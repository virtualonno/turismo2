/*
 * Race 3D vehicle/wheel/sprite rendering, LOD/material selection, SPU car
 * audio update/suspend/resume wrappers, and race tick-rate control.
 */
#include "race/race_block.h"
#include "gt2_config.h"
#include "gt2_timing.h"
#include <string.h>
#include <sys/types.h>
#include <libgte.h>
#include "race/camera_path.h"
#include "car/race_car_data.h"
#include "race/race_context.h"
#include "race/race_session.h"
#include "car/race_car_dimensions.h"
#include "race_ui/race_hud_display.h"
#include "car/race_car_simulation.h"
#include "race/race_entries.h"
#include "race/race_hooks.h"
#include "race/race_timing.h"
#include "race/race_view_setup.h"
#include "psx_intrinsics.h"


enum {
    RACE_INPUT_MODE_STANDARD = 0,
    RACE_INPUT_MODE_RECORDED = 1,
    RACE_INPUT_MODE_PLAYER_THRESHOLD = 2,
    RACE_VOICE_SUSPENDED_NO = 0,
    RACE_VOICE_SUSPENDED_YES = 1,
    RACE_SURFACE_DETAIL_ROAD = 0,
    RACE_SURFACE_DETAIL_GRASS = 1,
    RACE_SURFACE_DETAIL_GRAVEL = 2,
    RACE_RACE_TYPE_RECORDED = 0,
    RACE_RACE_TYPE_GHOST = 1,
    RACE_RACE_TYPE_ARCADE = 2,
    RACE_RACE_TYPE_SIMULATION = 3,
    RACE_AUDIO_MODE_NORMAL = 0,
    RACE_AUDIO_MODE_PLAYER = 1,
    RACE_AUDIO_MODE_OPPONENT = 2,
    RACE_AUDIO_MODE_GHOST = 3,
    RACE_AUDIO_MODE_REPLAY = 5,
    RACE_PAD_TYPE_ROW_ONE = 7,
    RACE_PAD_TYPE_ROW_THREE = 14,
    RACE_GHOST_CAR_WORK_OFFSET = 0xc0a8,
    RACE_GHOST_CAR_SETUP_OFFSET = 0x1519a,
    RACE_GHOST_CAR_SOURCE_OFFSET = 0x14fda,
    RACE_TYPE_RECORD = 1,
    RACE_TYPE_SPECIAL = 10,
    RACE_HUD_MODE_OPPONENT = 4,
    RACE_HUD_MODE_REPLAY = 11
};

struct RaceOtLayer g_race_ot_layer;

/* Octagonal L-inf distance approximation (max + 11/32*mid + 1/4*min) for LOD & audio attenuation. */
static void race_render_car_lod_for_view(struct RaceSimulationCarEntry *car, struct RaceRenderView *view, int replay)
{
    struct VehicleRenderParams params;
    struct RaceSimulationCarEntry *sortedCar, *previousCar;
    VECTOR *cameraOffset;
    long *carPosition, *cameraPosition;
    unsigned int largestDelta, middleDelta, smallestDelta, swapDelta;
    int cameraDistance, attenuationScale, useNearAttenuation, audioAttenuation;
    int surface0Count, surface1Count, surface2Count, i, cur, hidePlayerOrDirtFractionQ12, setting, lodOverride;
    unsigned char materialVariant, ok;
    struct RaceEntry *raceEntry;
    unsigned verticalDelta;

    carPosition = (long *)car->motion.render_matrix[0].t;
    cameraPosition = view->matrix.t;
    cameraOffset = (VECTOR *)car->motion.voice_offset;
    cameraOffset->vx = carPosition[0] - cameraPosition[0];
    cameraOffset->vy = carPosition[1] - cameraPosition[1];
    cameraOffset->vz = smallestDelta = carPosition[2] - cameraPosition[2];
    largestDelta = cameraOffset->vx;
    verticalDelta = cameraOffset->vy;
    if ((int)largestDelta < 0) largestDelta = -largestDelta;
    middleDelta = (int)verticalDelta < 0 ? -verticalDelta : verticalDelta;
    if ((int)smallestDelta < 0) smallestDelta = -smallestDelta;
    if (largestDelta < middleDelta) { swapDelta = largestDelta; largestDelta = middleDelta; middleDelta = swapDelta; }
    if (largestDelta < smallestDelta) { swapDelta = largestDelta; largestDelta = smallestDelta; smallestDelta = swapDelta; }
    if (middleDelta < smallestDelta) { swapDelta = middleDelta; middleDelta = smallestDelta; smallestDelta = swapDelta; }
    cameraDistance = largestDelta + (middleDelta >> 1) + (smallestDelta >> 2);
    audioAttenuation = cameraDistance >> 16;
    attenuationScale = 0x80000;
    useNearAttenuation = !g_race_context.entries[0].flag && car->input_mode < RACE_INPUT_MODE_PLAYER_THRESHOLD;
    if (useNearAttenuation)
        attenuationScale = 0x18000;
    if (replay && cameraDistance >= 0x640000)
        return;
    /* Start hardware division early so it overlaps linked-list insertion before mflo. */
    MIPS_DIV_START(attenuationScale, audioAttenuation + 1);
    car->motion.camera_distance = cameraDistance;
    if (!replay) {
        previousCar = 0;
        for (sortedCar = g_race_context.sorted; sortedCar; sortedCar = sortedCar->next) {
            if (cameraDistance < sortedCar->motion.camera_distance)
                break;
            previousCar = sortedCar;
        }
        if (!previousCar)
            g_race_context.sorted = car;
        else
            previousCar->next = car;
        car->next = sortedCar;
    }
    MIPS_MFLO(audioAttenuation);
    if (audioAttenuation > 16384)
        audioAttenuation = 16384;
    if (audioAttenuation < 1024 && car->input_mode < 2)
        audioAttenuation = 0;
    car->motion.voice_volume = audioAttenuation;
    if (car->reset_flag)
        return;
    if (car->car_slot_index != view->player)
        hidePlayerOrDirtFractionQ12 = 0;
    else
        hidePlayerOrDirtFractionQ12 = view->hide_player_car != 0;
    if (hidePlayerOrDirtFractionQ12)
        return;
    surface2Count = surface1Count = surface0Count = 0;
    for (i = 0; i < 4; i++) {
        switch (car->motion.wheels[i].surface_detail) {
        case RACE_SURFACE_DETAIL_ROAD: surface0Count++; break;
        case RACE_SURFACE_DETAIL_GRASS: surface1Count++; break;
        case RACE_SURFACE_DETAIL_GRAVEL: surface2Count++; break;
        }
    }
    materialVariant = 0;
    if (surface0Count < surface1Count) {
        materialVariant = 1;
        if (surface1Count < surface2Count)
            materialVariant = 2;
    } else if (surface0Count < surface2Count)
        materialVariant = 2;
    if (!replay) {
        int player = car->car_slot_index;
        lodOverride = player == view->player;
        if (car->input_mode == RACE_INPUT_MODE_RECORDED) {
            cur = car->motion.camera_distance;
            if (!race_is_recorded_car_enabled())
                goto entries;
            ok = g_race_context.enabled;
        check:
            if (!ok)
                return;
            switch (setting = g_race_type_selection) {
            case RACE_SURFACE_DETAIL_ROAD:
                if (race_is_recorded_car_enabled())
                    return;
            case RACE_SURFACE_DETAIL_GRASS:
            ghost_lod:
                materialVariant = 3;
                lodOverride = 3;
                break;
            case RACE_SURFACE_DETAIL_GRAVEL:
                if (cur < 0x30000)
                    goto ghost_lod;
                break;
            case RACE_RACE_TYPE_SIMULATION:
                if (cur < 0x50000)
                    goto ghost_lod;
                break;
            }
            goto done;
        entries:
            {
                int offset = sizeof(g_race_context.header);
                raceEntry = (struct RaceEntry *)((char *)&g_race_context + offset);
                if (raceEntry->countdown_current || raceEntry->flag)
                    goto done;
                ok = ((struct RaceContextPayload *)raceEntry)->enabled;
                goto check;
            }
        }
    } else
        lodOverride = 3;
done:
    params.lod_override = lodOverride;
    params.material_variant = materialVariant;
    params.brake_lights = car->motion.brake_input != 0;
    params.draw_shadow = 1;
    params.model_data = car->motion.car_model;
    params.matrix = car->motion.render_matrix[0];
    params.prev_matrix = car->motion.render_matrix[1];
    hidePlayerOrDirtFractionQ12 = ((int)car->motion.dust_accumulator << 12) / 600000;
    if (hidePlayerOrDirtFractionQ12 >= 4096)
        hidePlayerOrDirtFractionQ12 = 4096;
    params.gloss_intensity = (unsigned int)((4096 - hidePlayerOrDirtFractionQ12) * 3) >> 7;
    params.clut = 0x7fd7;
    params.texture_page = 9;
    {
        int j;
        j = 0;
        for (;;) {
            int track, y, angle, height, x;
            if (j >= 4)
                break;
            params.wheels[j].pos = car->motion.wheel_positions[j].current;
            track = car->motion.data.camber[j >> 1];
            angle = car->motion.wheels[j].steer_angle;
            height = car->motion.wheels[j].spin_angle;
            y = -track;
            if (j & 1) {
                x = angle + 1024;
                y = track;
            } else {
                x = angle - 1024;
            }
            params.wheels[j].x = x;
            params.wheels[j].y = y;
            params.wheels[j].z = height;
            j++;
        }
    }
    render_vehicle_model_lod(view, &params, replay);
}

unsigned int race_start_car_voice(struct RaceSimulationCarEntry *car)
{
    unsigned int voiceResult;
    int usePlayerParams = car->input_mode >= RACE_INPUT_MODE_PLAYER_THRESHOLD;
    if (usePlayerParams)
        voiceResult = race_init_car_voice(&car->motion.voice, (int *)((char *)&g_race_player_voice_params + car->car_slot_index * 24), 0);
    else
        voiceResult = race_init_car_voice(&car->motion.voice, (int *)((char *)&g_race_slot_voice_params + car->is_turbo * 12), 1);
    car->motion.voice_suspended = RACE_VOICE_SUSPENDED_NO;
    return voiceResult;
}

void race_stop_car_voice_from_state(struct RaceSimulationCarEntry *car)
{
    race_stop_car_voice(&car->motion.voice);
}

static void race_suspend_car_voice(struct RaceSimulationCarEntry *car)
{
    car->motion.voice_suspended = RACE_VOICE_SUSPENDED_YES;
    race_stop_car_voice_from_state(car);
}

static unsigned int race_resume_car_voice(struct RaceSimulationCarEntry *car)
{
    unsigned int voiceResult;

    car->motion.voice_suspended = 0;
    voiceResult = race_start_car_voice(car);
    return voiceResult;
}

/* Computes stereo pan, distance attenuation, Doppler pitch shift, and exhaust
 * or tire-screech voice levels relative to the active viewport camera. */
static void race_update_car_voice_params(struct RaceSimulationCarEntry *carState, int voiceIndex, struct RaceViewport *viewport)
{
    struct RaceSimulationCarEntry *car = carState;
    struct VoiceView *voiceView = (struct VoiceView *)viewport;
    SVECTOR carDirection, velocityVector;
    SVECTOR *panDir, *right;
    char *entries;
    int offset;
    int voiceVolume, level, ref, range, ratio, boost;
    unsigned char replay;
    int throttle, brake, clutch;
    int road, front_grip, rear_grip, n0, n1, n5, front_slip, rear_slip, i;

    voiceVolume = car->motion.voice_volume;
    if (car->motion.voice_suspended)
        voiceVolume = 0;
    car->motion.voice.priority_group = voiceView->player == car->car_slot_index ? 1 : voiceIndex + 1;
    car->motion.voice.level = voiceVolume;
    panDir = (SVECTOR *)(((u_long)&carDirection + 3) & ~3);
    right = &voiceView->right;
    normalize_scaled_vector(&carDirection, (VECTOR *)car->motion.voice_offset);
    do {
        SVECTOR *up = &voiceView->up;
        car->motion.voice.pan_right_q12 = gte_svector_dot_q12(panDir, right);
        car->motion.voice.pan_q12 = gte_svector_dot_q12(&carDirection, up);
    } while (0);
    do {
        offset = sizeof(g_race_context.header);
        entries = (char *)&g_race_context + offset;
        ref = ((struct RaceContextPayload *)entries)->doppler_reference_speed;
        range = voiceView->range;
        ratio = 4096;
        if (range < ref >> 1) {
            int a, b;
            SVECTOR *velp = &velocityVector;
            a = normalize_scaled_vector(velp, (VECTOR *)car->motion.translation_delta);
            a = a * gte_svector_dot_q12(&carDirection, velp) >> 12;
            b = range * gte_svector_dot_q12(&carDirection, &voiceView->forward) >> 12;
            ratio = ((long long)(ref + b) << 12) / (ref + a);
        }
        level = voiceVolume;
    } while (0);
    throttle = 8192;
    brake = 16384;
    clutch = 4915;
    car->motion.voice.gain = ratio;
    replay = ((struct RaceEntry *)entries)->flag != 0;
    voiceVolume = 4096;
    if (replay)
        voiceVolume = 12288;
    if (car->car_slot_index == voiceView->player) {
        unsigned char normal = !replay;
        if (normal && car->motion.impact_timer == race_simulation_fps) {
            int fade = car->motion.impact_strength << 3;
            if (fade >= 4096)
                fade = 4096;
            race_play_car_sound_effect(&car->motion.voice, 5, 64, fade << 14 >> 12);
        }
        switch (car->input_mode) {
        case RACE_AUDIO_MODE_OPPONENT:
        case RACE_AUDIO_MODE_GHOST:
            voiceVolume = 12288;
            if (!voiceView->inside) {
                car->motion.voice.gain = 4096;
                car->motion.voice.pan_right_q12 = 0;
                car->motion.voice.pan_q12 = 0;
                level = 16384;
                if (voiceView->wide) {
                    throttle = 12288;
                    brake = 6144;
                    clutch = 12288;
                } else {
                    throttle = 8601;
                    brake = 11059;
                    clutch = 8601;
                }
            }
            break;
        }
    }
    {
        int t = throttle * car->motion.engine_feedback_gain;
        int b = brake * car->motion.engine_feedback_pitch;
        boost = car->motion.boost_delta;
        car->motion.voice.level = level;
        car->motion.voice.rpm = (unsigned short)car->motion.rpm;
        car->motion.voice.engine0_level = t >> 7;
        car->motion.voice.engine1_level = b >> 7;
    }
    if (boost >= 0)
        car->motion.voice.oneshot_level = boost << 2;
    else
        car->motion.voice.oneshot_level = 0;
    car->motion.voice.effect0_gain_scale = (car->motion.previous_rpm << 12) / 6144;
    car->motion.voice.effect0_level = clutch * car->motion.boost_level >> 7;

    road = 0;
    front_grip = 0;
    rear_grip = 0;
    n0 = 0;
    n1 = 0;
    n5 = 0;
    front_slip = 0;
    rear_slip = 0;
    for (i = 0; i < 4; i++) {
        switch (car->motion.wheels[i].surface_type) {
        case RACE_AUDIO_MODE_NORMAL:
            n0++;
            road += car->motion.wheels[i].feedback_pan;
            break;
        case RACE_AUDIO_MODE_PLAYER:
            n1++;
            front_grip += car->motion.wheels[i].feedback_pan;
            front_slip += car->motion.wheels[i].surface_feedback;
            break;
        case RACE_AUDIO_MODE_REPLAY:
            n5++;
            rear_grip += car->motion.wheels[i].feedback_pan;
            rear_slip += car->motion.wheels[i].surface_feedback;
            break;
        }
    }
    if (n0)
        road = (road << 4) * voiceVolume >> 12;
    if (n1) {
        front_grip = (front_grip << 6) * voiceVolume >> 12;
        front_slip = (front_slip << 7) / n1;
    }
    if (n5) {
        rear_slip = (rear_slip << 7) / n5;
        rear_grip = (rear_grip << 4) * voiceVolume >> 12;
        rear_slip = rear_slip * 614 >> 12;
    }
    {
        int v = road;
        if (v > 16384) v = 16384;
        car->motion.voice.effect1_level = v;
        v = front_grip;
        if (v > 16384) v = 16384;
        car->motion.voice.effect2_level = v;
        v = front_slip;
        if (v > 16383) v = 16383;
        car->motion.voice.effect2_gain_scale = v;
        v = rear_grip;
        if (v > 16384) v = 16384;
        car->motion.voice.effect3_level = v;
        v = rear_slip;
        if (v > 16383) v = 16383;
        car->motion.voice.effect3_gain_scale = v;
    }
    race_update_car_voice(&car->motion.voice);
}

/* Install the movie pad source and bind the selected port to its race input record. */
void race_pad_open(struct RaceRecordBinding *binding, int index)
{
    unsigned char *base;
    pad_port_push_source((struct PadVibSource *)binding, index, &g_movie_pad_table);
    base = g_race_block_base;
    binding->record = base + (10 + 82 * index);
}

/* Selects the eleven-control mapping row: pad types 5 and 7 use row 1, type 2 uses row 2, type 14 uses row 3, and all others use row 0. */
static inline int race_pad_layout(int type)
{
    int mode = 0;
    switch (type) {
    case RACE_AUDIO_MODE_REPLAY:
    case RACE_PAD_TYPE_ROW_ONE:
        mode = 1;
        break;
    case RACE_AUDIO_MODE_OPPONENT:
        mode = 2;
        break;
    case RACE_PAD_TYPE_ROW_THREE:
        mode = 3;
        break;
    }
    return mode;
}

void race_pad_update(struct RacePadState * pad)
{
    struct RacePadState *p = (struct RacePadState *)pad;
    unsigned char *table;
    unsigned char *map;
    unsigned int in_held, in_pressed, in_released, in_repeat;
    unsigned int out_held, out_pressed, out_released, out_repeat;
    int mode;
    int i, off;
    char *outp;
    char *inp;
    int max;
    unsigned int one;

    movie_pad_poll(p->hw, p->raw_btn);
    p->analog = p->raw_analog;
    table = p->table;
    mode = race_pad_layout(p->type);
    map = table + mode * 11;
    out_held = 0;
    out_pressed = 0;
    out_released = 0;
    out_repeat = 0;
    i = 0;
    one = 1;
    inp = (char *)p + 120;
    max = 127;
    outp = (char *)p + 156;
    in_held = p->raw_btn[0];
    in_pressed = p->raw_btn[1];
    in_released = p->raw_btn[2];
    in_repeat = p->raw_btn[3];
    off = 2;
    p->out_analog.mask = 0;
    for (; ; off += 2, i++) {
        int code;
        if (i >= 11)
            break;
        code = map[i];
        if (code < 128) {
            unsigned int src = one << code;
            unsigned int dst = one << i;
            if (in_held & src) out_held |= dst;
            if (in_pressed & src) out_pressed |= dst;
            if (in_released & src) out_released |= dst;
            if (in_repeat & src) out_repeat |= dst;
        } else {
            int axis = code & 31;
            int val = ((unsigned short *)inp)[axis + 1];
            unsigned int bit = one << axis;
            if (p->analog.mask & bit) {
                p->out_analog.mask |= one << i;
                if (code >= 160) {
                    if (code < 192)
                        val = max - val;
                    else if (code >= 224 && val < 128)
                        val = max - val;
                    else
                        val = val - 128;
                    if (val < 0) val = 0;
                    if (val >= 128) val = 127;
                    val = (val << 1) | (val >> 7);
                }
                *(unsigned short *)(outp + off) = val;
            }
        }
    }
    p->out_btn[0] = out_held;
    p->out_btn[1] = out_pressed;
    p->out_btn[2] = out_released;
    p->out_btn[3] = out_repeat;
}

/* Clear the simulation state and retain the requested mode and current course record. */
void race_sim_init_once(struct RaceInitState *state, int mode)
{
    memset(state, 0, sizeof(*state));
    state->mode = mode;
    state->entry = get_current_course_record();
}

/* Update each linked car's voice relative to the single active viewport. */
void race_update_car_audio_1p(struct RaceSimState *sim, struct RaceViewport *vp)
{
    struct RaceSimulationCarEntry *car = ((struct RaceContextPayload *)sim)->sorted;
    int carIndex;

    for (carIndex = 0; car; carIndex++) {
        race_update_car_voice_params(car, carIndex + 1, vp);
        car = car->next;
    }
}

void race_update_car_audio_2p(struct RaceSimState *sim, struct RaceViewport *vp)
{
    int playerIndex;

    for (playerIndex = 0; ; playerIndex++) {
        int carOffset = playerIndex * 2880 + 388;
        if (playerIndex >= 2)
            break;
        race_update_car_voice_params((struct RaceSimulationCarEntry *)((char *)sim + carOffset), 0, (struct RaceViewport *)((char *)vp + playerIndex * 272));
    }
}

void race_suspend_car_audio(char *sim)
{
    int i = 0;
    struct RaceContextPayload *entries = (struct RaceContextPayload *)g_race_context.entries;

    for (; ; i++) {
        struct RaceSimulationCarEntry *car;
        int offset = i * 2880 + 388;
        if (i >= entries->car_count)
            break;
        car = (struct RaceSimulationCarEntry *)(sim + offset);
        if (car->active)
            race_suspend_car_voice(car);
    }
}

void race_resume_car_audio(char *sim)
{
    int i = 0;
    struct RaceContextPayload *entries = (struct RaceContextPayload *)g_race_context.entries;

    for (; ; i++) {
        struct RaceSimulationCarEntry *car;
        int offset = i * 2880 + 388;
        if (i >= entries->car_count)
            break;
        car = (struct RaceSimulationCarEntry *)(sim + offset);
        if (car->active)
            race_resume_car_voice(car);
    }
}

static inline int race_slot_active(struct RaceBlockCar *slot)
{
    return slot->active != 0;
}

/* Apply the course lap restriction and configure the starting car count and recorded-car slot. */
void race_sim_start(struct RaceContextPayload *sim)
{
    struct RaceTrackMeta *meta;
    struct RaceBlock *cfg;

    meta = (struct RaceTrackMeta *)get_course_entry(sim->id);
    if (meta->flags & 0x20) {
        unsigned char *base = g_race_block_base;
        int off = RACE_SETUP_OFFSET;
        ((struct RaceBlock *)(base + off))->lap_limit = 1;
    }
    {
        unsigned char *base = g_race_block_base;
        int offset = RACE_SETUP_OFFSET;
        cfg = (struct RaceBlock *)(base + offset);
    }
    sim->car_count = cfg->car_count;
    if (race_is_recorded_car_enabled()) {
        if (!g_race_context.entries[0].flag) {
            struct RaceBlockCar *ghost_slot = &cfg->cars[1];
            if (!ghost_slot->active) {
                unsigned char *race;
                int off, off1, off0;
                *ghost_slot = cfg->cars[0];
                race = g_race_block_base;
                off = RACE_GHOST_CAR_WORK_OFFSET;
                ((struct RaceBlockCar *)(race + off))->active = 0;
                off1 = RACE_GHOST_CAR_SETUP_OFFSET;
                off0 = RACE_GHOST_CAR_SOURCE_OFFSET;
                *(struct RaceCarSetupBlock *)(race + off1) = *(struct RaceCarSetupBlock *)(race + off0);
            }
            sim->car_count = 2;
        }
        {
            unsigned char *base = g_race_block_base;
            int off = RACE_GHOST_CAR_WORK_OFFSET;
            ((struct RaceBlockCar *)(base + off))->control_mode = 2;
        }
    } else {
        int ok = cfg->car_count == 1 && race_slot_active(&cfg->cars[1]);
        if (ok) {
            unsigned char mode = cfg->race_type;
            if (mode != RACE_TYPE_RECORD && mode != RACE_TYPE_SPECIAL) {
                cfg->cars[0].driver_index = 0;
                cfg->cars[1].control_mode = 2;
                sim->car_count = 2;
            }
        }
    }
}

static inline void race_set_rate(int mode)
{
    enum { fps = GT2_REFRESH_HZ };
    switch (mode) {
    case RACE_AUDIO_MODE_PLAYER:
        race_simulation_fps = fps;
        race_simulation_step_q16 = 65536 / fps;
        break;
    case RACE_AUDIO_MODE_NORMAL:
    case RACE_AUDIO_MODE_OPPONENT:
        race_simulation_fps = fps / 2;
        race_simulation_step_q16 = 65536 / (fps / 2);
        break;
    }
}

void race_sim_post_start(char *sim)
{
    struct RaceBlock *settings;
    unsigned char *base = g_race_block_base;
    char *entries;
    int i, offset;

    offset = RACE_SETUP_OFFSET;
    settings = (struct RaceBlock *)(base + offset);
    race_set_rate(settings->frame_interval);
    offset = sizeof(g_race_context.header);
    entries = (char *)&g_race_context + offset;
    if (!((struct RaceEntry *)entries)->flag) {
        unsigned char *race = g_race_block_base;
        race_reset_lap_log(race + RACE_LAP_LOG_OFFSET);
        race_reset_lap_log(race + 0x10ac0);
        init_three_word_record_with_sentinel(race + RACE_RESULT_OFFSET);
    }
    race_initialize_simulation_session();
    i = 0;
    g_race_reset_request = 0;
    {
    struct RaceContextPayload *all = (struct RaceContextPayload *)entries;
    for (; ; i++) {
        unsigned char *race = g_race_block_base;
        int offset = i * 2880 + 388;
        int slot = i * 448 + 0x14fda;
        if (i >= all->car_count)
            break;
        race_init_session_car((struct RaceSimulationCarEntry *)(sim + offset), i, slot + race);
    }
    }
    race_initialize_car_collision_state();
    pad_source_reset_buttons(sim + 36);
    pad_source_reset_buttons(sim + 212);
}

void race_sim_end(char *sim)
{
    int i = 0;
    struct RaceContextPayload *entries = (struct RaceContextPayload *)g_race_context.entries;
    int ok;

    for (; ; i++) {
        int offset = i * 2880 + 388;
        if (i >= entries->car_count)
            break;
        race_process_car_finish_state((struct RaceSimulationCarEntry *)(sim + offset));
    }
    ok = !((struct RaceEntry *)entries)->flag && race_is_recorded_car_enabled();
    if (ok) {
        race_advance_lap_record_ring();
        race_finalize_lap_records();
    }
}

/* Render each car for the viewport; rebuild the distance list and draw projected sprites outside replay. */
void race_render_cars_and_sprites(char *sim, struct RaceRenderView *view, int replay)
{
    struct RaceEntries *raceContext;
    struct RaceContextPayload *entries;
    int carIndex;

    if (!replay)
        g_race_context.sorted = 0;
    carIndex = 0;
    raceContext = &g_race_context;
    entries = (struct RaceContextPayload *)raceContext->entries;
    for (; ; carIndex++) {
        int carOffset = carIndex * 2880 + 388;
        if (carIndex >= entries->car_count)
            break;
        race_render_car_lod_for_view((struct RaceSimulationCarEntry *)(sim + carOffset), view, replay);
    }
    if (!replay)
        race_draw_projected_sprites((struct SpriteList *)raceContext->fade_pool_bytes, (const struct SpriteViewInput *)view);
}

/* Set the car's timing flag before recording its split time. */
void race_hook_split_time(int carIndex, int splitIndex, int splitTime, int timingFlag)
{
    struct RaceSimulationCarEntry *car;
    char *base = (char *)&g_race_context;
    base -= carIndex * -2880;
    car = (struct RaceSimulationCarEntry *)(392 + base);
    car->motion.hud.warning = timingFlag != 0;
    race_record_split_time(car, splitIndex, splitTime);
}

/* Set the car's timing flag and pass the elapsed and crossing times to lap completion handling. */
void race_hook_lap_time(int carIndex, int lap, int crossingTime, unsigned int elapsedTime, unsigned short lapCount, int timingFlag)
{
    struct RaceSimulationCarEntry *car;
    char *base = (char *)&g_race_context;
    base -= carIndex * -2880;
    car = (struct RaceSimulationCarEntry *)(392 + base);
    car->motion.hud.warning = timingFlag != 0;
    race_handle_lap_completion(car, lap, elapsedTime, crossingTime, lapCount);
}

#define HOOK_DURATION GT2_TWO_SECOND_FRAMES
/* Display complementary timing values for both cars in mode zero, or update only the first car in modes 2, 4 and 11. */
static inline void race_hook_timing(int mode, int index, int value)
{
    char *entries;
    int offset;
    int other;

    switch (mode) {
    case RACE_AUDIO_MODE_NORMAL:
        other = 1 - index;
        offset = sizeof(g_race_context.header);
        entries = (char *)&g_race_context + offset;
        {
            struct RaceCarHudState *hud = (struct RaceCarHudState *)(entries + other * 2880 + 2564);
            hud->reference_time = value;
            hud->comparison_frames = HOOK_DURATION;
            hud->comparison_time = 0;
        }
        {
            struct RaceCarHudState *hud = (struct RaceCarHudState *)(entries + index * 2880 + 2564);
            hud->reference_time = 0;
            hud->comparison_frames = HOOK_DURATION;
            hud->comparison_time = value;
        }
        break;
    case RACE_AUDIO_MODE_OPPONENT:
    case RACE_HUD_MODE_OPPONENT:
    case RACE_HUD_MODE_REPLAY:
        if (index == 0) {
            char *p = (char *)&g_race_context;
            struct RaceCarHudState *hud;
            p += index * 2880;
            hud = (struct RaceCarHudState *)(p + 2568);
            hud->reference_time = 0;
            hud->comparison_frames = HOOK_DURATION;
            hud->comparison_time = value;
        }
        break;
    }
}

void race_hook_time_gap(int carIndex, int timeGap)
{
    unsigned char *base = g_race_block_base;
    int settingsOffset = RACE_SETUP_OFFSET;
    struct RaceBlock *settings = (struct RaceBlock *)(base + settingsOffset);

    race_hook_timing(settings->race_type, carIndex, timeGap);
}

/* Accept lap-deficit notifications without changing race state. */
void race_hook_noop(int car, int laps_behind)
{
}

/* Set the selected car's state and restart its two-second timer. */
void race_set_timed_car_state(int carIndex, int state)
{
    struct RaceCarHudState *hud;
    char *base = (char *)&g_race_context;
    base -= carIndex * -2880;
    hud = (struct RaceCarHudState *)(base + 2568);
    hud->message_timer = GT2_TWO_SECOND_FRAMES;
    hud->message_type = state;
}

void race_hook_timing_event(int carIndex, int unused, int eventMode, int eventValue, unsigned short count)
{
    struct RaceBlock *settings = (struct RaceBlock *)g_race_block_base;
    struct RaceTimingEvent *event = &settings[1].result.event;
    struct RaceEntries *raceContext = &g_race_context;
    struct RaceEntry *entries = raceContext->entries;
    short *control;
    event->mode = eventMode;
    event->value = eventValue;
    entries[carIndex].value = -1;
    control = &settings[1].result.lap_control;
    if (eventMode == 1)
        race_record_completed_lap(control, 1, eventValue, count, 0);
    if (!entries->flag) {
        race_hud_start_finish_display(&raceContext->field);
        race_music_request_mode_track(g_current_race_view_loop);
    }
}
