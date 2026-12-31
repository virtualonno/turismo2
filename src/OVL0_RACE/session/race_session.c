#include "race/race_block.h"
#include "gt2_config.h"
#include "car/race_car_data.h"
#include "race/race_context.h"
#include "race/race_session.h"
#include <string.h>
#include "race/race_entries.h"
#include "race/race_game_state.h"
#include "race/input_stream.h"
#include "car/car_pose.h"
#include "car/car_update_time_step.h"
#include "car/race_car_dimensions.h"
#include "race/race_track_nodes.h"
#include "car/race_car_simulation.h"
#include "race/race_hooks.h"
#include "race/race_input_control.h"
#include "car/table_hook.h"

enum {
    RACE_SESSION_PLAYBACK_OFF = 0,
    RACE_SESSION_PLAYBACK_RECORDED = 1,
    RACE_SESSION_DRIVER_MODE_PLAYER = 3,
    RACE_SESSION_DRIVER_MODE_AI = 4,
    RACE_SESSION_DRIVER_MODE_GHOST = 2
};

static unsigned char s_race_session_state[2][834];
static unsigned char s_race_timing_record_pair[200];

/* Returns the paired motion snapshots used for recording and playback timing. */
struct RaceSnapshotPair *race_get_timing_record_pair(void)
{
    return (struct RaceSnapshotPair *)s_race_timing_record_pair;
}

/* Returns the single-player lap record group. */
static __inline__ struct RaceRecordGroup *race_record_group(struct RaceGameState *state)
{
    return &state->records_1p;
}

/* Returns the current recording slot selected by the single-player lap ring index. */
struct RaceCarPlaybackData *call_race_record_group(void)
{
    struct RaceRecordGroup *group = race_record_group(&g_game_state);
    unsigned char (*records)[4348] = group->records;
    return (struct RaceCarPlaybackData *)records[group->index];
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
struct RaceCarPlaybackData *race_get_session_timing_data(void)
{
    struct RaceEntries *race = &g_race_context;
    if (race->entries[0].flag == 0) {
        return (struct RaceCarPlaybackData *)race_records_2p_0(&g_game_state);
    }
    return (struct RaceCarPlaybackData *)race_records_1p(&g_game_state)[race->entries[0].replay_record_index];
}

/* Returns the recorded car's playback progress slot. */
struct RaceCarRecordSlot *race_get_session_state(void)
{
    return (struct RaceCarRecordSlot *)s_race_session_state[1];
}

/* Returns the current lap's recording progress slot, copied to playback state when a best lap is accepted. */
struct RaceCarRecordSlot *race_get_session_progress_header(void)
{
    return (struct RaceCarRecordSlot *)s_race_session_state[0];
}

/* Reports whether the active race type enables recorded-car playback. */
int race_is_recorded_car_enabled(void)
{
    return race_active_block(g_race_block_base)->race_type == RACE_TYPE_TIME_TRIAL;
}

/* Returns the first car's simulation snapshot within the race entries. */
static __inline__ struct RaceCarData *race_car0_snapshot(struct RaceEntries *race)
{
    return (struct RaceCarData *)((char *)&race->entries[0] + 432);
}

struct CarSnapshot {
    int front_extent;
    int car_physics_state[278];
};

static void race_copy_car0_snapshot(struct RaceCarData *dst)
{
    *(struct CarSnapshot *)dst = *(struct CarSnapshot *)race_car0_snapshot(&g_race_context);
    race_car_rebind_curve_pointers(dst);
}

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
    struct RaceCarRecordSlot *state;

    reset_car_buffer(g_race_recorded_car_input_stream, 1, 4096);
    state = race_get_session_state();
    state->index = 0;
}

/* Returns the runtime car state for the indexed race entry. */
static __inline__ struct RaceSimulationCarEntry *race_car_at(struct RaceEntries *race, int idx)
{
    return (struct RaceSimulationCarEntry *)((char *)&race->entries[idx] + 388);
}

/* Consumes one set of recorded controls for the second car and advances the playback step count. */
void race_step_recorded_car_input(void)
{
    struct RaceCarInputSample ctrl;
    struct RaceCarRecordSlot *state;

    race_play_input_stream_controls(race_car_at(&g_race_context, 1), &ctrl);
    state = race_get_session_state();
    state->index++;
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
    unsigned char *base = g_race_block_base;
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
    unsigned char stream_slot_state[252];
    short count, index;
    unsigned char stream_slot_gap[480 - 256];
    struct InputStream buffer;
    unsigned char stream_slot_tail[0x4518 - 480 - sizeof(struct InputStream)];
};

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

struct RaceLapRecord {
    int car_snapshot_header[56];
    struct InputStream input_stream;
    unsigned char input_stream_payload[4096];
};

struct RaceLapRecordGroupView {
    unsigned char lap_record_state[252];
    short count;
    short index;
    struct RaceLapRecord records[4];
};

struct RaceSessionCarCopy {
    int body;
    int color;
    int paint[7];
    unsigned short wheel;
    unsigned short part_fields[44];
    CarPartSettingValues derived;
    unsigned short saved_final_drive;
    unsigned short saved_front_tire;
    unsigned short saved_rear_tire;
    unsigned short record_tail;
};

struct RacePlaybackBlockCopy {
    struct InputStream stream_header;
    unsigned char stream_payload[4096];
};

/* Reorders a full lap ring from its current index and copies the player's car and settings into the recorded-car slot after a best lap. */
void race_finalize_lap_records(void)
{
    struct RaceLapRecord ordered_lap_records[4];
    struct RaceLapRecordGroupView *group = (struct RaceLapRecordGroupView *)race_record_group(&g_game_state);
    int count = group->count;
    int index = group->index;
    int i;

    if (count >= 4) {
        struct RaceLapRecord *dst;
        struct RaceLapRecord *src;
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
        *race_car_at(race, 1) = *race_car_at(race, 0);
        ptrs[1] = ptrs[0];
        cfg = game_session_config(&g_game_state);
        *(&cfg->car + 1) = cfg->car;
        game_event_state(&g_game_state)->event_param_c = 2;
        *(CarSettingsSpec *)game_car_settings_slot(&g_game_state, 1) = *(CarSettingsSpec *)game_car_settings_slot(&g_game_state, 0);
    }
}

/* Returns the second car's snapshot used to preserve and replay a best lap. */
static __inline__ struct RaceCarMotion *race_second_car_snapshot(struct RaceEntries *race)
{
    return (struct RaceCarMotion *)((char *)&race->entries[1] + 432);
}

/* Closes the current input recording, preserves an eligible best lap and optionally starts the next lap's recording and playback. */
void race_process_car_finish_time(struct RaceCarMotion *car, unsigned int time_val, int crossing_fraction, int crossing_remainder, int exclude_from_best_lap, int begin_next_lap)
{
    struct RaceEntries *race;
    struct RaceSimulationCarEntry *car0;
    struct RaceSimulationCarEntry *car1;

    if (car->data.car_index != 0) {
        return;
    }
    race = &g_race_context;
    if (race->entries[0].flag != 0) {
        return;
    }
    car0 = race_car_at(race, 0);
    car1 = race_car_at(race, 1);
    input_stream_finish(car0->input_stream, 0);
    if (time_val != 0x405f7dfd) {
        unsigned int lap_time = (time_val / 3U) - car->lap_start_time;
        unsigned char is_best = 0;
        if (exclude_from_best_lap == 0) {
            if (car1->active == 0) {
                is_best = 1;
            } else {
                if (GT2_CHECK_EMPTY_BEST_LAP && race_get_session_timing_data()->best_lap_time == 0) {
                    if (!car1->motion.finished)
                        is_best = 1;
                } else if (lap_time < race_get_session_timing_data()->best_lap_time) {
                    is_best = 1;
                }
            }
        }
        if (is_best) {
            struct RaceSessionConfig *cfg;
            struct RaceCarPlaybackData *dst_playback;
            struct RaceCarRecordSlot *dst_slot;
            struct RaceWheelPose *w1;
            int i;
            struct RaceWheelPose *w0;

            g_race_best_lap_updated = 1;
            call_race_record_group()->best_lap_time = lap_time;
            cfg = game_session_config(&g_game_state);
            *(struct RaceSessionCarCopy *)&cfg->event = *(struct RaceSessionCarCopy *)&cfg->car;
            *(CarSettingsSpec *)game_car_settings_slot(&g_game_state, 1) = *(CarSettingsSpec *)game_car_settings_slot(&g_game_state, 0);
            dst_playback = race_get_session_timing_data();
            *dst_playback = *call_race_record_group();
            dst_slot = race_get_session_state();
            *dst_slot = *race_get_session_progress_header();
            *(struct RacePlaybackBlockCopy *)car1->input_stream = *(struct RacePlaybackBlockCopy *)car0->input_stream;
            race_copy_car0_snapshot(&race_second_car_snapshot(&g_race_context)->data);
            race_stop_car_voice_from_state(car1);
            car1->motion.car_model = car0->motion.car_model;
            w1 = car1->motion.wheel_positions;
            i = 3;
            w0 = car0->motion.wheel_positions;
            do {
                *w1 = *w0;
                w1++;
                w0++;
            } while (--i != -1);
            car1->active = 1;
            car1->reset_flag = 0;
            race_start_car_voice(car1);
        }
    }
    if (begin_next_lap != 0) {
        struct RaceRecordGroup *group;
        int idx;
        struct InputStream *stream;

        if (car1->active != 0) {
            race_start_recorded_car_playback(race_second_car_snapshot(&g_race_context), car->current_lap, (short)crossing_fraction);
        }
        group = race_record_group(&g_game_state);
        idx = race_advance_lap_record_ring();
        stream = (struct InputStream *)((char *)group + idx * 4348 + 480);
        car0->input_stream = stream;
        reset_car_buffer(stream, 0, 4096);
        race_begin_car_recording(car, crossing_fraction, crossing_remainder);
    }
}

static void race_init_lap_record_stream(struct RaceSimulationCarEntry *);

/* Returns the indexed car entry in the session configuration. */
static __inline__ struct RaceSessionCar *game_session_car_entry(struct RaceSessionConfig *cfg, int idx)
{
    return &cfg->car + idx;
}

/* Returns the single-player input stream used for full-session recording or playback. */
static __inline__ struct InputStream *game_record_stream_1p(struct RaceGameState *state)
{
    return (struct InputStream *)((char *)&state->records_1p + 252);
}

/* Returns the second player's input stream following the record header. */
static __inline__ struct InputStream *game_record_stream_2p(struct RaceGameState *state)
{
    return (struct InputStream *)((char *)&state->records_2p + 252);
}

/* Initializes a 2880-byte race car slot at its grid transform and nearest
 * track sector, attaching replay/recording streams and vehicle dimensions. */
void race_init_session_car(struct RaceSimulationCarEntry *car, int index, unsigned char *car_slot)
{
    enum {
        RACE_PLAYBACK_MODE_RECORDED = 1,
        RACE_DRIVER_MODE_AI = 2,
        RACE_DRIVER_MODE_RECORDING = 3
    };
    char *race_base = (char *)&g_race_context;
    CourseState *course = (CourseState *)(race_base + 0xb534);
    struct RaceGameState *gs = &g_game_state;
    struct RaceSessionConfig *cfg = game_session_config(gs);
    struct RaceSessionCar *session_car = game_session_car_entry(cfg, index);
    int sector = find_nearest_track_sector((struct TrackNodeList *)course->track_nodes, &course->grid_positions[0]);
    int handicap_cfg = cfg->seed.battle_handicap_start;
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

    memset(car, 0, sizeof(*car));
    entries = (unsigned char *)g_race_context.entries;
    car->active = 1;
    mat = (struct CameraMatrix *)&car->motion.render_matrix[0];
    car->is_turbo = (car_slot[45] != 0);
    car->car_slot_index = index;
    car->motion.car_model = ((struct CarModelView **)entries)[index];
    matrix_set_identity((long *)mat);

    grid_slot = session_car->grid_slot;
#if GT2_LOCALE_WEST
    {
        int use_recorded_grid_slot = 0;
        if (race_is_recorded_car_enabled()) {
            if ((get_course_entry(entries[23852])[4] & COURSE_FLAG_POINT_TO_POINT) == 0) {
                use_recorded_grid_slot = 1;
            }
        }
        if (use_recorded_grid_slot) {
            grid_slot = 2;
        }
    }
#endif
    matrix_translate_local((MATRIX *)mat, (long *)&course->grid_positions[grid_slot]);

    yaw = course->grid_yaw;
    matrix_rotate_local_y((MATRIX *)mat, yaw);
    race_init_car_dimensions(car, (struct RaceCarSpec *)car_slot);
    sector = resolve_track_sector((struct TrackNodeList *)course->track_nodes, sector, (Vec3i *)car->motion.render_matrix[0].t);

    replay = 1;
    playback_mode = RACE_SESSION_PLAYBACK_OFF;
    ctrl_mode = CAR_CONTROL_PLAYER;
    start_time = 0;
    handicap = 0;
    session_car_init_option = session_car->init_option;
    mode = session_car->driver_mode;
    type = mode;
    switch (type) {
    case RACE_SESSION_DRIVER_MODE_PLAYER:
        if (!race_is_recorded_car_enabled()) {
            struct InputStream *stream = game_record_stream_1p(gs);
            car->input_stream = stream;
            reset_car_buffer(stream, entries[24] != 0, 17408);
        } else {
            race_init_lap_record_stream(car);
            if (entries[24] != 0) {
                playback_mode = CAR_SLOT_RECORDED;
            }
        }
        car->input_mode = CAR_INPUT_MODE_PRIMARY_PAD;
        if (handicap_cfg != 0) {
            handicap = 1;
            if (handicap_cfg > 0) {
                handicap = handicap_cfg * 10;
            }
        }
        start_time = game_session_config(&g_game_state)->initial_dirt_q12;
        break;
    case RACE_SESSION_DRIVER_MODE_AI:
    {
        struct InputStream *stream = game_record_stream_2p(gs);
        car->input_stream = stream;
        reset_car_buffer(stream, entries[24] != 0, 17408);
        car->input_mode = CAR_INPUT_MODE_SECONDARY_PAD;
        if (handicap_cfg != 0) {
            handicap = 1;
            if (handicap_cfg < 0) {
                handicap = (-handicap_cfg) * 10;
            }
        }
        break;
    }
    case RACE_SESSION_DRIVER_MODE_GHOST:
        g_race_best_lap_updated = 0;
        if (!race_is_recorded_car_enabled()) {
            struct InputStream *stream = game_record_stream_2p(gs);
            car->input_stream = stream;
            reset_car_buffer(stream, 1, 17408);
            playback_mode = RACE_PLAYBACK_MODE_RECORDED;
        } else {
            struct CarStreamSlot *slot = (struct CarStreamSlot *)((char *)gs + (RACE_LAP_LOG_OFFSET + car->car_slot_index * (int)sizeof(struct CarStreamSlot)));
            struct InputStream *buffer = &slot->buffer;
            struct InputStream *stream;
            car->input_stream = buffer;
            stream = buffer;
            if (session_car->active == 0) {
                car->motion.car_model = ((struct RaceContext *)&g_race_context)->payload.cars[0].motion.car_model;
                reset_car_buffer(buffer, 0, 4096);
                input_stream_finish(stream, 0);
                car->active = 0;
                car->reset_flag = replay;
            } else {
                car->reset_flag = replay;
            }
            reset_car_buffer(stream, 1, 4096);
            playback_mode = CAR_SLOT_RECORDED;
        }
        car->input_mode = CAR_INPUT_MODE_REPLAY;
        break;
    default:
        car->input_mode = 0;
        ctrl_mode = CAR_CONTROL_AI;
        break;
    }

    if (race_settings_1(g_race_block_base)->state != 0) {
        handicap = 0;
    }

    race_initialize_car(
        &car->motion,
        (struct RaceCarSpec *)car_slot,
        sector,
        car->motion.render_matrix[0].t[0] >> 4,
        (-car->motion.render_matrix[0].t[2]) >> 4,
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
        switch (session_car->driver_mode) {
        case RACE_DRIVER_MODE_RECORDING:
            if (!g_split_recording_disabled) {
                race_begin_car_recording_zero_phase(&car->motion);
            } else {
                g_race_reset_request = 1;
            }
            break;
        case RACE_DRIVER_MODE_AI:
            break;
        }
    }

    car->motion.dust_accumulator = (unsigned int)(((long long)start_time * 600000) >> 12);
    race_setup_car_wheels(car);
    race_start_car_voice(car);
    race_car_update_render_pose(car);
}

/* Stops the car voice, closes non-playback input streams and saves the first player's dirt value when recording is enabled. */
void race_process_car_finish_state(struct RaceSimulationCarEntry *car)
{
    race_stop_car_voice_from_state(car);
    if (car->input_mode != CAR_INPUT_MODE_REPLAY) {
        input_stream_finish(car->input_stream, g_split_recording_disabled != 0);
    }
    if (car->input_mode == CAR_INPUT_MODE_PRIMARY_PAD && !g_split_recording_disabled) {
        struct RaceGameState *st = &g_game_state;
        int val = ((int)car->motion.dust_accumulator << 12) / 600000;
        st->player_car_dirt_q12 = val;
    }
}

/* Attaches the car's lap input buffer and resets it for recording or playback according to the split-recording setting. */
static void race_init_lap_record_stream(struct RaceSimulationCarEntry *state)
{
    unsigned char *base = g_race_block_base;
    struct CarStreamSlot *slot = (struct CarStreamSlot *)(base + (RACE_LAP_LOG_OFFSET + state->car_slot_index * (int)sizeof(struct CarStreamSlot)));
    if (!g_split_recording_disabled) {
        slot->count = 0;
        slot->index = 0;
    } else {
        state->replay_record_index = 0;
    }
    state->input_stream = &slot->buffer;
    reset_car_buffer(state->input_stream, g_split_recording_disabled != 0, 4096);
}

/* Selects and rewinds a recorded lap for playback. Returns one when the index reaches or exceeds the recorded count, otherwise zero. */
int race_select_replay_slot(struct RaceSimulationCarEntry *state, int index)
{
    unsigned char *base = g_race_block_base;
    struct CarStreamSlot *slot = (struct CarStreamSlot *)(base + (RACE_LAP_LOG_OFFSET + state->car_slot_index * (int)sizeof(struct CarStreamSlot)));

    if (index >= slot->count)
        return 1;
    state->replay_record_index = index;
    state->input_stream = (struct InputStream *)(index * 4348 + (int)slot + 480);
    reset_car_buffer(state->input_stream, 1, 4096);
    return 0;
}

unsigned char g_race_best_lap_updated = 0;
unsigned char g_arcade_tt_choice_4_enabled = 0;
int g_race_session_records_initialized = 0;
int g_race_reset_request = 0;
