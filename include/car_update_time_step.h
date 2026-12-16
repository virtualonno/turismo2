#ifndef CAR_UPDATE_TIME_STEP_H
#define CAR_UPDATE_TIME_STEP_H

struct CarStep;
struct RaceCurve {
    unsigned short count;
    short *x;
    short *y;
};

typedef struct {
    unsigned char pad_0x0[1786];
    unsigned char timing_flags;
    unsigned char pad_0x6fb[91];
    unsigned char test_result_code;
    unsigned char pad_0x757[5];
    unsigned int test_finish_time;
} CarSectorTimingView;

typedef struct {
    unsigned char pad_0x0[1786];
    unsigned char timing_flags;
    unsigned char pad_0x6fb[91];
    unsigned char test_result_code;
    unsigned char pad_0x757[5];
    unsigned int test_finish_time;
} CarLapTimingView;

void car_record_sector_time(CarSectorTimingView *car, unsigned int index, int lap, unsigned int sector, unsigned int time);
void car_record_lap_time(CarLapTimingView *car, unsigned int index, int lap, unsigned int time, unsigned int elapsed, unsigned short lap_count);
int race_decode_record_time_ms(unsigned char *record, int index);
int race_interpolate_curve(struct RaceCurve *curve, short value);
int race_interpolate_curve_pair(struct RaceCurve *curve, struct RaceCurve *other, short value, short *out, short *other_out);
void car_update_ground_pose_from_wheels(unsigned char *car);
unsigned int race_try_load_recorded_car(unsigned char *car);
void race_begin_car_recording(char *car, int arg1, int arg2);
void race_begin_car_recording_zero_phase(struct RaceCarMotion *car_motion);
void race_start_recorded_car_playback(char *car, int value, int arg2);
void race_update_car_record_snapshots(unsigned int arg1);
struct RaceCarRecordSlotHeader;
void race_clear_car_record_slot(struct RaceCarRecordSlotHeader *record_slot);
struct RaceCarPlaybackData;
void race_reset_car_record_header(struct RaceCarPlaybackData *state);
struct RaceSnapshotPair;
void race_reset_motion_snapshot_pair(struct RaceSnapshotPair *snapshot_pair);
void race_init_car_collision_cache(void);
void race_invalidate_car_collision_corners(int car, int count);
struct RaceSimulationCarEntry;
void race_update_car_collision_corners(struct RaceSimulationCarEntry *cars_arg, int count);
void race_detect_car_pair_collisions(unsigned int cars, int count);
struct RaceSimulationCarEntry;
void race_resolve_car_collision_impulses(struct RaceSimulationCarEntry *cars, int count);
struct RaceSimulationCarEntry;
void race_refresh_impacted_car_corners(struct RaceSimulationCarEntry *cars, int count);
void race_compute_car_overlap_corrections(unsigned int cars, int count);
unsigned int car_get_mode_rule_class(void *motion);
int car_is_eligible_for_mode_3_or_6(void *motion);
int race_is_outside_modes_3_and_6(void);
void car_compute_world_corners(unsigned char *car);
void car_copy_current_corners_to_previous(unsigned char *car);
int car_probe_corner_wall_hits(unsigned char *car, int *out_t, int *out_idx);
void race_configure_gap_time_scaling(int enable);
void car_update_time_step(struct CarStep *car);

typedef struct RaceSimulationCarEntry { char reserved_before_motion[44]; unsigned char motion[2836]; } RaceSimulationCarEntry;

typedef struct RaceMotionTransformBlock { int words[9]; } RaceMotionTransformBlock;

typedef struct RaceCarTableHeader { char data[392]; } RaceCarTableHeader;

typedef struct RaceCarInputHistoryRecord { unsigned short data[414]; } RaceCarInputHistoryRecord;

typedef struct RaceCarInputHistorySlot { unsigned char active, status; unsigned short index, reserved_before_record; struct RaceCarInputHistoryRecord record; } RaceCarInputHistorySlot;

typedef struct RacePoseTransformBlock { int words[9]; } RacePoseTransformBlock;

typedef struct RaceContextEntryHeader { char data[392]; } RaceContextEntryHeader;

typedef struct RaceCarStateRecord { unsigned short data[414]; } RaceCarStateRecord;

typedef struct RaceCarStateRecordSlot { unsigned char active, status; unsigned short index, reserved_before_record; struct RaceCarStateRecord record; } RaceCarStateRecordSlot;

typedef struct RaceContextCarListHeader { char data[392]; } RaceContextCarListHeader;

typedef struct RaceContextCarArrayHeader { char data[392]; } RaceContextCarArrayHeader;

typedef struct RaceCarInputRecordSlot { unsigned char active, status; unsigned short index, reserved_before_record; struct RaceCarInputHistoryRecord record; } RaceCarInputRecordSlot;

#endif
