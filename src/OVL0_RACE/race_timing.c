#include "gt2_config.h"
#include "gt2_timing.h"
#include "race_hud_display.h"
#include "race_car_simulation.h"
#include "race_view_setup.h"
#include "race_entries.h"
#include "race_timing.h"

struct TimingSlot {
    char pad[232];
    int split_times[4];
};

struct TimeTable {
    int lap_time;
    int split_times[1];
};

struct RaceTiming {
    char pad[526];
    short display_frames, comparison_frames;
    int display_time, label_address, reference_time, comparison_time;
};

struct TimedCar {
    char pad[24];
    short mode;
    char rest[2176 - 26];
    struct RaceTiming timing;
};

struct TimingBlock {
    char pad[10];
    unsigned char race_mode;
};

extern unsigned char g_race_block_base, g_split_recording_disabled;
extern struct TimeTable *g_best_lap_split_table;

extern char g_split_time_label_1[];
extern char g_split_time_label_2[];
extern char g_split_time_label_3[];
extern char g_split_time_label_4[];
static int s_split_time_labels[4] = { (int)&g_split_time_label_1, (int)&g_split_time_label_2, (int)&g_split_time_label_3, (int)&g_split_time_label_4 };

void race_record_split_time(struct TimedCar *car, int split_index, int split_time)
{
    struct RaceTiming *timing;
    struct TimingBlock *race_settings;
    int label_address, display_frames, settings_offset;
    unsigned char *base = &g_race_block_base;
    unsigned char *split_record_base = base + 0xc5a8;

    switch (car->mode) {
    case 3:
        split_record_base = base + 0x10ac0;
    case 2:
        if (!g_split_recording_disabled)
            ((struct TimingSlot *)split_record_base)->split_times[split_index] = split_time;
    }
    label_address = s_split_time_labels[split_index];
    timing = &car->timing;
    display_frames = GT2_TWO_SECOND_FRAMES;
    timing->display_frames = display_frames;
    timing->display_time = split_time;
    timing->label_address = label_address;
    settings_offset = 0xbf7c;
    race_settings = (struct TimingBlock *)(&g_race_block_base + settings_offset);
    if (race_settings->race_mode == 6) {
        struct TimeTable *reference_lap = g_best_lap_split_table;
        timing->reference_time = -1;
        if (~reference_lap->lap_time)
            timing->reference_time = reference_lap->split_times[split_index];
        timing->comparison_frames = display_frames;
        timing->comparison_time = split_time;
    }
}

struct LapTime { unsigned int time; int split_times[4]; };
struct LapTableBinding { char pad[32]; struct LapTime *best_lap; };
struct LapRecords { short finish_place, unknown, lap_count, reserved; struct LapTime laps[12]; int finish_value; };
struct LapCar { char pad[24]; short mode; char gap[10]; int finish_value; int unused; char data[1872]; char place; char rest[2176-1917]; struct RaceTiming timing; };
struct LapSettings { char pad[10]; unsigned char mode; char gap[4]; unsigned char lap_limit; char gap2[48]; int course_id; char gap3[22]; unsigned char car_count; };
struct LapResult { char finish_place, best_lap_updated; char pad[10]; char grid[142]; char points_by_car[6]; };
extern char g_race_points_by_place[], g_lap_time_label;
struct RaceViewLoop;
extern struct RaceViewLoop *g_current_race_view_loop;
void race_record_completed_lap(void *, int, int, unsigned short, int);
void apply_record_value_adjustments(void *);
int find_course_index(int arg0);
unsigned int *get_course_entry(int);
static inline struct LapSettings *lap_settings(unsigned char *base)
{
    return (struct LapSettings *)(base + 0xbf7c);
}
static inline void update_race_grid(char *grid, struct LapSettings *settings)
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
        struct LapCar *lap_car;
        if (i >= settings->car_count) break;
        {
            char *base = (char *)&g_race_context.entries;
            int car_offset = i * sizeof(struct RaceEntry) + 388;
            lap_car = (struct LapCar *)(car_offset + base);
        }
        place_index = lap_car->place - 1;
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
    unsigned char *race = &g_race_block_base;
    if (lap_settings(race)->mode == 6) {
        int latest_lap_offset = (records->lap_count - 1) * sizeof(struct LapTime) + 8;
        *best_lap_target = *(struct LapTime *)((char *)records + latest_lap_offset);
        result_offset = 0xc508;
        result = (struct LapResult *)(race + result_offset);
        result->best_lap_updated = 1;
    }
}

void race_handle_lap_completion(struct LapCar *car, int lap_number, unsigned int lap_time, int finish_value, unsigned short count)
{
    struct LapSettings *settings = lap_settings(&g_race_block_base);
    struct LapRecords *records;
    struct LapTime *best_lap;
    struct LapResult *result;
    struct LapTime *best_lap_target;
    struct RaceEntry *entries;
    unsigned char *base;
    struct RaceTiming *timing;
    int race_mode, finished = 0, lap_limit;
    unsigned short *course_entry;
    enum { lap_timer_frames = GT2_TWO_SECOND_FRAMES };
    int entries_offset;
    race_mode = settings->mode;
    course_entry = (unsigned short *)get_course_entry(find_course_index(settings->course_id));
    switch (race_mode) {
    case 1: case 6: case 10:
        if (lap_number >= 999) return;
        finished = (course_entry[4] >> 5) & 1;
        break;
    default: {
        unsigned char *race = &g_race_block_base;
        lap_limit = lap_settings(race)->lap_limit;
        if (!lap_limit) lap_limit = 100;
        if (lap_number > lap_limit) return;
        if (lap_number == lap_limit) finished = 1;
        else if (race_check_finish_condition()) finished = 1;
        if (finished) {
            race_apply_post_finish_driving_mode(car->data);
            car->finish_value = finish_value;
        }
        break;
    }
    }
    base = &g_race_block_base;
    records = (struct LapRecords *)(base + 0xc5a8);
    entries_offset = sizeof(g_race_context.header);
    entries = (struct RaceEntry *)((char *)&g_race_context + entries_offset);
    best_lap = ((struct LapTableBinding *)entries)->best_lap;

    best_lap_target = best_lap;
    switch (car->mode) {
    case 3:
        records = (struct LapRecords *)(base + 0x10ac0);
    case 2:
        if (!entries->flag) {
            struct RaceTiming *timing = &car->timing;
            race_record_completed_lap(records, lap_number, lap_time, count, timing->pad[524] != 0);
            if (lap_settings(base)->mode == 6) {
                timing->reference_time = -1;
                if (~best_lap->time) timing->reference_time = best_lap->time;
                timing->comparison_frames = lap_timer_frames;
                timing->comparison_time = lap_time;
            }
            if (!car->timing.pad[524]) {
                int is_new_best_lap = 1;
                if (~best_lap_target->time) is_new_best_lap = lap_time < best_lap_target->time;
                if (is_new_best_lap) {
                    record_best_lap(records, best_lap_target);
                }
            }
            if (finished) {
                unsigned char *race = &g_race_block_base;
                result = (struct LapResult *)(race + 0xc508);
                {
                    int place = car->place;
                    result->finish_place = place;
                }
                {
                    int place = car->place;
                    records->finish_value = finish_value;
                    records->finish_place = place;
                }
                {
                    struct RaceEntries *all = &g_race_context;
                    race_hud_start_finish_display(&all->field);
                }
                if (race_mode == 2 || race_mode == 11) {
                    update_race_grid((char *)(race + 0xc514), settings);
                }
            }
        } else {
            struct RaceTiming *timing = &car->timing;
            timing->reference_time = -1;
            if (~best_lap->time) timing->reference_time = best_lap->time;
        }
    }
    timing = &car->timing;
    timing->display_frames = lap_timer_frames;
    timing->display_time = lap_time;
    timing->label_address = (int)&g_lap_time_label;
    if (finished) switch (car->mode) {
    case 2: case 3: race_music_request_mode_track(g_current_race_view_loop);
    }
}

char g_race_points_by_place[8] = { 8, 6, 4, 3, 2, 1, 0, 0 };
