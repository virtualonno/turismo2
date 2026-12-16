#ifndef RACE_CAR_SIMULATION_H
#define RACE_CAR_SIMULATION_H

struct RaceCarMotion;

typedef struct {
    unsigned char pad_0x0[1540];
    unsigned int track_dist;
    short current_lap;
    unsigned char pad_0x60a[387];
    unsigned char finish_flags;
} RaceCarStateView;

void race_car_rebind_curve_pointers(unsigned int base);
int race_initialize_car(void *state, void *setup, int sector, int x, int y, int dx, int dy, int control, int param, int mode, int options, int index, int distance);
unsigned int race_car_advance_and_test_wall_contact(unsigned int car_address, unsigned int delta_address, int *remaining_fraction_q12_out, int contact_mode);
void race_update_car_collisions(void *arg1, int count);
void race_store_car_motion_record(void *arg1, void *arg2);
void race_restore_car_motion_record(void *car, void *snap);
int race_compute_throttle_output(struct RaceCarMotion *car, int effective_throttle_q12);
int race_compute_engine_output(struct RaceCarMotion *car, int arg2);
int race_evaluate_car_timer_envelope(int arg1, int *arg2);
int race_set_car_driving_mode(unsigned char *car, int mode);
void race_apply_post_finish_driving_mode(unsigned char *vehicle);
int race_is_distance_in_pit_lane(int arg1, int arg2);
void race_update_ai_driver_controls(unsigned char *car, int arg2, int arg3);
int race_setup_course_section20(unsigned int arg1);
int race_drive_speed_difference_gain_q12(int arg1);
void race_update_longitudinal_slip_ratios(char *base, int count);
void race_update_tire_wear_and_grip(void *arg1, int count);
void race_update_wheel_slip_angles_and_weights(void *arg1, int count);
struct DriveEntry;
void race_update_drivetrains_and_tire_forces(struct DriveEntry *cars, int count);
unsigned int race_initialize_simulation_session(void);
void race_initialize_car_collision_state(void);
void race_read_car_input_by_mode(void *arg1, void *arg2);
int race_compute_planar_magnitude(int x, int y);
int race_compute_speed_from_velocity(int x, int y, int z);
void race_update_car_progress_and_sector_gaps(unsigned int arg1, int arg2);
int race_check_finish_condition(void);
void race_advance_elapsed_time(void);
int race_get_car_display_lap(RaceCarStateView *car);

#endif
