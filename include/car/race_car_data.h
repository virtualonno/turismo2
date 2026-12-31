#ifndef RACE_CAR_DATA_H
#define RACE_CAR_DATA_H

#include "car/engine_curve.h"
#include "audio/sound_driver.h"

struct InputStream;

enum CarDrivetrainType {
    CAR_DRIVE_RWD = 0,
    CAR_DRIVE_FWD = 1,
    CAR_DRIVE_AWD_FRONT_PRIMARY = 2,
    CAR_DRIVE_AWD_CENTER_DIFF = 3,
    CAR_DRIVE_AWD_VARIABLE = 4,
    CAR_DRIVE_AWD_REAR_VARIABLE = 5,
    CAR_DRIVE_AWD_TORQUE_SPLIT = 6
};

enum CarControlMode {
    CAR_CONTROL_PLAYER = 0,
    CAR_CONTROL_TIMED_AUTO = 1,
    CAR_CONTROL_AI = 2
};

enum CarSlotRole {
    CAR_SLOT_ACTIVE = 0,
    CAR_SLOT_RECORDED = 2
};

enum CarDrivingMode {
    CAR_DRIVING_MODE_NORMAL = 0,
    CAR_DRIVING_MODE_CRUISE = 1,
    CAR_DRIVING_MODE_PIT_ENTRY = 2,
    CAR_DRIVING_MODE_PIT_SERVICE = 3,
    CAR_DRIVING_MODE_PIT_EXIT = 4,
    CAR_DRIVING_MODE_GUIDED_STOP = 5,
    CAR_DRIVING_MODE_STRAIGHT_STOP = 6,
    CAR_DRIVING_MODE_STOPPED = 7
};

enum CarCourseLine {
    CAR_COURSE_LINE_RACING = 0,
    CAR_COURSE_LINE_PASSING_1 = 1,
    CAR_COURSE_LINE_PASSING_2 = 2,
    CAR_COURSE_LINE_PIT_LANE = 3,
    CAR_COURSE_LINE_PIT_SERVICE = 4,
    CAR_COURSE_LINE_PASSING_SIDE = 5,
    CAR_COURSE_LINE_DEFAULT = 6
};

enum CarDriveState {
    CAR_DRIVE_STATE_DISENGAGED = 0,
    CAR_DRIVE_STATE_ENGAGED = 1,
    CAR_DRIVE_STATE_ENGAGING = 2,
    CAR_DRIVE_STATE_SHIFTING = 3
};

enum CarWheelFlags {
    CAR_WHEEL_FLAG_AIRBORNE = 0x01,
    CAR_WHEEL_FLAG_BRAKING = 0x02,
    CAR_WHEEL_FLAG_LOCKED_MASK = 0x0d
};

enum CarInputMode {
    CAR_INPUT_MODE_REPLAY = 1,
    CAR_INPUT_MODE_PRIMARY_PAD = 2,
    CAR_INPUT_MODE_SECONDARY_PAD = 3
};

enum CarPenaltyFlags {
    CAR_PENALTY_HARD_IMPACT = 0x01,
    CAR_PENALTY_OFF_COURSE = 0x02
};

enum CarCollisionFlags {
    CAR_COLLISION_WALL = 0x01,
    CAR_COLLISION_CAR = 0x02
};

enum CarStateFlags {
    CAR_FLAG_REVERSE_PROGRESS = 0x01,
    CAR_FLAG_PRE_START_LAP = 0x02,
    CAR_FLAG_PIT_NEEDED = 0x04,
    CAR_FLAG_PIT_REQUESTED = 0x08,
    CAR_FLAG_OFF_TRACK_SURFACE = 0x10
};

enum CarTestStatus {
    CAR_TEST_STATUS_RUNNING = 0,
    CAR_TEST_STATUS_PASSED = 1,
    CAR_TEST_STATUS_FAILED = 2
};

enum CarTestResultCode {
    CAR_TEST_RESULT_NONE = 0,
    CAR_TEST_RESULT_PASS = 1,
    CAR_TEST_RESULT_OVERSHOT = 3,
    CAR_TEST_RESULT_OFF_COURSE = 4,
    CAR_TEST_RESULT_IMPACT = 5
};

enum CarCollisionOutcode {
    CAR_OUTCODE_INSIDE = 0x0,
    CAR_OUTCODE_RIGHT = 0x1,
    CAR_OUTCODE_LEFT = 0x2,
    CAR_OUTCODE_REAR = 0x4,
    CAR_OUTCODE_FRONT = 0x8,
    CAR_OUTCODE_INVALID = 0xf
};

enum CarCollisionEdge {
    CAR_COLLISION_EDGE_NONE = -1,
    CAR_COLLISION_EDGE_FRONT = 0,
    CAR_COLLISION_EDGE_REAR = 1,
    CAR_COLLISION_EDGE_LEFT = 2,
    CAR_COLLISION_EDGE_RIGHT = 3
};

enum CarInputFlags {
    CAR_INPUT_ANALOG_STEER = 0x01,
    CAR_INPUT_ANALOG_THROTTLE = 0x02,
    CAR_INPUT_ANALOG_BRAKE = 0x04,
    CAR_INPUT_STEER_CURVE = 0x08
};

enum CarPlaybackMode {
    CAR_PLAYBACK_INACTIVE = 0,
    CAR_PLAYBACK_RECORDING = 1,
    CAR_PLAYBACK_ACTIVE = 2,
    CAR_PLAYBACK_LOADING = 3
};

enum CarPlaybackState {
    CAR_PLAYBACK_STATE_EMPTY = 0,
    CAR_PLAYBACK_STATE_READY = 1,
    CAR_PLAYBACK_STATE_CAPTURED = 2
};

enum CarWallContactMode {
    CAR_WALL_CONTACT_STEP = 0,
    CAR_WALL_CONTACT_RETEST = 1,
    CAR_WALL_CONTACT_IMPULSE = 2
};

struct RaceCurve {
    unsigned short count;
    short *x;
    short *y;
};

struct RaceIntCurve {
    short count;
    int *x;
    int *y;
};

struct RaceCarSpec {
    unsigned char spec_id[8];
    short front_extent_mm;
    short rear_extent_mm;
    short width_mm;
    short height_mm;
    short wheelbase_mm;
    unsigned char front_weight_percent;
    short front_track_mm;
    short rear_track_mm;
    short gear_ratios[8];
    short final_drive;
    unsigned char gear_count;
    unsigned char flywheel_mass_percent;
    unsigned char engine_brake_torque;
    unsigned char boost_limit;
    unsigned char front_setting_tenths;
    unsigned char rear_setting_tenths;
    unsigned char engine_spec_flags;
    unsigned char redline_rpm_hundreds;
    unsigned char max_rpm_hundreds;
    unsigned char rpm_scale;
    unsigned char engine_rpm_hundreds[16];
    unsigned char steering_point_count;
    unsigned char steering_speeds[6];
    unsigned char steering_angles[6];
    unsigned char steering_curve_tail[5];
    unsigned char curve_points;
    unsigned char yaw_inertia;
    unsigned char pitch_inertia;
    unsigned char roll_inertia;
    short mass_kg;
    unsigned char body_type;
    unsigned char idle_rpm_tens;
    unsigned char steering_angle_degrees;
    unsigned char steering_rate_degrees;
    unsigned char front_scale;
    unsigned char rear_scale;
    unsigned char drag_percent;
    unsigned char rear_scale_base;
    unsigned char wheel_inertia[2];
    unsigned char tire_aspect_code[2];
    unsigned char front_tire_width_code;
    unsigned char rear_tire_width_code;
    unsigned char tire_rim_code[2];
    unsigned char front_camber;
    unsigned char rear_camber;
    unsigned char front_suspension[12];
    unsigned char rear_suspension[12];
    unsigned char front_grip;
    unsigned char rear_grip;
    unsigned char front_downforce;
    unsigned char rear_downforce;
    unsigned char tire_group;
    unsigned char torque_scale;
    unsigned char grip_curve_flags[2];
    unsigned char front_grip_count;
    unsigned char front_grip_x[8];
    unsigned char front_grip_y[8];
    unsigned char rear_grip_count;
    unsigned char rear_grip_x[8];
    unsigned char rear_grip_y[8];
    unsigned char front_negative_count;
    unsigned char front_negative_slip[6];
    unsigned char front_negative_grip_x[6];
    unsigned char front_negative_grip_y[6];
    unsigned char front_positive_count;
    unsigned char front_positive_slip[6];
    unsigned char front_positive_grip_x[6];
    unsigned char front_positive_grip_y[6];
    unsigned char rear_negative_count;
    unsigned char rear_negative_slip[6];
    unsigned char rear_negative_grip_x[6];
    unsigned char rear_negative_grip_y[6];
    unsigned char rear_positive_count;
    unsigned char rear_positive_slip[6];
    unsigned char rear_positive_grip_x[6];
    unsigned char rear_positive_grip_y[6];
    unsigned char tire_wear_params[26];
    unsigned char front_height_mm;
    unsigned char rear_height_mm;
    unsigned char steering_rate_tens;
    unsigned char ride_height_flags;
    unsigned char front_load_count;
    unsigned char front_load_axis[4];
    unsigned char front_load_grip[4];
    unsigned char rear_load_count;
    unsigned char rear_load_axis[4];
    unsigned char rear_load_grip[4];
    unsigned char front_camber_count;
    unsigned char front_camber_axis[4];
    unsigned char front_camber_grip[4];
    unsigned char rear_camber_count;
    unsigned char rear_camber_axis[4];
    unsigned char rear_camber_grip[4];
    unsigned short curve_torque[16];
    unsigned char torque_curve_tail[26];
    unsigned char primary_boost_rpm;
    unsigned char primary_boost_peak;
    unsigned char primary_boost_response;
    unsigned char secondary_boost_rpm;
    unsigned char secondary_boost_peak;
    unsigned char secondary_boost_response;
    unsigned char front_grip_percent;
    unsigned char rear_grip_percent;
    unsigned char grip_bias_flags[2];
    unsigned char driveshaft_inertia[2];
    char differential[2];
    unsigned char lsd_preload[2];
    unsigned char lsd_accel[2];
    unsigned char lsd_decel[2];
    unsigned char front_damper_percent;
    unsigned char rear_damper_percent;
    unsigned char toe_bias[2];
    unsigned char damper_bias_flags[2];
    unsigned char surface_percent[8];
    unsigned char boost_stage_flags[2];
    unsigned char primary_boost_mode;
    unsigned char secondary_boost_mode;
    unsigned char travel_threshold_mm[2];
    unsigned char additional_travel_mm[2];
    unsigned char traction_scale_tenths;
    unsigned char traction_bias_percent;
    unsigned char traction_gain_tenths;
    unsigned char wheel_limit_rate_percent;
    unsigned char wheel_limit_threshold_percent;
    unsigned char traction_flags[3];
    unsigned char auto_gearing_enabled;
    unsigned char target_speed_code;
};

struct RaceCarSuspension {
    short travel_threshold_q12;
    short travel_reference_q12;
    short travel_limit_q12;
    short static_position_q12 __attribute__((aligned(4)));
    short static_deflection_q12;
    int spring_rate_q12;
    int bound_damper[3];
    int rebound_damper[3];
    int anti_roll_stiffness;
    int bump_stop_stiffness;
    short unsprung_mass;
    short unsprung_weight;
};

struct RaceCarTireCurves {
    struct RaceCurve lateral_grip_curve;
    short lateral_slip_axis[8];
    short lateral_grip_values[8];
    struct RaceCurve slip_grip_x_curve;
    short slip_axis[12];
    short slip_grip_x_values[12];
    short peak_slip_neg;
    short peak_slip_pos;
    struct RaceCurve slip_grip_y_curve;
    short slip_grip_y_values[12];
    struct RaceIntCurve load_curve;
    int load_xs[4];
    int load_ys[4];
    struct RaceCurve camber_curve;
    short camber_xs[4];
    short camber_ys[4];
};

struct RaceCarTransmission {
    unsigned char drivetrain_type;
    unsigned char drivetrain_flags;
    unsigned char count;
    unsigned char driven_axle_mode;
    short torque_split;
    short differential_slip_limit;
    short flywheel_mass_q6;
    unsigned char differential[2];
    int preload[2];
    int accel[2];
    int decel[2];
    unsigned short idle_rpm;
    unsigned short redline_rpm;
    short shift_rpm[6];
    int gear_ratios[8];
    int wheel_ratios[8];
    short wheel_radius_q12[2];
    short inv_wheel_radius_q12[2];
    short tire_width[2];
    short tire_sidewall[2];
    short torque_scale;
    short peak_torque_rpm;
    int axle_drive_scale[2];
    int drivetrain_inertia[2];
    int inverse_total_inertia;
    int flywheel_inertia;
    short wheel_inertia[2];
};

struct RaceCarData {
    int front_extent;
    int rear_extent;
    short body_width;
    short body_height;
    short front_axle_distance;
    short rear_axle_distance;
    short wheelbase;
    short weighted_track;
    short rear_weight_q12;
    short front_weight_q12;
    short front_half_track;
    short rear_half_track;
    unsigned char setup_options;
    unsigned char grip_group;
    short lateral_transfer;
    short longitudinal_transfer;
    short ride_height;
    short axle_height[2];
    short mass;
    short inverse_mass;
    short inverse_sprung_mass;
    short center_offset;
    int reference_grip;
    short inverse_reference_grip;
    short inverse_grip;
    short steering_angle;
    short steering_rate_limit;
    struct RaceCurve steering_curve;
    short steering_speeds[6];
    short steering_angles[6];
    short peak_slip_angle;
    short steering_rate;
    short inner_steer_scale;
    short outer_steer_scale;
    int inverse_inertia;
    int front_pitch_gain;
    int rear_pitch_gain;
    int front_roll_gain;
    int rear_roll_gain;
    EngineCurve engine;
    struct RaceCarSuspension susp[2];
    struct RaceCarTireCurves tire[2];
    int top_speed_q12;
    short surface_scale_q8[8];
    short inverse_surface_scale_q8[8];
    short camber[2];
    short toe[2];
    struct RaceCarTransmission gears;
    int axle_scale[2];
    int rear_scale;
    int rolling_resistance_ratio;
    int axle_setting_q12[2];
    short wheel_mass_ratio[2];
    int weight;
    int sprung_axle_weight[2];
    int aero_drag_area;
    int aero_downforce_area[2];
    short lateral_wear[2];
    short slip_wear[2];
    int traction_gain;
    short traction_scale;
    short traction_bias;
    short wheel_limit_rate;
    short wheel_limit_threshold;
    unsigned char car_index;
    signed char control_mode;
    unsigned char car_role;
};

struct RaceCarWheel {
    int ground_y;
    int ground_y_hi;
    int contact_load;
    short steer_angle;
    short suspension_travel __attribute__((aligned(4)));
    short compression_vel;
    unsigned char surface_type;
    unsigned char surface_detail;
    short angular_velocity;
    int speed;
    unsigned char feedback_level;
    unsigned char feedback_pan;
    unsigned char surface_phase;
    unsigned char surface_feedback;
    short spin_angle;
    unsigned char toe_correction;
    short offset_x;
    short offset_z;
    short offset_y;
    short speed_factor;
    int velocity_x;
    int velocity_z;
    int grip;
    short grip_factor;
    short slip_magnitude;
    short lateral_slip;
    unsigned char wear_delta;
    signed char wear_indicator;
    short speed_scale_q12;
    short bump;
    short slip_ratio;
    short slip_curve_y;
    int spring_force;
    int damper_force;
    short slip_angle;
    short slip_gain;
    int lateral_force;
    int drive_force;
    int brake_force;
    short brake_input;
    unsigned char brake_state_flags;
    unsigned char flags;
    int tire_wear;
};

struct RaceCarTransform {
    int pos[3];
    short axes[3][4];
};

union RaceCarCorner2D {
    struct {
        int x;
        int z;
    } pt;
    int coords[2];
};

union RaceWheelVec {
    struct {
        short vx;
        short vy;
        short vz;
    } __attribute__((aligned(4))) v;
    int words[2];
};

struct RaceWheelPose {
    union RaceWheelVec current;
    union RaceWheelVec base_position;
};

struct CarZoomSpec {
    unsigned int header_words[5];
    unsigned int stream_offsets[2];
    unsigned int geometry_words[8];
    short min_x;
    short min_y;
    short min_z;
    short max_x __attribute__((aligned(4)));
    short max_y;
    short max_z;
    unsigned short shift __attribute__((aligned(4)));
    unsigned short denom;
};

struct CarModelView {
    unsigned int model_header[8];
    union RaceWheelVec wheels[4];
    unsigned char wheel_geometry[2096];
    struct CarZoomSpec *zoom;
};

struct RaceCarVoiceState {
    unsigned char voice_mode;
    unsigned char priority_group;
    short gain;
    unsigned short rpm;
    short effect0_gain_scale;
    short effect2_gain_scale;
    short effect3_gain_scale;
    short level;
    short pan_right_q12;
    short pan_q12;
    short pan_left_q12;
    short pan_flags;
    short engine0_level;
    short engine1_level;
    short effect0_level;
    short effect1_level;
    short effect2_level;
    short effect3_level;
    short oneshot_level;
    unsigned char engine0;
    unsigned char engine0_bank_header[7];
    unsigned short engine0_rpm;
    short engine0_gain;
    short engine0_left_volume;
    short engine0_right_volume;
    struct EngineSoundChannel engine0_channels[2];
    unsigned char engine1;
    unsigned char engine1_bank_header[7];
    unsigned short engine1_rpm;
    short engine1_gain;
    short engine1_left_volume;
    short engine1_right_volume;
    struct EngineSoundChannel engine1_channels[2];
    unsigned char effect_voice0;
    unsigned char effect_voice0_params[7];
    unsigned char effect_voice1;
    unsigned char effect_voice1_params[7];
    unsigned char effect_voice2;
    unsigned char effect_voice2_params[7];
    unsigned char effect_voice3;
    unsigned char effect_voice3_params[7];
    unsigned char state_flags[2];
};

struct RaceRenderMatrix {
    short m[3][3];
    int t[3];
};

struct RaceHudDialPoint {
    int inner;
    int outer;
};

struct RaceCarHudState {
    short dial_image;
    short redline_rpm;
    short rpm_limit;
    short engine_speed_limit;
    short dial_segment_count;
    short redline_segment;
    struct RaceHudDialPoint dial_points[64];
    signed char warning;
    signed char message_type;
    short display_frames;
    short comparison_frames;
    short message_timer;
    unsigned int display_time;
    char *label_address;
    unsigned int reference_time;
    unsigned int comparison_time;
};

struct RaceCarMotion {
    struct RaceCarData data;
    struct RaceCarWheel wheels[4];
    unsigned int sector;
    int track_dist;
    short current_lap;
    short clutch_engagement;
    short steer_angle;
    short steer_velocity;
    short throttle_input;
    short brake_input;
    short handbrake_input;
    unsigned char gear __attribute__((aligned(4)));
    unsigned char drive_active;
    unsigned char differential_locked[2];
    unsigned char shift_timer;
    unsigned char rev_limiter_active;
    short boost_gain;
    short boost_rpm[2];
    int engine_speed;
    int velocity[3];
    int axle_speed[2];
    unsigned char variable_transmission;
    unsigned char collision_flags;
    unsigned char wall_contact_state;
    unsigned char car_contact_state;
    short contact_timer;
    unsigned char control_parameter;
    short pitch;
    short roll;
    short yaw;
    short lateral_load;
    int yaw_velocity;
    short pitch_velocity;
    short roll_velocity;
    short wall_normal[2];
    unsigned int dust_accumulator;
    struct RaceCarTransform body_pose;
    struct RaceCarTransform ground_pose;
    int longitudinal_velocity;
    int lateral_velocity;
    short rpm;
    short converted_speed;
    unsigned char checkpoint;
    signed char airborne;
    unsigned char reverse_index;
    unsigned char corner_buffer_index;
    union RaceCarCorner2D world_corners[2][4];
    short ground_pitch;
    short ground_roll;
    unsigned short peak_speed;
    unsigned char penalty_flags;
    unsigned char offroad_frames;
    unsigned char finished;
    unsigned char full_throttle_latch;
    short time_step_q16;
    short countersteer;
    int inverse_time_step;
    short throttle_demand;
    short steer_limit_left;
    short steer_limit_right;
    int engine_power;
    int engine_torque;
    unsigned char countdown_active;
    unsigned char traction_control_state;
    short aero_drag_force;
    int aero_downforce[2];
    int longitudinal_accel;
    int lateral_accel;
    int longitudinal_force_adjustment;
    int lateral_force_adjustment;
    int drive_force;
    short held_impact_strength;
    unsigned short yaw_error;
    unsigned short pitch_error;
    short impact_timer;
    short impact_strength;
    short boost;
    short boost_delta;
    unsigned short previous_rpm;
    short smoothed_yaw;
    short yaw_rate;
    short smoothed_pitch;
    short pitch_rate;
    unsigned char position;
    unsigned char test_status;
    short previous_yaw_accel;
    short test_yaw_accel;
    unsigned char test_result_code;
    unsigned char engine_feedback_gain;
    unsigned char engine_feedback_pitch;
    unsigned char boost_level;
    unsigned int test_finish_time;
    short vibration_timer;
    unsigned char vibration_strength;
    unsigned char impact_vibration_active;
    unsigned char notice;
    unsigned char notice_timer;
    short time_scale_q12;
    signed char steering_percent;
    unsigned char launch_throttle_active;
    short ai_throttle_reduction;
    signed char ai_traffic_zones[8];
    short slipstream_rate;
    short slipstream_level;
    int overlap_correction[2];
    unsigned int lap_start_time;
    unsigned char pit_slow_zone;
    unsigned char ai_recovery_flags;
    unsigned char driving_mode;
    unsigned char ai_driving_state __attribute__((aligned(4)));
    unsigned char course_line_index;
    unsigned char course_line_point_index;
    unsigned char prev_course_point_type;
    unsigned char course_point_type;
    unsigned char flags;
    unsigned short ai_delay;
    int ai_target_speed_q12;
    int ai_alternate_target_speed_q12;
    struct RaceWheelPose wheel_positions[4];
    int camera_distance;
    int voice_volume;
    int voice_offset[3];
    int voice_pitch_offset;
    struct RaceRenderMatrix render_matrix[2];
    int previous_translation[3];
    int translation_delta[3];
    int render_state_flags;
    struct CarModelView *car_model;
    int zoom_offset;
    struct RaceCarHudState hud;
    struct RaceCarVoiceState voice;
    unsigned char voice_suspended;
};

struct RaceSimulationCarEntry {
    struct RaceSimulationCarEntry *next;
    int car_entry_header[2];
    short car_slot_index;
    unsigned char active;
    unsigned char reset_flag;
    unsigned char is_turbo;
    int track_node_copy;
    short input_mode;
    struct InputStream *input_stream;
    signed char replay_record_index;
    signed char replay_index_delta;
    int hidden;
    int car_entry_flags;
    struct RaceCarMotion motion;
};

struct RaceSlipParam {
    short inverse_rate_q12;
    short base_slip_scale_q12;
    int speed_offset;
    short low_slip_gain_q12;
    short mid_slip_gain_q12;
    short high_slip_gain_q12;
    short inverse_speed;
    int min_slip_threshold_q16;
    int max_slip_threshold_q16;
    short limit_rate;
    short limit_threshold;
    short traction_scale;
    short traction_threshold;
    int traction_gain;
    short front_grip_weight;
    short setup_scale;
};

#endif
