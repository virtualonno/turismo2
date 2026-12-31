#include <memory.h>

#include "boot/boot_startup.h"
#include "boot_internal.h"

void boot_clear_state_and_set_range(void)
{
    memset(&g_race_options, 0, sizeof(g_race_options));
    pad_axis_ranges[0] = -64;
    pad_axis_ranges[1] = 64;
}
