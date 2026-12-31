#include "gt2_config.h"
#include "gt2_hud_layout.h"
#include "race/race_block.h"
#include "car/race_car_data.h"
#include "race/race_context.h"
#include "race/race_session.h"
#include <string.h>
#include "race/race_entries.h"
#include "race/race_game_state.h"
#include "race/input_stream.h"
#include "car/car_pose.h"
#include "car/car_update_time_step.h"
#include "car/race_car_dimensions.h"
#include "race/race_track_nodes.h"
#include "car/race_car_simulation.h"
#include "race/race_input_control.h"
#include "race/race_hooks.h"
#include "gte_inline.h"
#include "race/camera_presets.h"
#include "render/projection_api.h"
#include <sys/types.h>
#include <libgte.h>

enum {
    CAMERA_REPLAY_MODE_TRACKSIDE = 0,
    CAMERA_REPLAY_MODE_CAR_FOLLOW = 1,
    CAMERA_REPLAY_MODE_EVENT = 2,
    CAMERA_REPLAY_MODE_WRAP = 3,
    CAMERA_REPLAY_RACE_STATE_SPLIT = 0,
    CAMERA_REPLAY_RACE_STATE_RECORDING = 6,
    CAMERA_VIEW_OPTION_WRAP = 3,
    CAMERA_VIEW_OPTION_FIRST = 0,
    CAMERA_REPLAY_CAMERA_MODE_COUNT = 9,
    CAMERA_REPLAY_SUBMODE_COUNT = 3,
    CAMERA_REPLAY_CAR_FIRST = 0,
    CAMERA_REPLAY_CAR_SECOND = 1,
    CAMERA_EVENT_TRACKING = 0,
    CAMERA_EVENT_FIXED = 1,
    CAMERA_EVENT_PRESET = 2,
    CAMERA_EVENT_AUTO_ZOOM = 3,
    CAMERA_INITIAL_SUBMODE = 1,
    CAMERA_LICENSE_SUBMODE = 2,
    CAMERA_DRIVING_VIEW_DIRECT = 0,
    CAMERA_PRESET_DIRECT = 0,
    CAMERA_PRESET_REAR = 7,
    CAMERA_PRESET_STATIONARY = 8,
    CAMERA_PRESET_FIXED_BASE = 12,
    CAMERA_REPLAY_CAMERA_MODE_CHASE_LEFT = 1,
    CAMERA_REPLAY_CAMERA_MODE_CHASE_RIGHT = 2,
    CAMERA_REPLAY_CAMERA_MODE_FIXED = 3,
    CAMERA_REPLAY_CAMERA_MODE_DIRECT = 0,
    CAMERA_REPLAY_CAMERA_MODE_REAR = 4,
    CAMERA_REPLAY_CAMERA_MODE_SIDE = 5,
    CAMERA_REPLAY_CAMERA_MODE_HIGH = 6,
    CAMERA_REPLAY_CAMERA_MODE_LOW = 7,
    CAMERA_REPLAY_CAMERA_MODE_TRACK = 8
};

static int g_camera_event_frac_q12;

struct CameraControl {
    unsigned char camera_input_state[108];
    int buttons;
    unsigned char camera_button_history[28];
    int held;
    int pressed;
};

struct CameraView {
    short rect[4];
    unsigned char camera_view_work[148];
    struct CameraControl *control;
    int distance;
    struct CameraMatrix matrix;
    short rot[4];
    Vec3i prev;
    Vec3i delta;
    char track[8];
    short axis_z[4];
    short axis_x[4];
    int length;
    unsigned short event_type;
    unsigned char event_type_reserved[1];
    unsigned char half;
    unsigned char half_view_reserved[1];
    unsigned char replay_mode;
    unsigned char cam_mode;
    unsigned char cam_submode;
    unsigned char ready;
    unsigned char fixed;
    unsigned char settled;
    unsigned char moving;
    unsigned char car;
    unsigned char camera_mode_reserved[1];
    unsigned char option;
    unsigned char flip;
};

/* Initialize a viewport for the selected car and derive its initial driving and replay options from race settings. */
void camera_init_viewport(struct CameraView *view, int car_index)
{
    struct RaceSettings *settings;
    int settings_index = 1;
    memset(view, 0, sizeof(*view));
    settings = (struct RaceSettings *)g_race_block_base;
    view->car = car_index;
    view->option = settings->option;
    view->cam_submode = CAMERA_INITIAL_SUBMODE;
    if (g_split_recording_disabled) {
        if (settings[settings_index].state == RACE_TYPE_LICENSE_TEST)
            view->cam_submode = CAMERA_LICENSE_SUBMODE;
        else
            view->cam_submode = settings->mode;
    }
}

void matrix_to_rot(short *, struct CameraMatrix *);
static void camera_update_driving_view(struct CameraView *view);
static void camera_apply_driving_view_mode(struct CameraView *view, int mode);
static void camera_update_timed_car_sequence(struct CameraView *view);
static void camera_update_replay_controls(struct CameraView *view);



/* Set projection bounds for a 320-pixel viewport, halving vertical dimensions and the vertical center offset for split views. */
static void camera_set_viewport_projection(struct CameraView *view, int projection_distance, int center_x, int center_y)
{
    short *rect = view->rect;
    int half_height_shift = view->half != 0;
    int height = GT2_SCREEN_HEIGHT;
    int half = GT2_CAMERA_HALF_HEIGHT;

    rect[0] = 0;
    rect[1] = 0;
    rect[2] = 320;
    height >>= half_height_shift;
    half >>= half_height_shift;
    center_y >>= half_height_shift;
    rect[3] = height;
    projection_set_bounds(view, center_x - 160, center_x + 160, center_y + half, center_y - half, projection_distance, 32767);
}

static __inline__ void set_axis(short *axis, int x, int y, int z)
{
    axis[0] = x;
    axis[1] = y;
    axis[2] = z;
}

/* Update the driving or replay camera, then derive frame displacement, rotation and camera axes from the resulting pose. */
void camera_update_viewport(struct CameraView *view)
{
    Vec3i *pos;
    Vec3i *prev;
    Vec3i *delta;

    view->flip = 0;
    view->ready = 0;
    view->fixed = 0;
    view->prev = view->matrix.pos;
    view->moving = 1;
    view->settled = 0;
    if (!g_split_recording_disabled) {
        camera_update_driving_view(view);
    } else {
        camera_update_replay_controls(view);
    }
    pos = &view->matrix.pos;
    prev = &view->prev;
    delta = &view->delta;
    delta->x = pos->x - prev->x;
    delta->y = pos->y - prev->y;
    delta->z = pos->z - prev->z;
    view->length = normalize_scaled_vector((unsigned int)view->track, (unsigned int)delta);
    matrix_to_rot(view->rot, &view->matrix);
    set_axis(view->axis_z, view->matrix.m[0][2], view->matrix.m[1][2], view->matrix.m[2][2]);
    set_axis(view->axis_x, view->matrix.m[0][0], view->matrix.m[1][0], view->matrix.m[2][0]);
}

static __inline__ struct RaceContextPayload *camera_get_race_simulation(struct RaceContext *ctx)
{
    return &ctx->payload;
}

static __inline__ struct RaceSimulationCarEntry *camera_get_car_setup(struct RaceContext *ctx, int car_index)
{
    return &camera_get_race_simulation(ctx)->cars[car_index];
}

/* Seed the camera transform and track distance from the selected simulation car. */
static void camera_prepare_car_pose(struct CameraView *view)
{
    struct RaceSimulationCarEntry *setup = camera_get_car_setup((struct RaceContext *)&g_race_context, view->car);

    view->distance = setup->track_node_copy;
    view->matrix = *(struct CameraMatrix *)&setup->motion.render_matrix[0];
    matrix_to_rot(view->rot, &view->matrix);
}

static void camera_set_default_projection(struct CameraView *view)
{
    camera_set_viewport_projection(view, g_camera_projection_distances[g_camera_projection_distance_index], 0, 0);
}

/* Process rear-view and camera-cycle inputs, using the timed camera sequence while the race countdown is active. */
static void camera_update_driving_view(struct CameraView *view)
{
    if (!g_split_recording_disabled) {
        int pressed = view->control->pressed;
        if (view->control->held & 0x200) {
            view->flip = 1;
        }
        if (pressed & 0x100) {
            if (++view->option == CAMERA_VIEW_OPTION_WRAP) {
                view->option = CAMERA_VIEW_OPTION_FIRST;
            }
        }
        if (g_race_start_countdown_frames) {
            camera_update_timed_car_sequence(view);
            return;
        }
    }
    camera_set_default_projection(view);
    camera_apply_driving_view_mode(view, view->option);
}

static void camera_apply_driving_view_at_distance(struct CameraView *view, int projection_distance)
{
    camera_set_viewport_projection(view, projection_distance, 0, 0);
    camera_apply_driving_view_mode(view, view->option);
}

MATRIX *matrix_rotate_local_euler(MATRIX *, int, int, int);

/* Mode zero follows the car transform directly; modes one and two use chase offsets chosen for the viewport height. */
static void camera_apply_driving_view_mode(struct CameraView *view, int mode)
{
    struct RaceSimulationCarEntry *setup = camera_get_car_setup((struct RaceContext *)&g_race_context, view->car);
    Vec3i translation;
    int x, y, z;
    int yaw, pitch;

    camera_prepare_car_pose(view);
    view->moving = 0;
    if (mode == CAMERA_DRIVING_VIEW_DIRECT) {
        translation.x = 0;
        translation.y = 0xcccc;
        translation.z = 0;
        matrix_translate_local((MATRIX *)&view->matrix, (long *)&translation);
        if (!view->flip) {
            view->fixed = 1;
        } else {
            matrix_rotate_local_y(&view->matrix, 2048);
        }
        view->ready = 1;
        view->settled = 1;
    } else {
        x = view->matrix.pos.x;
        y = view->matrix.pos.y;
        z = view->matrix.pos.z;
        yaw = view->rot[0] - (short)setup->motion.yaw_error;
        pitch = view->rot[1] + (short)setup->motion.pitch_error;
        if (view->flip) {
            yaw += 2048;
            pitch = -pitch;
        }
        if (view->half) {
            pitch += 32;
        }
        matrix_set_identity((long *)&view->matrix);
        translation.x = x;
        translation.y = y;
        translation.z = z;
        matrix_translate_local((MATRIX *)&view->matrix, (long *)&translation);
        matrix_rotate_local_euler(&view->matrix, yaw, pitch, 0);
        x = 0;
        if (!view->half) {
            y = g_camera_chase_y_offsets[mode - 1];
            z = g_camera_chase_z_offsets[mode - 1];
        } else {
            y = g_camera_half_height_chase_y_offsets[mode - 1];
            z = g_camera_half_height_chase_z_offsets[mode - 1];
        }
        translation.x = x;
        translation.y = y;
        translation.z = z;
        matrix_translate_local((MATRIX *)&view->matrix, (long *)&translation);
    }
}

static int camera_lerp_ratio(int start, int end, int numerator, int denominator)
{
    return start + (int)((long long)(end - start) * numerator / denominator);
}

static int camera_lerp_q12(int start, int end, int fraction_q12)
{
    return start + (int)(((long long)(end - start) * fraction_q12) >> 12);
}

static __inline__ int clamp_int(int v, int lo, int hi)
{
    if (v < lo) {
        return lo;
    }
    if (v > hi) {
        return hi;
    }
    return v;
}

static __inline__ int clamp_int_high_first(int v, int lo, int hi)
{
    if (v > hi) {
        return hi;
    }
    if (v < lo) {
        return lo;
    }
    return v;
}

struct CameraRaceTimingView {
    unsigned char pad_00[26];
    unsigned short sequence_duration;
    unsigned short phase_time;
};

/* Animate the countdown camera through driving-view projection interpolation, an orbit and a final pullback. */
static void camera_update_timed_car_sequence(struct CameraView *view)
{
    struct RaceEntries *race = &g_race_context;
    char *entries = (char *)race->entries;
    int phase_time = ((struct CameraRaceTimingView *)entries)->phase_time;
    int sequence_duration = ((struct CameraRaceTimingView *)entries)->sequence_duration;
    int default_projection_distance = g_camera_projection_distances[g_camera_projection_distance_index];
    Vec3i translation;
    int elapsed_time = phase_time;

    camera_prepare_car_pose(view);
    if (phase_time < 60) {
        camera_apply_driving_view_at_distance(view, camera_lerp_ratio(default_projection_distance, 921, phase_time, 60));
        return;
    }
    phase_time -= 60;
    if (phase_time < 60) {
        struct CameraMatrix *m;
        int x, y, z;
        int yaw_offset, dpitch, yaw, pitch;
        int f;
        phase_time -= 6;
        if (phase_time < 0) {
            phase_time = 0;
        }
        f = (phase_time << 12) / 54;
        x = view->matrix.pos.x;
        z = view->matrix.pos.z;
        y = view->matrix.pos.y + 0x4ccc;
        yaw_offset = camera_lerp_q12(0, 1472, f);
        dpitch = camera_lerp_q12(170, 0, f);
        m = &view->matrix;
        yaw = view->rot[0] + yaw_offset;
        pitch = view->rot[1];
        pitch += dpitch;
        matrix_set_identity((long *)m);
        translation.x = x;
        translation.y = y;
        translation.z = z;
        matrix_translate_local((MATRIX *)m, (long *)&translation);
        matrix_rotate_local_euler(m, yaw, pitch, 0);
        z = camera_lerp_q12(0x354bc, 0x28000, f);
        translation.x = 0;
        translation.y = 0;
        translation.z = z;
        matrix_translate_local((MATRIX *)m, (long *)&translation);
        yaw = camera_lerp_q12(0, 140, f);
        pitch = camera_lerp_q12(0, 256, f);
        matrix_rotate_local_euler(m, yaw, -pitch, 0);
        camera_set_viewport_projection(view, 160, 0, 0);
    } else {
        struct CameraMatrix *m;
        int x, y, z;
        int yaw, dpitch;
        int f;
        int span;
        int end_z;
        int roll;
        int total = sequence_duration;
        phase_time = elapsed_time - 138;
        span = total - 120;
        if (phase_time < 0) {
            phase_time = 0;
        }
        f = (phase_time << 12) / (total - 138);
        end_z = span * 0x4ccc;
        x = view->matrix.pos.x;
        z = view->matrix.pos.z;
        y = view->matrix.pos.y + 0xcccc;
        yaw = view->rot[0] + 2048;
        dpitch = camera_lerp_q12(24, 170, f);
        m = &view->matrix;
        total = view->rot[1] + dpitch;
        matrix_set_identity((long *)m);
        translation.x = x;
        translation.y = y;
        translation.z = z;
        matrix_translate_local((MATRIX *)m, (long *)&translation);
        matrix_rotate_local_euler(m, yaw, total, 0);
        z = camera_lerp_q12(0x5d4bc, end_z, f);
        translation.x = 0;
        translation.y = 0;
        translation.z = z;
        matrix_translate_local((MATRIX *)m, (long *)&translation);
        yaw = 0;
        roll = clamp_int(camera_lerp_q12(80, 0, f), 0, 80);
        matrix_rotate_local_euler(&view->matrix, yaw, -roll, 0);
        x = 0;
        y = -80;
        z = clamp_int_high_first(camera_lerp_q12(450, 921, f), 450, 921);
        camera_set_viewport_projection(view, z, x, y);
    }
}

static __inline__ int camera_get_race_car_count(char *entries)
{
    return ((unsigned char *)entries)[23853];
}

/* Return the car index matching the requested race rank, falling back to car zero for recorded-car playback or no match. */
static int camera_find_car_by_rank(int target_rank)
{
    int car_index, car_count;
    struct RaceEntries *race;
    char *entries;

    if (race_is_recorded_car_enabled()) {
        return 0;
    }
    race = &g_race_context;
    car_count = camera_get_race_car_count((char *)race->entries);
    car_index = 0;
    entries = (char *)race->entries;
    while (1) {
        char *setup;
        int setup_offset;
        if (car_index >= car_count) {
            break;
        }
        setup_offset = car_index * 2880 + 388;
        setup = (char *)(setup_offset + (int)entries);
        if (setup[1916] == target_rank) {
            return car_index;
        }
        car_index++;
    }
    return 0;
}

struct InputStream;
struct CameraPathEvent {
    CameraEvent base;
    unsigned short fov0;
    unsigned short fov1;
    unsigned char tracking_event_reserved[4];
    CameraPath path;
};
struct CameraFixedEvent {
    CameraEvent base;
    int fov;
    Vec3i pos;
    short rot[3];
};
struct CameraZoomEvent {
    CameraEvent base;
    unsigned short fov_max;
    unsigned short fov_min;
    unsigned short scale;
    unsigned char zoom_event_reserved[6];
    CameraPath path;
};
static void camera_apply_tracking_path_event(struct CameraView *, struct CameraPathEvent *);
static void camera_apply_fixed_event(struct CameraView *, struct CameraFixedEvent *);
static void camera_apply_preset_event(struct CameraView *, struct InputStream *);
static void camera_apply_auto_zoom_path_event(struct CameraView *, struct CameraZoomEvent *);
static void camera_apply_replay_view_mode(struct CameraView *);
static CameraEvent *camera_find_event_by_lap_and_position(CameraEventList *, int, int);

static __inline__ CourseState *camera_get_race_course(RaceState *race)
{
    return &race->course;
}

static __inline__ int is_replay_mode_wrap(int mode)
{
    return mode == CAMERA_REPLAY_MODE_WRAP;
}

/* Processes replay camera cycling, target-car switching, and trackside
 * camera-event selection (tracking, fixed, preset, and auto-zoom paths). */
static void camera_update_replay_controls(struct CameraView *view)
{
    int car_count;
    int replay_mode_changed;
    int race_state;
    int buttons;

    if (!race_is_recorded_car_enabled()) {
        car_count = camera_get_race_car_count((char *)g_race_context.entries);
        replay_mode_changed = 0;
    } else {
        car_count = 1;
        replay_mode_changed = 0;
    }
    buttons = view->control->buttons;
    race_state = race_settings_1(g_race_block_base)->state;

    if (buttons & 0x800) {
        if (is_replay_mode_wrap(++view->replay_mode)) {
            view->replay_mode = CAMERA_REPLAY_MODE_TRACKSIDE;
        }
        replay_mode_changed = 1;
    }

    switch (race_state) {
    case CAMERA_REPLAY_RACE_STATE_RECORDING:
    {
        struct RaceEntries *race = &g_race_context;
        char *entries = (char *)race->entries;
        if (((struct CameraRaceTimingView *)entries)->phase_time == 0) {
            switch (buttons & 0x1010) {
            case 0x10:
                (entries + view->car * 2880)[421] = -1;
                break;
            case 0x1000:
                (entries + view->car * 2880)[421] = 1;
                break;
            }
        }
        break;
    }
    case CAMERA_REPLAY_RACE_STATE_SPLIT:
        if (buttons & 0x100) {
            view->half = !view->half;
        }
        break;
    default:
    {
        struct RaceSimulationCarEntry *setup = camera_get_car_setup((struct RaceContext *)&g_race_context, view->car);
        int rank = (signed char)setup->motion.position;
        switch (buttons & 3) {
        case 1:
            if (--rank == CAMERA_REPLAY_CAR_FIRST) {
                rank = car_count;
            }
            view->car = camera_find_car_by_rank(rank);
            break;
        case 2:
            if (++rank > car_count) {
                rank = CAMERA_REPLAY_CAR_SECOND;
            }
            view->car = camera_find_car_by_rank(rank);
            break;
        }
        break;
    }
    }

    if (buttons & 0x400) {
        if (++view->cam_mode == CAMERA_REPLAY_CAMERA_MODE_COUNT) {
            view->cam_mode = CAMERA_VIEW_OPTION_FIRST;
        }
    }
    if (buttons & 0x200) {
        if (++view->cam_submode == CAMERA_REPLAY_SUBMODE_COUNT) {
            view->cam_submode = CAMERA_VIEW_OPTION_FIRST;
        }
    }

    switch (view->replay_mode) {
    case CAMERA_REPLAY_MODE_EVENT:
        if (race_state != CAMERA_REPLAY_RACE_STATE_SPLIT) {
            view->replay_mode = CAMERA_REPLAY_MODE_TRACKSIDE;
        } else {
            if (replay_mode_changed) {
                camera_apply_replay_view_mode((unsigned int)view);
                break;
            }
            if (!view->half) {
                if (((signed char *)&g_race_context)[2308] == 1) {
                    view->car = CAMERA_REPLAY_CAR_FIRST;
                } else {
                    view->car = CAMERA_REPLAY_CAR_SECOND;
                }
            }
        }
        /* fall through */
    case CAMERA_REPLAY_MODE_TRACKSIDE:
    {
        struct RaceContext *ctx = (struct RaceContext *)&g_race_context;
        CourseState *course = (CourseState *)((char *)ctx + 0xb534);
        struct RaceSimulationCarEntry *setup;
        CameraEvent *ev;
        int pos, start, end, track_len;
        unsigned short type;

        setup = &camera_get_race_simulation(ctx)->cars[view->car];
        ev = camera_find_event_by_lap_and_position(
            course->events,
            setup->motion.current_lap,
            setup->motion.track_dist);
        if (!ev) {
            camera_update_driving_view(view);
            break;
        }
        pos = setup->motion.track_dist;
        end = ev->end;
        start = ev->start;
        track_len = course->track_nodes->length;
        if (end < start) {
            end += track_len;
        }
        if (pos < start) {
            pos += track_len;
        }
        end -= start;
        pos -= start;
        g_camera_event_frac_q12 = (end != 0) ? (int)(((long long)pos << 12) / end) : 0;
        type = ev->type;
        view->event_type = type;
        switch (type & 0xf) {
        case CAMERA_EVENT_TRACKING:
            camera_apply_tracking_path_event((unsigned int)view, (unsigned int)ev);
            break;
        case CAMERA_EVENT_FIXED:
            camera_apply_fixed_event((unsigned int)view, (unsigned int)ev);
            break;
        case CAMERA_EVENT_PRESET:
            camera_apply_preset_event((unsigned int)view, (struct InputStream *)ev);
            break;
        case CAMERA_EVENT_AUTO_ZOOM:
            camera_apply_auto_zoom_path_event((unsigned int)view, (unsigned int)ev);
            break;
        }
        break;
    }
    case CAMERA_REPLAY_MODE_CAR_FOLLOW:
        camera_apply_replay_view_mode((unsigned int)view);
        break;
    }
}

/* Construct camera rotation from a target direction using scaled Q12 yaw and pitch components. */
static void camera_set_rotation_from_direction(struct CameraMatrix *mat, Vec3i *dir)
{
    int x = dir->x;
    int y = dir->y;
    int z = dir->z;
    int abs_x = x < 0 ? -x : x;
    int abs_y = y < 0 ? -y : y;
    int abs_z = z < 0 ? -z : z;
    int sin_pitch_q12, cos_pitch_q12;
    int sin_yaw_q12, cos_yaw_q12;

    {
        int mask = abs_x | abs_y | abs_z;
        int highest;
        int lz;
        int shift;
        int sx, scaled_y, sz;
        int x2, y2, z2;
        int len;

        GTE_SET_LZCS(mask);
        highest = 31;
        GTE_GET_LZCR_N1(lz);
        shift = (highest - lz) - 14;
        if (shift >= 0) {
            sx = x >> shift;
            scaled_y = y >> shift;
            sz = z >> shift;
        } else {
            int lsh = -shift;
            sx = x << lsh;
            scaled_y = y << lsh;
            sz = z << lsh;
        }

        x2 = sx * sx;
        y2 = scaled_y * scaled_y;
        z2 = sz * sz;
        sin_pitch_q12 = 0;
        cos_pitch_q12 = 4096;
        len = fixed_sqrt(x2 + y2 + z2, 0);
        if (len != 0) {
            int horizontal_length = fixed_sqrt(x2 + z2, 0);
            sin_pitch_q12 = (scaled_y << 12) / len;
            cos_pitch_q12 = (horizontal_length << 12) / len;
        }
    }

    {
        int mask = abs_x | abs_z;
        int highest;
        int lz;
        int shift;
        int sx, sz;
        int len;

        GTE_SET_LZCS(mask);
        highest = 31;
        GTE_GET_LZCR_N1(lz);
        shift = (highest - lz) - 14;
        if (shift >= 0) {
            sx = x >> shift;
            sz = z >> shift;
        } else {
            int lsh = -shift;
            sx = x << lsh;
            sz = z << lsh;
        }

        sin_yaw_q12 = 0;
        cos_yaw_q12 = 4096;
        len = fixed_sqrt(sx * sx + sz * sz, 0);
        if (len != 0) {
            sin_yaw_q12 = (sx << 12) / len;
            cos_yaw_q12 = (sz << 12) / len;
        }
    }

    sin_yaw_q12 = -sin_yaw_q12;
    sin_pitch_q12 = -sin_pitch_q12;
    cos_yaw_q12 = -cos_yaw_q12;

    mat->m[0][0] = cos_yaw_q12;
    mat->m[0][1] = -((sin_yaw_q12 * sin_pitch_q12) >> 12);
    mat->m[0][2] = (sin_yaw_q12 * cos_pitch_q12) >> 12;
    mat->m[1][0] = 0;
    mat->m[1][1] = cos_pitch_q12;
    mat->m[1][2] = sin_pitch_q12;
    mat->m[2][0] = -sin_yaw_q12;
    mat->m[2][1] = -((cos_yaw_q12 * sin_pitch_q12) >> 12);
    mat->m[2][2] = (cos_yaw_q12 * cos_pitch_q12) >> 12;
}

static __inline__ int lerp_q12_inline(int a, int b, int t)
{
    return a + (int)(((long long)(b - a) * t) >> 12);
}

int *vec3_lerp_q12(int *dst, int *a, int *b, int t)
{
    int x = lerp_q12_inline(a[0], b[0], t);
    int y = lerp_q12_inline(a[1], b[1], t);
    int z = lerp_q12_inline(a[2], b[2], t);

    dst[0] = x;
    dst[1] = y;
    dst[2] = z;
    return dst;
}

int camera_distance(Vec3i *dir)
{
    int x = dir->x >> 10;
    int y = dir->y >> 10;
    int z = dir->z >> 10;

    return fixed_sqrt(x * x + y * y + z * z, 0);
}

static __inline__ void camera_vec3_sub(Vec3i *dst, Vec3i *a, Vec3i *b)
{
    dst->x = a->x - b->x;
    dst->y = a->y - b->y;
    dst->z = a->z - b->z;
}

/* Event type zero samples the camera path, aims at the selected car and interpolates projection distance over the event. */
static void camera_apply_tracking_path_event(struct CameraView * view_ptr,struct CameraPathEvent * ev_ptr)
{
    struct CameraView *view = (struct CameraView *)view_ptr;
    struct CameraPathEvent *ev = (struct CameraPathEvent *)ev_ptr;
    CameraPath *path = &ev->path;
    Vec3i *cam_pos = &view->matrix.pos;
    struct RaceContext *ctx = (struct RaceContext *)&g_race_context;
    CourseState *course = (CourseState *)((char *)ctx + 0xb534);
    struct RaceSimulationCarEntry *setup = camera_get_car_setup(ctx, view->car);
    Vec3i target_direction;
    int start_fov;

    camera_sample_path(path, cam_pos);
    view->distance = resolve_track_sector(course->track_nodes, ev->base.sector, cam_pos);
    camera_vec3_sub(&target_direction, (Vec3i *)setup->motion.render_matrix[0].t, cam_pos);
    target_direction.y += 0xcccc;
    camera_set_rotation_from_direction(&view->matrix, &target_direction);
    start_fov = ev->fov0;
    camera_set_viewport_projection(view, (((ev->fov1 - start_fov) * g_camera_event_frac_q12) >> 12) + start_fov, 0, 0);
}

/* Event type one applies the authored position, rotation and projection distance in camera coordinates. */
static void camera_apply_fixed_event(struct CameraView * view_ptr,struct CameraFixedEvent * ev_ptr)
{
    struct CameraView *view = (struct CameraView *)view_ptr;
    struct CameraFixedEvent *ev = (struct CameraFixedEvent *)ev_ptr;
    char *base = (char *)&g_race_context;
    CourseState *course = (CourseState *)(base + 0xb534);
    Vec3i *cam_pos;

    camera_set_viewport_projection(view, ev->fov, 0, 0);
    view->matrix.pos = ev->pos;
    view->matrix.pos.z = -view->matrix.pos.z;
    cam_pos = &view->matrix.pos;
    BuildRotationMatrixXYZ(&view->matrix, -ev->rot[1], -ev->rot[0], ev->rot[2]);
    view->distance = resolve_track_sector(course->track_nodes, ev->base.sector, cam_pos);
}

static void camera_apply_car_preset(struct CameraView *view, int mode);

/* Event type two selects a car-relative camera preset and its projection distance. */
static void camera_apply_preset_event(struct CameraView * view_ptr, struct InputStream *event_data)
{
    struct CameraView *view = (struct CameraView *)view_ptr;
    unsigned short *ev = (unsigned short *)event_data;

    camera_set_viewport_projection(view, ev[9], 0, 0);
    camera_apply_car_preset(view, ev[8]);
}


/* Apply preset rotations and translation around the selected car, adjusting lateral presets for the car model. */
static void camera_apply_car_preset(struct CameraView *view, int mode)
{
    struct RaceSimulationCarEntry *setup = camera_get_car_setup((struct RaceContext *)&g_race_context, view->car);
    struct CameraPreset *preset = &g_camera_car_presets[mode];
    struct CameraMatrix *camera_matrix;
    Vec3i translation;
    int x, y, z;
    int yaw, pitch, roll;
    int lateral_offset;

    switch (mode) {
    case CAMERA_PRESET_DIRECT:
    case CAMERA_PRESET_REAR:
        view->ready = 1;
        view->settled = 1;
        view->moving = 0;
        break;
    case CAMERA_PRESET_STATIONARY:
        break;
    }

    lateral_offset = setup->motion.zoom_offset + 0x4ccc;
    g_camera_car_presets[8].pos.x = -lateral_offset;
    g_camera_car_presets[9].pos.x = lateral_offset;
    g_camera_car_presets[10].pos.x = -lateral_offset;
    g_camera_car_presets[11].pos.x = lateral_offset;

    camera_prepare_car_pose(view);

    yaw = view->rot[0];
    pitch = view->rot[1];
    roll = view->rot[2];
    x = view->matrix.pos.x;
    y = view->matrix.pos.y;
    z = view->matrix.pos.z;
    if (mode >= CAMERA_PRESET_FIXED_BASE) {
        yaw = 0;
        pitch = 0;
        roll = 0;
    }

    camera_matrix = &view->matrix;
    matrix_set_identity((long *)camera_matrix);
    translation.x = x;
    translation.y = y;
    translation.z = z;
    matrix_translate_local((MATRIX *)camera_matrix, (long *)&translation);
    matrix_rotate_local_euler(camera_matrix, yaw, pitch, roll);
    matrix_rotate_local_euler(camera_matrix, preset->rot0[0], preset->rot0[1], preset->rot0[2]);
    {
        int preset_x = preset->pos.x;
        int preset_y = preset->pos.y;
        int preset_z = preset->pos.z;
        translation.x = preset_x;
        translation.y = preset_y;
        translation.z = preset_z;
        matrix_translate_local((MATRIX *)camera_matrix, (long *)&translation);
    }
    matrix_rotate_local_euler(camera_matrix, preset->rot1[0], preset->rot1[1], preset->rot1[2]);
}

/* Event type three tracks the selected car along a path and clamps distance-based projection to the event limits. */
static void camera_apply_auto_zoom_path_event(struct CameraView * view_ptr,struct CameraZoomEvent * ev_ptr)
{
    struct CameraView *view = (struct CameraView *)view_ptr;
    struct CameraZoomEvent *ev = (struct CameraZoomEvent *)ev_ptr;
    CameraPath *path = &ev->path;
    Vec3i *cam_pos = &view->matrix.pos;
    struct RaceContext *ctx = (struct RaceContext *)&g_race_context;
    CourseState *course = (CourseState *)((char *)ctx + 0xb534);
    struct RaceSimulationCarEntry *setup = camera_get_car_setup(ctx, view->car);
    struct CarZoomSpec *zoom_spec = setup->motion.car_model->zoom;
    Vec3i target_direction;
    int zoom_shift;
    int fov;
    int max_fov, min_fov;

    camera_sample_path(path, cam_pos);
    view->distance = resolve_track_sector(course->track_nodes, ev->base.sector, cam_pos);
    camera_vec3_sub(&target_direction, (Vec3i *)setup->motion.render_matrix[0].t, cam_pos);
    target_direction.y += 0xcccc;
    camera_set_rotation_from_direction(&view->matrix, &target_direction);
    fov = camera_distance(&target_direction);
    fov = fov * 13824;
    zoom_shift = zoom_spec->shift - 16;
    if (zoom_shift >= 0) {
        fov >>= zoom_shift;
    } else {
        fov <<= -zoom_shift;
    }
    fov /= zoom_spec->denom;
    fov = (fov * ev->scale) >> 12;
    max_fov = ev->fov_max;
    min_fov = ev->fov_min;
    if (fov > max_fov) {
        fov = max_fov;
    } else if (fov < min_fov) {
        fov = min_fov;
    }
    camera_set_viewport_projection(view, fov, 0, 0);
}

/* Replay modes 1 and 2 use chase views. Modes 0, 3, 4, 5, 6, 7 and 8 select car presets 0, 12, 7, 8, 9, 10 and 11 respectively. */
static void camera_apply_replay_view_mode(struct CameraView * view_ptr)
{
    enum { CAMERA_PRESET_HIGH = 9, CAMERA_PRESET_LOW = 10, CAMERA_PRESET_TRACK = 11 };
    struct CameraView *view = (struct CameraView *)view_ptr;
    int mode = CAMERA_REPLAY_CAMERA_MODE_DIRECT;

    camera_set_default_projection(view);
    switch (view->cam_mode) {
    case CAMERA_REPLAY_CAMERA_MODE_CHASE_LEFT:
        mode = CAMERA_REPLAY_CAMERA_MODE_CHASE_LEFT;
        goto chase;
    case CAMERA_REPLAY_CAMERA_MODE_CHASE_RIGHT:
        mode = CAMERA_REPLAY_CAMERA_MODE_CHASE_RIGHT;
    chase:
        camera_apply_driving_view_mode(view, mode);
        return;
    case CAMERA_REPLAY_CAMERA_MODE_FIXED:
        mode = CAMERA_PRESET_FIXED_BASE;
        break;
    case CAMERA_REPLAY_CAMERA_MODE_DIRECT:
        mode = CAMERA_REPLAY_CAMERA_MODE_DIRECT;
        break;
    case CAMERA_REPLAY_CAMERA_MODE_REAR:
        mode = CAMERA_PRESET_REAR;
        break;
    case CAMERA_REPLAY_CAMERA_MODE_SIDE:
        mode = CAMERA_PRESET_STATIONARY;
        break;
    case CAMERA_REPLAY_CAMERA_MODE_HIGH:
        mode = CAMERA_PRESET_HIGH;
        break;
    case CAMERA_REPLAY_CAMERA_MODE_LOW:
        mode = CAMERA_PRESET_LOW;
        break;
    case CAMERA_REPLAY_CAMERA_MODE_TRACK:
        mode = CAMERA_PRESET_TRACK;
        break;
    }
    camera_apply_car_preset(view, mode);
}

/* Find the first event covering the lap and half-open track interval, accounting for periodic laps and start-line crossings. */
static CameraEvent *camera_find_event_by_lap_and_position(CameraEventList *list, int lap, int track_position)
{
    int track_len = camera_get_race_course((RaceState *)&g_race_context)->track_nodes->length;
    int lap_period = list->mod;
    int event_count = list->count;
    int i;

    if (lap_period != 0 && lap > lap_period) {
        lap = (lap - 1) % lap_period + 1;
    }
    for (i = 0; ; i++) {
        CameraEvent *ev;
        int lap_min;
        int lap_max;
        if (i >= event_count) {
            break;
        }
        ev = list->items[i];
        lap_min = ev->lap_min;
        lap_max = ev->lap_max;
        if (lap >= lap_min && lap <= lap_max) {
            int end = ev->end;
            int start = ev->start;
            int adjusted_position = track_position;
            if (end < start) {
                end += track_len;
            }
            if (lap > lap_min) {
                adjusted_position += track_len;
            }
            if (adjusted_position >= start && adjusted_position < end) {
                return ev;
            }
        }
    }
    return 0;
}

/* Sample the active event's linear or spline path and reverse Z to convert to camera coordinates. */
void camera_sample_path(CameraPath *path, Vec3i *out)
{
    unsigned short type = path->type;

    switch (type) {
    case CAMERA_PATH_LINEAR:
        camera_path_linear((LinePath *)path, out);
        break;
    case CAMERA_PATH_SPLINE:
        camera_path_spline((SplinePath *)path, out);
        break;
    }
    out->z = -out->z;
}

/* Interpolate adjacent path positions using weighted event progress, returning the first position for a degenerate path. */
void camera_path_linear(LinePath *path, Vec3i *out)
{
    int i;
    int total = 0;
    int count = path->path.count;
    int remaining_weight;
    int segment_fraction_q12;

    for (i = 0; i < count; i++) {
        total += path->segs[i].weight;
    }
    if (total == 0 || count < 2) {
        *out = path->segs[0].pos;
        return;
    }
    remaining_weight = (int)(((long long)total * g_camera_event_frac_q12) >> 12);
    for (i = 0; i < count - 1; i++) {
        total = path->segs[i + 1].weight;
        if (remaining_weight < total) {
            break;
        }
        remaining_weight -= total;
    }
    if (total != 0) {
        segment_fraction_q12 = (int)(((long long)remaining_weight << 12) / total);
    } else {
        segment_fraction_q12 = 0;
    }
    if (segment_fraction_q12 < 0) {
        segment_fraction_q12 = 0;
    } else if (segment_fraction_q12 >= 4096) {
        segment_fraction_q12 = 4096;
    }
    vec3_lerp_q12(&out->x, &path->segs[i].pos.x, &path->segs[i + 1].pos.x, segment_fraction_q12);
}

/* Select a weighted spline segment and evaluate its scaled cubic polynomial using Q24 powers of local progress. */
void camera_path_spline(SplinePath *path, Vec3i *out)
{
    int i;
    int total = 0;
    int count = path->path.count;
    int remaining_weight;
    int segment_fraction_q12, fraction_q24, fraction_squared_q24, fraction_cubed_q24;
    SplineSeg *seg;

    for (i = 0; i < count; i++) {
        total += path->segs[i].weight;
    }
    if (total == 0 || count < 2) {
        *out = path->segs[0].pos;
        return;
    }
    remaining_weight = (int)(((long long)total * g_camera_event_frac_q12) >> 12);
    for (i = 0; i < count; i++) {
        total = path->segs[i].weight;
        if (remaining_weight < total) {
            break;
        }
        remaining_weight -= total;
    }
    if (total != 0) {
        segment_fraction_q12 = (int)(((long long)remaining_weight << 12) / total);
    } else {
        segment_fraction_q12 = 0;
    }
    if (segment_fraction_q12 < 0) {
        segment_fraction_q12 = 0;
    } else if (segment_fraction_q12 >= 4096) {
        segment_fraction_q12 = 4096;
    }
    fraction_q24 = segment_fraction_q12 << 12;
    fraction_squared_q24 = (int)(((long long)fraction_q24 * fraction_q24) >> 24);
    fraction_cubed_q24 = (int)(((long long)fraction_squared_q24 * fraction_q24) >> 24);
    seg = &path->segs[i];
    out->x = seg->pos.x + (int)((((long long)seg->scale) *
        ((((long long)seg->cx[0] * fraction_cubed_q24) >> 24) +
         (((long long)seg->cx[1] * fraction_squared_q24) >> 24) +
         (((long long)seg->cx[2] * fraction_q24) >> 24))) >> 24);
    out->y = seg->pos.y + (int)((((long long)seg->scale) *
        ((((long long)seg->cy[0] * fraction_cubed_q24) >> 24) +
         (((long long)seg->cy[1] * fraction_squared_q24) >> 24) +
         (((long long)seg->cy[2] * fraction_q24) >> 24))) >> 24);
    out->z = seg->pos.z + (int)((((long long)seg->scale) *
        ((((long long)seg->cz[0] * fraction_cubed_q24) >> 24) +
         (((long long)seg->cz[1] * fraction_squared_q24) >> 24) +
         (((long long)seg->cz[2] * fraction_q24) >> 24))) >> 24);
}
