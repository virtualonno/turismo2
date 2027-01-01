#ifndef RACE_TIMING_H
#define RACE_TIMING_H

struct RaceSimulationCarEntry;
struct TimeTable;
struct RaceViewLoop;
struct AdjustedValues;

void race_record_split_time(struct RaceSimulationCarEntry *car, int i, int value);
void race_handle_lap_completion(struct RaceSimulationCarEntry *car, int lap, unsigned int time, int last, unsigned short count);
void apply_record_value_adjustments(struct AdjustedValues *record);

extern struct TimeTable *g_best_lap_split_table;
extern char g_split_time_label_1[];
extern char g_split_time_label_2[];
extern char g_split_time_label_3[];
extern char g_split_time_label_4[];
extern char g_race_points_by_place[];
extern char g_lap_time_label;
extern struct RaceViewLoop *g_current_race_view_loop;

#endif
