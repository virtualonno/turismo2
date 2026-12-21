#ifndef RACE_CAR_SIMULATION_H
#define RACE_CAR_SIMULATION_H

struct RaceCarData;
struct RaceCarInputSample;
struct RaceCarMotion;
struct RaceCarMotionRecord;
struct RaceCarSpec;
struct RaceSimulationCarEntry;

void race_car_rebind_curve_pointers(struct RaceCarData *car);
int race_initialize_car(struct RaceCarMotion *car, struct RaceCarSpec *spec, int sector, int x, int y, int dx, int dy, int control, int param, int mode, int options, int index, int distance);
unsigned int race_car_advance_and_test_wall_contact(struct RaceCarMotion *car, int *delta, int *remaining_fraction_q12_out, int contact_mode);
void race_update_car_collisions(struct RaceSimulationCarEntry *cars, int count);
void race_store_car_motion_record(struct RaceCarMotionRecord *record, struct RaceCarMotion *car);
void race_restore_car_motion_record(struct RaceCarMotion *car, struct RaceCarMotionRecord *record);
int race_compute_throttle_output(struct RaceCarMotion *car, int effective_throttle_q12);
int race_compute_engine_output(struct RaceCarMotion *car, int arg2);
int race_evaluate_car_timer_envelope(int arg1, int *arg2);
int race_set_car_driving_mode(struct RaceCarMotion *car, int mode);
void race_apply_post_finish_driving_mode(struct RaceCarMotion *car);
int race_is_distance_in_pit_lane(int arg1, int arg2);
void race_update_ai_driver_controls(struct RaceCarMotion *car, int input, int car_index);
int race_setup_course_section20(unsigned int arg1);
int race_drive_speed_difference_gain_q12(int arg1);
void race_update_longitudinal_slip_ratios(struct RaceSimulationCarEntry *cars, int count);
void race_update_tire_wear_and_grip(struct RaceSimulationCarEntry *cars, int count);
void race_update_wheel_slip_angles_and_weights(struct RaceSimulationCarEntry *cars, int count);
void race_update_drivetrains_and_tire_forces(struct RaceSimulationCarEntry *cars, int count);
unsigned int race_initialize_simulation_session(void);
void race_initialize_car_collision_state(void);
void race_read_car_input_by_mode(struct RaceCarInputSample *controls, struct RaceSimulationCarEntry *entry);
int race_compute_planar_magnitude(int x, int y);
int race_compute_speed_from_velocity(int x, int y, int z);
void race_update_car_progress_and_sector_gaps(struct RaceSimulationCarEntry *cars, int count);
int race_check_finish_condition(void);
void race_advance_elapsed_time(void);
int race_get_car_display_lap(struct RaceCarMotion *car);

#endif
