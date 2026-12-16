#ifndef OVL0_SIM_INTERNAL_H
#define OVL0_SIM_INTERNAL_H

#include "car_suspension_and_gears.h"
#include "car_wheel_update_dispatch.h"
#include "angle_wrap.h"
#include "camera_path.h"
#include "car_control.h"
#include "car_update_time_step.h"
#include "gt2_config.h"
#include "gt2_units.h"
#include "gt2_race_config.h"
#include "gt2_timing.h"
#include "race_track_nodes.h"
#include "race_car_performance.h"
#include "race_car_simulation.h"
#include "race_car_data.h"
#include "race_hooks.h"
#include "race_input_control.h"
#include "race_progress.h"
#include <memory.h>

struct RaceSingleGearDriveState {
    char pad[1546];
    short value;
    char pad2[13];
    char flag;
};

struct WheelSpeedState {
    char pad[24];
    int speed;
    char pad2[16];
    int previous_speed;
    char pad3[56];
};

struct RaceCarMotion {
    struct RaceCarData data;
    struct WheelSpeedState wheels[4];
    char pad4[10];
    short gain;
    char pad5[12];
    unsigned char gear;
    unsigned char active;
    char pad6[4];
    short boost_gain;
    short boost_rpm[2];
    int engine_speed;
    int vector[3];
    int scaled[2];
    char pad7[8];
    unsigned short pitch;
    char pad7b[2];
    unsigned short yaw;
    char pad7c[2];
    int counter;
    char pad8[24];
    short factors[3];
    char pad9[54];
    int speed;
    int acceleration;
    short rpm;
    short converted_speed;
    char pad10[72];
    short previous_speed;
    char pad_6fa[14];
    short throttle_demand;
    char pad_70a[48];
    unsigned short yaw_error;
    unsigned short pitch_error;
    char pad12[4];
    short boost;
    short boost_delta;
    unsigned short previous_rpm;
    unsigned short smoothed_yaw;
    unsigned short yaw_rate;
    unsigned short smoothed_pitch;
    unsigned short pitch_rate;
    char pad13[2];
    unsigned short previous_yaw_accel;
    char pad14[5];
    unsigned char boost_level;
    char pad15[44];
    unsigned char driving_mode;
};

extern struct RaceCurve race_analog_steer_curve;
extern short race_throttle_rise_rates[2];
extern short race_throttle_fall_rates[2];
extern short race_brake_rise_rates[2];
extern short race_brake_fall_rates[2];
extern short race_handbrake_rise_rates[2];
extern short race_handbrake_fall_rates[2];
#if GT2_HAS_RACE_TIME_SCALE
extern int g_race_scale_q12;
#endif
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

struct PlaceVec3 {
    int x;
    int y;
    int z;
};

struct PlaceSurfaceQuery {
    unsigned char surface0;
    unsigned char surface1;
    unsigned char flags;
    unsigned char pad3;
    unsigned short sector;
    unsigned short pad6;
    struct PlaceVec3 pos;
    int height;
};

struct PlaceSusp {
    unsigned short travel_threshold;
    char pad02[38];
    short static_load;
    char pad2a[10];
};

struct PlaceCarData {
    char pad0[16];
    short wheelbase;
    char pad12[16];
    short ride_height;
    short front_height;
    short rear_height;
    char pad28[270];
    struct PlaceSusp susp[2];
    char pad19e[662];
    int sprung_axle_weight[2];
    char pad43c[36];
};

struct PlaceWheel {
    int ground_y;
    int ground_y_hi;
    int load;
    char pad0c[4];
    short suspension_travel;
    char pad12[2];
    unsigned char surface0;
    unsigned char surface1;
    char pad16[14];
    short offset_x;
    short offset_z;
    short offset_y;
    char pad2a[10];
    int grip;
    char pad38[48];
};

struct PlaceCar {
    struct PlaceCarData data;
    struct PlaceWheel wheels[4];
    unsigned int sector;
    int track_dist;
    char pad_608[53];
    unsigned char collision_flags;
    char pad_63e[6];
    short rot_x;
    short rot_z;
    short rot_y;
    char pad64a[18];
    int pos_x;
    int pos_z;
    int pos_y;
    short basis0[4];
    short basis1[4];
    short basis2[4];
    char pad_680[36];
    int longitudinal_velocity;
    int lateral_velocity;
    char pad_6ac[7];
    unsigned char corner_buffer_index;
    char pad6b4[64];
    short ground_pitch;
    short ground_roll;
    char pad_6f8[142];
    unsigned char driving_mode;
    char pad_787[6];
    unsigned char flags;
};

struct RaceEntries {
    unsigned char reserved_before_replay_flag[28];
    unsigned char replay_flag;
    unsigned char reserved_after_replay_flag;
    unsigned short countdown_total;
    unsigned short countdown_frames;
};

extern short gt_sin_tbl[];
extern short gt_cos_tbl[];

struct RaceSlipParam {
    unsigned char pad0[36];
    short front_grip_weight;
    short setup_scale;
};

extern int *g_race_course_lines;
extern int race_simulation_step_q16;
extern int race_simulation_fps;
extern signed char g_race_car_rank_order[8];
extern int g_race_resistance_curve[4];
extern unsigned char g_race_block_base;
extern struct RaceEntries g_race_context;
extern int g_race_course_id;
extern struct CarSetup g_race_options;
extern struct RaceSlipParam g_race_tire_slip_params[4];
extern unsigned char g_race_timing_mode;
extern unsigned short g_race_start_countdown_frames;
extern int g_race_course_sector_info;

extern void *get_course_entry(int);
extern int rotation_atan2_i32(int, int);
extern int ComputeSquareRoot(int, int);
extern int fixed_mul_q12_low32_trunc(int, int);
extern int fixed_mul_q16_floor64(int, int);

int fixed_mul_q12_trunc(int, int);
int fixed_mul_q12_floor64(int, int);
int fixed_mul_q12_floor64_shift(int, int, int);
int fixed_div_shift(int, int, int);
int fixed_atan2(int, int);
int fixed_sum_products_q12_trunc64_shift(int, int, int, int, int);
int eval_engine_curve_clamped(void *, int);

void race_car_reset_tire_state(void *arg1);
void race_car_reset_rotation_history(struct RaceCarMotion *car);
void race_car_reset_motion_state(struct RaceCarMotion *car_state);
struct DriveSpec;
struct Transmission;
void race_build_transmission_data(struct DriveSpec *spec, struct Transmission *gears, EngineCurve *eng, int build_flags);
unsigned int race_car_check_finish_condition(RaceCarStateView *arg1);
unsigned int race_select_available_course_line(unsigned int mode);
int race_interpolate_course_line_position(int line_idx, int start, int dist, int *out_x, int *out_y);
void race_set_car_course_line(void *arg1, int arg2);
void race_update_pit_stop_state(unsigned char *car, int dist, int old);
int race_compute_car_placement_at_distance(int *out_value, int *out_x, int *out_y, int *out_dx, int *out_dy, int dist);
unsigned int race_initial_car_reverse_index(unsigned int arg1);
void race_update_engine_rpm_clamped(struct RaceCarMotion *car);
int race_find_peak_front_lateral_force_angle(void *arg1);
void race_reset_clock_and_sector_timing(void);
void race_reset_car_timing_fields(unsigned char *p);

typedef struct LongitudinalSlipWheel { char reserved_before_speed[24]; int speed; char reserved_before_scale[14]; short scale; int x, z; char reserved_before_ratio[16]; short ratio; char reserved_after_ratio[34]; } LongitudinalSlipWheel;

typedef struct DriveSlipRatioWheel { char reserved_before_speed[24]; int speed; char reserved_before_scale[14]; short scale; int x, z; char reserved_before_ratio[16]; short ratio; char reserved_after_ratio[34]; } DriveSlipRatioWheel;

typedef struct WallMotionScratch { char pad[180]; char slots[6][16]; } WallMotionScratch;

typedef struct WheelSlipRatioState { char reserved_before_speed[24]; int speed; char reserved_before_scale[14]; short scale; int x, z; char reserved_before_ratio[16]; short ratio; char reserved_after_ratio[34]; } WheelSlipRatioState;

typedef struct WallImpactFeedbackParams { char pad[2]; unsigned char limit, percent; unsigned char alt_limit, alt_percent; } WallImpactFeedbackParams;

typedef struct WallCollisionScratch { char pad[180]; char slots[6][16]; } WallCollisionScratch;

typedef struct CourseLineTrackView { int pad[4]; int *nodes; } CourseLineTrackView;

typedef struct CourseLineSetupPoint { int type, x, z, height; short sector; unsigned char surface0, surface1; int distance, radius, pitch, bank, angle; } CourseLineSetupPoint;

typedef struct CourseLineSetupRecord { int count; struct CourseLineSetupPoint points[1]; } CourseLineSetupRecord;

typedef struct CourseLineSection { int size, pad; struct CourseLineSetupRecord *lines[7]; } CourseLineSection;

#endif
