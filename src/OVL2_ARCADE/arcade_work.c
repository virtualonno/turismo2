#include "arcade_record_view.h"
#include "arcade_car_info.h"
#include "arcade_car_selection.h"
#include "gt2_config.h"
#include "gt2_race_config.h"
#include "arcade_movie_close.h"
#include "record_view_entry.h"

/* The two player loaders use adjacent 32K banks. The list loader reuses
 * the first pair for its packed and decoded images. */
#define WORK __attribute__((section(".bss")))
#define WORK8 __attribute__((section(".bss"), aligned(8)))
unsigned char g_arcade_car_load_buffer_2_p1[0x8000] WORK;
unsigned char g_arcade_car_load_buffer_2_p2[0x8000] WORK;
unsigned char g_arcade_car_load_buffers_3[2][0x8000] WORK;
#if GT2_QUIRK_CAR_BUFFERS_IN_BSS
unsigned char g_arcade_car_load_buffers_4[2][0x1000] WORK;
#endif
unsigned char g_arcade_car_load_buffer_5[0x4000] WORK;
unsigned char g_arcade_image_pair_buffers[2][0x6000] WORK;
unsigned char g_arcade_player_load_states[2][1096] WORK;
unsigned char g_arcade_menu_text_state[32] WORK;
short g_arcade_asset_pack_read_state[4] WORK;
ArcadeMovie g_arcade_movie_work WORK;

/* Player entries, panel icons, selection and record screens. The opaque
 * records here are delimited by the next independently addressed object. */
unsigned char g_arcade_slot0_car_summary_table[0x3f0] WORK8;
unsigned char g_arcade_slot1_car_summary_table[0x3f0] WORK;
int g_arcade_require_flagged_car WORK;
struct PanelIcon g_arcade_menu_panel_icons[22] WORK8;
short g_arcade_car_selection_state[24] WORK;
unsigned char g_arcade_car_preview_state[224] WORK;
unsigned char g_arcade_car_info_display[3200] WORK;
unsigned char g_arcade_primary_choice_menu[152] WORK;
unsigned char g_arcade_secondary_choice_menu[152] WORK;
short g_arcade_saved_car_index_map[100] WORK;
unsigned char g_arcade_pair_label_elements[56] WORK;
unsigned char g_arcade_pair_player_captions[88] WORK;
struct PanelIcon g_arcade_pair_panel_icons[18] WORK;
unsigned char g_arcade_pair_class_captions[88] WORK;
unsigned char g_arcade_pair_car_selections[88] WORK;
unsigned char g_arcade_pair_car_previews[440] WORK;
unsigned char g_arcade_pair_car_info_displays[2][3200] WORK;
unsigned char g_arcade_pair_primary_choice_menus[2][152] WORK;
unsigned char g_arcade_pair_secondary_choice_menus[2][152] WORK;
short g_arcade_pair_saved_car_index_maps[200] WORK;
unsigned char g_arcade_course_selection_state[48] WORK;
ArcadeRecordView g_arcade_course_record_pair_view WORK;
ArcadeRecordView g_arcade_course_lap_record_view WORK;
unsigned char g_arcade_course_label_element_1[32] WORK;
unsigned char g_arcade_course_label_element_2[28] WORK;
short g_arcade_selected_entry_mode WORK;
short g_arcade_entry_table_0_count WORK;
short g_arcade_entry_table_1_count WORK;
short g_arcade_entry_table_2_count WORK;
short g_arcade_entry_table_3_count WORK;
short g_arcade_entry_table_4_count WORK;
short g_arcade_entry_table_5_count WORK;
short g_arcade_entry_table_6_count WORK;
int g_arcade_entry_mode_flag WORK;
ArcadePlayerChoice g_arcade_pair_player_states[2] WORK;
short g_arcade_course_movie_delay_timer WORK;
short g_arcade_course_pending_movie_command WORK;
unsigned char g_arcade_course_record_dialog[60] WORK;
short g_arcade_course_record_list_count WORK;
short g_arcade_selected_record_option WORK;
unsigned char g_arcade_record_choice_0_icon[24] WORK;
unsigned char g_arcade_record_choice_1_icon[24] WORK;

/* The common screen transition code uses the active record view. */
struct RecordView *g_record_view WORK;
__asm__(".globl g_screen_transition_state\ng_screen_transition_state = g_record_view");
struct RecordViewEntry g_record_second WORK8;
struct RecordViewEntry g_record_third WORK8;
struct RecordViewEntry g_record_first WORK8;
unsigned char g_arcade_bgm_sequence[0x2bc] WORK8;

/* The player gets 18432 bytes; the following common block starts on
 * a 16-byte boundary. ECOFF alignment directives are section-relative,
 * so account for the low bits of the sequence buffer's load address. */
#define SEQ_START_MOD16 GT2_ARCADE_SEQ_START_MOD16
#define SEQ_ALLOCATION (((18432 + SEQ_START_MOD16 + 15) & ~15) - SEQ_START_MOD16)
unsigned char g_arcade_bgm_sequence_buffer[SEQ_ALLOCATION] WORK8;
