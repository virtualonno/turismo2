#include "boot_resource_init.h"
#include "boot_car_info_count.h"
#include "boot_game_state_defaults.h"
#include "boot_state_range_defaults.h"
#include "boot_sound_bank.h"
#include "boot_volume_key.h"
#include "boot_course_resources.h"

extern unsigned char g_boot_default_byte __attribute__((section(".sbss"), aligned(4)));

void boot_set_default_byte_to_96(void)
{
    g_boot_default_byte = 96;
}

extern unsigned char g_overlay_transition_state[32];

void boot_reset_indexed_state(void)
{
    struct { char a, b, c; char pad[5]; int value; short index, count; char flag; } *state = (void *)g_overlay_transition_state;
    state->a = 0;
    state->b = 0;
    state->c = 0;
    state->value = 0;
    state->index = -1;
    state->count = 0;
    state->flag = 0;
}

/* Initialize vehicle indices, course resources and the sound bank before applying game-state defaults and resetting auxiliary state. Compute the car information count last. */
void boot_init_resources_and_game_state(void)
{
    boot_init_vehicle_resource_indices();
    boot_init_course_resources();
    boot_init_sound_bank();
    boot_init_game_state_defaults();
    boot_clear_state_and_set_range();
    boot_set_default_byte_to_96();
    boot_reset_indexed_state();
    boot_init_car_info_count();
}
