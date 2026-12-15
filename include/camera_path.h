#ifndef CAMERA_PATH_H
#define CAMERA_PATH_H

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

typedef struct CourseState {
    unsigned char pad0[16];
    TrackNodes *track_nodes;
    unsigned char pad14[8];
    CameraEventList *events;
} CourseState;

typedef struct RaceState {
    unsigned char pad0[0xb534];
    CourseState course;
} RaceState;


int fixed_sqrt(unsigned int value, int fraction);
int *vec3_lerp_q12(int *dst, int *a, int *b, int t);

int camera_distance(Vec3i *dir);
void camera_sample_path(CameraPath *path, Vec3i *out);
void camera_path_linear(LinePath *path, Vec3i *out);
void camera_path_spline(SplinePath *path, Vec3i *out);


struct CarStreamState;

void *race_get_timing_record_pair(void);
void *call_race_record_group(void);
void *race_get_session_timing_data(void);
void *race_get_session_state(void);
void *race_get_session_progress_header(void);
int race_is_recorded_car_enabled(void);
void race_reset_motion_and_init_session_records(void);
void race_rewind_recorded_car_input(void);
void race_step_recorded_car_input(void);
int race_session_has_ended(void);
void race_process_car_finish_time(unsigned char *car, unsigned int time_val, int arg2, int arg3, int arg4, int arg5);
int race_select_replay_slot(struct CarStreamState *state, int index);

struct CarStreamState;

int race_advance_lap_record_ring(void);
void race_finalize_lap_records(void);
void race_init_session_car(char *car, int index, unsigned char *car_slot);
#endif
