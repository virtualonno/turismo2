#include "psx_thunks.h"
#include "race/race_block.h"
#include "psx_scratchpad.h"
#include "gt2_config.h"
#include "gt2_hud_layout.h"
#include "gt2_volume_ids.h"
#include "render/matrix.h"
#include "menu/menu_draw.h"
#include "race/race_session.h"
#include "race/race_sound_bank.h"
#include "audio/sound_driver.h"
#include "car/race_car_dimensions.h"
#include "race/race_entries.h"
#include "race/race_prim.h"
#include "render/matrix_translation.h"
#include "gte_inline.h"

enum {
    RACE_GEOMETRY_TYPE_ARCADE_RACE = 4,
    RACE_GEOMETRY_TYPE_SPLIT_SCREEN = 0,
    SKY_CLIP_EMPTY = 0,
    SKY_CLIP_TOP_LEFT = 1,
    SKY_CLIP_TOP_RIGHT = 2,
    SKY_CLIP_TOP_EDGE = 3,
    SKY_CLIP_BOTTOM_LEFT = 4,
    SKY_CLIP_DIAGONAL = 5,
    SKY_CLIP_SIDE_GAPS = 6,
    SKY_CLIP_CORNER_GAPS = 7,
    SKY_CLIP_FULL = 15,
    SKY_CLIP_CORNER_GAPS_MIRROR = 8,
    SKY_CLIP_SIDE_GAPS_MIRROR = 9,
    SKY_CLIP_DIAGONAL_MIRROR = 10,
    SKY_CLIP_BOTTOM_LEFT_MIRROR = 11,
    SKY_CLIP_TOP_EDGE_MIRROR = 12,
    SKY_CLIP_TOP_RIGHT_MIRROR = 13,
    SKY_CLIP_TOP_LEFT_MIRROR = 14
};

struct SkyScratch {
    unsigned char sky_transform_state[100];
    unsigned int *ot;
    unsigned char sky_ordering_table_gap[8];
    unsigned char *verts;
};

struct SkyScratchView {
    unsigned char sky_transform_state[100];
    unsigned int *volatile ot;
    unsigned char sky_ordering_table_gap[8];
    unsigned char *volatile verts;
};

struct RaceRowRevealTask {
    unsigned char row_reveal_state[8];
    void (*callback)(struct RaceRowRevealTask *);
    unsigned char row_reveal_callback_gap[4];
    short frame_counter;
    unsigned char row_reveal_frame_reserved[2];
};


char g_race_row_reveal_task[20];
void sound_voice_set_mute_flag(unsigned char *, int);

/* Subtract half the tire width from the absolute wheel offset and double the resulting distance in millimeters. */
static int race_calc_wheel_track_mm(int tire_width_code, int wheel_x)
{
    int tire_width_q12 = (tire_width_code * 40960 + 20480) / 1000;
    if (wheel_x < 0)
        wheel_x = -wheel_x;
    return ((wheel_x - (tire_width_q12 >> 1)) * 1000 >> 12) * 2;
}

void race_init_car_dimensions(struct RaceSimulationCarEntry *car, struct RaceCarSpec *slot)
{
    struct CarZoomSpec *bounds;
    int min_x, min_z, max_x, max_z;
    int bounds_scale_shift;
    int min_z_vector[3];

    if (car->motion.car_model == 0)
        return;

    bounds = car->motion.car_model->zoom;
    min_z = bounds->min_z;
    max_z = bounds->max_z;
    min_x = bounds->min_x;
    bounds_scale_shift = bounds->shift - 16;
    max_x = bounds->max_x;

    if (min_x < 0)
        min_x = -min_x;
    if (max_x < min_x)
        max_x = min_x;

    if (bounds_scale_shift >= 0) {
        min_z <<= bounds_scale_shift;
        max_z <<= bounds_scale_shift;
        max_x <<= bounds_scale_shift;
    } else {
        bounds_scale_shift = -bounds_scale_shift;
        min_z >>= bounds_scale_shift;
        max_z >>= bounds_scale_shift;
        max_x >>= bounds_scale_shift;
    }

    car->motion.zoom_offset = max_x << 4;
    slot->front_extent_mm = (-min_z * 1000) >> 12;
    slot->rear_extent_mm = (max_z * 1000) >> 12;

    {
        struct CarModelView *model = car->motion.car_model;
        slot->front_track_mm = race_calc_wheel_track_mm(slot->front_tire_width_code, model->wheels[0].v.vx);
        slot->rear_track_mm = race_calc_wheel_track_mm(slot->rear_tire_width_code, model->wheels[2].v.vx);
    }

    min_z_vector[0] = 0;
    min_z_vector[1] = 0;
    min_z_vector[2] = min_z << 4;
    matrix_translate_local((MATRIX *)&car->motion.render_matrix[0], (long *)min_z_vector);
}

void race_setup_car_wheels(struct RaceSimulationCarEntry *car)
{
    short front_wheel_params[4];
    short rear_wheel_params[4];
    int front_radius, front_width, front_profile_q12;
    int rear_radius, rear_width, rear_profile_q12;
    int wheel_index;
    int wheel_offset;
    struct RaceBlock *race;
    unsigned int car_flags;

    get_default_wheel_geometry_params((CarModelWheelDimensions *)car->motion.car_model,
                                      (WheelGeometryParams *)front_wheel_params,
                                      (WheelGeometryParams *)rear_wheel_params);

    rear_width = 0;
    front_width = 0;
    rear_radius = 0;
    front_radius = 0;
    rear_profile_q12 = 0;
    front_profile_q12 = 0;
    wheel_index = 0;
    while (1) {
        int x;
        int wheel_z;
        if (wheel_index >= 4)
            break;
        if ((wheel_index & 2) == 0) {
            front_radius = car->motion.data.gears.wheel_radius_q12[0];
            front_profile_q12 = 4096 - ((car->motion.data.gears.tire_sidewall[0] << 12) / front_radius);
            x = car->motion.data.front_half_track;
            front_width = car->motion.data.gears.tire_width[0];
        } else {
            rear_radius = car->motion.data.gears.wheel_radius_q12[1];
            rear_profile_q12 = 4096 - ((car->motion.data.gears.tire_sidewall[1] << 12) / rear_radius);
            x = car->motion.data.rear_half_track;
            rear_width = car->motion.data.gears.tire_width[1];
        }
        if ((wheel_index & 1) == 0)
            x = -x;
        wheel_z = car->motion.car_model->wheels[wheel_index].v.vz;
        car->motion.wheel_positions[wheel_index].base_position.v.vx = x;
        car->motion.wheel_positions[wheel_index].base_position.v.vy = 0;
        car->motion.wheel_positions[wheel_index].base_position.v.vz = wheel_z;
        wheel_index++;
    }

    race = race_active_block(g_race_block_base);
    car_flags = race->cars[car->car_slot_index].wheel_flags;
    wheel_offset = race_wheel_offsets_by_car_flags[(car_flags >> 8) & 3];

    front_wheel_params[0] = front_radius;
    front_wheel_params[1] = front_width;
    front_wheel_params[2] = front_profile_q12;
    rear_wheel_params[0] = rear_radius;
    rear_wheel_params[1] = rear_width;
    rear_wheel_params[2] = rear_profile_q12;
    front_wheel_params[3] = wheel_offset;
    rear_wheel_params[3] = wheel_offset;

    build_front_and_rear_wheel_geometry(car->motion.car_model->wheel_geometry, front_wheel_params, rear_wheel_params);
}

/* Set the mute flag on both voices of an initialized engine sound pair. */
static void race_configure_engine_voice_pair(unsigned char *engine)
{
    sound_voice_set_mute_flag(engine + 16, 1);
    sound_voice_set_mute_flag(engine + 28, 1);
}

int sound_bank_play_sample(int *, int, int, int, int);

unsigned int sound_bank_get_sample(int *bank_ref, unsigned int sample_index);
unsigned int sound_effect_voice_init(unsigned char *, unsigned int);

/* Initialize both engine sounds in mode zero or only the second in mode one, then bind four effect voices to shared bank samples. */
unsigned int race_init_car_voice(struct RaceCarVoiceState *voice, int *banks, int mode)
{
    voice->voice_mode = mode;
    voice->level = 0;
    voice->state_flags[1] = 0;
    voice->state_flags[0] = 0;
    switch (voice->voice_mode) {
    case 0:
        engine_sound_init(&voice->engine0, banks[0], 0, 0);
        engine_sound_init(&voice->engine1, banks[3], 0, 0);
        race_configure_engine_voice_pair(&voice->engine0);
        race_configure_engine_voice_pair(&voice->engine1);
        break;
    case 1:
        engine_sound_init(&voice->engine1, banks[0], 0, 0);
        break;
    }
    sound_effect_voice_init(&voice->effect_voice0, sound_bank_get_sample(&race_shared_effect_sound_bank, race_car_effect_sample_ids[0]));
    sound_effect_voice_init(&voice->effect_voice1, sound_bank_get_sample(&race_shared_effect_sound_bank, race_car_effect_sample_ids[1]));
    sound_effect_voice_init(&voice->effect_voice2, sound_bank_get_sample(&race_shared_effect_sound_bank, race_car_effect_sample_ids[2]));
    return sound_effect_voice_init(&voice->effect_voice3, sound_bank_get_sample(&race_shared_effect_sound_bank, race_car_effect_sample_ids[3]));
}

struct RaceVoiceStereoVolume {
    short l;
    short r;
};

union RaceVoiceVolumePair {
    struct RaceVoiceStereoVolume ch;
    unsigned int w;
};

void sound_effect_voice_update(unsigned char *, int, int, int, int);

/* Mix engine and effect voices using the car's pan and gain. Mode zero updates both engines; mode one updates only the second. */
void race_update_car_voice(struct RaceCarVoiceState *voice)
{
    union RaceVoiceVolumePair vol;
    int pan;
    int level;
    int gain;
    int left_volume;
    int right_volume;
    int base_priority;
    int effect_level;
    unsigned short rpm;

    pan = voice->pan_q12;
    level = voice->level;
    gain = voice->gain;
    pan = (pan + 4096) >> 1;
    pan = pan * 127 >> 12;
    rpm = voice->rpm;
    voice->engine0_gain = gain;
    voice->engine1_gain = gain;
    voice->engine0_rpm = rpm;
    voice->engine1_rpm = rpm;
    voice_pan_volume(&vol.ch, level, pan);
    left_volume = vol.ch.l;
    right_volume = vol.ch.r;
    left_volume = *(unsigned char *)&race_car_voice_volume_scale * left_volume / 255;
    right_volume = *(unsigned char *)&race_car_voice_volume_scale * right_volume / 255;
    { int t = left_volume; if (t > 16383) t = 16383; left_volume = t; }
    { int t = right_volume; if (t > 16383) t = 16383; right_volume = t; }
    voice->engine0_left_volume = left_volume * voice->engine0_level >> 14;
    voice->engine0_right_volume = right_volume * voice->engine0_level >> 14;
    voice->engine1_left_volume = left_volume * voice->engine1_level >> 14;
    voice->engine1_right_volume = right_volume * voice->engine1_level >> 14;
    if (voice->voice_mode == 1) {
        voice->engine1_left_volume = (long long)voice->engine1_left_volume * 3276 >> 12;
        voice->engine1_right_volume = (long long)voice->engine1_right_volume * 3276 >> 12;
    }
    base_priority = voice->priority_group * 6;
    engine_sound_set_priority(&voice->engine0, base_priority);
    engine_sound_set_priority(&voice->engine1, base_priority + 1);
    effect_level = voice->effect0_level;
    sound_effect_voice_update(&voice->effect_voice0, left_volume * effect_level >> 14, right_volume * effect_level >> 14, base_priority + 2, gain * voice->effect0_gain_scale >> 12);
    effect_level = voice->effect1_level;
    sound_effect_voice_update(&voice->effect_voice1, left_volume * effect_level >> 14, right_volume * effect_level >> 14, base_priority + 4, gain);
    effect_level = voice->effect2_level;
    sound_effect_voice_update(&voice->effect_voice2, left_volume * effect_level >> 14, right_volume * effect_level >> 14, base_priority + 3, gain * voice->effect2_gain_scale >> 12);
    effect_level = voice->effect3_level;
    sound_effect_voice_update(&voice->effect_voice3, left_volume * effect_level >> 14, right_volume * effect_level >> 14, base_priority + 3, gain * voice->effect3_gain_scale >> 12);
    if (voice->voice_mode == 0) {
        short oneshot = voice->oneshot_level;
        if (oneshot != 0)
            race_play_car_sound_effect(voice, 4, pan, oneshot * level >> 14);
    }
    switch (voice->voice_mode) {
    case 0:
        engine_sound_update(&voice->engine0);
    case 1:
        engine_sound_update(&voice->engine1);
        break;
    }
}

void sound_effect_voice_stop(unsigned char *sound);

/* Stop both engines in mode zero or only the second in mode one, then stop all four effect voices. */
void race_stop_car_voice(struct RaceCarVoiceState *voice)
{
    switch (voice->voice_mode) {
    case 0:
        engine_sound_stop(&voice->engine0);
    case 1:
        engine_sound_stop(&voice->engine1);
        break;
    }
    sound_effect_voice_stop(&voice->effect_voice0);
    sound_effect_voice_stop(&voice->effect_voice1);
    sound_effect_voice_stop(&voice->effect_voice2);
    sound_effect_voice_stop(&voice->effect_voice3);
}

/* Play an indexed shared-bank effect at the base priority of the car's six-priority voice group. */
void race_play_car_sound_effect(struct RaceCarVoiceState *voice, int effect_index, int pan, int level)
{
    int base_priority = voice->priority_group * 6;
    sound_bank_play_sample(&race_shared_effect_sound_bank, race_car_effect_sample_ids[effect_index], pan, level, base_priority);
}

int sound_bank_init_buffer(unsigned char *, unsigned char *, int);
int sound_bank_load_by_id(unsigned char *, int, int, int);

/* Initialize and load the requested bank only on the first call for this race context. */
void race_start_sound_bank_once(RaceSoundBankStartState *state, int bank_id)
{
    if (!state->sound_bank_started) {
        state->sound_bank_started = 1;
        sound_bank_init_buffer(state->sound_bank, state->sound_bank_buffer, 1280);
        sound_bank_load_by_id(state->sound_bank, bank_id, 0, 1);
    }
}

int car_id_to_sound_bank_group_index(unsigned int);
int sound_bank_load_slot(struct RaceSoundBankSlot *, int, int, int);
int sound_buffer_restore_state(int);
int sound_buffer_init_workspace(unsigned char *, int);

void race_setup_car_sound_banks(RaceSoundBankStartState *sound_context)
{
    int saved_sound_buffer_state;
    int car_count;
    int first_car_bank_id;
    int car_index;
    int bank_slot = 0;

    sound_buffer_init_workspace(sound_context->workspace, 1024);
    saved_sound_buffer_state = sound_buffer_state;
    car_count = 1;
    if (race_active_block(g_race_block_base)->race_type == 0)
        car_count = 2;
    first_car_bank_id = race_first_car_sound_bank_id;
    car_index = 0;
    while (1) {
        struct RaceBlockCar *car;
        int car_bank_id;
        int variant_bank_id;
        if (car_index >= car_count)
            break;
        car = &race_active_block(g_race_block_base)->cars[car_index];
        car_bank_id = first_car_bank_id + car_id_to_sound_bank_group_index(car->car_id) * 9;
        variant_bank_id = car_bank_id + car->sound_variant_index + 1;
        sound_bank_load_slot(&sound_context->slots[bank_slot++], car_bank_id, 1, 0);
        sound_bank_load_slot(&sound_context->slots[bank_slot++], variant_bank_id, 1, 0);
        car_index++;
    }
    if (car_count < 2) {
        sound_bank_load_slot(&sound_context->slots[bank_slot++], GT2_VOL_SOLO_BANK_A, 1, 1);
        sound_bank_load_slot(&sound_context->slots[bank_slot++], GT2_VOL_SOLO_BANK_B, 1, 1);
    }
    sound_buffer_restore_state(saved_sound_buffer_state);
}

struct RaceStereoSamplePair {
    unsigned char left_sample_id;
    unsigned char right_sample_id;
};

/* Play matching sample IDs once at center pan, or split distinct samples between the left and right channels. */
void race_play_stereo_sound_pair(int pair_index)
{
    unsigned char *sample_pairs = race_stereo_sample_pairs;
    struct RaceStereoSamplePair *pair = (struct RaceStereoSamplePair *)(sample_pairs + pair_index * 2);
    int left = pair->left_sample_id;
    int right = pair->right_sample_id;
    int *effect_bank = &race_shared_effect_sound_bank;

    if (left == right) {
        sound_bank_play_sample(effect_bank, right, 64, 0x4000, -1);
    } else {
        sound_bank_play_sample(effect_bank, left, 0, 0x4000, -1);
        sound_bank_play_sample(effect_bank, right, 127, 0x4000, -1);
    }
}

void race_update_row_reveal_task(struct RaceRowRevealTask *reveal_task);
int draw_task_register(struct RaceRowRevealTask *);
int draw_task_submit_gpu_commands(unsigned int *, int);

PSX_ENTRY_race_init_row_reveal_task();
/* Register the row reveal callback, reset its timer and initialize the GPU drawing environment. */
static void race_init_row_reveal_task_body(struct RaceRowRevealTask *task)
{
    unsigned int draw_env_commands[4];

    draw_task_register(task);
    task->callback = race_update_row_reveal_task;
    task->frame_counter = 0;
    draw_env_commands[0] = 0xe3000000;
    draw_env_commands[1] = 0xe403c140;
    draw_env_commands[2] = 0xe5000000;
    draw_env_commands[3] = 0xe1000020;
    draw_task_submit_gpu_commands(draw_env_commands, 4);
}

PSX_ENTRY_race_remove_row_reveal_task();
static void race_remove_row_reveal_task_body(unsigned int task)
{
    draw_task_remove(task);
}

PSX_ENTRY_race_update_row_reveal_task();
/* Reveal six rows at 40-frame intervals using VRAM copies and fading quads. Pause the timer while the reveal is blocked. */
static void race_update_row_reveal_task_body(struct RaceRowRevealTask *reveal_task)
{
    unsigned int gpu_commands[9];
    struct RaceBlock *race = race_active_block(g_race_block_base);
    int reveal_blocked;
    int row_index;

    reveal_blocked = race_row_reveal_block_flags[0] != 0 || race_row_reveal_block_flags[1] != 0;
    if (reveal_blocked)
        return;
    if (*(unsigned char *)&g_race_context != 0)
        return;
    if (race->mode_dispatch != 0)
        return;
    if (race->race_type != RACE_GEOMETRY_TYPE_ARCADE_RACE)
        return;
    reveal_task->frame_counter++;
    row_index = 0;
    for (;;) {
        int row_frame, command_word_count, row_top_y, source_row_y, row_bottom_y;
        if (row_index >= 6)
            break;
        row_frame = reveal_task->frame_counter - (row_index + 2) * 40;
        command_word_count = 0;
        row_top_y = 61 + row_index * 24;
        source_row_y = GT2_SCREEN_HEIGHT + row_top_y;
        row_bottom_y = 83 + row_index * 24;
        if (row_frame == 0)
            play_menu_sfx(1);
        if ((unsigned int)row_frame < 16) {
            short *copy_command = (short *)gpu_commands;
            command_word_count = 4;
            gpu_commands[0] = 0x80000000;
            copy_command[4] = 0;
            copy_command[2] = 0;
            copy_command[5] = row_top_y;
            copy_command[3] = source_row_y;
            copy_command[6] = 320;
            copy_command[7] = 22;
        }
        if ((unsigned int)(row_frame - 1) < 14) {
            short *fade_quad = (short *)(gpu_commands + command_word_count);
            int fade_step = 16 - row_frame;
            command_word_count += 5;
            *(unsigned int *)fade_quad = (fade_step << 3) | (fade_step << 11) | (fade_step << 19) | 0x2a000000;
            fade_quad[6] = 0;
            fade_quad[2] = 0;
            fade_quad[8] = 320;
            fade_quad[4] = 320;
            fade_quad[5] = row_top_y;
            fade_quad[3] = row_top_y;
            fade_quad[9] = row_bottom_y;
            fade_quad[7] = row_bottom_y;
        }
        if (command_word_count > 0)
            draw_task_submit_gpu_commands(gpu_commands, command_word_count);
        row_index++;
    }
}

static void race_clear_sky_translation(struct SkyScratch *sky_transform)
{
    matrix_set_translation_xyz(sky_transform, 0, 0, 0);
    /* GTE: clear the translation vector (TRX, TRY, TRZ) */
    GTE_ZERO_TRX();
    GTE_ZERO_TRY();
    GTE_ZERO_TRZ();
}

static void race_draw_sky_horizon(unsigned int *ordering_table_entry, RaceSkyView *view, RaceSkyMeshHeader *sky_data);

#define SKY_TRI_LOOP(TYPE, XY0, XY1, XY2) \
    unsigned int *ot = spad->ot; \
    TYPE *end = p + count; \
    if (count != 0) { \
        do { \
            int w0 = p->w0; \
            unsigned char *verts = spad->verts; \
            int w1 = p->w1; \
            unsigned char *vert0 = verts + ((w0 & 0xfff) << 3); \
            unsigned char *vert1 = verts + (((w0 >> 12) & 0xfff) << 3); \
            unsigned char *vert2 = verts + (((w1 >> 12) & 0xfff) << 3); \
            unsigned char *prim; \
            int flag; \
            unsigned int sxy0, sxy1, sxy2; \
            unsigned int sxy_and; \
            GTE_LOAD_VXY0_OFF(vert0, 0); \
            GTE_LOAD_VZ0_OFF(vert0, 4); \
            GTE_LOAD_VXY1_OFF(vert1, 0); \
            GTE_LOAD_VZ1_OFF(vert1, 4); \
            GTE_LOAD_VXY2_OFF(vert2, 0); \
            GTE_LOAD_VZ2_OFF(vert2, 4); \
            GTE_RTPT_B(); \
            prim = p->poly[buf]; \
            GTE_GET_FLAG(flag); \
            GTE_GET_SXY0(sxy0); \
            GTE_GET_SXY1(sxy1); \
            GTE_GET_SXY2(sxy2); \
            sxy_and = sxy0 & sxy1 & sxy2; \
            if (flag >= 0 && (sxy_and & 0x80008000) == 0) { \
                unsigned int *ot_p = ot; \
                unsigned int *poly_words = (unsigned int *)prim; \
                if (w0 > 0) \
                    ot_p++; \
                poly_words[(XY0) >> 2] = sxy0; \
                poly_words[(XY1) >> 2] = sxy1; \
                poly_words[(XY2) >> 2] = sxy2; \
                ADD_PRIM24(ot_p, prim); \
            } \
            p++; \
        } while (p != end); \
    }

#define SKY_QUAD_BODY(TYPE, XY0, XY1, XY2, XY3) \
    TYPE *p = ptr; \
    int buf = race_sky_primitive_buffer_index; \
    struct SkyScratchView *spad = PSX_SCRATCH(struct SkyScratchView); \
    unsigned int *ot = spad->ot; \
    TYPE *end = p + count; \
    if (count != 0) { \
        do { \
            int w0 = p->w0; \
            unsigned char *verts = spad->verts; \
            int w1 = p->w1; \
            unsigned char *vert0 = verts + ((w0 & 0xfff) << 3); \
            unsigned char *vert1 = verts + (((w0 >> 12) & 0xfff) << 3); \
            unsigned char *vert2 = verts + (((w1 >> 12) & 0xfff) << 3); \
            unsigned char *vert3 = verts + ((w1 & 0xfff) << 3); \
            unsigned char *prim; \
            unsigned int *poly_words; \
            int flag1, flag2; \
            unsigned int sxy0, sxy1, sxy2, sxy3; \
            unsigned int sxy_and; \
            GTE_LOAD_VXY0_OFF(vert0, 0); \
            GTE_LOAD_VZ0_OFF(vert0, 4); \
            GTE_LOAD_VXY1_OFF(vert1, 0); \
            GTE_LOAD_VZ1_OFF(vert1, 4); \
            GTE_LOAD_VXY2_OFF(vert2, 0); \
            GTE_LOAD_VZ2_OFF(vert2, 4); \
            GTE_RTPT_B(); \
            prim = p->poly[buf]; \
            GTE_GET_FLAG(flag1); \
            GTE_LOAD_VXY0_OFF(vert3, 0); \
            GTE_LOAD_VZ0_OFF(vert3, 4); \
            GTE_GET_SXY012_RTPS_NR(sxy0, sxy1, sxy2); \
            sxy_and = sxy0 & sxy1 & sxy2; \
            poly_words = (unsigned int *)prim; \
            poly_words[(XY0) >> 2] = sxy0; \
            poly_words[(XY1) >> 2] = sxy1; \
            poly_words[(XY3) >> 2] = sxy2; \
            GTE_GET_FLAG(flag2); \
            GTE_GET_SXY2(sxy3); \
            sxy_and &= sxy3; \
            if ((flag1 | flag2) >= 0 && (sxy_and & 0x80008000) == 0) { \
                unsigned int *ot_p = ot; \
                if (w0 > 0) \
                    ot_p++; \
                poly_words[(XY2) >> 2] = sxy3; \
                ADD_PRIM24(ot_p, prim); \
            } \
            p++; \
        } while (p != end); \
    } \
    return (unsigned char *)p;

/* Select the buffer before loading the mesh count and ordering table
 * for each triangle batch. */
static inline unsigned char *draw_sky_f3(SkyFlatTriangleRecord *ptr, RaceSkyMeshHeader *mesh, int previous_buffer_index)
{
    SkyFlatTriangleRecord *p = ptr;
    int buf = previous_buffer_index ^ 1;

    race_sky_primitive_buffer_index = buf;
    /* GTE/scratchpad memory barrier before reading PSX_SCRATCH. */
    __asm__ volatile ("" : : : "memory");
    {
        struct SkyScratchView *spad = PSX_SCRATCH(struct SkyScratchView);
        int count = mesh->f3_count;
        SKY_TRI_LOOP(SkyFlatTriangleRecord, 8, 12, 16)
    }
    return (unsigned char *)p;
}

/* Project and queue the sky mesh's Gouraud triangles, returning the next polygon batch. */
static inline unsigned char *draw_sky_g3(SkyG3Record *ptr, RaceSkyMeshHeader *mesh)
{
    SkyG3Record *p = ptr;
    int buf = race_sky_primitive_buffer_index;

    /* GTE/scratchpad memory barrier before reading PSX_SCRATCH. */
    __asm__ volatile ("" : : : "memory");
    {
        struct SkyScratchView *spad = PSX_SCRATCH(struct SkyScratchView);
        int count = mesh->g3_count;
        SKY_TRI_LOOP(SkyG3Record, 8, 16, 24)
    }
    return (unsigned char *)p;
}

/* Project flat textured sky triangles into the active packet buffer and return the next batch. */
static inline unsigned char *draw_sky_ft3(SkyFT3Record *ptr, RaceSkyMeshHeader *mesh)
{
    SkyFT3Record *p = ptr;
    int buf = race_sky_primitive_buffer_index;

    /* GTE/scratchpad memory barrier before reading PSX_SCRATCH. */
    __asm__ volatile ("" : : : "memory");
    {
        struct SkyScratchView *spad = PSX_SCRATCH(struct SkyScratchView);
        int count = mesh->ft3_count;
        SKY_TRI_LOOP(SkyFT3Record, 8, 16, 24)
    }
    return (unsigned char *)p;
}

/* Project textured Gouraud sky triangles and return the cursor after the batch. */
static inline unsigned char *draw_sky_gt3(SkyGT3Record *ptr, RaceSkyMeshHeader *mesh)
{
    SkyGT3Record *p = ptr;
    int buf = race_sky_primitive_buffer_index;

    /* GTE/scratchpad memory barrier before reading PSX_SCRATCH. */
    __asm__ volatile ("" : : : "memory");
    {
        struct SkyScratchView *spad = PSX_SCRATCH(struct SkyScratchView);
        int count = mesh->gt3_count;
        SKY_TRI_LOOP(SkyGT3Record, 8, 20, 32)
    }
    return (unsigned char *)p;
}

static inline unsigned char *draw_sky_f4(SkyFlatQuadRecord *ptr, int count) { SKY_QUAD_BODY(SkyFlatQuadRecord, 8, 12, 16, 20) }
/* Project and queue the Gouraud sky quads, advancing past every record including rejected quads. */
static inline unsigned char *draw_sky_g4(SkyG4Record *ptr, int count) { SKY_QUAD_BODY(SkyG4Record, 8, 16, 24, 32) }
/* Project and queue flat textured sky quads and return the next batch. */
static inline unsigned char *draw_sky_ft4(SkyFT4Record *ptr, int count) { SKY_QUAD_BODY(SkyFT4Record, 8, 16, 24, 32) }
/* Project textured Gouraud sky quads and return the cursor after the batch. */
static inline unsigned char *draw_sky_gt4(SkyGT4Record *ptr, int count) { SKY_QUAD_BODY(SkyGT4Record, 8, 20, 32, 44) }

/* Suppress the horizon for race type zero while split recording is enabled. */
static inline int sky_horizon_suppressed_by_split_recording(struct RaceBlock *race)
{
    return !g_split_recording_disabled && race->race_type == RACE_GEOMETRY_TYPE_SPLIT_SCREEN;
}

/* Allow horizon fill only at frame intervals of at least two and outside the split-recording exclusion. */
static inline int should_draw_sky_horizon(void)
{
    struct RaceBlock *blocks = (struct RaceBlock *)g_race_block_base;
    struct RaceBlock *race = &blocks[1];
    int mode = race->frame_interval;
    int draw_horizon = 1;

    if (mode < 2)
        draw_horizon = 0;
    else if (sky_horizon_suppressed_by_split_recording(race))
        draw_horizon = 0;
    return draw_horizon;
}

void race_draw_sky(unsigned int *ordering_table, RaceSkyView *view, RaceSkyMeshHeader *sky_mesh, int skip_polygons)
{
    long sky_rotation[8];
    struct SkyScratch *sky_scratch = PSX_SCRATCH(struct SkyScratch);

    *(struct RaceSkyViewTransform *)sky_scratch = view->view.block;
    matrix_set_identity(sky_rotation);
    matrix_rotate_local_y((struct CameraMatrix *)sky_rotation, 2048);
    matrix_postmultiply_transform((MATRIX *)sky_scratch, (MATRIX *)sky_rotation);
    race_clear_sky_translation(sky_scratch);
    sky_scratch->ot = ordering_table;

    if (skip_polygons == 0) {
        unsigned int vertex_count = sky_mesh->vertex_count;
        unsigned char *sky_vertices = (unsigned char *)(sky_mesh + 1);
        unsigned char *polygon_cursor;
        int previous_buffer_index;

        sky_scratch->verts = sky_vertices;
        polygon_cursor = sky_vertices + (vertex_count << 3);
        previous_buffer_index = race_sky_primitive_buffer_index;
        polygon_cursor = draw_sky_f3((SkyFlatTriangleRecord *)polygon_cursor, sky_mesh, previous_buffer_index);
        polygon_cursor = draw_sky_f4((SkyFlatQuadRecord *)polygon_cursor, sky_mesh->f4_count);
        polygon_cursor = draw_sky_g3((SkyG3Record *)polygon_cursor, sky_mesh);
        polygon_cursor = draw_sky_g4((SkyG4Record *)polygon_cursor, sky_mesh->g4_count);
        polygon_cursor = draw_sky_ft3((SkyFT3Record *)polygon_cursor, sky_mesh);
        polygon_cursor = draw_sky_ft4((SkyFT4Record *)polygon_cursor, sky_mesh->ft4_count);
        polygon_cursor = draw_sky_gt3((SkyGT3Record *)polygon_cursor, sky_mesh);
        polygon_cursor = draw_sky_gt4((SkyGT4Record *)polygon_cursor, sky_mesh->gt4_count);
    }

    if (should_draw_sky_horizon()) {
        race_draw_sky_horizon(sky_scratch->ot + 1, view, sky_mesh);
    }
}

/* Emit a flat triangle covering part of the sky or ground at the horizon. */
static inline void emit_sky_f3(unsigned int *ordering_table_entry, unsigned int fill_color, int x0, int y0, int x1, int y1, int x2, int y2)
{
    short *p = gpu_alloc_flat_triangle(ordering_table_entry, fill_color);
    p[2] = x0;
    p[3] = y0;
    p[4] = x1;
    p[5] = y1;
    p[6] = x2;
    p[7] = y2;
}

/* Emit a flat quad covering part of the sky or ground at the horizon. */
static inline void emit_sky_f4(unsigned int *ordering_table_entry, unsigned int fill_color, int x0, int y0, int x1, int y1, int x2, int y2, int x3, int y3)
{
    short *p = (short *)gpu_alloc_flat_quad((unsigned long *)ordering_table_entry, fill_color);
    p[2] = x0;
    p[3] = y0;
    p[4] = x1;
    p[5] = y1;
    p[6] = x2;
    p[7] = y2;
    p[8] = x3;
    p[9] = y3;
}

static void race_draw_sky_horizon(unsigned int *ordering_table_entry, RaceSkyView *view, RaceSkyMeshHeader *sky_data)
{
    int width;
    int height;
    int projection_distance;
    int horizontal_scale_q12, vertical_scale_q12;
    int horizontal_distance_delta, vertical_distance_delta, horizon_normal_z;
    int negative_horizontal_delta, negative_vertical_delta;
    int top_left_distance, top_right_distance, bottom_left_distance, bottom_right_distance;
    int horizon_clip_mask;
    unsigned int sky_color, ground_color;
    unsigned int opposite_fill_color, bottom_right_color;
    int y_left, x_top, y_right, x_bottom;
    short *primitive_coords;

    width = view->view.fields.width;
    projection_distance = view->view.fields.projection_distance;
    horizontal_scale_q12 = (width << 12) / projection_distance;
    height = view->view.fields.height;
    vertical_scale_q12 = (height << 12) / projection_distance;

    horizontal_distance_delta = (-view->view.fields.rotation[0][1] * horizontal_scale_q12) >> 13;
    vertical_distance_delta = (-view->view.fields.rotation[1][1] * vertical_scale_q12) >> 13;
    horizon_clip_mask = 0;
    horizon_normal_z = view->view.fields.rotation[2][1];

    negative_horizontal_delta = -horizontal_distance_delta;
    negative_vertical_delta = -vertical_distance_delta;
    top_left_distance = horizontal_distance_delta + vertical_distance_delta + horizon_normal_z;
    if (top_left_distance >= 0) {
        horizon_clip_mask |= 0x01;
        horizon_clip_mask ^= 0x30;
    }
    top_right_distance = negative_horizontal_delta + vertical_distance_delta + horizon_normal_z;
    if (top_right_distance >= 0) {
        horizon_clip_mask |= 0x02;
        horizon_clip_mask ^= 0x60;
    }
    bottom_left_distance = horizontal_distance_delta + negative_vertical_delta + horizon_normal_z;
    if (bottom_left_distance >= 0) {
        horizon_clip_mask |= 0x04;
        horizon_clip_mask ^= 0x90;
    }
    bottom_right_distance = negative_horizontal_delta + negative_vertical_delta + horizon_normal_z;
    if (bottom_right_distance >= 0) {
        horizon_clip_mask |= 0x08;
        horizon_clip_mask ^= 0xc0;
    }

    sky_color = sky_data->sky_color & 0xffffff;
    ground_color = sky_data->ground_color & 0xffffff;
    opposite_fill_color = sky_color;
    bottom_right_color = ground_color;
    if (horizon_clip_mask & 8) {
        opposite_fill_color = ground_color;
        bottom_right_color = sky_color;
    }

    y_left = 0;
    if (horizon_clip_mask & 0x10)
        y_left = (height * top_left_distance) / (top_left_distance - bottom_left_distance);
    x_top = 0;
    if (horizon_clip_mask & 0x20)
        x_top = (width * top_left_distance) / (top_left_distance - top_right_distance);
    y_right = 0;
    if (horizon_clip_mask & 0x40)
        y_right = (height * top_right_distance) / (top_right_distance - bottom_right_distance);
    x_bottom = 0;
    if (horizon_clip_mask & 0x80)
        x_bottom = (width * bottom_left_distance) / (bottom_left_distance - bottom_right_distance);

    switch (horizon_clip_mask & 0xf) {
    case SKY_CLIP_EMPTY:
    case SKY_CLIP_FULL:
        primitive_coords = (short *)menu_alloc_clip(ordering_table_entry, bottom_right_color);
        primitive_coords[0] = 0;
        primitive_coords[1] = 0;
        primitive_coords[2] = width;
        primitive_coords[3] = height;
        break;
    case SKY_CLIP_TOP_LEFT:
    case SKY_CLIP_TOP_LEFT_MIRROR:
        emit_sky_f3(ordering_table_entry, opposite_fill_color, 0, 0, 0, y_left, x_top, 0);
        emit_sky_f3(ordering_table_entry, bottom_right_color, x_top, 0, width, 0, width, height);
        emit_sky_f4(ordering_table_entry, bottom_right_color, x_top, 0, 0, y_left, width, height, 0, height);
        break;
    case SKY_CLIP_TOP_RIGHT:
    case SKY_CLIP_TOP_RIGHT_MIRROR:
        emit_sky_f3(ordering_table_entry, opposite_fill_color, x_top, 0, width, 0, width, y_right);
        emit_sky_f3(ordering_table_entry, bottom_right_color, x_top, 0, 0, 0, 0, height);
        emit_sky_f4(ordering_table_entry, bottom_right_color, x_top, 0, width, y_right, 0, height, width, height);
        break;
    case SKY_CLIP_TOP_EDGE:
    case SKY_CLIP_TOP_EDGE_MIRROR:
        emit_sky_f4(ordering_table_entry, opposite_fill_color, 0, y_left, 0, 0, width, y_right, width, 0);
        emit_sky_f4(ordering_table_entry, bottom_right_color, 0, y_left, 0, height, width, y_right, width, height);
        break;
    case SKY_CLIP_BOTTOM_LEFT:
    case SKY_CLIP_BOTTOM_LEFT_MIRROR:
        emit_sky_f3(ordering_table_entry, opposite_fill_color, x_bottom, height, 0, height, 0, y_left);
        emit_sky_f3(ordering_table_entry, bottom_right_color, x_bottom, height, 0, 0, 0, y_left);
        emit_sky_f4(ordering_table_entry, bottom_right_color, x_bottom, height, 0, 0, width, height, width, 0);
        break;
    case SKY_CLIP_DIAGONAL:
    case SKY_CLIP_DIAGONAL_MIRROR:
        emit_sky_f4(ordering_table_entry, opposite_fill_color, x_top, 0, 0, 0, x_bottom, height, 0, height);
        emit_sky_f4(ordering_table_entry, bottom_right_color, x_top, 0, width, 0, x_bottom, height, width, height);
        break;
    case SKY_CLIP_CORNER_GAPS:
    case SKY_CLIP_CORNER_GAPS_MIRROR:
        emit_sky_f3(ordering_table_entry, opposite_fill_color, x_bottom, height, width, y_right, width, 0);
        emit_sky_f3(ordering_table_entry, bottom_right_color, x_bottom, height, width, y_right, width, height);
        emit_sky_f4(ordering_table_entry, opposite_fill_color, x_bottom, height, width, 0, 0, height, 0, 0);
        break;
    case SKY_CLIP_SIDE_GAPS:
    case SKY_CLIP_SIDE_GAPS_MIRROR:
        break;
    }
}

unsigned char race_car_effect_sample_ids[6] = { 17, 11, 15, 14, 10, 5 };
unsigned char race_stereo_sample_pairs[4] = { 0, 1, 2, 3 };
int race_sky_primitive_buffer_index = 0;
int race_sky_reserved_words[4] = { 0 };
const unsigned char race_sky_primitive_sizes[16] = {
    12, 12, 20, 24, 24, 24, 32, 36, 12, 12, 20, 24, 12, 12, 20, 24
};
