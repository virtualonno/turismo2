#include "boot_car_info_count.h"
#include "gt2_volume_ids.h"
#include "boot_internal.h"

void boot_init_car_info_count(void)
{
    g_car_info_entry_count = g_archive_file_offset_indices[GT2_VOL_CAR_INFO_END] - g_archive_file_offset_indices[GT2_VOL_CAR_INFO_START] - 1;
}
