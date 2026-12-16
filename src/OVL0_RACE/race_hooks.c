/*
 * Race 3D vehicle/wheel/sprite rendering, LOD/material selection, SPU car
 * audio update/suspend/resume wrappers, and race tick-rate control.
 */
#include "race_block.h"
#include "gt2_config.h"
#include "gt2_timing.h"
#include <string.h>
#include <sys/types.h>
#include <libgte.h>
#include "camera_path.h"
#include "race_car_dimensions.h"
#include "race_hud_display.h"
#include "race_car_simulation.h"
#include "race_entries.h"
#include "race_timing.h"
#include "race_view_setup.h"

struct RaceOtLayer {
    unsigned short id;
    unsigned short count;
    unsigned int words[3];
};
struct RaceOtLayer g_race_ot_layer;

struct RaceInitState {
    char pad[24];
    unsigned char mode;
    char pad19[7];
    void *entry;
    char rest[0x5d30 - 36];
};

extern void *get_current_course_record(void);

struct RaceRecordBinding {
    char pad[100];
    unsigned char *record;
};
extern unsigned char g_race_block_base, g_movie_pad_table;
extern void pad_port_push_source(struct RaceRecordBinding *, int, void *);

struct CarWheel {
    short angle;
    char pad2[7];
    unsigned char surface;
    char pad10[10];
    short height;
    char pad22[82];
};

struct VehicleWheelPos {
    int xy, z;
};

struct CarWheelAnchor {
    struct VehicleWheelPos pos;
    char pad[8];
};

struct RaceCarRenderState {
    struct RaceCarRenderState *next;
    char pad4[8];
    short player;
    char active;
    unsigned char hidden;
    char pad16[8];
    short kind;
    char pad26[890];
    short track[2];
    char pad920[256];
    struct CarWheel wheels[4];
    char pad1592[6];
    short brake_input;
    char pad1600[68];
    int dirt_distance;
    char pad1672[316];
    struct CarWheelAnchor points[4];
    int camera_distance;
    int audio_attenuation;
    VECTOR camera_offset;
    MATRIX matrix;
    MATRIX prev;
    char pad2140[28];
    int model_data;
};

struct RaceRenderView {
    char pad[164];
    MATRIX matrix;
    char pad196[68];
    unsigned char hide_player_car;
    char pad265[3];
    unsigned char player;
};

struct VehicleWheelRenderPose {
    struct VehicleWheelPos pos;
    short x, y, z, pad;
};

struct VehicleRenderParams {
    unsigned char lod_override;
    unsigned char material_variant;
    unsigned char brake_lights;
    unsigned char draw_shadow;
    unsigned char gloss_intensity;
    short clut;
    short texture_page;
    int model_data;
    MATRIX matrix;
    struct VehicleWheelRenderPose wheels[4];
    MATRIX prev_matrix;
};

extern unsigned char g_race_type_selection;
extern void render_vehicle_model_lod(struct RaceRenderView *, struct VehicleRenderParams *, int);

/* Octagonal L-inf distance approximation (max + 11/32*mid + 1/4*min) for LOD & audio attenuation. */
static void race_render_car_lod_for_view(struct RaceCarRenderState *car, struct RaceRenderView *view, int replay)
{
    struct VehicleRenderParams params;
    struct RaceCarRenderState *sortedCar, *previousCar;
    VECTOR *cameraOffset;
    long *carPosition, *cameraPosition;
    unsigned int largestDelta, middleDelta, smallestDelta, swapDelta;
    int cameraDistance, attenuationScale, useNearAttenuation, audioAttenuation;
    int surface0Count, surface1Count, surface2Count, i, cur, hidePlayerOrDirtFractionQ12, setting, lodOverride;
    unsigned char materialVariant, ok;
    struct RaceEntry *raceEntry;
    unsigned verticalDelta;

    carPosition = car->matrix.t;
    cameraPosition = view->matrix.t;
    cameraOffset = &car->camera_offset;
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
    useNearAttenuation = !g_race_context.entries[0].flag && car->kind < 2;
    if (useNearAttenuation)
        attenuationScale = 0x18000;
    if (replay && cameraDistance >= 0x640000)
        return;
    /* Start hardware division early so it overlaps linked-list insertion before mflo. */
    __asm__ ("div $0, %0, %1" : : "r"(attenuationScale), "r"(audioAttenuation + 1));
    car->camera_distance = cameraDistance;
    if (!replay) {
        previousCar = 0;
        for (sortedCar = g_race_context.sorted; sortedCar; sortedCar = sortedCar->next) {
            if (cameraDistance < sortedCar->camera_distance)
                break;
            previousCar = sortedCar;
        }
        if (!previousCar)
            g_race_context.sorted = car;
        else
            previousCar->next = car;
        car->next = sortedCar;
    }
    __asm__ volatile ("mflo %0" : "=r"(audioAttenuation));
    if (audioAttenuation > 16384)
        audioAttenuation = 16384;
    if (audioAttenuation < 1024 && car->kind < 2)
        audioAttenuation = 0;
    car->audio_attenuation = audioAttenuation;
    if (car->hidden)
        return;
    if (car->player != view->player)
        hidePlayerOrDirtFractionQ12 = 0;
    else
        hidePlayerOrDirtFractionQ12 = view->hide_player_car != 0;
    if (hidePlayerOrDirtFractionQ12)
        return;
    surface2Count = surface1Count = surface0Count = 0;
    for (i = 0; i < 4; i++) {
        switch (car->wheels[i].surface) {
        case 0: surface0Count++; break;
        case 1: surface1Count++; break;
        case 2: surface2Count++; break;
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
        int player = car->player;
        lodOverride = player == view->player;
        if (car->kind == 1) {
            cur = car->camera_distance;
            if (!race_is_recorded_car_enabled())
                goto entries;
            ok = g_race_context.enabled;
        check:
            if (!ok)
                return;
            switch (setting = g_race_type_selection) {
            case 0:
                if (race_is_recorded_car_enabled())
                    return;
            case 1:
            ghost_lod:
                materialVariant = 3;
                lodOverride = 3;
                break;
            case 2:
                if (cur < 0x30000)
                    goto ghost_lod;
                break;
            case 3:
                if (cur < 0x50000)
                    goto ghost_lod;
                break;
            }
            goto done;
        entries:
            {
                int offset = sizeof(g_race_context.header);
                raceEntry = (struct RaceEntry *)((char *)&g_race_context + offset);
                if (*(unsigned short *)((char *)raceEntry + 28) || raceEntry->flag)
                    goto done;
                ok = ((unsigned char *)raceEntry)[23854];
                goto check;
            }
        }
    } else
        lodOverride = 3;
done:
    params.lod_override = lodOverride;
    params.material_variant = materialVariant;
    params.brake_lights = car->brake_input != 0;
    params.draw_shadow = 1;
    params.model_data = car->model_data;
    params.matrix = car->matrix;
    params.prev_matrix = car->prev;
    hidePlayerOrDirtFractionQ12 = (car->dirt_distance << 12) / 600000;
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
            params.wheels[j].pos = car->points[j].pos;
            track = car->track[j >> 1];
            angle = car->wheels[j].angle;
            height = car->wheels[j].height;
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

extern int g_race_player_voice_params;
extern int g_race_slot_voice_params;

struct SoundCar { char pad12[12]; short player; char pad14[2]; unsigned char slot; char pad17[7]; short kind; char pad26[2698]; char voice[152]; unsigned char reset; };

unsigned int race_start_car_voice(struct SoundCar *car)
{
    unsigned int voiceResult;
    int usePlayerParams = car->kind >= 2;
    if (usePlayerParams)
        voiceResult = race_init_car_voice(car->voice, (int *)((char *)&g_race_player_voice_params + car->player * 24), 0);
    else
        voiceResult = race_init_car_voice(car->voice, (int *)((char *)&g_race_slot_voice_params + car->slot * 12), 1);
    car->reset = 0;
    return voiceResult;
}

void race_stop_car_voice_from_state(char *carState)
{
    race_stop_car_voice(carState + 0xaa4);
}

static void race_suspend_car_voice(unsigned int carAddress)
{
    *(unsigned char *)(void *)(2876 + carAddress) = 1;
    race_stop_car_voice_from_state(carAddress);
}

static unsigned int race_resume_car_voice(unsigned int carAddress)
{
    unsigned int voiceResult;

    *(unsigned char *)(void *)(2876 + carAddress) = 0;
    voiceResult = race_start_car_voice(carAddress);
    return voiceResult;
}

struct RaceSimState;
struct RaceViewport;

struct VoiceView {
    char pad[228];
    SVECTOR forward;
    SVECTOR right;
    SVECTOR up;
    int range;
    char pad256[10];
    unsigned char wide;
    unsigned char inside;
    unsigned char player;
};

extern int race_simulation_fps;
extern int normalize_scaled_vector(SVECTOR *, VECTOR *);
extern int gte_svector_dot_q12(SVECTOR *, SVECTOR *);

/* Computes stereo pan, distance attenuation, Doppler pitch shift, and exhaust
 * or tire-screech voice levels relative to the active viewport camera. */
static void race_update_car_voice_params(void *carState, int voiceIndex, struct RaceViewport *viewport)
{
    struct RaceWheelVoiceInput {
        char pad[8];
        unsigned char type;
        char pad9[8];
        unsigned char grip;
        char pad18;
        unsigned char slip;
        char pad20[84];
    };
    struct VoiceCar2 {
        char pad[12];
        short player;
        char pad14[10];
        short kind;
        char pad26[1150];
        struct RaceWheelVoiceInput wheels[4];
        char pad1592[160];
        unsigned short rpm;
        char pad1754[144];
        short gear_time;
        short gear_fade;
        char pad1902[2];
        short boost;
        unsigned short load;
        char pad1908[15];
        unsigned char throttle;
        unsigned char brake;
        unsigned char clutch;
        char pad1926[130];
        int volume;
        VECTOR offset;
        char pad2076[76];
        VECTOR velocity;
        char pad2168[556];
        unsigned char voice;
        unsigned char slot;
        short doppler;
        unsigned short pitch;
        unsigned short load_level;
        short slip_rate;
        short drift_rate;
        short level;
        short pan;
        short depth;
        char pad2742[4];
        short throttle_level;
        short brake_level;
        short clutch_level;
        short road_level;
        short slip_level;
        short drift_level;
        short boost_level;
        char pad2760[116];
        unsigned char reset;
    };
    struct VoiceCar2 *car = carState;
    struct VoiceView *voiceView = (struct VoiceView *)viewport;
    SVECTOR carDirection, velocityVector;
    SVECTOR *panDir, *right;
    char *entries;
    int offset;
    int voiceVolume, level, ref, range, ratio, boost;
    unsigned char replay;
    int throttle, brake, clutch;
    int road, grip1, grip5, n0, n1, n5, slip1, slip5, i;

    voiceVolume = car->volume;
    if (car->reset)
        voiceVolume = 0;
    car->slot = voiceView->player == car->player ? 1 : voiceIndex + 1;
    car->level = voiceVolume;
    panDir = (SVECTOR *)(((u_long)&carDirection + 3) & ~3);
    right = &voiceView->right;
    normalize_scaled_vector(&carDirection, &car->offset);
    do {
        SVECTOR *up = &voiceView->up;
        car->pan = gte_svector_dot_q12(panDir, right);
        car->depth = gte_svector_dot_q12(&carDirection, up);
    } while (0);
    do {
        offset = sizeof(g_race_context.header);
        entries = (char *)&g_race_context + offset;
        ref = *(int *)(entries + 23848);
        range = voiceView->range;
        ratio = 4096;
        if (range < ref >> 1) {
            int a, b;
            SVECTOR *velp = &velocityVector;
            a = normalize_scaled_vector(velp, &car->velocity);
            a = a * gte_svector_dot_q12(&carDirection, velp) >> 12;
            b = range * gte_svector_dot_q12(&carDirection, &voiceView->forward) >> 12;
            ratio = ((long long)(ref + b) << 12) / (ref + a);
        }
        level = voiceVolume;
    } while (0);
    throttle = 8192;
    brake = 16384;
    clutch = 4915;
    car->doppler = ratio;
    replay = ((struct RaceEntry *)entries)->flag != 0;
    voiceVolume = 4096;
    if (replay)
        voiceVolume = 12288;
    if (car->player == voiceView->player) {
        unsigned char normal = !replay;
        if (normal && car->gear_time == race_simulation_fps) {
            int fade = car->gear_fade << 3;
            if (fade >= 4096)
                fade = 4096;
            race_play_car_sound_effect(&car->voice, 5, 64, fade << 14 >> 12);
        }
        switch (car->kind) {
        case 2:
        case 3:
            voiceVolume = 12288;
            if (!voiceView->inside) {
                car->doppler = 4096;
                car->pan = 0;
                car->depth = 0;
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
        int t = throttle * car->throttle;
        int b = brake * car->brake;
        boost = car->boost;
        car->level = level;
        car->pitch = car->rpm;
        car->throttle_level = t >> 7;
        car->brake_level = b >> 7;
    }
    if (boost >= 0)
        car->boost_level = boost << 2;
    else
        car->boost_level = 0;
    car->load_level = (car->load << 12) / 6144;
    car->clutch_level = clutch * car->clutch >> 7;

    road = 0;
    grip1 = 0;
    grip5 = 0;
    n0 = 0;
    n1 = 0;
    n5 = 0;
    slip1 = 0;
    slip5 = 0;
    for (i = 0; i < 4; i++) {
        switch (car->wheels[i].type) {
        case 0:
            n0++;
            road += car->wheels[i].grip;
            break;
        case 1:
            n1++;
            grip1 += car->wheels[i].grip;
            slip1 += car->wheels[i].slip;
            break;
        case 5:
            n5++;
            grip5 += car->wheels[i].grip;
            slip5 += car->wheels[i].slip;
            break;
        }
    }
    if (n0)
        road = (road << 4) * voiceVolume >> 12;
    if (n1) {
        grip1 = (grip1 << 6) * voiceVolume >> 12;
        slip1 = (slip1 << 7) / n1;
    }
    if (n5) {
        slip5 = (slip5 << 7) / n5;
        grip5 = (grip5 << 4) * voiceVolume >> 12;
        slip5 = slip5 * 614 >> 12;
    }
    {
        int v = road;
        if (v > 16384) v = 16384;
        car->road_level = v;
        v = grip1;
        if (v > 16384) v = 16384;
        car->slip_level = v;
        v = slip1;
        if (v > 16383) v = 16383;
        car->slip_rate = v;
        v = grip5;
        if (v > 16384) v = 16384;
        car->drift_level = v;
        v = slip5;
        if (v > 16383) v = 16383;
        car->drift_rate = v;
    }
    race_update_car_voice(&car->voice);
}

/* Install the movie pad source and bind the selected port to its race input record. */
void race_pad_open(struct RaceRecordBinding *binding, int index)
{
    unsigned char *base;
    pad_port_push_source(binding, index, &g_movie_pad_table);
    base = &g_race_block_base;
    binding->record = base + (10 + 82 * index);
}

extern void movie_pad_poll(void *, void *);

/* Selects the eleven-control mapping row: pad types 5 and 7 use row 1, type 2 uses row 2, type 14 uses row 3, and all others use row 0. */
static inline int race_pad_layout(int type)
{
    int mode = 0;
    switch (type) {
    case 5:
    case 7:
        mode = 1;
        break;
    case 2:
        mode = 2;
        break;
    case 14:
        mode = 3;
        break;
    }
    return mode;
}

void race_pad_update(char *pad)
{
    struct PadAnalog {
        unsigned short mask;
        unsigned short axes[8];
    };
    struct PadOutAnalog {
        unsigned short mask;
        unsigned short axes[11];
    };
    struct PadState {
        char pad0[2];
#if !GT2_PAD_TRACKS_CONNECTION
        short type;
        char pad4[8];
#else
        unsigned char type;
        char pad3[9];
#endif
        char hw[60];
        struct PadAnalog raw_analog;
        char pad90[10];
        unsigned char *table;
        unsigned int raw_btn[4];
        struct PadAnalog analog;
        char pad138[2];
        unsigned int out_btn[4];
        struct PadOutAnalog out_analog;
    };
    struct PadState *p = (struct PadState *)pad;
    unsigned char *table;
    unsigned char *map;
    unsigned int in0, in1, in2, in3;
    unsigned int out0, out1, out2, out3;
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
    out0 = 0;
    out1 = 0;
    out2 = 0;
    out3 = 0;
    i = 0;
    one = 1;
    inp = (char *)p + 120;
    max = 127;
    outp = (char *)p + 156;
    in0 = p->raw_btn[0];
    in1 = p->raw_btn[1];
    in2 = p->raw_btn[2];
    in3 = p->raw_btn[3];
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
            if (in0 & src) out0 |= dst;
            if (in1 & src) out1 |= dst;
            if (in2 & src) out2 |= dst;
            if (in3 & src) out3 |= dst;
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
    p->out_btn[0] = out0;
    p->out_btn[1] = out1;
    p->out_btn[2] = out2;
    p->out_btn[3] = out3;
}

/* Clear the simulation state and retain the requested mode and current course record. */
void race_sim_init_once(struct RaceInitState *state, int mode)
{
    memset(state, 0, sizeof(*state));
    state->mode = mode;
    state->entry = get_current_course_record();
}

struct RaceCarLink {
    struct RaceCarLink *next;
};

struct RaceCarList {
    char pad[17668];
    struct RaceCarLink *head;
};

/* Update each linked car's voice relative to the single active viewport. */
void race_update_car_audio_1p(struct RaceSimState *sim, struct RaceViewport *vp)
{
    struct RaceCarLink *car = ((struct RaceCarList *)sim)->head;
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
        race_update_car_voice_params((char *)sim + carOffset, 0, (struct RaceViewport *)((char *)vp + playerIndex * 272));
    }
}

void race_suspend_car_audio(unsigned int sim)
{
    int i = 0;
    char *entries = (char *)&g_race_context.entries;

    for (; ; i++) {
        unsigned int car;
        int offset = i * 2880 + 388;
        if (i >= ((unsigned char *)entries)[23853])
            break;
        car = sim + offset;
        if (((unsigned char *)car)[14])
            race_suspend_car_voice(car);
    }
}

void race_resume_car_audio(unsigned int sim)
{
    int i = 0;
    char *entries = (char *)&g_race_context.entries;

    for (; ; i++) {
        unsigned int car;
        int offset = i * 2880 + 388;
        if (i >= ((unsigned char *)entries)[23853])
            break;
        car = sim + offset;
        if (((unsigned char *)car)[14])
            race_resume_car_voice(car);
    }
}

extern void *get_course_entry(int);

struct TrackMeta { char pad[8]; unsigned short flags; };
struct CarSetup448 { unsigned char bytes[448]; };
static inline int race_slot_active(struct RaceBlockCar *slot)
{
    return slot->active != 0;
}

struct RaceSimStartState {
    unsigned char pad_00[23852];
    char course_id;
    char car_count;
};

/* Apply the course lap restriction and configure the starting car count and recorded-car slot. */
void race_sim_start(struct RaceSimStartState *sim)
{
    struct TrackMeta *meta;
    struct RaceBlock *cfg;

    meta = (struct TrackMeta *)get_course_entry((unsigned char)sim->course_id);
    if (meta->flags & 0x20) {
        unsigned char *base = &g_race_block_base;
        int off = RACE_SETUP_OFFSET;
        ((struct RaceBlock *)(base + off))->lap_limit = 1;
    }
    {
        unsigned char *base = &g_race_block_base;
        int offset = RACE_SETUP_OFFSET;
        cfg = (struct RaceBlock *)(base + offset);
    }
    sim->car_count = cfg->car_count;
    if (race_is_recorded_car_enabled()) {
        if (!g_race_context.entries[0].flag) {
            struct RaceBlockCar *slot1 = &cfg->cars[1];
            if (!slot1->active) {
                unsigned char *race;
                int off, off1, off0;
                *slot1 = cfg->cars[0];
                race = &g_race_block_base;
                off = 0xc0a8;
                ((struct RaceBlockCar *)(race + off))->active = 0;
                off1 = 0x1519a;
                off0 = 0x14fda;
                *(struct CarSetup448 *)(race + off1) = *(struct CarSetup448 *)(race + off0);
            }
            sim->car_count = 2;
        }
        {
            unsigned char *base = &g_race_block_base;
            int off = 0xc0a8;
            ((struct RaceBlockCar *)(base + off))->control_mode = 2;
        }
    } else {
        int ok = cfg->car_count == 1 && race_slot_active(&cfg->cars[1]);
        if (ok) {
            unsigned char mode = cfg->race_type;
            if (mode != 1 && mode != 10) {
                cfg->cars[0].driver_index = 0;
                cfg->cars[1].control_mode = 2;
                sim->car_count = 2;
            }
        }
    }
}

extern int g_race_reset_request;
extern int race_simulation_step_q16;
void race_reset_lap_log(unsigned int arg1);
unsigned int init_three_word_record_with_sentinel(unsigned int arg1);
unsigned int pad_source_reset_buttons(void *source);

static inline void race_set_rate(int mode)
{
    enum { fps = GT2_REFRESH_HZ };
    switch (mode) {
    case 1:
        race_simulation_fps = fps;
        race_simulation_step_q16 = 65536 / fps;
        break;
    case 0:
    case 2:
        race_simulation_fps = fps / 2;
        race_simulation_step_q16 = 65536 / (fps / 2);
        break;
    }
}

void race_sim_post_start(char *sim)
{
    struct RaceBlock *settings;
    unsigned char *base = &g_race_block_base;
    char *entries;
    int i, offset;

    offset = RACE_SETUP_OFFSET;
    settings = (struct RaceBlock *)(base + offset);
    race_set_rate(settings->frame_interval);
    offset = sizeof(g_race_context.header);
    entries = (char *)&g_race_context + offset;
    if (!((struct RaceEntry *)entries)->flag) {
        unsigned char *race = &g_race_block_base;
        race_reset_lap_log(race + RACE_LAP_LOG_OFFSET);
        race_reset_lap_log(race + 0x10ac0);
        init_three_word_record_with_sentinel(race + RACE_RESULT_OFFSET);
    }
    race_initialize_simulation_session();
    i = 0;
    g_race_reset_request = 0;
    {
    char *all = entries;
    for (; ; i++) {
        unsigned char *race = &g_race_block_base;
        int offset = i * 2880 + 388;
        int slot = i * 448 + 0x14fda;
        if (i >= ((unsigned char *)all)[23853])
            break;
        race_init_session_car(sim + offset, i, slot + race);
    }
    }
    race_initialize_car_collision_state();
    pad_source_reset_buttons(sim + 36);
    pad_source_reset_buttons(sim + 212);
}

struct CarFinishState;
extern void race_process_car_finish_state(struct CarFinishState *);

void race_sim_end(unsigned int sim)
{
    int i = 0;
    char *entries = (char *)&g_race_context.entries;
    int ok;

    for (; ; i++) {
        int offset = i * 2880 + 388;
        if (i >= ((unsigned char *)entries)[23853])
            break;
        race_process_car_finish_state((struct CarFinishState *)(sim + offset));
    }
    ok = !((struct RaceEntry *)entries)->flag && race_is_recorded_car_enabled();
    if (ok) {
        race_advance_lap_record_ring();
        race_finalize_lap_records();
    }
}

struct SpriteList;
struct SpriteViewInput;
extern void race_draw_projected_sprites(struct SpriteList *list, const struct SpriteViewInput *input);

/* Render each car for the viewport; rebuild the distance list and draw projected sprites outside replay. */
void race_render_cars_and_sprites(char *sim, struct RaceRenderView *view, int replay)
{
    struct RaceEntries *raceContext;
    char *entries;
    int carIndex;

    if (!replay)
        g_race_context.sorted = 0;
    carIndex = 0;
    raceContext = &g_race_context;
    entries = (char *)raceContext->entries;
    for (; ; carIndex++) {
        int carOffset = carIndex * 2880 + 388;
        if (carIndex >= ((unsigned char *)entries)[23853])
            break;
        race_render_car_lod_for_view((struct RaceCarRenderState *)(sim + carOffset), view, replay);
    }
    if (!replay)
        race_draw_projected_sprites((struct SpriteList *)raceContext->gap, (const struct SpriteViewInput *)view);
}

struct TimedCar;

/* Set the car's timing flag before recording its split time. */
void race_hook_split_time(int carIndex, int splitIndex, int splitTime, int timingFlag)
{
    struct RaceTimingHookCar { char pad[2700]; unsigned char flag; };
    struct RaceTimingHookCar *car;
    char *base = (char *)&g_race_context;
    base -= carIndex * -2880;
    car = (struct RaceTimingHookCar *)(392 + base);
    car->flag = timingFlag != 0;
    race_record_split_time((struct TimedCar *)car, splitIndex, splitTime);
}

/* Set the car's timing flag and pass the elapsed and crossing times to lap completion handling. */
void race_hook_lap_time(int carIndex, int lap, int crossingTime, unsigned int elapsedTime, unsigned short lapCount, int timingFlag)
{
    struct RaceTimingHookCar { char pad[2700]; unsigned char flag; };
    struct RaceTimingHookCar *car;
    char *base = (char *)&g_race_context;
    base -= carIndex * -2880;
    car = (struct RaceTimingHookCar *)(392 + base);
    car->flag = timingFlag != 0;
    race_handle_lap_completion((void *)car, lap, elapsedTime, crossingTime, lapCount);
}

#define HOOK_DURATION GT2_TWO_SECOND_FRAMES
/* Display complementary timing values for both cars in mode zero, or update only the first car in modes 2, 4 and 11. */
static inline void race_hook_timing(int mode, int index, int value)
{
    struct RaceCarTimingValues { char pad[528]; short extra; char gap[10]; int previous, extra_value; };
    char *entries;
    int offset;
    int other;

    switch (mode) {
    case 0:
        other = 1 - index;
        offset = sizeof(g_race_context.header);
        entries = (char *)&g_race_context + offset;
        {
            struct RaceCarTimingValues *timing = (struct RaceCarTimingValues *)(entries + other * 2880 + 2564);
            timing->previous = value;
            timing->extra = HOOK_DURATION;
            timing->extra_value = 0;
        }
        {
            struct RaceCarTimingValues *timing = (struct RaceCarTimingValues *)(entries + index * 2880 + 2564);
            timing->previous = 0;
            timing->extra = HOOK_DURATION;
            timing->extra_value = value;
        }
        break;
    case 2:
    case 4:
    case 11:
        if (index == 0) {
            char *p = (char *)&g_race_context;
            struct RaceCarTimingValues *timing;
            p += index * 2880;
            timing = (struct RaceCarTimingValues *)(p + 2568);
            timing->previous = 0;
            timing->extra = HOOK_DURATION;
            timing->extra_value = value;
        }
        break;
    }
}

void race_hook_time_gap(int carIndex, int timeGap)
{
    unsigned char *base = &g_race_block_base;
    int settingsOffset = RACE_SETUP_OFFSET;
    struct RaceBlock *settings = (struct RaceBlock *)(base + settingsOffset);

    race_hook_timing(settings->race_type, carIndex, timeGap);
}

/* Accept lap-deficit notifications without changing race state. */
void race_hook_noop(int car, int laps_behind)
{
}

struct RaceViewLoop;
extern struct RaceViewLoop *g_current_race_view_loop;
extern void race_record_completed_lap(void *, int, int, unsigned short, int);

/* Set the selected car's state and restart its two-second timer. */
void race_set_timed_car_state(int carIndex, int state)
{
    struct RaceCarStateTimer { char pad[525]; unsigned char state; char gap[4]; short timer; };
    struct RaceCarStateTimer *carTimer;
    char *base = (char *)&g_race_context;
    base -= carIndex * -2880;
    carTimer = (struct RaceCarStateTimer *)(base + 2568);
    carTimer->timer = GT2_TWO_SECOND_FRAMES;
    carTimer->state = state;
}

void race_hook_timing_event(int carIndex, int unused, int eventMode, int eventValue, unsigned short count)
{
    struct RaceBlock *settings = (struct RaceBlock *)&g_race_block_base;
    struct RaceTimingEvent *event = &settings[1].result.event;
    struct RaceEntries *raceContext = &g_race_context;
    struct RaceEntry *entries = raceContext->entries;
    void *control;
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
