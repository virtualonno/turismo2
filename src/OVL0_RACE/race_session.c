#include "race_block.h"
#include "gt2_config.h"
#include "race_session.h"
#include <string.h>
#include "race_entries.h"
#include "race_game_state.h"
#include "input_stream.h"
#include "car_pose.h"
#include "car_update_time_step.h"
#include "race_car_dimensions.h"
#include "race_track_nodes.h"
#include "race_car_simulation.h"
#include "race_hooks.h"
#include "race_input_control.h"

static unsigned char s_race_session_state[2][834];
static unsigned char s_race_timing_record_pair[200];
extern unsigned char g_split_recording_disabled;

/* Returns the paired motion snapshots used for recording and playback timing. */
void *race_get_timing_record_pair(void)
{
    return s_race_timing_record_pair;
}

/* Returns the single-player lap record group. */
static __inline__ struct RaceRecordGroup *race_record_group(struct RaceGameState *state)
{
    return &state->records_1p;
}

/* Returns the current recording slot selected by the single-player lap ring index. */
void *call_race_record_group(void)
{
    struct RaceRecordGroup *group = race_record_group(&g_game_state);
    unsigned char (*records)[4348] = group->records;
    return records[group->index];
}

static __inline__ unsigned char (*race_records_1p(struct RaceGameState *state))[4348]
{
    return race_record_group(state)->records;
}

/* Returns the first timing record in the two-player group. */
static __inline__ unsigned char *race_records_2p_0(struct RaceGameState *state)
{
    return state->records_2p.records[0];
}

/* Selects the default two-player timing record or the indexed one-player replay record for the current session. */
void *race_get_session_timing_data(void)
{
    struct RaceEntries *race = &g_race_context;
    if (race->entries[0].flag == 0) {
        return race_records_2p_0(&g_game_state);
    }
    return race_records_1p(&g_game_state)[race->entries[0].replay_record_index];
}

/* Returns the recorded car's playback progress slot. */
void *race_get_session_state(void)
{
    return s_race_session_state[1];
}

/* Returns the current lap's recording progress slot, copied to playback state when a best lap is accepted. */
void *race_get_session_progress_header(void)
{
    return s_race_session_state[0];
}

extern unsigned char g_race_block_base;

/* Reports whether the active race type enables recorded-car playback. */
int race_is_recorded_car_enabled(void)
{

    return race_active_block(&g_race_block_base)->race_type == 6;
}

extern struct InputStream *g_race_recorded_car_input_stream;

/* Returns the first car's simulation snapshot within the race entries. */
static __inline__ char *race_car0_snapshot(struct RaceEntries *race)
{
    return (char *)&race->entries[0] + 432;
}

static void race_copy_car0_snapshot(void *dst)
{
    struct CarSnapshot {
        int words[279];
    };
    *(struct CarSnapshot *)dst = *(struct CarSnapshot *)race_car0_snapshot(&g_race_context);
    race_car_rebind_curve_pointers((unsigned int)dst);
}

extern int g_race_session_records_initialized;

/* Resets both motion snapshots. On the first call, clears the timing and progress records if split recording is enabled. */
void race_reset_motion_and_init_session_records(void)
{
    race_reset_motion_snapshot_pair(race_get_timing_record_pair());
    if (!g_race_session_records_initialized) {
        int flag = g_split_recording_disabled != 0;
        int cond = flag ^ 1;
        g_race_session_records_initialized = 1;
        if (cond) {
            race_reset_car_record_header(race_get_session_timing_data());
            race_clear_car_record_slot(race_get_session_state());
        }
        if (!flag) {
            race_reset_car_record_header(call_race_record_group());
            race_clear_car_record_slot(race_get_session_progress_header());
        }
    }
}

/* Rewinds the recorded car's input stream and resets its playback step count. */
void race_rewind_recorded_car_input(void)
{
    unsigned short *state;

    reset_car_buffer(g_race_recorded_car_input_stream, 1, 4096);
    state = race_get_session_state();
    state[1] = 0;
}

/* Returns the runtime car state for the indexed race entry. */
static __inline__ char *race_car_at(struct RaceEntries *race, int idx)
{
    return (char *)&race->entries[idx] + 388;
}

/* Consumes one set of recorded controls for the second car and advances the playback step count. */
void race_step_recorded_car_input(void)
{
    struct {
        short flags, steer, brake, throttle;
        char shift, button5, button4;
    } ctrl;
    unsigned short *state;

    race_play_input_stream_controls(race_car_at(&g_race_context, 1), &ctrl);
    state = race_get_session_state();
    state[1]++;
}

/* Treats a missing or exhausted second-car stream as finished unless the first entry's flag is set. */
int race_session_has_ended(void)
{
    struct InputStream *stream;
    if (g_race_context.entries[0].flag)
        return 0;
    stream = g_race_context.entries[1].stream;
    if (!stream)
        return 1;
    return stream->ended != 0;
}

/* Advances the four-slot lap ring, saturates its count at four and returns the new slot index. */
int race_advance_lap_record_ring(void)
{
    unsigned char *base = &g_race_block_base;
    int offset = RACE_LAP_LOG_OFFSET;
    short *p = (short *)(base + offset);
    int index = p[127];
    int count = p[126];
    if (++index == 4) index = 0;
    if (++count >= 4) count = 4;
    p[127] = index;
    p[126] = count;
    return index;
}

struct CarStreamSlot {
    char pad[252];
    short count, index;
    char rest[480 - 256];
    struct InputStream buffer;
    char tail[0x4518 - 480 - sizeof(struct InputStream)];
};
struct CarStreamState {
    char pad[12];
    short car;
    char rest[14];
    struct InputStream *buffer;
    unsigned char flag;
};
extern unsigned char g_race_best_lap_updated;
extern unsigned char g_arcade_tt_choice_4_enabled;

/* Returns the race configuration embedded in the game state. */
static __inline__ struct RaceSessionConfig *game_session_config(struct RaceGameState *state)
{
    return &state->config;
}

/* Returns the event configuration embedded in the game state. */
static __inline__ struct RaceEventState *game_event_state(struct RaceGameState *state)
{
    return &state->config.event;
}

/* Returns the indexed car settings block used when copying the player's setup to the recorded car. */
static __inline__ char *game_car_settings_slot(struct RaceGameState *state, int idx)
{
    return (char *)state + (0x14fda + idx * 448);
}

/* Reorders a full lap ring from its current index and copies the player's car and settings into the recorded-car slot after a best lap. */
void race_finalize_lap_records(void)
{
    struct LapRecord {
        int words[1087];
    };
    struct LapRecordGroup {
        char pad[252];
        short count;
        short index;
        struct LapRecord records[4];
    };
    struct CarData {
        int words[720];
    };
    struct SessionCarData {
        int words[52];
    };
    struct Slot448 {
        char bytes[448];
    };
    struct LapRecord ordered_lap_records[4];
    struct LapRecordGroup *group = (struct LapRecordGroup *)race_record_group(&g_game_state);
    int count = group->count;
    int index = group->index;
    int i;

    if (count >= 4) {
        struct LapRecord *dst;
        struct LapRecord *src;
        int j;
        for (i = 0; i < count; i++) {
            ordered_lap_records[i] = group->records[index];
            if (++index >= 4) {
                index = 0;
            }
        }
        dst = group->records;
        j = 3;
        src = ordered_lap_records;
        do {
            *dst = *src;
            dst++;
            src++;
        } while (--j != -1);
        group->index = 0;
    }
    if (g_race_best_lap_updated) {
        struct RaceEntries *race;
        int *ptrs;
        struct RaceSessionConfig *cfg;
        g_arcade_tt_choice_4_enabled = 1;
        race = &g_race_context;
        ptrs = (int *)race->entries;
        *(struct CarData *)((char *)race->entries + 388 + 2880) = *(struct CarData *)(388 + (char *)race->entries);
        ptrs[1] = ptrs[0];
        cfg = game_session_config(&g_game_state);
        *(struct SessionCarData *)(&cfg->car + 1) = *(struct SessionCarData *)(&cfg->car);
        game_event_state(&g_game_state)->event_param_c = 2;
        *(struct Slot448 *)game_car_settings_slot(&g_game_state, 1) = *(struct Slot448 *)game_car_settings_slot(&g_game_state, 0);
    }
}

/* Returns the second car's snapshot used to preserve and replay a best lap. */
static __inline__ char *race_second_car_snapshot(struct RaceEntries *race)
{
    return (char *)&race->entries[1] + 432;
}

/* Closes the current input recording, preserves an eligible best lap and optionally starts the next lap's recording and playback. */
void race_process_car_finish_time(unsigned char *car, unsigned int time_val, int crossing_fraction, int crossing_remainder, int exclude_from_best_lap, int begin_next_lap)
{
    struct S140 {
        int words[35];
    };
    struct S224 {
        int words[56];
    };
    struct S834 {
        short halves[417];
    };
    struct S4124 {
        int words[1031];
    };
    struct S448 {
        char bytes[448];
    };
    struct S16 {
        int words[4];
    };
    struct RaceFinishCarState {
        char pad_00[14];
        unsigned char active;
        unsigned char flag_0f;
        char pad_10[12];
        struct S4124 *stream;
        char pad_20[1956];
        struct S16 wheels[4];
        char pad_804[116];
        int field_878;
    };
    struct RaceEntries *race;
    struct RaceFinishCarState *car0;
    struct RaceFinishCarState *car1;

    if (car[1116] != 0) {
        return;
    }
    race = &g_race_context;
    if (race->entries[0].flag != 0) {
        return;
    }
    car0 = (struct RaceFinishCarState *)((char *)race->entries + 388);
    car1 = (struct RaceFinishCarState *)((char *)race->entries + 388 + 2880);
    input_stream_finish((struct InputStream *)car0->stream, 0);
    if (time_val != 0x405f7dfd) {
        unsigned int lap_time = (time_val / 3U) - *(unsigned int *)(car + 1920);
        unsigned char is_best = 0;
        if (exclude_from_best_lap == 0) {
            if (car1->active == 0) {
                is_best = 1;
            } else {
                if (GT2_CHECK_EMPTY_BEST_LAP && *(unsigned int *)((char *)race_get_session_timing_data() + 4) == 0) {
                    if (!((unsigned char *)car1)[1832])
                        is_best = 1;
                } else if (lap_time < *(unsigned int *)((char *)race_get_session_timing_data() + 4)) {
                    is_best = 1;
                }
            }
        }
        if (is_best) {
            struct RaceSessionConfig *cfg;
            struct S224 *dst224;
            struct S834 *dst834;
            struct S16 *w1;
            int i;
            struct S16 *w0;

            g_race_best_lap_updated = 1;
            *(unsigned int *)((char *)call_race_record_group() + 4) = lap_time;
            cfg = game_session_config(&g_game_state);
            *(struct S140 *)(&cfg->car + 1) = *(struct S140 *)(&cfg->car);
            *(struct S448 *)game_car_settings_slot(&g_game_state, 1) = *(struct S448 *)game_car_settings_slot(&g_game_state, 0);
            dst224 = (struct S224 *)race_get_session_timing_data();
            *dst224 = *(struct S224 *)call_race_record_group();
            dst834 = (struct S834 *)race_get_session_state();
            *dst834 = *(struct S834 *)race_get_session_progress_header();
            *car1->stream = *car0->stream;
            race_copy_car0_snapshot(race_second_car_snapshot(&g_race_context));
            race_stop_car_voice_from_state((char *)car1);
            car1->field_878 = car0->field_878;
            w1 = car1->wheels;
            i = 3;
            w0 = car0->wheels;
            do {
                *w1 = *w0;
                w1++;
                w0++;
            } while (--i != -1);
            car1->active = 1;
            car1->flag_0f = 0;
            race_start_car_voice(car1);
        }
    }
    if (begin_next_lap != 0) {
        struct RaceRecordGroup *group;
        int idx;
        struct InputStream *stream;

        if (car1->active != 0) {
            race_start_recorded_car_playback(race_second_car_snapshot(&g_race_context), *(short *)(car + 1544), (short)crossing_fraction);
        }
        group = race_record_group(&g_game_state);
        idx = race_advance_lap_record_ring();
        stream = (struct InputStream *)((char *)group + idx * 4348 + 480);
        car0->stream = (struct S4124 *)stream;
        reset_car_buffer(stream, 0, 4096);
        race_begin_car_recording((char *)car, crossing_fraction, crossing_remainder);
    }
}

extern unsigned int *get_course_entry(int);
static void race_init_lap_record_stream(struct CarStreamState *);
extern int g_race_reset_request;
extern short gt_sin_tbl[];

/* Returns the indexed car entry in the session configuration. */
static __inline__ struct RaceSessionCar *game_session_car_entry(struct RaceSessionConfig *cfg, int idx)
{
    return &cfg->car + idx;
}

/* Returns the single-player input stream used for full-session recording or playback. */
static __inline__ char *game_record_stream_1p(struct RaceGameState *state)
{
    return (char *)&state->records_1p + 252;
}

/* Returns the second player's input stream following the record header. */
static __inline__ char *game_record_stream_2p(struct RaceGameState *state)
{
    return (char *)&state->records_2p + 252;
}

/* Initializes a 2880-byte race car slot at its grid transform and nearest
 * track sector, attaching replay/recording streams and vehicle dimensions. */
void race_init_session_car(char *car, int index, unsigned char *car_slot)
{
    char *race_base = (char *)&g_race_context;
    CourseState *course = (CourseState *)(race_base + 0xb534);
    struct RaceGameState *gs = &g_game_state;
    struct RaceSessionConfig *cfg = game_session_config(gs);
    struct RaceSessionCar *session_car = game_session_car_entry(cfg, index);
    int sector = find_nearest_track_sector(course->track_nodes, (char *)course + 88);
    int handicap_cfg = (signed char)cfg->seed.bytes[6];
#if GT2_LOCALE_WEST
    int use_slot2 = 0;
#endif
    struct CameraMatrix *mat;
    unsigned char *entries;
    int grid_slot;
    int yaw;
    int playback_mode;
    int ctrl_mode;
    int session_car_init_option;
    int handicap;
    int start_time;
    int replay;
    int mode, type;

    memset(car, 0, 2880);
    entries = (unsigned char *)g_race_context.entries;
    car[14] = 1;
    mat = (struct CameraMatrix *)(car + 2076);
    car[16] = (car_slot[45] != 0);
    *(short *)(car + 12) = index;
    *(int *)(car + 2168) = ((int *)entries)[index];
    matrix_set_identity((long *)mat);

    grid_slot = session_car->field_8d;
#if GT2_LOCALE_WEST
    if (race_is_recorded_car_enabled()) {
        if ((*(unsigned short *)(get_course_entry(entries[23852]) + 2) & 0x20) == 0) {
            use_slot2 = 1;
        }
    }
    if (use_slot2) {
        grid_slot = 2;
    }
#endif
    matrix_translate_local(mat, (char *)course + 88 + grid_slot * 12);

    yaw = *(int *)((char *)course + 84);
    matrix_rotate_local_y(mat, yaw);
    race_init_car_dimensions(car, car_slot);
    sector = resolve_track_sector(course->track_nodes, sector, (struct Vec3 *)(car + 2096));

    replay = 1;
    playback_mode = 0;
    ctrl_mode = 0;
    start_time = 0;
    handicap = 0;
    session_car_init_option = session_car->field_8f;
    mode = session_car->field_8e;
    type = mode;
    switch (type) {
    case 3:
        if (!race_is_recorded_car_enabled()) {
            void *stream = game_record_stream_1p(gs);
            *(void **)(car + 28) = stream;
            reset_car_buffer(stream, entries[24] != 0, 17408);
        } else {
            race_init_lap_record_stream((struct CarStreamState *)car);
            if (entries[24] != 0) {
                playback_mode = 2;
            }
        }
        *(short *)(car + 24) = 2;
        if (handicap_cfg != 0) {
            handicap = 1;
            if (handicap_cfg > 0) {
                handicap = handicap_cfg * 10;
            }
        }
        start_time = *(unsigned short *)((char *)game_session_config(&g_game_state) + 88);
        break;
    case 4:
    {
        void *stream = game_record_stream_2p(gs);
        *(void **)(car + 28) = stream;
        reset_car_buffer(stream, entries[24] != 0, 17408);
        *(short *)(car + 24) = 3;
        if (handicap_cfg != 0) {
            handicap = 1;
            if (handicap_cfg < 0) {
                handicap = (-handicap_cfg) * 10;
            }
        }
        break;
    }
    case 2:
        g_race_best_lap_updated = 0;
        if (!race_is_recorded_car_enabled()) {
            void *stream = game_record_stream_2p(gs);
            *(void **)(car + 28) = stream;
            reset_car_buffer(stream, 1, 17408);
            playback_mode = 1;
        } else {
            struct CarStreamSlot *slot = (struct CarStreamSlot *)((char *)gs + (RACE_LAP_LOG_OFFSET + *(short *)(car + 12) * (int)sizeof(struct CarStreamSlot)));
            struct InputStream *buffer = &slot->buffer;
            struct InputStream *stream;
            *(struct InputStream **)(car + 28) = buffer;
            stream = buffer;
            if (session_car->active == 0) {
                *(int *)(car + 2168) = *(int *)((char *)&g_race_context + 2560);
                reset_car_buffer(buffer, 0, 4096);
                input_stream_finish(stream, 0);
                car[14] = 0;
                car[15] = replay;
            } else {
                car[15] = replay;
            }
            reset_car_buffer(stream, 1, 4096);
            playback_mode = 2;
        }
        *(short *)(car + 24) = 1;
        break;
    default:
        *(short *)(car + 24) = 0;
        ctrl_mode = 2;
        break;
    }

    if (race_settings_1(&g_race_block_base)->state != 0) {
        handicap = 0;
    }

    race_initialize_car(
        car + 44,
        car_slot,
        sector,
        *(int *)(car + 2096) >> 4,
        (-*(int *)(car + 2104)) >> 4,
        gt_sin_tbl[yaw & 0xfff],
        gt_sin_tbl[(yaw & 0xfff) + 1024],
        ctrl_mode,
        session_car_init_option,
        playback_mode,
        0,
        index,
        -handicap
    );

    if (race_is_recorded_car_enabled()) {
        switch (session_car->field_8e) {
        case 3:
            if (!g_split_recording_disabled) {
                race_begin_car_recording_zero_phase(car + 44);
            } else {
                g_race_reset_request = 1;
            }
            break;
        case 2:
            break;
        }
    }

    *(int *)(car + 1668) = (int)(((long long)start_time * 600000) >> 12);
    race_setup_car_wheels(car);
    race_start_car_voice(car);
    race_car_update_render_pose(car);
}

struct CarFinishState {
    char pad0[24];
    short kind;
    short pad1a;
    struct InputStream *stream;
    char pad20[1668 - 32];
    int time;
};

/* Stops the car voice, closes non-playback input streams and saves the first player's dirt value when recording is enabled. */
void race_process_car_finish_state(struct CarFinishState *car)
{
    race_stop_car_voice_from_state((char *)car);
    if (car->kind != 1) {
        input_stream_finish(car->stream, g_split_recording_disabled != 0);
    }
    if (car->kind == 2 && !g_split_recording_disabled) {
        struct RaceGameState *st = &g_game_state;
        int val = (car->time << 12) / 600000;
        st->player_car_dirt_q12 = val;
    }
}

/* Attaches the car's lap input buffer and resets it for recording or playback according to the split-recording setting. */
static void race_init_lap_record_stream(struct CarStreamState *state)
{
    unsigned char *base = &g_race_block_base;
    struct CarStreamSlot *slot = (struct CarStreamSlot *)(base + (RACE_LAP_LOG_OFFSET + state->car * (int)sizeof(struct CarStreamSlot)));
    if (!g_split_recording_disabled) {
        slot->count = 0;
        slot->index = 0;
    } else {
        state->flag = 0;
    }
    state->buffer = &slot->buffer;
    reset_car_buffer(state->buffer, g_split_recording_disabled != 0, 4096);
}

/* Selects and rewinds a recorded lap for playback. Returns one when the index reaches or exceeds the recorded count, otherwise zero. */
int race_select_replay_slot(struct CarStreamState *state, int index)
{
    unsigned char *base = &g_race_block_base;
    struct CarStreamSlot *slot = (struct CarStreamSlot *)(base + (RACE_LAP_LOG_OFFSET + state->car * (int)sizeof(struct CarStreamSlot)));

    if (index >= slot->count)
        return 1;
    state->flag = index;
    state->buffer = (struct InputStream *)(index * 4348 + (int)slot + 480);
    reset_car_buffer(state->buffer, 1, 4096);
    return 0;
}

unsigned char g_race_best_lap_updated = 0;
unsigned char g_arcade_tt_choice_4_enabled = 0;
int g_race_session_records_initialized = 0;
int g_race_reset_request = 0;
