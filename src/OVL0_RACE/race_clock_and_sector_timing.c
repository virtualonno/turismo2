/*
 * Race master clock (1/3 ms ticks), start/finish and sector crossing
 * interpolation, lap/split recording, and sector time-gap dispatch.
 */
#include "race_block.h"
#include "ovl0_sim_internal.h"
#include "race_context.h"

int g_race_elapsed_time = 0;
unsigned char g_race_lap_split_crossing_state = 0;
unsigned char g_race_finish_check_state = 0;

static int sector_crossing_times[4][6];
static short sector_leader_laps[4];
static signed char sector_crossing_counts[4];
static signed char sector_processed_crossing_counts[4];

/* Reset the race clock and sector crossing lists, then configure initial crossing and finish checks for the current race. */
void race_reset_clock_and_sector_timing(void)
{
    int i, j;

    g_race_elapsed_time = 0;
    for (i = 0; i < 4; i++) {
        for (j = 0; j < 6; j++) {
            sector_crossing_times[i][j] = RACE_TIME_UNSET_SENTINEL;
        }
        sector_leader_laps[i] = -1;
        sector_crossing_counts[i] = 0;
        sector_processed_crossing_counts[i] = 0;
    }

    g_race_lap_split_crossing_state = 0;
    if (race_is_recorded_car_enabled()) {
        g_race_lap_split_crossing_state = 1;
    }

    g_race_finish_check_state = 0;
    switch (race_active_block(&g_race_block_base)->race_type) {
    case RACE_TYPE_EVENT_RACE:
    case RACE_TYPE_ARCADE_RACE:
    case RACE_TYPE_DEMO:
        if (race_active_block(&g_race_block_base)->lap_limit == 99) {
            g_race_finish_check_state = 1;
        }
        break;
    }
}

static signed char sector_crossing_car_indices[4][6];
extern void race_hook_noop(int, int);

static void race_record_sector_crossing(struct RaceCarMotion *car_motion, int lap, int sector, unsigned int time, int elapsed_lap_time, int car)
{
    int pos, i;
    int best = sector_leader_laps[sector];

    if (lap > best) {
        sector_leader_laps[sector] = lap;
        sector_crossing_counts[sector] = 1;
        sector_processed_crossing_counts[sector] = 0;
        sector_crossing_times[sector][0] = time;
        sector_crossing_car_indices[sector][0] = car;
    } else if (lap == best) {
        if (sector_crossing_counts[sector] == sector_processed_crossing_counts[sector]) {
            pos = sector_processed_crossing_counts[sector];
        } else {
            pos = sector_crossing_counts[sector];
            for (i = pos; i > sector_processed_crossing_counts[sector]; i--) {
                if (time >= (unsigned int)sector_crossing_times[sector][i - 1])
                    break;
                pos = i - 1;
            }
            /* Retail quirk: shifts sector_crossing_times right on same-tick
             * ordering without shifting the parallel sector_crossing_car_indices array. */
            for (i = sector_crossing_counts[sector]; i > pos; i--)
                sector_crossing_times[sector][i] = sector_crossing_times[sector][i - 1];
        }
        sector_crossing_times[sector][pos] = time;
        sector_crossing_car_indices[sector][pos] = car;
        sector_crossing_counts[sector]++;
    } else {
        race_hook_noop(car, best - lap);
    }
}

/* Return the course timing data within the race context. */
static inline CourseState *race_course_state(unsigned char *base)
{
    return (CourseState *)(base + 0xb534);
}

static int race_process_car_lap_and_split_crossings(struct RaceCarMotion *car, int old, int index)
{
    enum { tick_fast = GT2_LAP_TIME_SCALE_HALF, tick_slow = GT2_LAP_TIME_SCALE_NUM };
    enum { check_split_lap = GT2_CHECK_SPLIT_LAP };
    int result = 0;
    int pos = car->track_dist;
    int length = race_course_state((unsigned char *)&g_race_context)->track_nodes->length;
    int mark, last, lap, fraction, rest, finish, update;

    if (pos >= old) {
        if (old + length / 2 < pos) {
            car->flags |= CAR_FLAG_PRE_START_LAP;
            result = 1;
        } else {
            if (!car->finished) {
                int drag_mark = 0;
                switch (race_active_block(&g_race_block_base)->race_type) {
                case RACE_TYPE_MACHINE_TEST_400M: drag_mark = 400 << 16; break;
                case RACE_TYPE_MACHINE_TEST_1000M: drag_mark = 1000 << 16; break;
                }
                if (drag_mark && !(car->flags & CAR_FLAG_PRE_START_LAP) && old < drag_mark && pos >= drag_mark) {
                    int dist, span, part;
                    unsigned int raw, time;
                    dist = drag_mark - old;
                    span = pos - old;
                    part = (race_active_block(&g_race_block_base)->frame_interval == 1 ?
                            dist * tick_fast : dist * tick_slow) / span;
                    raw = g_race_elapsed_time + part;
                    time = raw / 3;
                    race_hook_lap_time(index, 1, time, time - car->lap_start_time, car->peak_speed, car->penalty_flags);
                }
            }
            {
                CourseSplitMarks *marks = &race_course_state((unsigned char *)&g_race_context)->split_marks;
                mark = marks->distance[car->checkpoint];
            }
            if (!(car->flags & CAR_FLAG_PRE_START_LAP) && (!check_split_lap || car->current_lap) && old < mark && pos >= mark) {
                if (!car->finished) {
                    int dist, span, part;
                    unsigned int raw, time, elapsed;
                    dist = mark - old;
                    span = pos - old;
                    part = (race_active_block(&g_race_block_base)->frame_interval == 1 ?
                            dist * tick_fast : dist * tick_slow) / span;
                    raw = g_race_elapsed_time + part;
                    time = raw / 3;
                    if (race_is_recorded_car_enabled() && car->data.car_role == CAR_SLOT_RECORDED)
                        elapsed = (raw + race_get_timing_record_pair()->time_adjustment) / 3 - car->lap_start_time;
                    else
                        elapsed = time - car->lap_start_time;
                    race_record_sector_crossing(car, car->current_lap - 1, car->checkpoint, time, elapsed, index);
                    if (race_active_block(&g_race_block_base)->race_type == RACE_TYPE_LICENSE_TEST) {
                        car_record_sector_time(car, index, car->current_lap, car->checkpoint, elapsed);
                    } else {
                        struct RaceContext *race = (struct RaceContext *)&g_race_context;
                        finish = (get_course_entry(race->payload.id)[4] & COURSE_FLAG_POINT_TO_POINT) &&
                            (car->checkpoint == race_course_state((unsigned char *)race)->split_marks.count - 1);
                        if (finish) {
                            race_hook_lap_time(index, 1, time, elapsed, car->peak_speed, car->penalty_flags);
                            car->current_lap = 2;
                            race_apply_post_finish_driving_mode(car);
/* SCPS-10116 overwrote car->lap_start_time before recording the point-to-point finish time. */
#if !GT2_RECORD_BEFORE_START_RESET
                            car->lap_start_time = time;
                            if (race_is_recorded_car_enabled())
                                race_process_car_finish_time(car, raw, 0, 0, car->penalty_flags, 0);
#else
                            if (race_is_recorded_car_enabled())
                                race_process_car_finish_time(car, raw, 0, 0, car->penalty_flags, 0);
                            car->lap_start_time = time;
#endif
                        } else {
                            race_hook_split_time(index, car->checkpoint, elapsed, car->penalty_flags);
                        }
                    }
                }
                car->checkpoint++;
            }
        }
    } else if (pos + length / 2 < old) {
        if (car->flags & CAR_FLAG_PRE_START_LAP) {
            car->flags &= ~CAR_FLAG_PRE_START_LAP;
#if GT2_LOCALE_JP
            if (!car->current_lap)
                car->current_lap++;
#endif
        } else if (!car->current_lap && !g_race_lap_split_crossing_state) {
            car->current_lap++;
        } else {
            int dist, span, part;
            unsigned int raw, time, elapsed;
            dist = length - old;
            span = dist + pos;
            part = (race_active_block(&g_race_block_base)->frame_interval == 1 ?
                    dist * tick_fast : dist * tick_slow) / span;
            last = car->checkpoint;
            car->checkpoint = 0;
            if (!car->finished) {
                raw = g_race_elapsed_time + part;
                time = raw / 3;
                if (race_is_recorded_car_enabled() && car->data.car_role == CAR_SLOT_RECORDED)
                    elapsed = (raw + race_get_timing_record_pair()->time_adjustment) / 3 - car->lap_start_time;
                else
                    elapsed = time - car->lap_start_time;
                rest = (race_active_block(&g_race_block_base)->frame_interval == 1 ? tick_fast : tick_slow) - part;
                lap = car->current_lap;
                car->current_lap++;
                fraction = (dist << 12) / span;
                if (!lap) {
                    if (race_is_recorded_car_enabled())
                        race_process_car_finish_time(car, 0x405f7dfd, fraction, rest, 0, 1);
                } else {
                    race_record_sector_crossing(car, lap - 1, last, time, elapsed, index);
                    if (race_active_block(&g_race_block_base)->race_type == RACE_TYPE_LICENSE_TEST) {
                        car_record_lap_time(car, index, lap, time, elapsed, car->peak_speed);
                    } else {
                        race_hook_lap_time(index, lap, time, elapsed, car->peak_speed, car->penalty_flags);
                        if (race_is_recorded_car_enabled())
                            race_process_car_finish_time(car, raw, fraction, rest, car->penalty_flags, 1);
                        if (race_active_block(&g_race_block_base)->race_type != RACE_TYPE_MACHINE_TEST_MAX_SPEED) {
                            car->peak_speed = (unsigned short)car->converted_speed;
                            car->offroad_frames = car->penalty_flags = 0;
                        }
                    }
                }
                if (race_active_block(&g_race_block_base)->race_type != RACE_TYPE_LICENSE_TEST)
                    car->lap_start_time = time;
            }
        }
    } else {
        result = 1;
    }
    update = 0;
    if (race_is_recorded_car_enabled())
        update = !g_race_context.replay_flag;
    if (update)
        race_update_car_record_snapshots(car);
    return result;
}

/* Refresh track distance and, after the countdown, process crossings, wrong-way notices and pit-stop state. */
static void race_update_car_track_progress(struct RaceCarMotion *car, int index)
{
    struct PlaceVec3 pos;
    int old = car->track_dist;
    struct RaceEntries *race = &g_race_context;
    int x, z, speed;

    pos.x = car->body_pose.pos[0] << 4;
    pos.y = car->body_pose.pos[2] << 4;
    pos.z = car->body_pose.pos[1] << 4;
    car->track_dist = race_interpolate_distance_along_track(race, car->sector, &pos);
    if (race->countdown_frames)
        return;
    if (race_process_car_lap_and_split_crossings(car, old, index) == 1) {
        car->flags |= CAR_FLAG_REVERSE_PROGRESS;
        x = car->longitudinal_velocity;
        speed = fixed_mul_q12_floor64(x, x);
        z = car->lateral_velocity;
        speed += fixed_mul_q12_floor64(z, z);
        if (speed >= 7905) {
            if (!car->collision_flags && car->data.control_mode != CAR_CONTROL_AI && !car->driving_mode)
                car_set_timed_notice(car, 1, 0);
        } else if (speed < 2845) {
            car_set_timed_notice(car, 0, 0);
        }
    } else {
        car->flags &= ~CAR_FLAG_REVERSE_PROGRESS;
        car_set_timed_notice(car, 0, 0);
    }
    race_update_pit_stop_state(car, car->track_dist, old);
}

/* Update cars in rank order, then report newly recorded sector gaps relative to each sector's first crossing. */
void race_update_car_progress_and_sector_gaps(struct RaceSimulationCarEntry *cars, int car_count)
{
    int i;
    int j;

    for (i = 0; ; i++) {
        int idx;
        if (i >= car_count)
            break;
        idx = g_race_car_rank_order[i];
        race_update_car_track_progress(&cars[idx].motion, idx);
    }

    for (i = 0; ; i++) {
        struct RaceContext *course = (struct RaceContext *)&g_race_course_sector_info;
        if (i >= course->payload.checkpoints[0] + 1)
            break;
        if (sector_processed_crossing_counts[i] != sector_crossing_counts[i]) {
            for (j = sector_processed_crossing_counts[i]; ; j++) {
                int car;
                if (j >= sector_crossing_counts[i])
                    break;
                car = sector_crossing_car_indices[i][j];
                if (j != 0) {
                    race_hook_time_gap(car, sector_crossing_times[i][j] - sector_crossing_times[i][0]);
                }
            }
            sector_processed_crossing_counts[i] = sector_crossing_counts[i];
        }
    }
}

/* Return whether the enabled race time limit has been exceeded. */
int race_check_finish_condition(void)
{
    return g_race_finish_check_state && (unsigned int)g_race_elapsed_time > 0x1499700;
}

/* Advance the race clock in thirds of a millisecond unless paused or waiting for the race-type timer. */
void race_advance_elapsed_time(void)
{
    struct RaceContext *race = (struct RaceContext *)&g_race_context;
    struct RaceBlock *block;
    int off = RACE_SETUP_OFFSET;
    int blocked;

    if (race->payload.paused != 0)
        return;

    block = (struct RaceBlock *)(&g_race_block_base + off);
    blocked = (block->race_type == RACE_TYPE_TIME_TRIAL && race->payload.cars[0].motion.current_lap == 0);
    if (blocked)
        return;

    g_race_elapsed_time = (block->frame_interval == 1) ? g_race_elapsed_time + GT2_LAP_TIME_SCALE_HALF : g_race_elapsed_time + GT2_LAP_TIME_SCALE_NUM;
}

/* Return the displayed lap, using lap one before the first lap or when the timing mode requires it. */
int race_get_car_display_lap(struct RaceCarMotion *car)
{
    int value = car->current_lap;

    if (value <= 0 || (race_active_block(&g_race_block_base)->race_type == RACE_TYPE_LICENSE_TEST && g_race_timing_mode == RACE_TIMING_MODE_LAP_TEST))
        value = 1;
    return value;
}

/* Clear two car timing status bytes and restore the unset time sentinel. */
void race_reset_car_timing_fields(struct RaceCarMotion *car)
{
    car->test_status = CAR_TEST_STATUS_RUNNING;
    car->test_result_code = CAR_TEST_RESULT_NONE;
    car->test_finish_time = RACE_TIME_UNSET_SENTINEL;
}
