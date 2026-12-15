#include <memory.h>

#include "boot_state_range_defaults.h"

extern unsigned char g_race_options[64];
extern short pad_axis_ranges[2];

void boot_clear_state_and_set_range(void)
{
    memset(g_race_options, 0, sizeof(g_race_options));
    pad_axis_ranges[0] = -64;
    pad_axis_ranges[1] = 64;
}
