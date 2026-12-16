#include "race_block.h"
#include "psx_scratchpad.h"
#include "gt2_config.h"
#include "gt2_hud_layout.h"
#include "gt2_volume_ids.h"
#include "race_car_dimensions.h"
#include "race_entries.h"
#include "race_prim.h"

void matrix_set_translation_xyz(void *, int, int, int);

char g_race_row_reveal_task[20];
extern void draw_task_remove(unsigned int task);
void sound_voice_set_mute_flag(void *, int);

/* Subtract half the tire width from the absolute wheel offset and double the resulting distance in millimeters. */
static int race_calc_wheel_track_mm(int tire_width_code, int wheel_x)
{
    int tire_width_q12 = (tire_width_code * 40960 + 20480) / 1000;
    if (wheel_x < 0)
        wheel_x = -wheel_x;
    return ((wheel_x - (tire_width_q12 >> 1)) * 1000 >> 12) * 2;
}

extern void matrix_translate_local(void *, void *);

struct RaceCarGeometryState {
    unsigned char pad_00[2076];
    char min_z_vector_storage;
    unsigned char pad_81d[91];
    char *car_model;
    int half_width_q16;
};

struct RaceCarDimensionSlot {
    unsigned char pad_00[8];
    short negative_z_extent_mm;
    short positive_z_extent_mm;
    unsigned char pad_0c[8];
    short front_track_mm;
    short rear_track_mm;
    unsigned char pad_18[80];
    unsigned char front_tire_width_code;
    unsigned char rear_tire_width_code;
};

struct RaceCarWheelLayout {
    unsigned char pad_00[32];
    short front_wheel_x;
    unsigned char pad_22[14];
    short rear_wheel_x;
};

void race_init_car_dimensions(void *car_data, void *slot_data)
{
    struct RaceCarDimensionSlot *slot = (struct RaceCarDimensionSlot *)((char *)slot_data);
    struct RaceCarGeometryState *car = (struct RaceCarGeometryState *)((char *)car_data);
    char *bounds;
    int min_x, min_z, max_x, max_z;
    int bounds_scale_shift;
    int min_z_vector[3];

    if (car->car_model == 0)
        return;

    bounds = *(char **)(2160 + car->car_model);
    min_z = *(short *)(bounds + 64);
    max_z = *(short *)(bounds + 72);
    min_x = *(short *)(bounds + 60);
    bounds_scale_shift = *(unsigned short *)(bounds + 76) - 16;
    max_x = *(short *)(bounds + 68);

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

    car->half_width_q16 = max_x << 4;
    slot->negative_z_extent_mm = (-min_z * 1000) >> 12;
    slot->positive_z_extent_mm = (max_z * 1000) >> 12;

    {
        struct RaceCarWheelLayout *model = (struct RaceCarWheelLayout *)(car->car_model);
        slot->front_track_mm = race_calc_wheel_track_mm(slot->front_tire_width_code, model->front_wheel_x);
        slot->rear_track_mm = race_calc_wheel_track_mm(slot->rear_tire_width_code, model->rear_wheel_x);
    }

    min_z_vector[0] = 0;
    min_z_vector[1] = 0;
    min_z_vector[2] = min_z << 4;
    matrix_translate_local(&car->min_z_vector_storage, min_z_vector);
}

extern unsigned char g_race_block_base;
extern short race_wheel_offsets_by_car_flags[];
extern void get_default_wheel_geometry_params(void *, void *, void *);
extern void build_front_and_rear_wheel_geometry(void *, void *, void *);

void race_setup_car_wheels(void *car_data)
{
    struct WheelPos {
        short x;
        short y;
        short z;
        short pad;
    };
    struct CarModel {
        char pad[32];
        struct WheelPos wheels[4];
    };
    char *car = (char *)car_data;
    short front_wheel_params[4];
    short rear_wheel_params[4];
    int front_radius, front_width, front_profile_q12;
    int rear_radius, rear_width, rear_profile_q12;
    int wheel_index;
    int wheel_offset;
    struct RaceBlock *race;
    unsigned int car_flags;

    get_default_wheel_geometry_params(*(void **)(2168 + car), front_wheel_params, rear_wheel_params);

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
            front_radius = *(short *)(car + 1040);
            front_profile_q12 = 4096 - ((*(short *)(car + 1052) << 12) / front_radius);
            x = *(short *)(car + 68);
            front_width = *(short *)(car + 1048);
        } else {
            rear_radius = *(short *)(car + 1042);
            rear_profile_q12 = 4096 - ((*(short *)(car + 1054) << 12) / rear_radius);
            x = *(short *)(car + 70);
            rear_width = *(short *)(car + 1050);
        }
        if ((wheel_index & 1) == 0)
            x = -x;
        wheel_z = ((struct CarModel *)(*(void **)(car + 2168)))->wheels[wheel_index].z;
        *(short *)(car + wheel_index * 16 + 1996) = x;
        *(short *)(car + wheel_index * 16 + 1998) = 0;
        *(short *)(car + wheel_index * 16 + 2000) = wheel_z;
        wheel_index++;
    }

    race = race_active_block(&g_race_block_base);
    car_flags = race->cars[*(short *)(car + 12)].wheel_flags;
    wheel_offset = race_wheel_offsets_by_car_flags[(car_flags >> 8) & 3];

    front_wheel_params[0] = front_radius;
    front_wheel_params[1] = front_width;
    front_wheel_params[2] = front_profile_q12;
    rear_wheel_params[0] = rear_radius;
    rear_wheel_params[1] = rear_width;
    rear_wheel_params[2] = rear_profile_q12;
    front_wheel_params[3] = wheel_offset;
    rear_wheel_params[3] = wheel_offset;

    build_front_and_rear_wheel_geometry(*(char **)(car + 2168) + 64, front_wheel_params, rear_wheel_params);
}

struct RaceCarVoiceState {
    unsigned char voice_mode;
    unsigned char priority_group;
    short gain;
    unsigned short rpm;
    short effect0_gain_scale;
    short effect2_gain_scale;
    short effect3_gain_scale;
    short level;
    unsigned char pad_0e[2];
    short pan_q12;
    unsigned char pad_12[4];
    short engine0_level;
    short engine1_level;
    short effect0_level;
    short effect1_level;
    short effect2_level;
    short effect3_level;
    short oneshot_level;
    unsigned char engine0;
    unsigned char pad_25[7];
    unsigned short engine0_rpm;
    short engine0_gain;
    short engine0_left_volume;
    short engine0_right_volume;
    unsigned char pad_34[24];
    unsigned char engine1;
    unsigned char pad_4d[7];
    unsigned short engine1_rpm;
    short engine1_gain;
    short engine1_left_volume;
    short engine1_right_volume;
    unsigned char pad_5c[24];
    unsigned char effect_voice0;
    unsigned char pad_75[7];
    unsigned char effect_voice1;
    unsigned char pad_7d[7];
    unsigned char effect_voice2;
    unsigned char pad_85[7];
    unsigned char effect_voice3;
};

/* Set the mute flag on both voices of an initialized engine sound pair. */
static void race_configure_engine_voice_pair(struct RaceCarVoiceState *engine)
{
    sound_voice_set_mute_flag(&engine->pan_q12, 1);
    sound_voice_set_mute_flag(&engine->effect1_level, 1);
}

extern unsigned char race_car_effect_sample_ids[6];
extern int race_shared_effect_sound_bank;
int sound_bank_play_sample(void *, int, int, int, int);

void engine_sound_init(void *, void *, int, int);
unsigned int sound_bank_get_sample(unsigned int arg1, unsigned int arg2);
unsigned int sound_effect_voice_init(void *, unsigned int);

/* Initialize both engine sounds in mode zero or only the second in mode one, then bind four effect voices to shared bank samples. */
unsigned int race_init_car_voice(unsigned char *voice, int *banks, int mode)
{
    voice[0] = mode;
    *(short *)(12 + voice) = 0;
    voice[149] = 0;
    voice[148] = 0;
    switch (voice[0]) {
    case 0:
        engine_sound_init(voice + 36, banks[0], 0, 0);
        engine_sound_init(voice + 76, banks[3], 0, 0);
        race_configure_engine_voice_pair(voice + 36);
        race_configure_engine_voice_pair(voice + 76);
        break;
    case 1:
        engine_sound_init(voice + 76, banks[0], 0, 0);
        break;
    }
    sound_effect_voice_init(voice + 116, sound_bank_get_sample(&race_shared_effect_sound_bank, race_car_effect_sample_ids[0]));
    sound_effect_voice_init(voice + 124, sound_bank_get_sample(&race_shared_effect_sound_bank, race_car_effect_sample_ids[1]));
    sound_effect_voice_init(voice + 132, sound_bank_get_sample(&race_shared_effect_sound_bank, race_car_effect_sample_ids[2]));
    return sound_effect_voice_init(voice + 140, sound_bank_get_sample(&race_shared_effect_sound_bank, race_car_effect_sample_ids[3]));
}

extern int race_car_voice_volume_scale;
void voice_pan_volume(void *, int, int);
void engine_sound_set_priority(void *s, unsigned char prio);
void engine_sound_update(void *);
void sound_effect_voice_update(void *, int, int, int, int);

/* Mix engine and effect voices using the car's pan and gain. Mode zero updates both engines; mode one updates only the second. */
void race_update_car_voice(struct RaceCarVoiceState *voice)
{
    union {
        struct { short l; short r; } ch;
        unsigned int w;
    } vol;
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

void engine_sound_stop(void *);
unsigned int sound_effect_voice_stop(unsigned int arg1);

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
    int base_priority = ((unsigned char *)voice)[1] * 6;
    sound_bank_play_sample(&race_shared_effect_sound_bank, race_car_effect_sample_ids[effect_index], pan, level, base_priority);
}

int sound_bank_init_buffer(void *, void *, int);
int sound_bank_load_by_id(void *, int, int, int);

/* Initialize and load the requested bank only on the first call for this race context. */
void race_start_sound_bank_once(unsigned char *context, int bank_id)
{
    struct RaceState {
        unsigned char pad[0x11d702];
        unsigned char sound_bank_started;
    };
    struct RaceState *state = (struct RaceState *)context;
    unsigned char *sound_bank;

    if (!state->sound_bank_started) {
        state->sound_bank_started = 1;
        sound_bank = context + 0xd4394;
        sound_bank_init_buffer(sound_bank, context + 0xd43a0, 1280);
        sound_bank_load_by_id(sound_bank, bank_id, 0, 1);
    }
}

extern int sound_buffer_state;
extern unsigned short race_first_car_sound_bank_id;
int car_id_to_sound_bank_group_index(unsigned int);
int sound_bank_load_slot(void *, int, int, int);
int sound_buffer_restore_state(int);
int sound_buffer_init_workspace(void *, int);

void race_setup_car_sound_banks(void *sound_context)
{
    struct RaceSoundBankSlot {
        unsigned char data[12];
    };
    struct RaceSoundBankContext {
        unsigned char pad0[0xd48a0];
        struct RaceSoundBankSlot slots[4];
        unsigned char buf[1024];
    };
    int saved_sound_buffer_state;
    int car_count;
    int first_car_bank_id;
    int car_index;
    int bank_slot = 0;

    sound_buffer_init_workspace(((struct RaceSoundBankContext *)sound_context)->buf, 1024);
    saved_sound_buffer_state = sound_buffer_state;
    car_count = 1;
    if (race_active_block(&g_race_block_base)->race_type == 0)
        car_count = 2;
    first_car_bank_id = race_first_car_sound_bank_id;
    car_index = 0;
    while (1) {
        struct RaceBlockCar *car;
        int car_bank_id;
        int variant_bank_id;
        if (car_index >= car_count)
            break;
        car = &race_active_block(&g_race_block_base)->cars[car_index];
        car_bank_id = first_car_bank_id + car_id_to_sound_bank_group_index(car->car_id) * 9;
        variant_bank_id = car_bank_id + car->sound_variant_index + 1;
        sound_bank_load_slot(&((struct RaceSoundBankContext *)sound_context)->slots[bank_slot++], car_bank_id, 1, 0);
        sound_bank_load_slot(&((struct RaceSoundBankContext *)sound_context)->slots[bank_slot++], variant_bank_id, 1, 0);
        car_index++;
    }
    if (car_count < 2) {
        sound_bank_load_slot(&((struct RaceSoundBankContext *)sound_context)->slots[bank_slot++], GT2_VOL_SOLO_BANK_A, 1, 1);
        sound_bank_load_slot(&((struct RaceSoundBankContext *)sound_context)->slots[bank_slot++], GT2_VOL_SOLO_BANK_B, 1, 1);
    }
    sound_buffer_restore_state(saved_sound_buffer_state);
}

extern unsigned char race_stereo_sample_pairs[4];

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

static void race_update_row_reveal_task(unsigned char *reveal_task);
int draw_task_register(void *);
int draw_task_submit_gpu_commands(void *, int);

__asm__(".text\n"
        ".align 2\n"
        ".globl race_init_row_reveal_task\n"
        "race_init_row_reveal_task:\n"
        "\tla $4, g_race_row_reveal_task\n");
static void race_init_row_reveal_task(char *task) __asm__(".L_race_init_row_reveal_task_body");
/* Register the row reveal callback, reset its timer and initialize the GPU drawing environment. */
static void race_init_row_reveal_task(char *task)
{
    unsigned int draw_env_commands[4];

    draw_task_register(task);
    *(void (**)(unsigned char *))(task + 8) = race_update_row_reveal_task;
    *(short *)(task + 16) = 0;
    draw_env_commands[0] = 0xe3000000;
    draw_env_commands[1] = 0xe403c140;
    draw_env_commands[2] = 0xe5000000;
    draw_env_commands[3] = 0xe1000020;
    draw_task_submit_gpu_commands(draw_env_commands, 4);
}

__asm__(".text\n"
        ".align 2\n"
        ".globl race_remove_row_reveal_task\n"
        "race_remove_row_reveal_task:\n"
        "\tla $4, g_race_row_reveal_task\n");
static void race_remove_row_reveal_task(void *task) __asm__(".L_race_remove_row_reveal_task_body");
static void race_remove_row_reveal_task(void *task)
{
    draw_task_remove(task);
}

extern unsigned char race_row_reveal_block_flags[];

void play_menu_sfx(int);

__asm__(".text\n"
        ".align 2\n"
        ".globl race_update_row_reveal_task\n"
        "race_update_row_reveal_task:\n"
        "\tlui $4, %hi(g_race_row_reveal_task)\n"
        "\taddiu $4, $4, %lo(g_race_row_reveal_task)\n");
static void race_update_row_reveal_task(unsigned char *reveal_task)
    __asm__(".L_race_update_row_reveal_task_body");
/* Reveal six rows at 40-frame intervals using VRAM copies and fading quads. Pause the timer while the reveal is blocked. */
static void race_update_row_reveal_task(unsigned char *reveal_task)
{
    unsigned int gpu_commands[9];
    struct RaceBlock *race = race_active_block(&g_race_block_base);
    int reveal_blocked;
    int row_index;

    reveal_blocked = race_row_reveal_block_flags[0] != 0 || race_row_reveal_block_flags[1] != 0;
    if (reveal_blocked)
        return;
    if (*(unsigned char *)&g_race_context != 0)
        return;
    if (race->mode_dispatch != 0)
        return;
    if (race->race_type != 4)
        return;
    (*(short *)(reveal_task + 16))++;
    row_index = 0;
    for (;;) {
        int row_frame, command_word_count, row_top_y, source_row_y, row_bottom_y;
        if (row_index >= 6)
            break;
        row_frame = *(short *)(reveal_task + 16) - (row_index + 2) * 40;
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

static void race_clear_sky_translation(void *sky_transform)
{
    matrix_set_translation_xyz(sky_transform, 0, 0, 0);
    /* GTE: clear the translation vector (TRX, TRY, TRZ) */
    __asm__ volatile ("ctc2 $0, $5");
    __asm__ volatile ("ctc2 $0, $6");
    __asm__ volatile ("ctc2 $0, $7");
}

extern long *matrix_set_identity(long *m);
extern void matrix_rotate_local_y(void *, int);
extern void matrix_postmultiply_transform(void *, void *);
static void race_draw_sky_horizon(void *, void *, void *);
extern int race_sky_primitive_buffer_index;
extern unsigned char g_split_recording_disabled;

struct SkyScratch {
    int pad0[25];
    unsigned int *ot;
    int pad1[2];
    unsigned char *verts;
};

#define SKY_TRI_LOOP(XY0, XY1, XY2) \
    unsigned int *ot = spad->ot; \
    void *end = p + count; \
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
            __asm__ volatile ("lwc2 $0, 0(%0)" : : "r"(vert0)); \
            __asm__ volatile ("lwc2 $1, 4(%0)" : : "r"(vert0)); \
            __asm__ volatile ("lwc2 $2, 0(%0)" : : "r"(vert1)); \
            __asm__ volatile ("lwc2 $3, 4(%0)" : : "r"(vert1)); \
            __asm__ volatile ("lwc2 $4, 0(%0)" : : "r"(vert2)); \
            __asm__ volatile ("lwc2 $5, 4(%0)" : : "r"(vert2)); \
            __asm__ volatile ("c2 0x280030"); \
            prim = p->poly[buf]; \
            __asm__ volatile ("cfc2 %0, $31" : "=r"(flag)); \
            __asm__ volatile ("mfc2 %0, $12" : "=r"(sxy0)); \
            __asm__ volatile ("mfc2 %0, $13" : "=r"(sxy1)); \
            __asm__ volatile ("mfc2 %0, $14" : "=r"(sxy2)); \
            sxy_and = sxy0 & sxy1 & sxy2; \
            if (flag >= 0 && (sxy_and & 0x80008000) == 0) { \
                unsigned int *ot_p = ot; \
                if (w0 > 0) \
                    ot_p++; \
                *(unsigned int *)(prim + XY0) = sxy0; \
                *(unsigned int *)(prim + XY1) = sxy1; \
                *(unsigned int *)(prim + XY2) = sxy2; \
                ADD_PRIM24(ot_p, prim); \
            } \
            p++; \
        } while ((void *)p != end); \
    }

#define SKY_QUAD_BODY(PRIM_SIZE, XY0, XY1, XY2, XY3) \
    struct { int w0; int w1; unsigned char poly[2][PRIM_SIZE]; } *p = ptr; \
    int buf = race_sky_primitive_buffer_index; \
    volatile struct SkyScratch *spad = PSX_SCRATCH(volatile struct SkyScratch); \
    unsigned int *ot = spad->ot; \
    void *end = p + count; \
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
            int flag1, flag2; \
            unsigned int sxy0, sxy1, sxy2, sxy3; \
            unsigned int sxy_and; \
            __asm__ volatile ("lwc2 $0, 0(%0)" : : "r"(vert0)); \
            __asm__ volatile ("lwc2 $1, 4(%0)" : : "r"(vert0)); \
            __asm__ volatile ("lwc2 $2, 0(%0)" : : "r"(vert1)); \
            __asm__ volatile ("lwc2 $3, 4(%0)" : : "r"(vert1)); \
            __asm__ volatile ("lwc2 $4, 0(%0)" : : "r"(vert2)); \
            __asm__ volatile ("lwc2 $5, 4(%0)" : : "r"(vert2)); \
            __asm__ volatile ("c2 0x280030"); \
            prim = p->poly[buf]; \
            __asm__ volatile ("cfc2 %0, $31" : "=r"(flag1)); \
            __asm__ volatile ("lwc2 $0, 0(%0)" : : "r"(vert3)); \
            __asm__ volatile ("lwc2 $1, 4(%0)" : : "r"(vert3)); \
            __asm__ volatile (".set noreorder\n\tmfc2 %0, $12\n\tmfc2 %1, $13\n\tmfc2 %2, $14\n\tc2 0x180001\n\t.set reorder" : "=r"(sxy0), "=r"(sxy1), "=r"(sxy2)); \
            sxy_and = sxy0 & sxy1 & sxy2; \
            *(unsigned int *)(prim + XY0) = sxy0; \
            *(unsigned int *)(prim + XY1) = sxy1; \
            *(unsigned int *)(prim + XY3) = sxy2; \
            __asm__ volatile ("cfc2 %0, $31" : "=r"(flag2)); \
            __asm__ volatile ("mfc2 %0, $14" : "=r"(sxy3)); \
            sxy_and &= sxy3; \
            if ((flag1 | flag2) >= 0 && (sxy_and & 0x80008000) == 0) { \
                unsigned int *ot_p = ot; \
                if (w0 > 0) \
                    ot_p++; \
                *(unsigned int *)(prim + XY2) = sxy3; \
                ADD_PRIM24(ot_p, prim); \
            } \
            p++; \
        } while ((void *)p != end); \
    } \
    return p;

/* Select the buffer before loading the mesh count and ordering table
 * for each triangle batch. */
static inline void *draw_sky_f3(struct SkyFlatTriangleRecord *ptr, unsigned char *mesh, int previous_buffer_index)
{
    struct { int w0; int w1; unsigned char poly[2][20]; } *p = ptr;
    int buf = previous_buffer_index ^ 1;

    race_sky_primitive_buffer_index = buf;
    /* GTE/scratchpad memory barrier before reading PSX_SCRATCH. */
    __asm__ volatile ("" : : : "memory");
    {
        volatile struct SkyScratch *spad = PSX_SCRATCH(volatile struct SkyScratch);
        int count = *(unsigned short *)(mesh + 16);
        SKY_TRI_LOOP(8, 12, 16)
    }
    return p;
}

/* Project and queue the sky mesh's Gouraud triangles, returning the next polygon batch. */
static inline void *draw_sky_g3(SkyG3Record *ptr, unsigned char *mesh)
{
    struct { int w0; int w1; unsigned char poly[2][28]; } *p = ptr;
    int buf = race_sky_primitive_buffer_index;

    /* GTE/scratchpad memory barrier before reading PSX_SCRATCH. */
    __asm__ volatile ("" : : : "memory");
    {
        volatile struct SkyScratch *spad = PSX_SCRATCH(volatile struct SkyScratch);
        int count = *(unsigned short *)(mesh + 20);
        SKY_TRI_LOOP(8, 16, 24)
    }
    return p;
}

/* Project flat textured sky triangles into the active packet buffer and return the next batch. */
static inline void *draw_sky_ft3(SkyFT3Record *ptr, unsigned char *mesh)
{
    struct { int w0; int w1; unsigned char poly[2][32]; } *p = ptr;
    int buf = race_sky_primitive_buffer_index;

    /* GTE/scratchpad memory barrier before reading PSX_SCRATCH. */
    __asm__ volatile ("" : : : "memory");
    {
        volatile struct SkyScratch *spad = PSX_SCRATCH(volatile struct SkyScratch);
        int count = *(unsigned short *)(mesh + 24);
        SKY_TRI_LOOP(8, 16, 24)
    }
    return p;
}

/* Project textured Gouraud sky triangles and return the cursor after the batch. */
static inline void *draw_sky_gt3(SkyGT3Record *ptr, unsigned char *mesh)
{
    struct { int w0; int w1; unsigned char poly[2][40]; } *p = ptr;
    int buf = race_sky_primitive_buffer_index;

    /* GTE/scratchpad memory barrier before reading PSX_SCRATCH. */
    __asm__ volatile ("" : : : "memory");
    {
        volatile struct SkyScratch *spad = PSX_SCRATCH(volatile struct SkyScratch);
        int count = *(unsigned short *)(mesh + 28);
        SKY_TRI_LOOP(8, 20, 32)
    }
    return p;
}

static inline void *draw_sky_f4(struct SkyFlatQuadRecord *ptr, int count) { SKY_QUAD_BODY(24, 8, 12, 16, 20) }
/* Project and queue the Gouraud sky quads, advancing past every record including rejected quads. */
static inline void *draw_sky_g4(SkyG4Record *ptr, int count) { SKY_QUAD_BODY(36, 8, 16, 24, 32) }
/* Project and queue flat textured sky quads and return the next batch. */
static inline void *draw_sky_ft4(SkyFT4Record *ptr, int count) { SKY_QUAD_BODY(40, 8, 16, 24, 32) }
/* Project textured Gouraud sky quads and return the cursor after the batch. */
static inline void *draw_sky_gt4(SkyGT4Record *ptr, int count) { SKY_QUAD_BODY(52, 8, 20, 32, 44) }

/* Suppress the horizon for race type zero while split recording is enabled. */
static inline int sky_horizon_suppressed_by_split_recording(struct RaceBlock *race)
{
    return !g_split_recording_disabled && race->race_type == 0;
}

/* Allow horizon fill only at frame intervals of at least two and outside the split-recording exclusion. */
static inline int should_draw_sky_horizon(void)
{
    struct RaceBlock *blocks = (struct RaceBlock *)&g_race_block_base;
    struct RaceBlock *race = &blocks[1];
    int mode = race->frame_interval;
    int draw_horizon = 1;

    if (mode < 2)
        draw_horizon = 0;
    else if (sky_horizon_suppressed_by_split_recording(race))
        draw_horizon = 0;
    return draw_horizon;
}

unsigned int race_draw_sky(ordering_table, view, sky_mesh, skip_polygons)
    void *ordering_table;
    void *view;
    void *sky_mesh;
    int skip_polygons;
{
    struct SkyViewTransformBlock {
        int transform_words[26];
    };
    long sky_rotation[8];
    struct SkyScratch *sky_scratch = PSX_SCRATCH(struct SkyScratch);

    *(struct SkyViewTransformBlock *)sky_scratch = *(struct SkyViewTransformBlock *)((unsigned char *)view + 8);
    matrix_set_identity(sky_rotation);
    matrix_rotate_local_y(sky_rotation, 2048);
    matrix_postmultiply_transform(sky_scratch, sky_rotation);
    race_clear_sky_translation(sky_scratch);
    sky_scratch->ot = (unsigned int *)ordering_table;

    if (skip_polygons == 0) {
        unsigned int vertex_count = *(unsigned int *)((unsigned char *)sky_mesh + 12);
        unsigned char *sky_vertices = (unsigned char *)sky_mesh + 32;
        void *polygon_cursor;
        int previous_buffer_index;

        sky_scratch->verts = sky_vertices;
        polygon_cursor = sky_vertices + (vertex_count << 3);
        previous_buffer_index = race_sky_primitive_buffer_index;
        polygon_cursor = draw_sky_f3(polygon_cursor, sky_mesh, previous_buffer_index);
        polygon_cursor = draw_sky_f4(polygon_cursor, *(unsigned short *)((unsigned char *)sky_mesh + 18));
        polygon_cursor = draw_sky_g3(polygon_cursor, sky_mesh);
        polygon_cursor = draw_sky_g4(polygon_cursor, *(unsigned short *)((unsigned char *)sky_mesh + 22));
        polygon_cursor = draw_sky_ft3(polygon_cursor, sky_mesh);
        polygon_cursor = draw_sky_ft4(polygon_cursor, *(unsigned short *)((unsigned char *)sky_mesh + 26));
        polygon_cursor = draw_sky_gt3(polygon_cursor, sky_mesh);
        polygon_cursor = draw_sky_gt4(polygon_cursor, *(unsigned short *)((unsigned char *)sky_mesh + 30));
    }

    if (should_draw_sky_horizon()) {
        race_draw_sky_horizon(sky_scratch->ot + 1, view, sky_mesh);
    }
}

extern void *menu_alloc_clip(void *, unsigned int);
unsigned long *gpu_alloc_flat_quad(unsigned long *, unsigned long);
extern void *gpu_alloc_flat_triangle(void *ot, long color);

/* Emit a flat triangle covering part of the sky or ground at the horizon. */
static inline void emit_sky_f3(unsigned int *ordering_table_entry, unsigned int fill_color, int x0, int y0, int x1, int y1, int x2, int y2)
{
    short *p = (short *)gpu_alloc_flat_triangle(ordering_table_entry, fill_color);
    p[2] = x0;
    p[3] = y0;
    p[4] = x1;
    p[5] = y1;
    p[6] = x2;
    p[7] = y2;
}

/* Emit a flat quad covering part of the sky or ground at the horizon. */
static inline void emit_sky_f4(unsigned long *ordering_table_entry, unsigned int fill_color, int x0, int y0, int x1, int y1, int x2, int y2, int x3, int y3)
{
    short *p = (short *)gpu_alloc_flat_quad(ordering_table_entry, fill_color);
    p[2] = x0;
    p[3] = y0;
    p[4] = x1;
    p[5] = y1;
    p[6] = x2;
    p[7] = y2;
    p[8] = x3;
    p[9] = y3;
}

static void race_draw_sky_horizon(void *ordering_table_entry, void *view, void *sky_data)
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

    width = *(unsigned short *)(102 + (char *)view);
    projection_distance = *(unsigned short *)((char *)view + 100);
    horizontal_scale_q12 = (width << 12) / projection_distance;
    height = *(unsigned short *)((char *)view + 104);
    vertical_scale_q12 = (height << 12) / projection_distance;

    horizontal_distance_delta = (-*(short *)((char *)view + 10) * horizontal_scale_q12) >> 13;
    vertical_distance_delta = (-*(short *)((char *)view + 16) * vertical_scale_q12) >> 13;
    horizon_clip_mask = 0;
    horizon_normal_z = *(short *)((char *)view + 22);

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

    sky_color = *(unsigned int *)((char *)sky_data + 4) & 0xffffff;
    ground_color = *(unsigned int *)((char *)sky_data + 8) & 0xffffff;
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
    case 0:
    case 15:
        primitive_coords = (short *)menu_alloc_clip(ordering_table_entry, bottom_right_color);
        primitive_coords[0] = 0;
        primitive_coords[1] = 0;
        primitive_coords[2] = width;
        primitive_coords[3] = height;
        break;
    case 1:
    case 14:
        emit_sky_f3(ordering_table_entry, opposite_fill_color, 0, 0, 0, y_left, x_top, 0);
        emit_sky_f3(ordering_table_entry, bottom_right_color, x_top, 0, width, 0, width, height);
        emit_sky_f4(ordering_table_entry, bottom_right_color, x_top, 0, 0, y_left, width, height, 0, height);
        break;
    case 2:
    case 13:
        emit_sky_f3(ordering_table_entry, opposite_fill_color, x_top, 0, width, 0, width, y_right);
        emit_sky_f3(ordering_table_entry, bottom_right_color, x_top, 0, 0, 0, 0, height);
        emit_sky_f4(ordering_table_entry, bottom_right_color, x_top, 0, width, y_right, 0, height, width, height);
        break;
    case 3:
    case 12:
        emit_sky_f4(ordering_table_entry, opposite_fill_color, 0, y_left, 0, 0, width, y_right, width, 0);
        emit_sky_f4(ordering_table_entry, bottom_right_color, 0, y_left, 0, height, width, y_right, width, height);
        break;
    case 4:
    case 11:
        emit_sky_f3(ordering_table_entry, opposite_fill_color, x_bottom, height, 0, height, 0, y_left);
        emit_sky_f3(ordering_table_entry, bottom_right_color, x_bottom, height, 0, 0, 0, y_left);
        emit_sky_f4(ordering_table_entry, bottom_right_color, x_bottom, height, 0, 0, width, height, width, 0);
        break;
    case 5:
    case 10:
        emit_sky_f4(ordering_table_entry, opposite_fill_color, x_top, 0, 0, 0, x_bottom, height, 0, height);
        emit_sky_f4(ordering_table_entry, bottom_right_color, x_top, 0, width, 0, x_bottom, height, width, height);
        break;
    case 7:
    case 8:
        emit_sky_f3(ordering_table_entry, opposite_fill_color, x_bottom, height, width, y_right, width, 0);
        emit_sky_f3(ordering_table_entry, bottom_right_color, x_bottom, height, width, y_right, width, height);
        emit_sky_f4(ordering_table_entry, opposite_fill_color, x_bottom, height, width, 0, 0, height, 0, 0);
        break;
    case 6:
    case 9:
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
