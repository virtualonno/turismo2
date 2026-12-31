#include "race/race_block.h"
#include "gt2_config.h"
#include "gt2_timing.h"
#include "car/race_car_data.h"
#include "race/race_context.h"
#include "race_ui/race_hud_display.h"
#include "car/race_car_simulation.h"
#include "race/race_session.h"
#include "race/race_view_setup.h"
#include "race/race_entries.h"
#include "race/race_timing.h"

struct TimingSlot {
    unsigned char timing_state[232];
    int split_times[4];
};

struct TimeTable {
    int lap_time;
    int split_times[1];
};

struct LapTime {
    unsigned int time;
    int split_times[4];
};

struct LapTableBinding {
    unsigned char lap_binding_state[32];
    struct LapTime *best_lap;
};

struct LapRecords {
    short finish_place;
    unsigned char finish_place_reserved[2];
    short lap_count;
    unsigned char lap_count_reserved[2];
    struct LapTime laps[12];
    int finish_value;
};

struct LapResult {
    char finish_place;
    char best_lap_updated;
    unsigned char lap_result_state[10];
    char grid[142];
    char points_by_car[6];
};

void race_record_completed_lap(struct LapLog *, int, int, unsigned short, int);
void apply_record_value_adjustments(char *);

static int s_split_time_labels[4] = { (int)&g_split_time_label_1, (int)&g_split_time_label_2, (int)&g_split_time_label_3, (int)&g_split_time_label_4 };

void race_record_split_time(struct RaceSimulationCarEntry *car, int split_index, int split_time)
{
    struct RaceCarHudState *timing;
    struct RaceBlock *race_settings;
    int label_address, display_frames, settings_offset;
    unsigned char *base = g_race_block_base;
    unsigned char *split_record_base = base + RACE_LAP_LOG_OFFSET;

    switch (car->input_mode) {
    case CAR_INPUT_MODE_SECONDARY_PAD:
        split_record_base = base + 0x10ac0;
    case CAR_INPUT_MODE_PRIMARY_PAD:
        if (!g_split_recording_disabled)
            ((struct TimingSlot *)split_record_base)->split_times[split_index] = split_time;
    }
    label_address = s_split_time_labels[split_index];
    timing = &car->motion.hud;
    display_frames = GT2_TWO_SECOND_FRAMES;
    timing->display_frames = display_frames;
    timing->display_time = split_time;
    timing->label_address = (char *)label_address;
    settings_offset = RACE_SETUP_OFFSET;
    race_settings = (struct RaceBlock *)(g_race_block_base + settings_offset);
    if (race_settings->race_type == RACE_TYPE_TIME_TRIAL) {
        struct TimeTable *reference_lap = g_best_lap_split_table;
        timing->reference_time = -1;
        if (~reference_lap->lap_time)
            timing->reference_time = reference_lap->split_times[split_index];
        timing->comparison_frames = display_frames;
        timing->comparison_time = split_time;
    }
}

static inline void update_race_grid(char *grid, struct RaceBlock *settings)
{
    int i, place_index;
    short car_by_place[6];
    for (i = 0; ; i++) {
        short *place_slot = &car_by_place[i];
        if (i >= 6) break;
        *place_slot = -1;
        (grid + i)[142] = 0;
    }
    for (i = 0; ; i++) {
        struct RaceSimulationCarEntry *lap_car;
        if (i >= settings->car_count) break;
        {
            char *base = (char *)&g_race_context.entries;
            int car_offset = i * sizeof(struct RaceSimulationCarEntry) + 388;
            lap_car = (struct RaceSimulationCarEntry *)(car_offset + base);
        }
        place_index = (signed char)lap_car->motion.position - 1;
        if ((unsigned int)place_index < 6) car_by_place[place_index] = i;
    }
    for (i = 0; ; i++) {
        int car_index;
        if (i >= 6) break;
        car_index = car_by_place[i];
        if (car_index >= 0) {
            int place_points = g_race_points_by_place[i];
            (grid + car_index)[142] = place_points;
        }
    }
    apply_record_value_adjustments(grid);
}

static inline void record_best_lap(struct LapRecords *records, struct LapTime *best_lap_target)
{
    struct LapResult *result;
    int result_offset;
    unsigned char *race = g_race_block_base;
    if (race_active_block(race)->race_type == RACE_TYPE_TIME_TRIAL) {
        int latest_lap_offset = (records->lap_count - 1) * sizeof(struct LapTime) + 8;
        struct LapTime *latest = (struct LapTime *)((char *)records + latest_lap_offset);
        *best_lap_target = *latest;
        result_offset = RACE_RESULT_OFFSET;
        result = (struct LapResult *)(race + result_offset);
        result->best_lap_updated = 1;
    }
}

void race_handle_lap_completion(struct RaceSimulationCarEntry *car, int lap_number, unsigned int lap_time, int finish_value, unsigned short count)
{
    struct RaceBlock *settings = race_active_block(g_race_block_base);
    struct LapRecords *records;
    struct LapTime *best_lap;
    struct LapResult *result;
    struct LapTime *best_lap_target;
    struct RaceEntry *entries;
    unsigned char *base;
    struct RaceCarHudState *timing;
    int race_mode, finished = 0, lap_limit;
    unsigned short *course_entry;
    enum { lap_timer_frames = GT2_TWO_SECOND_FRAMES };
    int entries_offset;
    race_mode = settings->race_type;
    course_entry = (unsigned short *)get_course_entry(find_course_index(settings->id));
    switch (race_mode) {
    case RACE_TYPE_FREE_RUN:
    case RACE_TYPE_TIME_TRIAL:
    case RACE_TYPE_PRACTICE:
        if (lap_number >= 999) return;
        finished = (course_entry[4] >> 5) & 1;
        break;
    default: {
        unsigned char *race = g_race_block_base;
        lap_limit = race_active_block(race)->lap_limit;
        if (!lap_limit) lap_limit = 100;
        if (lap_number > lap_limit) return;
        if (lap_number == lap_limit) finished = 1;
        else if (race_check_finish_condition()) finished = 1;
        if (finished) {
            race_apply_post_finish_driving_mode(&car->motion);
            car->hidden = finish_value;
        }
        break;
    }
    }
    base = g_race_block_base;
    records = (struct LapRecords *)(base + RACE_LAP_LOG_OFFSET);
    entries_offset = sizeof(g_race_context.header);
    entries = (struct RaceEntry *)((char *)&g_race_context + entries_offset);
    best_lap = ((struct LapTableBinding *)entries)->best_lap;

    best_lap_target = best_lap;
    switch (car->input_mode) {
    case CAR_INPUT_MODE_SECONDARY_PAD:
        records = (struct LapRecords *)(base + 0x10ac0);
    case CAR_INPUT_MODE_PRIMARY_PAD:
        if (!entries->flag) {
            struct RaceCarHudState *car_timing = &car->motion.hud;
            race_record_completed_lap(records, lap_number, lap_time, count, car_timing->warning != 0);
            if (race_active_block(base)->race_type == RACE_TYPE_TIME_TRIAL) {
                car_timing->reference_time = -1;
                if (~best_lap->time) car_timing->reference_time = best_lap->time;
                car_timing->comparison_frames = lap_timer_frames;
                car_timing->comparison_time = lap_time;
            }
            if (!car->motion.hud.warning) {
                int is_new_best_lap = 1;
                if (~best_lap_target->time) is_new_best_lap = lap_time < best_lap_target->time;
                if (is_new_best_lap) {
                    record_best_lap(records, best_lap_target);
                }
            }
            if (finished) {
                unsigned char *race = g_race_block_base;
                result = (struct LapResult *)(race + RACE_RESULT_OFFSET);
                {
                    int place = (signed char)car->motion.position;
                    result->finish_place = place;
                }
                {
                    int place = (signed char)car->motion.position;
                    records->finish_value = finish_value;
                    records->finish_place = place;
                }
                {
                    struct RaceEntries *all = &g_race_context;
                    race_hud_start_finish_display(&all->field);
                }
                if (race_mode == RACE_TYPE_EVENT_RACE || race_mode == RACE_TYPE_SPECIAL_EVENT) {
                    update_race_grid((char *)(race + 0xc514), settings);
                }
            }
        } else {
            struct RaceCarHudState *car_timing = &car->motion.hud;
            car_timing->reference_time = -1;
            if (~best_lap->time) car_timing->reference_time = best_lap->time;
        }
    }
    timing = &car->motion.hud;
    timing->display_frames = lap_timer_frames;
    timing->display_time = lap_time;
    timing->label_address = &g_lap_time_label;
    if (finished) switch (car->input_mode) {
    case CAR_INPUT_MODE_PRIMARY_PAD:
    case CAR_INPUT_MODE_SECONDARY_PAD:
        race_music_request_mode_track(g_current_race_view_loop);
    }
}

char g_race_points_by_place[8] = { 8, 6, 4, 3, 2, 1, 0, 0 };
