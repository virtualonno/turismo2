#ifndef OVL0_SIM_INTERNAL_H
#define OVL0_SIM_INTERNAL_H

#include "race/race_block.h"
#include "car/car_suspension_and_gears.h"
#include "car/car_wheel_update_dispatch.h"
#include "race/angle_wrap.h"
#include "race/camera_path.h"
#include "car/car_control.h"
#include "car/car_update_time_step.h"
#include "gt2_config.h"
#include "gt2_units.h"
#include "gt2_race_config.h"
#include "gt2_timing.h"
#include "race/race_track_nodes.h"
#include "car/race_car_performance.h"
#include "car/race_car_simulation.h"
#include "car/race_car_data.h"
#include "race/race_course_line.h"
#include "race/race_hooks.h"
#include "race/race_input_control.h"
#include "race/race_progress.h"
#include <memory.h>

extern struct RaceCurve race_analog_steer_curve;
extern short race_throttle_rise_rates[2];
extern short race_throttle_fall_rates[2];
extern short race_brake_rise_rates[2];
extern short race_brake_fall_rates[2];
extern short race_handbrake_rise_rates[2];
extern short race_handbrake_fall_rates[2];
extern int g_race_scale_q12;
extern unsigned char race_interpolation_output_at_10;
extern unsigned char race_interpolation_output_at_255;
extern char race_differential_type_codes[8];
extern int race_course_line_priority_by_mode[9];
extern unsigned char race_course_line_setup_order[8];
extern int race_surface_resistance_scale_q12[8];
extern struct FeedbackTable g_race_feedback_table;
extern unsigned char race_input_response_params[20];
extern unsigned char race_wheel_limit_percent[8];
extern int race_aero_area_scale_q12;
extern int race_aero_force_base;
extern int race_feedback_speed_breakpoints[8];
extern int race_feedback_response_q12[8];
extern int race_feedback_curve_point_count;
extern int race_steer_error_gain;
extern int race_steer_velocity_damping;
extern int race_steer_centering_gain;
extern int g_race_tire_wear_enabled;
extern int race_tire_max_wear_grip_reduction_q12;
extern int race_drivetrain_tire_force_scale_q12;
extern int race_initial_tire_condition;
extern unsigned short race_tire_reset_reduction_q12[2];
extern int race_tire_wear_breakpoint;
extern int race_tire_breakpoint_grip_reduction_q12;
extern int g_race_elapsed_time;
extern unsigned char g_race_lap_split_crossing_state;
extern unsigned char g_race_finish_check_state;
extern unsigned char g_race_use_adjacent_rank_catchup;
extern int g_race_max_leader_slowdown_q12;
extern int g_race_leader_slowdown_start_gap;
extern int g_race_leader_slowdown_full_gap;
extern int g_race_max_catchup_boost_q12;
extern int g_race_catchup_start_gap;
extern int g_race_catchup_full_gap;
extern int g_race_base_time_scale_q12;

struct PlaceVec3 {
    int x;
    int y;
    int z;
};

struct PlaceSurfaceQuery {
    unsigned char surface0;
    unsigned char surface1;
    unsigned char flags;
    unsigned short sector;
    struct PlaceVec3 pos;
    int height;
};

struct RaceCourseInfo {
    unsigned char id;
};

struct RaceEntries {
    int context_header;
    int sim_header[3];
    int *course_length;
    int sim_reserved[2];
    unsigned char replay_flag;
    unsigned short countdown_total;
    unsigned short countdown_frames;
};

extern short gt_sin_tbl[];
extern short gt_cos_tbl[];

extern int *g_race_course_lines;
extern int race_simulation_step_q16;
extern int race_simulation_fps;
extern signed char g_race_car_rank_order[8];
extern int g_race_resistance_curve[4];
extern unsigned short g_race_start_countdown_frames;
extern unsigned char g_race_block_base[88672];
extern unsigned char g_race_type_selection;
extern unsigned char g_split_recording_disabled;
extern char g_race_car_resource_table[];
extern struct RaceEntries g_race_context;
extern unsigned char g_race_course_id;
extern struct CarSetup g_race_options;
extern struct RaceSlipParam g_race_tire_slip_params[4];
extern unsigned char g_race_timing_mode;
extern int g_race_course_sector_info;
extern unsigned char g_race_render_options[];
extern int g_race_car_count;

extern unsigned short *get_course_entry(int);
extern int rotation_atan2_i32(int, int);
extern int ComputeSquareRoot(unsigned x, int fraction);
extern int fixed_mul_q12_low32_trunc(int, int);
extern int fixed_mul_q12_low32_trunc_shift(int, int, int);
extern int fixed_mul_q12_trunc_shift(int, int, int);
extern int fixed_mul_q16_low32_trunc(int, int);
extern int fixed_mul_q16_trunc_shift(int, int, int);
extern int fixed_mul_q16_floor64(int, int);

int fixed_mul_q12_trunc(int, int);
int fixed_mul_q12_floor64(int, int);
int fixed_mul_q12_floor64_shift(int, int, int);
int fixed_div_shift(int, int, int);
int fixed_sum_products_q12_trunc64_shift(int, int, int, int, int);
int eval_engine_curve_clamped(EngineCurve *, int);

void race_car_reset_tire_state(struct RaceCarMotion *car);
void race_car_reset_rotation_history(struct RaceCarMotion *car);
void race_car_reset_motion_state(struct RaceCarMotion *car);
void race_build_transmission_data(struct RaceCarSpec *spec, struct RaceCarTransmission *gears, EngineCurve *eng, int build_flags);
unsigned int race_car_check_finish_condition(struct RaceCarMotion *car);
unsigned int race_select_available_course_line(unsigned int mode);
int race_interpolate_course_line_position(int line_idx, int start, int dist, int *out_x, int *out_y);
void race_set_car_course_line(struct RaceCarMotion *car, int line_index);
void race_update_pit_stop_state(struct RaceCarMotion *car, int dist, int old);
int race_compute_car_placement_at_distance(int *out_value, int *out_x, int *out_y, int *out_dx, int *out_dy, int dist);
unsigned int race_initial_car_reverse_index(unsigned int car_index);
void race_update_engine_rpm_clamped(struct RaceCarMotion *car);
int race_find_peak_front_lateral_force_angle(struct RaceCarData *car);
void race_reset_clock_and_sector_timing(void);
void race_reset_car_timing_fields(struct RaceCarMotion *car);

#endif
