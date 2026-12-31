#ifndef CAR_UPDATE_TIME_STEP_INTERNAL_H
#define CAR_UPDATE_TIME_STEP_INTERNAL_H

#include "race/race_block.h"
#include "psx_scratchpad.h"
#include "../ovl0_sim_internal.h"
#include "car/car_pose.h"
#include "race_ui/race_options.h"
#include "race/race_context.h"

enum { RACE_CAR_FINISHED_FAILED = 1 };

extern const int race_heading_spring_q12_by_mode[2];
extern const int race_heading_damping_q12_by_mode[2];

void race_update_car_collision_corners(struct RaceSimulationCarEntry *, int);
void race_invalidate_car_collision_corners(int, int);
void race_detect_car_pair_collisions(struct RaceSimulationCarEntry *, int);
void race_resolve_car_collision_impulses(struct RaceSimulationCarEntry *, int);
void race_refresh_impacted_car_corners(struct RaceSimulationCarEntry *, int);
void race_compute_car_overlap_corrections(struct RaceSimulationCarEntry *, int);
unsigned int race_get_mode_rule_class(void);
unsigned int car_get_mode_rule_class(struct RaceCarMotion *);
int car_is_eligible_for_mode_3_or_6(struct RaceCarMotion *);
int race_is_outside_modes_3_and_6(void);
void car_compute_world_corners(struct RaceCarMotion *);
void car_copy_current_corners_to_previous(struct RaceCarMotion *);
int car_probe_corner_wall_hits(struct RaceCarMotion *, int *, int *);
void race_configure_gap_time_scaling(int);
void car_update_time_step(struct RaceCarMotion *);
void car_set_pair_catchup_scale(struct RaceCarMotion *, struct RaceCarMotion *, int, int);
void race_apply_pair_catchup_scales(struct RaceCarMotion *, struct RaceCarMotion *);
void car_set_trailing_time_scale(struct RaceCarMotion *, int, int);
void car_set_leading_time_scale(struct RaceCarMotion *, int, int);
void car_adjust_time_scale_for_gap(struct RaceCarMotion *, struct RaceCarMotion *);

#endif
