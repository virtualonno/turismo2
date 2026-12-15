#include <string.h>
#include <sys/types.h>
#include <libgte.h>
#include "car_pose.h"
#include "race_entries.h"
typedef struct RaceFadeEntry RaceFadeEntry;
#include "race_fade_pool.h"

struct CarPose {
    long position[3];
    SVECTOR axis[3];
};
struct CarAxle {
    short height;
    char rest[50];
};
struct CarWheel {
    char front[16];
    short height;
    char pad[10];
    signed char slip;
    char rest[75];
};
union WheelVector {
    SVECTOR v;
    long words[2];
};
struct WheelPosition {
    union WheelVector current, base_position;
};
struct RaceCarPose {
    char pad[12];
    short index;
    unsigned char reset, flag;
    int reserved, value;
    short mode;
    char pad1[10];
    int hidden;
    char pad2[50];
    short local_z_shift;
    char pad2b[260];
    struct CarAxle axles[2];
    char pad3[1164 - 456];
    struct CarWheel wheels[4];
    int source;
    char pad6[88];
    struct CarPose pose[2];
    char pad7[1932 - 1744];
    short light_angle;
    unsigned char left_light_level, right_light_level;
    char pad8[52];
    struct WheelPosition wheel_positions[4];
    char pad9[24];
    MATRIX matrix[2];
    long previous_translation[3], translation_delta[3];
};
struct CarLight {
    short angle, left, right, mode;
};
struct LightSlot {
    char pad[90];
    struct CarLight light;
    char rest[78];
};
struct CarInfo {
    char pad[54];
    unsigned char suppress_lights;
    char rest[27];
};
extern unsigned char g_race_block_base;
extern VECTOR *matrix_rotate_svector_to_vector(VECTOR *, MATRIX *, SVECTOR *);
extern RaceFadeEntry *race_fade_pool_alloc_entry(struct RaceFadePool *, int);
extern MATRIX *matrix_copy(MATRIX *dst, const MATRIX *src);
extern long *matrix_set_identity(long *m);
extern void matrix_postmultiply_transform(MATRIX *, MATRIX *);

static __inline__ void difference(long *out, long *current_translation, long *previous_translation)
{
    out[0] = current_translation[0] - previous_translation[0];
    out[1] = current_translation[1] - previous_translation[1];
    out[2] = current_translation[2] - previous_translation[2];
}
static __inline__ void set_xyz(long *p, long x, long y, long z)
{
    p[0] = x;
    p[1] = y;
    p[2] = z;
}
void car_pose_to_matrix(MATRIX *dst, struct CarPose *src)
{
    int component_x, component_z, component_y;

    component_x = src->position[0];
    component_z = src->position[2];
    dst->t[0] = component_x << 4;
    component_y = src->position[1];
    dst->t[1] = component_z << 4;
    dst->t[2] = (-component_y) << 4;

    component_x = src->axis[1].vx;
    component_z = src->axis[1].vz;
    dst->m[0][0] = component_x;
    component_y = src->axis[1].vy;
    dst->m[1][0] = component_z;
    component_x = src->axis[2].vx;
    dst->m[2][0] = -component_y;

    component_z = src->axis[2].vz;
    dst->m[0][1] = component_x;
    component_y = src->axis[2].vy;
    dst->m[1][1] = component_z;
    component_x = src->axis[0].vx;
    dst->m[2][1] = -component_y;

    component_z = src->axis[0].vz;
    dst->m[0][2] = -component_x;
    component_y = src->axis[0].vy;
    dst->m[1][2] = -component_z;
    dst->m[2][2] = component_y;
}

void race_car_update_render_pose(struct RaceCarPose *car)
{
    VECTOR world_shift;
    SVECTOR local_shift;
    MATRIX wheel_world_matrix, wheel_local_matrix;
    int wheel_index;
    long shift_x, shift_y, shift_z;
    struct RaceEntry *entry;
    char *race_context_bytes;

    if (car->reset)
        car->flag = 0;
    car->value = car->source;
    memcpy(car->previous_translation, car->matrix[0].t, sizeof(car->previous_translation));
    car_pose_to_matrix(&car->matrix[0], &car->pose[0]);
    car_pose_to_matrix(&car->matrix[1], &car->pose[1]);
    difference(car->translation_delta, car->matrix[0].t, car->previous_translation);
    local_shift.vx = 0;
    local_shift.vy = 0;
    local_shift.vz = car->local_z_shift;
    matrix_rotate_svector_to_vector(&world_shift, car->matrix, &local_shift);
    {
        long a = car->matrix[0].t[0], b = car->matrix[0].t[1], c = car->matrix[0].t[2];
        shift_x = world_shift.vx;
        shift_y = world_shift.vy;
        shift_z = world_shift.vz;
        shift_x >>= 8;
        shift_y >>= 8;
        shift_z >>= 8;
        a += shift_x;
        b += shift_y;
        c += shift_z;
        set_xyz(car->matrix[0].t, a, b, c);
    }
    {
        long a = car->matrix[1].t[0], b = car->matrix[1].t[1], c = car->matrix[1].t[2];
        a += shift_x;
        b += shift_y;
        c += shift_z;
        set_xyz(car->matrix[1].t, a, b, c);
    }
    race_context_bytes = (char *)&g_race_context;
    for (wheel_index = 0;; wheel_index++) {
        int relative_wheel_height, wheel_height;
        if (wheel_index >= 4)
            break;
        wheel_height = car->wheels[wheel_index].height;
        relative_wheel_height = car->axles[wheel_index >> 1].height - wheel_height;

        car->wheel_positions[wheel_index].current = car->wheel_positions[wheel_index].base_position;
        car->wheel_positions[wheel_index].current.v.vy = relative_wheel_height;
        if (car->wheels[wheel_index].slip < 0) {
            RaceFadeEntry *wheel_fade_entry = race_fade_pool_alloc_entry((struct RaceFadePool *)(17676 + race_context_bytes), 0);
            if (wheel_fade_entry) {
                matrix_copy(&wheel_world_matrix, car->matrix);
                matrix_set_identity((long *)&wheel_local_matrix);
                wheel_local_matrix.t[0] = car->wheel_positions[wheel_index].current.v.vx << 4;
                wheel_local_matrix.t[1] = car->wheel_positions[wheel_index].current.v.vy << 4;
                wheel_local_matrix.t[2] = car->wheel_positions[wheel_index].current.v.vz << 4;
                matrix_postmultiply_transform(&wheel_world_matrix, &wheel_local_matrix);
                memcpy((char *)wheel_fade_entry + 12, wheel_world_matrix.t, 12);
                wheel_fade_entry->position_xor = wheel_world_matrix.t[0] ^ wheel_world_matrix.t[1] ^ wheel_world_matrix.t[2];
                wheel_fade_entry->life = (unsigned char)car->wheels[wheel_index].slip << 4;
                wheel_fade_entry->pos = 0;
            }
        }
    }
    {
        struct RaceEntries *entries = &g_race_context;
        entry = entries->entries;
    }
    if (!entry->flag && car->mode < 4 && car->mode >= 2) {
        int car_index = car->index;
        int light_slot_offset = car_index * (int)sizeof(struct LightSlot) + 36;
        struct LightSlot *light_slot = (struct LightSlot *)((char *)entry + light_slot_offset);
        struct CarLight *light = &light_slot->light;
        light->mode = 2;
        if (!((struct CarInfo *)&g_race_block_base)[car_index].suppress_lights && !car->hidden) {
            light_slot->light.angle = car->light_angle;
            light_slot->light.left = car->left_light_level << 4;
            light_slot->light.right = car->right_light_level << 4;
        } else {
            light->angle = 0;
            light->left = 0;
            light->right = 0;
        }
    }
}
