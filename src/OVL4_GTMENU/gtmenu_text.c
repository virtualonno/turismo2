#include "gt2_config.h"
#include "gtmenu_storage.h"

/* The two text tables share one allocation. */
int g_gtmenu_car_variant_text_indices GTMENU_BSS;
int g_gtmenu_car_variant_text_table GTMENU_BSS;
int g_gtmenu_car_variant_text_is_byte_encoded GTMENU_BSS;
#if GT2_EARLY_JP_ARCADE_LAYOUT
char g_gtmenu_text_table[0xc000];
#else
char g_gtmenu_text_table[0xc800];
#endif
