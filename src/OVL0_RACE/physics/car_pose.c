#include "race/race_block.h"
#include <string.h>
#include <sys/types.h>
#include <libgte.h>
#include "car/car_pose.h"
#include "car/race_car_data.h"
#include "race/race_entries.h"
#include "race/race_fade_pool.h"
#include "render/matrix.h"
#include "race/race_session.h"

struct CarActuatorOutput {
    short angle, left, right, mode;
};
struct CarActuatorSlot {
    unsigned char actuator_input_state[90];
    struct CarActuatorOutput output;
    unsigned char actuator_output_tail[78];
};

static __inline__ void difference(int *out, int *current_translation, int *previous_translation)
{
    out[0] = current_translation[0] - previous_translation[0];
    out[1] = current_translation[1] - previous_translation[1];
    out[2] = current_translation[2] - previous_translation[2];
}

static __inline__ void set_xyz(int *p, int x, int y, int z)
{
    p[0] = x;
    p[1] = y;
    p[2] = z;
}

static void car_pose_to_matrix(struct RaceRenderMatrix *dst, struct RaceCarTransform *src)
{
    int component_x, component_z, component_y;

    component_x = src->pos[0];
    component_z = src->pos[2];
    dst->t[0] = component_x << 4;
    component_y = src->pos[1];
    dst->t[1] = component_z << 4;
    dst->t[2] = (-component_y) << 4;

    component_x = src->axes[1][0];
    component_z = src->axes[1][2];
    dst->m[0][0] = component_x;
    component_y = src->axes[1][1];
    dst->m[1][0] = component_z;
    component_x = src->axes[2][0];
    dst->m[2][0] = -component_y;

    component_z = src->axes[2][2];
    dst->m[0][1] = component_x;
    component_y = src->axes[2][1];
    dst->m[1][1] = component_z;
    component_x = src->axes[0][0];
    dst->m[2][1] = -component_y;

    component_z = src->axes[0][2];
    dst->m[0][2] = -component_x;
    component_y = src->axes[0][1];
    dst->m[1][2] = -component_z;
    dst->m[2][2] = component_y;
}

void race_car_update_render_pose(struct RaceSimulationCarEntry *car)
{
    VECTOR world_shift;
    SVECTOR local_shift;
    MATRIX wheel_world_matrix, wheel_local_matrix;
    int wheel_index;
    long shift_x, shift_y, shift_z;
    struct RaceEntry *entry;
    char *race_context_bytes;

    if (car->active)
        car->reset_flag = 0;
    car->track_node_copy = car->motion.sector;
    memcpy(car->motion.previous_translation, car->motion.render_matrix[0].t, sizeof(car->motion.previous_translation));
    car_pose_to_matrix(&car->motion.render_matrix[0], &car->motion.body_pose);
    car_pose_to_matrix(&car->motion.render_matrix[1], &car->motion.ground_pose);
    difference(car->motion.translation_delta, car->motion.render_matrix[0].t, car->motion.previous_translation);
    local_shift.vx = 0;
    local_shift.vy = 0;
    local_shift.vz = car->motion.data.center_offset;
    matrix_rotate_svector_to_vector(&world_shift, (MATRIX *)&car->motion.render_matrix[0], &local_shift);
    {
        int a = car->motion.render_matrix[0].t[0], b = car->motion.render_matrix[0].t[1], c = car->motion.render_matrix[0].t[2];
        shift_x = world_shift.vx;
        shift_y = world_shift.vy;
        shift_z = world_shift.vz;
        shift_x >>= 8;
        shift_y >>= 8;
        shift_z >>= 8;
        a += shift_x;
        b += shift_y;
        c += shift_z;
        set_xyz(car->motion.render_matrix[0].t, a, b, c);
    }
    {
        int a = car->motion.render_matrix[1].t[0], b = car->motion.render_matrix[1].t[1], c = car->motion.render_matrix[1].t[2];
        a += shift_x;
        b += shift_y;
        c += shift_z;
        set_xyz(car->motion.render_matrix[1].t, a, b, c);
    }
    race_context_bytes = (char *)&g_race_context;
    for (wheel_index = 0;; wheel_index++) {
        int relative_wheel_height, wheel_height;
        if (wheel_index >= 4)
            break;
        wheel_height = car->motion.wheels[wheel_index].suspension_travel;
        relative_wheel_height = car->motion.data.susp[wheel_index >> 1].static_position_q12 - wheel_height;

        car->motion.wheel_positions[wheel_index].current = car->motion.wheel_positions[wheel_index].base_position;
        car->motion.wheel_positions[wheel_index].current.v.vy = relative_wheel_height;
        if ((signed char)car->motion.wheels[wheel_index].feedback_level < 0) {
            SpriteEntry *wheel_fade_entry = race_fade_pool_alloc_entry((struct RaceFadePool *)(17676 + race_context_bytes), 0);
            if (wheel_fade_entry) {
                matrix_copy(&wheel_world_matrix, (MATRIX *)&car->motion.render_matrix[0]);
                matrix_set_identity((long *)&wheel_local_matrix);
                wheel_local_matrix.t[0] = car->motion.wheel_positions[wheel_index].current.v.vx << 4;
                wheel_local_matrix.t[1] = car->motion.wheel_positions[wheel_index].current.v.vy << 4;
                wheel_local_matrix.t[2] = car->motion.wheel_positions[wheel_index].current.v.vz << 4;
                matrix_postmultiply_transform(&wheel_world_matrix, &wheel_local_matrix);
                memcpy((char *)wheel_fade_entry + 12, wheel_world_matrix.t, 12);
                wheel_fade_entry->angle = wheel_world_matrix.t[0] ^ wheel_world_matrix.t[1] ^ wheel_world_matrix.t[2];
                wheel_fade_entry->brightness = car->motion.wheels[wheel_index].feedback_level << 4;
                wheel_fade_entry->size = 0;
            }
        }
    }
    {
        struct RaceEntries *entries = &g_race_context;
        entry = entries->entries;
    }
    if (!entry->flag && car->input_mode < 4 && car->input_mode >= 2) {
        int car_index = car->car_slot_index;
        int slot_offset = car_index * (int)sizeof(struct CarActuatorSlot) + 36;
        struct CarActuatorSlot *slot = (struct CarActuatorSlot *)((char *)entry + slot_offset);
        struct CarActuatorOutput *output = &slot->output;
        output->mode = 2;
        if (!((struct RaceProfile *)g_race_block_base)->players[car_index].suppress_lights && !car->hidden) {
            slot->output.angle = car->motion.vibration_timer;
            slot->output.left = car->motion.vibration_strength << 4;
            slot->output.right = car->motion.impact_vibration_active << 4;
        } else {
            output->angle = 0;
            output->left = 0;
            output->right = 0;
        }
    }
}
