#include "gt2_config.h"
#include "gtmenu_storage.h"

struct GTMenu *g_current_gt_menu GTMENU_BSS;
/* Both list states start on doubleword boundaries. Only the PAL BSS
 * origin is itself doubleword aligned, before the current-menu pointer. */
#if GT2_LOCALE_EU
struct GTMenuStateBox g_gtmenu_box_a GTMENU_BSS8;
#else
struct GTMenuStateBox g_gtmenu_box_a GTMENU_BSS;
#endif
struct GTMenuStateBox g_gtmenu_box_b GTMENU_BSS;
int g_gtmenu_active_panel_ptr GTMENU_BSS;
int g_gtmenu_panel_entry_count GTMENU_BSS;
int g_gtmenu_panel_flags GTMENU_BSS;

/* The selected race name survives the menu task. All three view loops
 * share the same ordering table pool. */
char g_gtmenu_selected_event_name[256];
unsigned char g_gtmenu_ot_mem[9024];
