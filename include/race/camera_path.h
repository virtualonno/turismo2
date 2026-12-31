#ifndef CAMERA_PATH_H
#define CAMERA_PATH_H

#include "car/race_car_data.h"

typedef struct {
    int x;
    int y;
    int z;
} Vec3i;

struct CameraPreset {
    Vec3i pos;
    short rot0[3];
    short rot1[3];
};

enum CameraPathType {
    CAMERA_PATH_LINEAR,
    CAMERA_PATH_SPLINE
};

typedef struct CameraPath {
    unsigned short type;
    unsigned short count;
} CameraPath;

typedef struct LineSeg {
    int weight;
    Vec3i pos;
} LineSeg;

typedef struct LinePath {
    CameraPath path;
    LineSeg segs[1];
} LinePath;

typedef struct SplineSeg {
    int weight;
    Vec3i pos;
    unsigned int scale;
    int cx[3];
    int cy[3];
    int cz[3];
} SplineSeg;

typedef struct SplinePath {
    CameraPath path;
    SplineSeg segs[1];
} SplinePath;

typedef struct CameraEvent {
    unsigned short type;
    unsigned short lap_min;
    unsigned short lap_max;
    unsigned short sector;
    int start;
    int end;
} CameraEvent;

typedef struct CameraEventList {
    unsigned short count;
    unsigned short mod;
    CameraEvent *items[1];
} CameraEventList;

typedef struct TrackNodes {
    int length;
} TrackNodes;

typedef struct CourseSplitMarks {
    int count;
    int distance[11];
} CourseSplitMarks;

typedef struct CourseState {
    unsigned int pack_header[4];
    TrackNodes *track_nodes;
    unsigned char *object_model_table;
    void *course_offset_directory;
    CameraEventList *events;
    void *course_aux_section;
    CourseSplitMarks split_marks;
    int grid_yaw;
    Vec3i grid_positions[6];
} CourseState;

typedef struct RaceState {
    int header;
    int sim_header[3];
    int *course_length;
    int sim_reserved[2];
    unsigned char replay_flag;
    unsigned short countdown_total;
    unsigned short paused;
    unsigned short music;
    struct CourseRecord *course_entry;
    unsigned char pads[2][176];
    struct RaceSimulationCarEntry cars[6];
    struct RaceSimulationCarEntry *sorted;
    /* opaque-witness: race fade sprite pool and replay frame staging buffer. */
    unsigned char fade_and_replay_pool[0x5d20 - 0x4508];
    short countdown_frames;
    short finish_frames;
    short finish_banner_frames;
    int doppler_reference_speed;
    unsigned char course_id;
    unsigned char car_count;
    unsigned char enabled;
    unsigned char sim_flags;
    /* opaque-witness: inflated sky mesh and horizon binary archive loaded at g_race_context + 0x5d34. */
    unsigned char sky_data_buffer[0x5800];
    CourseState course;
} RaceState;


int fixed_sqrt(unsigned int value, int fraction);
int *vec3_lerp_q12(int *dst, int *a, int *b, int t);

int camera_distance(Vec3i *dir);
void camera_sample_path(CameraPath *path, Vec3i *out);
void camera_path_linear(LinePath *path, Vec3i *out);
void camera_path_spline(SplinePath *path, Vec3i *out);


struct RaceCarMotion;
struct RaceCarPlaybackData;
struct RaceCarRecordSlot;
struct RaceSimulationCarEntry;
struct RaceSnapshotPair;

struct RaceSnapshotPair *race_get_timing_record_pair(void);
struct RaceCarPlaybackData *call_race_record_group(void);
struct RaceCarPlaybackData *race_get_session_timing_data(void);
struct RaceCarRecordSlot *race_get_session_state(void);
struct RaceCarRecordSlot *race_get_session_progress_header(void);
int race_is_recorded_car_enabled(void);
void race_reset_motion_and_init_session_records(void);
void race_rewind_recorded_car_input(void);
void race_step_recorded_car_input(void);
int race_session_has_ended(void);
void race_process_car_finish_time(struct RaceCarMotion *car, unsigned int time_val, int crossing_fraction, int crossing_remainder, int exclude_from_best_lap, int begin_next_lap);
int race_select_replay_slot(struct RaceSimulationCarEntry *car, int index);
void race_process_car_finish_state(struct RaceSimulationCarEntry *car);

int race_advance_lap_record_ring(void);
void race_finalize_lap_records(void);
void race_init_session_car(struct RaceSimulationCarEntry *car, int index, unsigned char *car_slot);
#endif
