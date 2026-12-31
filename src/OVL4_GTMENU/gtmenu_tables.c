#include "gtmenu_storage.h"
#include "car/car_prep_entry.h"

/* License car lookup: settings, expanded specification and dyno result. */
CarRecord g_gtmenu_license_car_record GTMENU_BSS;
char g_gtmenu_race_entry_state[0x1c0] GTMENU_BSS8;
unsigned short g_gtmenu_license_car_dyno_result[54] GTMENU_BSS;
unsigned char g_gtmenu_work_b[0xb3a0] GTMENU_BSS8;

/* Name and car tables loaded before running GTMenu. */
char g_gtmenu_car_availability_table[0xc800];
char g_gtmenu_car_data_buffer[0xc8000];
