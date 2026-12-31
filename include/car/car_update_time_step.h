#ifndef CAR_UPDATE_TIME_STEP_H
#define CAR_UPDATE_TIME_STEP_H

#include "car/race_car_data.h"

struct RaceCarInputSample {
    unsigned short flags;
    short steer;
    short brake;
    short throttle;
    unsigned char shift;
    signed char launch;
    signed char handbrake;
};

struct RaceCarWheelRecord {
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
};

struct RaceCarBodyRecord {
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
    int pos[3];
};

struct RaceCarMotionRecord {
    struct RaceCarBodyRecord body;
    struct RaceCarWheelRecord wheels[4];
};

struct RaceCarPlaybackData {
    short recorded_start_fraction;
    unsigned char time_offset;
    signed char time_remainder;
    unsigned int best_lap_time;
    struct RaceCarMotionRecord motion_record;
};

struct RaceCarDynamicRecord {
    /* opaque-witness: 828-byte raw halfword-aligned snapshot slice copied verbatim between RaceCarMotion.data.car_index..ai_alternate_target_speed_q12 and offset +6 of RaceCarRecordSlot. */
    unsigned short data[414];
};

struct RaceCarRecordSlot {
    unsigned char mode;
    unsigned char status;
    unsigned short index;
    unsigned short record_flags;
    struct RaceCarDynamicRecord record;
};

struct RaceMotionSnapshot {
    struct RaceCarTransform body_pose;
    struct RaceCarTransform ground_pose;
    int track_dist;
    int prev_track_dist;
    short angles[3];
    short ground_pitch __attribute__((aligned(4)));
    short ground_roll;
};

struct RaceSnapshotPair {
    struct RaceMotionSnapshot samples[2];
    short active;
    short pending_start;
    short pending_value;
    short weight;
    int time_adjustment;
};

struct RaceCollisionCornerState {
    unsigned char code[2];
    int x[2];
    int z[2];
};

void car_record_sector_time(struct RaceCarMotion *car, unsigned int index, int lap, unsigned int sector, unsigned int time);
void car_record_lap_time(struct RaceCarMotion *car, unsigned int index, int lap, unsigned int time, unsigned int elapsed, unsigned short lap_count);
int race_decode_record_time_ms(unsigned char *record, int index);
int race_interpolate_curve(struct RaceCurve *curve, short value);
int race_interpolate_curve_pair(struct RaceCurve *curve, struct RaceCurve *other, short value, short *out, short *other_out);
void car_update_ground_pose_from_wheels(struct RaceCarMotion *car);
unsigned int race_try_load_recorded_car(struct RaceCarMotion *car);
void race_begin_car_recording(struct RaceCarMotion *car, int sample_fraction, int sample_time_offset);
void race_begin_car_recording_zero_phase(struct RaceCarMotion *car_motion);
void race_start_recorded_car_playback(struct RaceCarMotion *car, int value, int start_fraction);
void race_update_car_record_snapshots(struct RaceCarMotion *car);
void race_clear_car_record_slot(struct RaceCarRecordSlot *record_slot);
void race_reset_car_record_header(struct RaceCarPlaybackData *state);
void race_reset_motion_snapshot_pair(struct RaceSnapshotPair *snapshot_pair);
void race_init_car_collision_cache(void);
void race_invalidate_car_collision_corners(int car, int count);
void race_update_car_collision_corners(struct RaceSimulationCarEntry *cars, int count);
void race_detect_car_pair_collisions(struct RaceSimulationCarEntry *cars, int count);
void race_resolve_car_collision_impulses(struct RaceSimulationCarEntry *cars, int count);
void race_refresh_impacted_car_corners(struct RaceSimulationCarEntry *cars, int count);
void race_compute_car_overlap_corrections(struct RaceSimulationCarEntry *cars, int count);
unsigned int race_get_mode_rule_class(void);
unsigned int car_get_mode_rule_class(struct RaceCarMotion *motion);
int car_is_eligible_for_mode_3_or_6(struct RaceCarMotion *motion);
int race_is_outside_modes_3_and_6(void);
void car_compute_world_corners(struct RaceCarMotion *car);
void car_copy_current_corners_to_previous(struct RaceCarMotion *car);
int car_probe_corner_wall_hits(struct RaceCarMotion *car, int *out_hit_time, int *out_hit_corner);
void race_configure_gap_time_scaling(int enable);
void car_update_time_step(struct RaceCarMotion *car);

#endif
