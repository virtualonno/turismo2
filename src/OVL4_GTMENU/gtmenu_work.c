#include "car/car_parts.h"
#include "gtmenu_storage.h"

struct BattleCarStats g_battle_res_a GTMENU_BSS;
int g_battle_res_b[41] GTMENU_BSS8;
short g_battle_param_a GTMENU_BSS;
short g_battle_param_b GTMENU_BSS;

/* The parts loader clears the entire workspace before filling it. */
CarSource g_gtmenu_car_parts_workspace GTMENU_BSS;
short g_gtmenu_part34_variant_index GTMENU_BSS;
short g_gtmenu_event_name_char_index[256] GTMENU_BSS8;
int g_gtmenu_requested_music_id GTMENU_BSS;
short g_gtmenu_music_start_countdown GTMENU_BSS;
short g_gtmenu_music_active GTMENU_BSS;

/* One record per event, with a shared list of eligible car IDs. */
struct MenuEvent g_gtmenu_event_records[248] GTMENU_BSS;
int g_gtmenu_event_eligible_car_ids[1000] GTMENU_BSS;
short g_gtmenu_lookup_b[256] GTMENU_BSS;
short g_gtmenu_lookup_a[256] GTMENU_BSS;
short gtmenu_garage_highlight_timer GTMENU_BSS;
int g_gtmenu_item_highlight_frame GTMENU_BSS;
int g_gtmenu_item_panel_car_entries GTMENU_BSS;

/* Page packet storage doubles as the battle menu's primitive pool. */
unsigned char g_gtmenu_work_a[0x1e000];
