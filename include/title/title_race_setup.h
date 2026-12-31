#ifndef TITLE_RACE_SETUP_H
#define TITLE_RACE_SETUP_H

#include "menu/menu_race_data.h"
#include "title_ui/title_page_data.h"
#include "pad/pad_calibration.h"

#ifdef __cplusplus
extern "C" {
#endif

RaceSetup *title_prepare_event_race_setup(void);
RaceSetup *title_prepare_license_race_setup(void);
int title_prepare_arcade_race_setup(void);
void title_prepare_garage_race_entries(void);
void title_load_active_record(void);
void __8BaseMenu(char *);
void set_root_page__8BaseMenuP12BaseMenuPage(char *, struct TitlePageData *);
void destroy_base_menu(char *, int) __asm__("_._8BaseMenu");
int exec__14ScreenViewLoop(void *);
void overlay_switch_to_entry(int mode, int entry, ...);
void title_load_next_car_and_switch_overlay(void);
void race_session_overlay_entry(int);
void gpu_set_display_disable(unsigned disableDisplay);
void overlay_return(int);
int title_load_read_selected_file(signed char *buf);
void title_unpack_replay_from_entry_blocks(signed char *base, signed char *out, int n);
extern unsigned char g_overlay_transition_state[];
extern struct TitlePageData g_title_load_and_language_pages[];
extern struct TitlePageData g_title_menu_list_page;
extern struct TitlePageData g_title_choice3_root_page;
extern struct TitlePageData g_title_choice4_root_page;
extern struct TitlePageData g_title_selection_transition_pages[];
extern struct TitlePageData g_title_menu_page_pair[];
extern struct TitlePageData g_title_hook_menu_entry_page_data;
void load_car_info_by_index(int count);
void title_dispatch_race_setup(void);
void title_read_asset_pack(u_long *data, int index);
void title_upload_tim_to_texture_page(u_long *tim, int tpage);
void title_initialize_textures_and_car_table(void);
void title_load_localized_textures(void);
void title_load_language_menu_textures(void);
void title_run_main_menu(int unused_entry_param);
void title_apply_pad_level_calibrations(const unsigned char *settings);

#ifdef __cplusplus
}
#endif

#endif
