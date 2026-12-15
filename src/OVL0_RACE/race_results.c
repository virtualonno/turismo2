#include "gt2_config.h"
#include "race_menu_text.h"
#include "race_late_hooks.h"
#include "race_tail_menu.h"

struct RaceLateHookContext;

extern int g_race_font_medium;
extern Vec3 g_race_font_large, g_race_font_body;
extern const char g_license_empty_prefix[];

/* Race record and results pages. */
extern unsigned int race_shared_record_page_init(unsigned int arg1, unsigned int arg2, unsigned int arg3, unsigned int arg4);
extern unsigned int race_shared_record_page_draw(struct RaceLateHookContext *arg1, unsigned int arg2, unsigned int arg3, unsigned int arg4);
extern unsigned int race_results_name_entry_draw(struct RaceLateHookContext *arg1, unsigned int arg2, unsigned int arg3, unsigned int arg4);
extern int race_shared_record_page_update(int active);
extern void race_results_menu_init(int mode), race_results_menu_draw(void), race_detailed_results_init(void);
extern int race_results_menu_update(void), race_detailed_results_update(int active);
extern void race_detailed_results_draw(TailPage *page), race_results_name_entry_init(void);
extern int race_results_name_entry_update(void);
extern void race_compact_results_init(void), race_compact_results_draw(TailPage *page);
extern int race_compact_results_update(int active);

RacePage g_race_shared_record_page = {
    (void (*)()) race_shared_record_page_init, race_shared_record_page_update, (void (*)()) race_shared_record_page_draw,
    0xf4, RACE_TEXT(0x281, 0x284, 0x26d)
};

struct RaceNotice g_race_results_notice = {
    0x1a400b0,
    { RACE_TEXT(0x1aa, 0x1ae, 0x1ad), RACE_TEXT(0x1c2, 0x1c6, 0x1c5), RACE_TEXT(0x1ce, 0x1d2, 0x1d1) },
    { 0x20c82aa, 0x2c8c8c8, 0x280400c, 0x2a08c78 }, 0x10004, 16, &g_race_font_medium, 5
};
struct RacePrompt g_race_results_prompt = {
    0x1a400b0, RACE_TEXT(0x1ce, 0x1d2, 0x1d1), { 0x20c82aa, 0x280400c, 0x2a08c78 }, 0x100104, &g_race_font_medium
};

RaceNameInput g_race_results_name_input = { &g_race_font_body, 0x2012610, 6, 30, 2, 176, 176, 0 };
RacePageLabel g_race_results_title_label = {
    0x1018b6, 0x10115, RACE_TEXT(0x297, 0x29a, 0x283), 0x7d7d7d, g_license_empty_prefix, 0x636363, 0, RACE_TIMING(0xc0070, 0xa0070)
};
RaceTextBox g_race_results_text_box = {
    { RACE_TIMING(0xc0140, 0xa0140), RACE_TIMING(0x500030, 0x420030), RACE_TIMING(0x3002003c, 0x30020032), 200 },
    &g_race_font_large, 0xc0c0c0, 0xd7d7d7
};
struct RaceSettingsPanel g_race_results_main_panel = { { 0x3400a0, RACE_TIMING(12, 10), 0x2000000, 0, 0xbcbcbc, 0 }, 0, 0 };

RaceNumberStyle g_race_results_medium_number_style = { 0x646464, 0, 7, 6, 130, -2, &g_race_font_medium };
RaceNumberStyle g_race_results_panel_number_style = { 0, 0, 7, 6, 130, -2, &g_race_font_medium };
RaceNumberStyle g_race_results_body_number_style = { 0x646464, 0, 9, 8, -1, 2, &g_race_font_body };

RacePageLabel g_race_results_shared_panel_label = {
    0x29c7c66, 0x10101, RACE_TEXT(0x2b3, 0x2b9, 0x2a2), 0x737373, g_license_empty_prefix, 0x2165266, 4, RACE_TIMING(0xc0070, 0xa0070)
};
short g_race_results_shared_panel_timing[2] = { RACE_TIMING(12, 10), 0 };
struct RaceSettingsPanel g_race_results_shared_panel = { { 0x100078, RACE_TIMING(12, 10), 0x2000000, 0, 0xbcbcbc, 0 }, 0, 0 };

RacePageLabel g_race_results_second_panel_label = {
    0x29c7c66, 0x10101, RACE_TEXT(0x2a1, 0x2a5, 0x28e), 0x737373, g_license_empty_prefix, 0x2165266, 4, RACE_TIMING(0xc0070, 0xa0070)
};
short g_race_results_second_panel_timing[2] = { RACE_TIMING(12, 10), 0 };
struct RaceSettingsPanel g_race_results_second_panel = { { 0x100078, RACE_TIMING(12, 10), 0x2000000, 0, 0xbcbcbc, 0 }, 0, 0 };

RacePageLabel g_race_results_third_panel_label = {
    0x29c7c66, 0x10101, RACE_TEXT(0x2c0, 0x2c6, 0x2af), 0x737373, g_license_empty_prefix, 0x2165266, 4, RACE_TIMING(0xc0070, 0xa0070)
};
short g_race_results_third_panel_timing[2] = { RACE_TIMING(8, 6), 0 };
struct RaceSettingsPanel g_race_results_third_panel = { { 0x10008c, RACE_TIMING(8, 6), 0x2000000, 0, 0xbcbcbc, 0 }, 0, 0 };

#if GT2_VIDEO_PAL
short g_race_results_third_panel_timing_steps[6] = { 6, 5, 3, 1, 0, 0 };
#else
short g_race_results_third_panel_timing_steps[6] = { 8, 6, 4, 2, 1, 0 };
#endif
unsigned int g_race_detailed_results_page_state[13] = { 0x40028, 5, 0x100080, 0xa060004, 0x14000b0, RACE_TIMING(0x8d0008, 0x8d0006) };

RacePage g_race_results_menu_page = { race_results_menu_init, race_results_menu_update, race_results_menu_draw, 0, 0 };
RacePage g_race_detailed_results_page = {
    race_detailed_results_init, race_detailed_results_update, race_detailed_results_draw, 0xf4be73, RACE_TEXT(0x297, 0x29a, 0x283)
};
RacePage g_race_results_name_entry_page = {
    race_results_name_entry_init, race_results_name_entry_update, (void (*)()) race_results_name_entry_draw, 0x4066dd, RACE_TEXT(0x37f, 0x385, 0x36d)
};
RacePage g_race_compact_results_page = {
    race_compact_results_init, race_compact_results_update, race_compact_results_draw, 0xf4be73, RACE_TEXT(0x297, 0x29a, 0x283)
};

struct Icon {
    unsigned int uv;
    union { unsigned int size; struct { short w, h; } dim; } extent;
    unsigned short page;
};

struct Icon g_race_menu_icons[9] = {
    { 0x79180000, { 0x34001c }, 22 }, { 0x7919001c, { 0x34001c }, 22 },
    { 0x791a0038, { 0x34001c }, 22 }, { 0x791b0054, { 0x34001c }, 22 },
    { 0x79580070, { 0x34001c }, 22 }, { 0x7959008c, { 0x34001c }, 22 },
    { 0x795a00a8, { 0x34001c }, 22 }, { 0x795b00c4, { 0x34001c }, 22 },
    { 0x799800e0, { 0x34001c }, 22 }
};
