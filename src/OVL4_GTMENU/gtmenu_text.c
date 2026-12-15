#include "gt2_config.h"
#include "gt2_text_layout.h"
#include "gtmenu_storage.h"

/* The two text tables share one allocation. */
int g_gtmenu_car_variant_text_indices GTMENU_BSS;
int g_gtmenu_car_variant_text_table GTMENU_BSS;
int g_gtmenu_car_variant_text_is_byte_encoded GTMENU_BSS;
char g_gtmenu_text_table[GT2_GTMENU_TEXT_BYTES];
