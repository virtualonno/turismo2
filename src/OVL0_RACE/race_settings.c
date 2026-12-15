#include "gt2_config.h"
#include "race_menu_text.h"
#include "race_late_hooks.h"
#include "race_tail_menu.h"

struct RaceLateHookContext;

extern int g_race_font_small;
extern const char g_race_setup_unitless_text[];
const char g_race_page_empty_text[] = "";
const char g_race_gt_prize_key[] = "gtprz";
extern int g_race_font_medium;
extern Vec3 g_race_font_large, g_race_font_body;

struct RaceIcon g_race_settings_banner_icon = { 0x79993400, 0x180100, 22 };
struct RaceIcon g_race_setup_banner_icon = { 0x799a4c00, 0x180100, 22 };
struct RaceIcon g_race_setting_choice_icons[14] = {
    { 0x799b6400, 0x400024, 22 },
    { 0x79d86424, 0x400024, 22 },
    { 0x79d96448, 0x400024, 22 },
    { 0x79da646c, 0x400024, 22 },
    { 0x79db6490, 0x400024, 22 },
    { 0x7a1864b4, 0x400024, 22 },
    { 0x7a1964d8, 0x400024, 22 },
    { 0x7a1aa400, 0x400024, 22 },
    { 0x7a1ba424, 0x400024, 22 },
    { 0x7a58a448, 0x400024, 22 },
    { 0x7a59a46c, 0x400024, 22 },
    { 0x7a5aa490, 0x400024, 22 },
    { 0x7a5ba4b4, 0x400024, 22 },
    { 0x7a98a4d8, 0x400024, 22 },
};

unsigned int g_race_settings_color_black = 0x2000000;
unsigned int g_race_settings_banner_color_black = 0x2000000;
unsigned int g_race_settings_color_dark_red = 0x2000060;
unsigned int g_race_settings_color_brown = 0x2003060;
unsigned int g_race_settings_color_light_gray = 0x2a0a0a0;
unsigned int g_race_settings_color_dark_gray = 0x2606060;
unsigned int g_race_settings_color_gray = 0x2808080;
unsigned int g_race_settings_color_dark_teal_a = 0x2505028;
unsigned int g_race_settings_color_dark_teal_b = 0x2505028;

static SettingChoice s_suspension_choices[5] = {
    { RACE_TEXT(0x544, 0x557, 0x538), RACE_TEXT(0xf46, 0xf6b, 0xe9b), 50 },
    { RACE_TEXT(0x54c, 0x55f, 0x540), RACE_TEXT(0xf4f, 0xf74, 0xea4), 35 },
    { RACE_TEXT(0x557, 0x56a, 0x54b), RACE_TEXT(0xf68, 0xf8d, 0xebd), 36 },
    { RACE_TEXT(0x17c9, 0x17f3, 0x1535), RACE_TEXT(0xf2b, 0xf50, 0xe80), 37 },
    { 0, 0, 0 },
};

static SettingChoice s_brake_choices[3] = {
    { RACE_TEXT(0x544, 0x557, 0x538), RACE_TEXT(0xf46, 0xf6b, 0xe9b), 50 },
    { RACE_TEXT(0x564, 0x577, 0x558), RACE_TEXT(0xf87, 0xfac, 0xedc), 1 },
    { 0, 0, 0 },
};

static SettingChoice s_brake_controller_choices[3] = {
    { RACE_TEXT(0x17e2, 0x180d, 0x1544), RACE_TEXT(0xfa2, 0xfc7, 0xef7), 50 },
    { RACE_TEXT(0x593, 0x5a6, 0x587), RACE_TEXT(0xfaa, 0xfcf, 0xefc), 2 },
    { 0, 0, 0 },
};

static SettingChoice s_front_tire_choices[9] = {
    { RACE_TEXT(0x544, 0x557, 0x538), RACE_TEXT(0xf46, 0xf6b, 0xe9b), 50 },
    { RACE_TEXT(0x54c, 0x55f, 0x540), RACE_TEXT(0xe68, 0xe8c, 0xdd5), 39 },
    { RACE_TEXT(0x589, 0x59c, 0x57d), RACE_TEXT(0xed6, 0xefa, 0xe41), 40 },
    { RACE_TEXT(0x57e, 0x591, 0x572), RACE_TEXT(0xeb7, 0xedb, 0xe22), 41 },
    { RACE_TEXT(0x571, 0x584, 0x565), RACE_TEXT(0xe9a, 0xebe, 0xe07), 42 },
    { RACE_TEXT(0x651, 0x663, 0x643), RACE_TEXT(0xe77, 0xe9b, 0xde4), 43 },
    { RACE_TEXT(0x673, 0x685, 0x665), RACE_TEXT(0xf11, 0xf36, 0xe6d), 44 },
    { RACE_TEXT(0x662, 0x674, 0x654), RACE_TEXT(0xef1, 0xf15, 0xe5c), 45 },
    { 0, 0, 0 },
};

static SettingChoice s_rear_tire_choices[9] = {
    { RACE_TEXT(0x544, 0x557, 0x538), RACE_TEXT(0xf46, 0xf6b, 0xe9b), 50 },
    { RACE_TEXT(0x54c, 0x55f, 0x540), RACE_TEXT(0xe68, 0xe8c, 0xdd5), 39 },
    { RACE_TEXT(0x589, 0x59c, 0x57d), RACE_TEXT(0xed6, 0xefa, 0xe41), 40 },
    { RACE_TEXT(0x57e, 0x591, 0x572), RACE_TEXT(0xeb7, 0xedb, 0xe22), 41 },
    { RACE_TEXT(0x571, 0x584, 0x565), RACE_TEXT(0xe9a, 0xebe, 0xe07), 42 },
    { RACE_TEXT(0x651, 0x663, 0x643), RACE_TEXT(0xe77, 0xe9b, 0xde4), 43 },
    { RACE_TEXT(0x673, 0x685, 0x665), RACE_TEXT(0xf11, 0xf36, 0xe6d), 44 },
    { RACE_TEXT(0x662, 0x674, 0x654), RACE_TEXT(0xef1, 0xf15, 0xe5c), 45 },
    { 0, 0, 0 },
};

static SettingChoice s_transmission_choices[5] = {
    { RACE_TEXT(0x544, 0x557, 0x538), RACE_TEXT(0xf46, 0xf6b, 0xe9b), 50 },
    { RACE_TEXT(0x59e, 0x5b1, 0x592), RACE_TEXT(0xfcd, 0xff2, 0xf1f), 13 },
    { RACE_TEXT(0x5a7, 0x5ba, 0x59a), RACE_TEXT(0xfe1, 0x1006, 0xf32), 14 },
    { RACE_TEXT(0x17c9, 0x17f3, 0x1535), RACE_TEXT(0xf2b, 0xf50, 0xe80), 15 },
    { 0, 0, 0 },
};

static SettingChoice s_clutch_choices[5] = {
    { RACE_TEXT(0x544, 0x557, 0x538), RACE_TEXT(0xf46, 0xf6b, 0xe9b), 50 },
    { RACE_TEXT(0x5be, 0x5d1, 0x5b1), RACE_TEXT(0xffc, 0x1021, 0xf4d), 3 },
    { RACE_TEXT(0x5cc, 0x5df, 0x5bf), RACE_TEXT(0x1024, 0x1048, 0xf66), 4 },
    { RACE_TEXT(0x5da, 0x5ed, 0x5cd), RACE_TEXT(0x103d, 0x1061, 0xf7f), 5 },
    { 0, 0, 0 },
};

static SettingChoice s_flywheel_choices[5] = {
    { RACE_TEXT(0x544, 0x557, 0x538), RACE_TEXT(0xf46, 0xf6b, 0xe9b), 50 },
    { RACE_TEXT(0x54c, 0x55f, 0x540), RACE_TEXT(0x1058, 0x107c, 0xf9a), 10 },
    { RACE_TEXT(0x557, 0x56a, 0x54b), RACE_TEXT(0x1071, 0x1095, 0xfb3), 11 },
    { RACE_TEXT(0x564, 0x577, 0x558), RACE_TEXT(0x1090, 0x10b4, 0xfd2), 12 },
    { 0, 0, 0 },
};

static SettingChoice s_propeller_shaft_choices[3] = {
    { RACE_TEXT(0x544, 0x557, 0x538), RACE_TEXT(0xf46, 0xf6b, 0xe9b), 50 },
    { RACE_TEXT(0x5e8, 0x5fb, 0x5db), RACE_TEXT(0x10ad, 0x10d1, 0xfed), 33 },
    { 0, 0, 0 },
};

static SettingChoice s_engine_computer_choices[3] = {
    { RACE_TEXT(0x544, 0x557, 0x538), RACE_TEXT(0xf46, 0xf6b, 0xe9b), 50 },
    { RACE_TEXT(0x564, 0x577, 0x558), RACE_TEXT(0x10d0, 0x10f4, 0x1008), 6 },
    { 0, 0, 0 },
};

static SettingChoice s_port_polish_choices[3] = {
    { RACE_TEXT(0x544, 0x557, 0x538), 0, 50 },
    { RACE_TEXT(0x63a, 0x64d, 0x62d), 0, 32 },
    { 0, 0, 0 },
};

static SettingChoice s_engine_balancing_choices[3] = {
    { RACE_TEXT(0x544, 0x557, 0x538), 0, 50 },
    { RACE_TEXT(0x63a, 0x64d, 0x62d), 0, 9 },
    { 0, 0, 0 },
};

static SettingChoice s_na_tuning_choices[5] = {
    { RACE_TEXT(0x544, 0x557, 0x538), RACE_TEXT(0xf46, 0xf6b, 0xe9b), 50 },
    { RACE_TEXT(0x61a, 0x62d, 0x60d), RACE_TEXT(0x10e9, 0x110d, 0x1021), 29 },
    { RACE_TEXT(0x622, 0x635, 0x615), RACE_TEXT(0x10f4, 0x1118, 0x102c), 30 },
    { RACE_TEXT(0x62a, 0x63d, 0x61d), RACE_TEXT(0x10ff, 0x1123, 0x1037), 31 },
    { 0, 0, 0 },
};

static SettingChoice s_displacement_increase_choices[3] = {
    { RACE_TEXT(0x544, 0x557, 0x538), 0, 50 },
    { RACE_TEXT(0x63a, 0x64d, 0x62d), 0, 7 },
    { 0, 0, 0 },
};

static SettingChoice s_turbo_stage_choices[6] = {
    { RACE_TEXT(0x544, 0x557, 0x538), RACE_TEXT(0xf46, 0xf6b, 0xe9b), 50 },
    { RACE_TEXT(0x61a, 0x62d, 0x60d), RACE_TEXT(0x10e9, 0x110d, 0x1021), 46 },
    { RACE_TEXT(0x622, 0x635, 0x615), RACE_TEXT(0x10f4, 0x1118, 0x102c), 47 },
    { RACE_TEXT(0x62a, 0x63d, 0x61d), RACE_TEXT(0x10ff, 0x1123, 0x1037), 48 },
    { RACE_TEXT(0x632, 0x645, 0x625), RACE_TEXT(0x110a, 0x112e, 0x1042), 49 },
    { 0, 0, 0 },
};

static SettingChoice s_intercooler_choices[4] = {
    { RACE_TEXT(0x544, 0x557, 0x538), RACE_TEXT(0xf46, 0xf6b, 0xe9b), 50 },
    { RACE_TEXT(0x54c, 0x55f, 0x540), RACE_TEXT(0x1115, 0x1139, 0x104d), 16 },
    { RACE_TEXT(0x564, 0x577, 0x558), RACE_TEXT(0x1144, 0x1168, 0x1068), 17 },
    { 0, 0, 0 },
};

static SettingChoice s_exhaust_choices[5] = {
    { RACE_TEXT(0x544, 0x557, 0x538), RACE_TEXT(0xf46, 0xf6b, 0xe9b), 50 },
    { RACE_TEXT(0x54c, 0x55f, 0x540), RACE_TEXT(0x1174, 0x1198, 0x1085), 26 },
    { RACE_TEXT(0x557, 0x56a, 0x54b), RACE_TEXT(0x1188, 0x11ac, 0x1098), 27 },
    { RACE_TEXT(0x564, 0x577, 0x558), RACE_TEXT(0x11a4, 0x11c8, 0x10b1), 28 },
    { 0, 0, 0 },
};

static SettingChoice s_weight_reduction_choices[5] = {
    { RACE_TEXT(0x544, 0x557, 0x538), 0, 50 },
    { RACE_TEXT(0x61a, 0x62d, 0x60d), 0, 18 },
    { RACE_TEXT(0x622, 0x635, 0x615), 0, 19 },
    { RACE_TEXT(0x62a, 0x63d, 0x61d), 0, 20 },
    { 0, 0, 0 },
};

static SettingChoice s_racing_modification_choices[6] = {
    { RACE_TEXT(0x544, 0x557, 0x538), 0, 50 },
    { RACE_TEXT(0x63a, 0x64d, 0x62d), 0, 34 },
    { RACE_TEXT(0x63a, 0x64d, 0x62d), 0, 34 },
    { RACE_TEXT(0x63a, 0x64d, 0x62d), 0, 34 },
    { 0, 0, 0 },
    { 0, 0, 0 },
};

static SettingChoice s_asc_choices[3] = {
    { RACE_TEXT(0x17e2, 0x180d, 0x1544), RACE_TEXT(0xfa2, 0xfc7, 0xef7), 50 },
    { RACE_TEXT(0x642, 0x654, 0x634), RACE_TEXT(0x11c0, 0x11e4, 0x10c6), 0 },
    { 0, 0, 0 },
};

static SettingChoice s_tcs_choices[3] = {
    { RACE_TEXT(0x17e2, 0x180d, 0x1544), RACE_TEXT(0xfa2, 0xfc7, 0xef7), 50 },
    { RACE_TEXT(0x647, 0x659, 0x639), RACE_TEXT(0x11e7, 0x120b, 0x10ed), 38 },
    { 0, 0, 0 },
};

static SettingChoice s_differential_choices[7] = {
    { RACE_TEXT(0x544, 0x557, 0x538), RACE_TEXT(0xf46, 0xf6b, 0xe9b), 50 },
    { RACE_TEXT(0x5f4, 0x607, 0x5e7), RACE_TEXT(0x1202, 0x1226, 0x1108), 21 },
    { RACE_TEXT(0x603, 0x616, 0x5f6), RACE_TEXT(0x1222, 0x1246, 0x111d), 22 },
    { RACE_TEXT(0x611, 0x624, 0x604), RACE_TEXT(0x1241, 0x1265, 0x1132), 23 },
    { RACE_TEXT(0x17c9, 0x17f3, 0x1535), RACE_TEXT(0xf2b, 0xf50, 0xe80), 24 },
    { RACE_TEXT(0xe53, 0xe77, 0xdc9), RACE_TEXT(0x1260, 0x1284, 0x114b), 25 },
    { 0, 0, 0 },
};

SettingsPage g_race_suspension_settings_page = {
    RACE_TEXT(0x680, 0x692, 0x673), RACE_TEXT(0x68c, 0x69e, 0x67f), 0x20000de, 0, {
        { RACE_TEXT(0x815, 0x827, 0x7eb), RACE_TEXT(0x1280, 0x12a4, 0x1168), s_suspension_choices, 0xa0000 },
        { 0, 0, 0, 0xffffff },
    }
};

SettingsPage g_race_tire_settings_page = {
    RACE_TEXT(0x6a5, 0x6b7, 0x698), RACE_TEXT(0x6b8, 0x6ca, 0x6a5), 0x2006fde, 1, {
        { RACE_TEXT(0x7e7, 0x7f9, 0x7bd), RACE_TEXT(0x1295, 0x12b9, 0x117d), s_front_tire_choices, 0xb0003 },
        { RACE_TEXT(0x7fe, 0x810, 0x7d4), RACE_TEXT(0x12aa, 0x12ce, 0x118c), s_rear_tire_choices, 0xb0004 },
        { 0, 0, 0, 0xffffff },
    }
};

SettingsPage g_race_brake_settings_page = {
    RACE_TEXT(0x6d3, 0x6e5, 0x6b9), RACE_TEXT(0x6db, 0x6ed, 0x6c1), 0x200b4b4, 2, {
        { RACE_TEXT(0x86d, 0x87f, 0x843), RACE_TEXT(0x12c0, 0x12e4, 0x1197), s_brake_choices, 1 },
        { RACE_TEXT(0x877, 0x889, 0x84d), RACE_TEXT(0x12cf, 0x12f3, 0x11a6), s_brake_controller_choices, 2 },
        { 0, 0, 0, 0xffffff },
    }
};

SettingsPage g_race_drivetrain_settings_page = {
    RACE_TEXT(0x6f0, 0x702, 0x6d6), RACE_TEXT(0x706, 0x718, 0x6ec), 0x2008c00, 3, {
        { RACE_TEXT(0x88f, 0x8a1, 0x865), RACE_TEXT(0x12f2, 0x1316, 0x11c3), s_transmission_choices, 0x50006 },
        { RACE_TEXT(0x898, 0x8aa, 0x870), RACE_TEXT(0x12fd, 0x1321, 0x11ce), s_clutch_choices, 0x10007 },
        { RACE_TEXT(0x8a2, 0x8b4, 0x87a), RACE_TEXT(0x1307, 0x132b, 0x11d7), s_propeller_shaft_choices, 0x80009 },
        { RACE_TEXT(0x8b8, 0x8ca, 0x890), RACE_TEXT(0x131d, 0x1341, 0x11e8), s_flywheel_choices, 0x20008 },
        { 0, 0, 0, 0xffffff },
    }
};

SettingsPage g_race_engine_settings_page = {
    RACE_TEXT(0x72a, 0x73c, 0x710), RACE_TEXT(0x73b, 0x74d, 0x721), 0x2a0a000, 4, {
        { RACE_TEXT(0x908, 0x91a, 0x8e0), RACE_TEXT(0x132c, 0x1350, 0x11f7), s_engine_computer_choices, 0x8009000a },
        { RACE_TEXT(0x950, 0x962, 0x930), RACE_TEXT(0x1339, 0x135d, 0x1204), s_na_tuning_choices, 0x8007000d },
        { RACE_TEXT(0x91c, 0x92e, 0x8f4), RACE_TEXT(0x135d, 0x1381, 0x1215), s_port_polish_choices, 0x4007000b },
        { RACE_TEXT(0x937, 0x949, 0x917), RACE_TEXT(0x1381, 0x13a5, 0x1220), s_engine_balancing_choices, 0x4007000c },
        { RACE_TEXT(0x966, 0x978, 0x951), RACE_TEXT(0x139c, 0x13c0, 0x1237), s_displacement_increase_choices, 0x4007000e },
        { 0, 0, 0, 0xffffff },
    }
};

SettingsPage g_race_engine_settings_without_na_tuning = {
    RACE_TEXT(0x72a, 0x73c, 0x710), RACE_TEXT(0x73b, 0x74d, 0x721), 0x2a0a000, 4, {
        { RACE_TEXT(0x908, 0x91a, 0x8e0), RACE_TEXT(0x132c, 0x1350, 0x11f7), s_engine_computer_choices, 0x8009000a },
        { RACE_TEXT(0x91c, 0x92e, 0x8f4), RACE_TEXT(0x135d, 0x1381, 0x1215), s_port_polish_choices, 0x4007000b },
        { RACE_TEXT(0x937, 0x949, 0x917), RACE_TEXT(0x1381, 0x13a5, 0x1220), s_engine_balancing_choices, 0x4007000c },
        { RACE_TEXT(0x966, 0x978, 0x951), RACE_TEXT(0x139c, 0x13c0, 0x1237), s_displacement_increase_choices, 0x4007000e },
        { 0, 0, 0, 0xffffff },
    }
};

SettingsPage g_race_turbo_settings_page = {
    RACE_TEXT(0x75a, 0x76c, 0x735), RACE_TEXT(0x760, 0x772, 0x73b), 0x2de0000, 5, {
        { RACE_TEXT(0x8e0, 0x8f2, 0x8b8), RACE_TEXT(0x13af, 0x13d3, 0x1244), s_turbo_stage_choices, 0x800c000f },
        { RACE_TEXT(0x8ed, 0x8ff, 0x8c5), RACE_TEXT(0x13be, 0x13e2, 0x1253), s_intercooler_choices, 0x80030010 },
        { 0, 0, 0, 0xffffff },
    }
};

SettingsPage g_race_exhaust_settings_page = {
    RACE_TEXT(0x774, 0x786, 0x74a), RACE_TEXT(0x791, 0x7a3, 0x767), 0x2de006f, 6, {
        { RACE_TEXT(0x774, 0x786, 0x74a), RACE_TEXT(0x13e7, 0x140b, 0x1264), s_exhaust_choices, 0x80060011 },
        { 0, 0, 0, 0xffffff },
    }
};

SettingsPage g_race_misc_settings_page = {
    RACE_TEXT(0x7ba, 0x7cc, 0x790), RACE_TEXT(0x7c8, 0x7da, 0x79e), 0x29a9a9a, 7, {
        { RACE_TEXT(0x8c7, 0x8d9, 0x89f), RACE_TEXT(0x1404, 0x1428, 0x127d), s_differential_choices, 0x40016 },
        { RACE_TEXT(0x642, 0x654, 0x634), RACE_TEXT(0x11c0, 0x11e4, 0x10c6), s_asc_choices, 0x90014 },
        { RACE_TEXT(0x647, 0x659, 0x639), RACE_TEXT(0x11e7, 0x120b, 0x10ed), s_tcs_choices, 0x90015 },
        { RACE_TEXT(0x973, 0x985, 0x95e), RACE_TEXT(0x1419, 0x143d, 0x1284), s_weight_reduction_choices, 0x40090012 },
        { RACE_TEXT(0x989, 0x99b, 0x974), RACE_TEXT(0x142f, 0x1453, 0x128b), s_racing_modification_choices, 0x40090013 },
        { 0, 0, 0, 0xffffff },
    }
};

SettingsPage *g_race_all_settings_pages[] = {
    &g_race_suspension_settings_page, &g_race_tire_settings_page, &g_race_brake_settings_page, &g_race_drivetrain_settings_page,
    &g_race_engine_settings_page, &g_race_turbo_settings_page, &g_race_exhaust_settings_page, &g_race_misc_settings_page,
};

SettingsPage *g_race_settings_pages_without_na_tuning[] = {
    &g_race_suspension_settings_page, &g_race_tire_settings_page, &g_race_brake_settings_page, &g_race_drivetrain_settings_page,
    &g_race_engine_settings_without_na_tuning, &g_race_turbo_settings_page, &g_race_exhaust_settings_page, &g_race_misc_settings_page,
};

SettingsPage *g_race_settings_pages_without_turbo[] = {
    &g_race_suspension_settings_page, &g_race_tire_settings_page, &g_race_brake_settings_page, &g_race_drivetrain_settings_page,
    &g_race_engine_settings_page, &g_race_exhaust_settings_page, &g_race_misc_settings_page,
};

struct RaceSettingsPanel g_race_settings_panel = { { 0x4000de, RACE_TIMING(12, 10), 0xc0, 0, 0x909090, 0 }, 0, 0 };

unsigned int g_race_settings_menu_layout[] = {
    4, 5, 0x1a0080, 0xa060004, 0x106010c,
    RACE_TIMING(0x10008, 0x10006), 0, 0, 0, 0,
    0, 0, 0,
};

short g_race_settings_bar_layout[14] = {
    352, 32, RACE_TIMING(8, 6), 0, 0x5ab4, 521, 0xc40, 10, -17220, 188, 0, 0, 0, 0
};

struct RaceWidget g_race_settings_text_widget = {
    { RACE_TIMING(0x280008, 0x280006), 0x40010e, 0x1060082, 0xbff },
    &g_race_font_small,
    { 0x20a50a0, 0x2a0500a, 0x2aeaeae }
};

unsigned int g_race_setup_degree_symbol = 0xb0;
int g_race_setup_color_black = 0x2000000;
int g_race_setup_color_slate_blue = 0x25e4d36;
int g_race_setup_color_navy = 0x24a250e;
int g_race_setup_color_gray_94 = 0x25e5e5e;
int g_race_setup_color_brown = 0x2003060;
int g_race_setup_color_light_gray = 0x2a0a0a0;
unsigned int g_race_setup_banner_color_brown = 0x2003c78;
int g_race_setup_color_deep_blue = 0x64300c;
int g_race_setup_color_pale_blue = 0xb4aaa0;
int g_race_setup_color_gray_80 = 0x505050;
int g_race_setup_color_charcoal = 0x28282b;
int g_race_setup_color_blue = 0x78500a;
int g_race_setup_color_gray_96 = 0x2606060;
int g_race_setup_color_gray_128 = 0x2808080;

char *g_race_gear_names[] = {
    RACE_TEXT(0x2e0, 0x2e6, 0x2cf),
    RACE_TEXT(0x2e4, 0x2ea, 0x2d3),
    RACE_TEXT(0x2e8, 0x2ee, 0x2d7),
    RACE_TEXT(0x2ec, 0x2f2, 0x2db),
    RACE_TEXT(0x2f0, 0x2f6, 0x2df),
    RACE_TEXT(0x2f4, 0x2fa, 0x2e3),
    RACE_TEXT(0x2f8, 0x2fe, 0x2e7),
};

SetupLabel g_setup_spring_rate_label = { RACE_TEXT(0x9b9, 0x9cb, 0x9a4), RACE_TEXT(0x1454, 0x1478, 0x12a2), RACE_TEXT(0x9cb, 0x9dd, 0x9b6), 0x8100 };
SetupLabel g_setup_ride_height_label = { RACE_TEXT(0x9d3, 0x9e5, 0x9be), RACE_TEXT(0x1471, 0x1495, 0x12bf), RACE_TEXT(0x9e5, 0x9f7, 0x9d0), 0x8001 };
SetupLabel g_setup_damper_label = { RACE_TEXT(0x9e9, 0x9fb, 0x9d4), RACE_TEXT(0x1490, 0x14b4, 0x12d8), RACE_TEXT(0xa2d, 0xa3f, 0xa18), 0x8003 };
SetupLabel g_setup_damper_bound_label = { RACE_TEXT(0x9f8, 0xa0a, 0x9e3), RACE_TEXT(0x14b5, 0x14d9, 0x12fd), RACE_TEXT(0xa2d, 0xa3f, 0xa18), 0x8003 };
SetupLabel g_setup_damper_rebound_label = { RACE_TEXT(0xa13, 0xa25, 0x9fe), RACE_TEXT(0x14d9, 0x14fd, 0x1314), RACE_TEXT(0xa2d, 0xa3f, 0xa18), 0x8002 };
SetupLabel g_setup_camber_angle_label = { RACE_TEXT(0xa35, 0xa47, 0xa20), RACE_TEXT(0x14fd, 0x1521, 0x132b), &g_race_setup_degree_symbol, 0x8104 };
SetupLabel g_setup_toe_label = { RACE_TEXT(0xa57, 0xa69, 0xa42), RACE_TEXT(0x1524, 0x1548, 0x134e), RACE_TEXT(0x9e5, 0x9f7, 0x9d0), 0x8405 };
SetupLabel g_setup_stabilizer_label = { RACE_TEXT(0xa41, 0xa53, 0xa2c), RACE_TEXT(0x153f, 0x1562, 0x135f), RACE_TEXT(0xa2d, 0xa3f, 0xa18), 0x8006 };
SetupLabel g_setup_brake_controller_label = { RACE_TEXT(0x877, 0x889, 0x84d), RACE_TEXT(0x1564, 0x1587, 0x1384), RACE_TEXT(0xa2d, 0xa3f, 0xa18), 0x8007 };
SetupLabel g_setup_auto_gear_ratio_label = { RACE_TEXT(0xb53, 0xb67, 0xb36), RACE_TEXT(0x158b, 0x15ae, 0x139d), &g_race_setup_unitless_text, 0x508 };
SetupLabel g_setup_first_gear_label = { RACE_TEXT(0x2e0, 0x2e6, 0x2cf), RACE_TEXT(0x15b3, 0x15d6, 0x13ba), &g_race_setup_unitless_text, 0x309 };
SetupLabel g_setup_second_gear_label = { RACE_TEXT(0x2e4, 0x2ea, 0x2d3), RACE_TEXT(0x15ce, 0x15f2, 0x13c7), &g_race_setup_unitless_text, 0x30a };
SetupLabel g_setup_third_gear_label = { RACE_TEXT(0x2e8, 0x2ee, 0x2d7), RACE_TEXT(0x15e9, 0x160e, 0x13d4), &g_race_setup_unitless_text, 0x30b };
SetupLabel g_setup_fourth_gear_label = { RACE_TEXT(0x2ec, 0x2f2, 0x2db), RACE_TEXT(0x1604, 0x162a, 0x13e1), &g_race_setup_unitless_text, 0x30c };
SetupLabel g_setup_fifth_gear_label = { RACE_TEXT(0x2f0, 0x2f6, 0x2df), RACE_TEXT(0x161f, 0x1646, 0x13ee), &g_race_setup_unitless_text, 0x30d };
SetupLabel g_setup_sixth_gear_label = { RACE_TEXT(0x2f4, 0x2fa, 0x2e3), RACE_TEXT(0x163a, 0x1662, 0x13fb), &g_race_setup_unitless_text, 0x30e };
SetupLabel g_setup_seventh_gear_label = { RACE_TEXT(0x2f8, 0x2fe, 0x2e7), RACE_TEXT(0x1655, 0x167e, 0x1408), &g_race_setup_unitless_text, 0x30f };
SetupLabel g_setup_final_drive_label = { RACE_TEXT(0x2fc, 0x302, 0x2eb), RACE_TEXT(0x1670, 0x169a, 0x1415), &g_race_setup_unitless_text, 0x310 };
SetupLabel g_setup_downforce_label = { RACE_TEXT(0xa61, 0xa73, 0xa4c), RACE_TEXT(0x168e, 0x16b8, 0x142a), &g_race_setup_unitless_text, 0x8211 };
SetupLabel g_setup_lsd_initial_torque_label = { RACE_TEXT(0xded, 0xe11, 0xda7), RACE_TEXT(0x16b9, 0x16e3, 0x1455), &g_race_setup_unitless_text, 0x612 };
SetupLabel g_setup_lsd_acceleration_label = { RACE_TEXT(0xe0e, 0xe32, 0xdb3), RACE_TEXT(0x16e0, 0x170a, 0x146e), &g_race_setup_unitless_text, 0x613 };
SetupLabel g_setup_lsd_deceleration_label = { RACE_TEXT(0xe30, 0xe54, 0xdbe), RACE_TEXT(0x1706, 0x1730, 0x1489), &g_race_setup_unitless_text, 0x614 };
SetupLabel g_setup_ayc_label = { RACE_TEXT(0xe53, 0xe77, 0xdc9), RACE_TEXT(0x172d, 0x1757, 0x14a4), &g_race_setup_unitless_text, 0x715 };
SetupLabel g_setup_asc_label = { RACE_TEXT(0x642, 0x654, 0x634), RACE_TEXT(0x174c, 0x1776, 0x14c1), &g_race_setup_unitless_text, 0x716 };
SetupLabel g_setup_tcs_label = { RACE_TEXT(0x647, 0x659, 0x639), RACE_TEXT(0x1771, 0x179b, 0x14e6), &g_race_setup_unitless_text, 0x717 };

SetupPage g_race_suspension_setup_split_dampers = {
    RACE_TEXT(0x680, 0x692, 0x673), RACE_TEXT(0xa81, 0xa93, 0xa6c), 0x20000de, 0, {
        { &g_setup_spring_rate_label, 0 },
        { &g_setup_ride_height_label, 1 },
        { &g_setup_damper_bound_label, 2 },
        { &g_setup_damper_rebound_label, 3 },
        { &g_setup_camber_angle_label, 4 },
        { &g_setup_toe_label, 5 },
        { &g_setup_stabilizer_label, 6 },
        { 0, 0xffff },
    }
};

SetupPage g_race_suspension_setup_single_damper = {
    RACE_TEXT(0x680, 0x692, 0x673), RACE_TEXT(0xa81, 0xa93, 0xa6c), 0x20000de, 0, {
        { &g_setup_spring_rate_label, 0 },
        { &g_setup_ride_height_label, 1 },
        { &g_setup_damper_label, 2 },
        { &g_setup_camber_angle_label, 4 },
        { &g_setup_toe_label, 5 },
        { &g_setup_stabilizer_label, 6 },
        { 0, 0xffff },
    }
};

SetupPage g_race_brake_setup_page = {
    RACE_TEXT(0x877, 0x889, 0x84d), RACE_TEXT(0xae6, 0xaf9, 0xad2), 0x200b4b4, 2, {
        { &g_setup_brake_controller_label, 7 },
        { 0, 0xffff },
    }
};

SetupPage g_race_gear_setup_1_speed = {
    RACE_TEXT(0xa9a, 0xaac, 0xa85), RACE_TEXT(0xaa4, 0xab6, 0xa8f), 0x2008c00, 3, {
        { &g_setup_first_gear_label, 8 },
        { &g_setup_final_drive_label, 8 },
        { 0, 0xffff },
    }
};

SetupPage g_race_gear_setup_2_speed = {
    RACE_TEXT(0xa9a, 0xaac, 0xa85), RACE_TEXT(0xaa4, 0xab6, 0xa8f), 0x2008c00, 3, {
        { &g_setup_first_gear_label, 8 },
        { &g_setup_second_gear_label, 8 },
        { &g_setup_final_drive_label, 8 },
        { 0, 0xffff },
    }
};

SetupPage g_race_gear_setup_3_speed = {
    RACE_TEXT(0xa9a, 0xaac, 0xa85), RACE_TEXT(0xaa4, 0xab6, 0xa8f), 0x2008c00, 3, {
        { &g_setup_first_gear_label, 8 },
        { &g_setup_second_gear_label, 8 },
        { &g_setup_third_gear_label, 8 },
        { &g_setup_final_drive_label, 8 },
        { 0, 0xffff },
    }
};

SetupPage g_race_gear_setup_4_speed = {
    RACE_TEXT(0xa9a, 0xaac, 0xa85), RACE_TEXT(0xaa4, 0xab6, 0xa8f), 0x2008c00, 3, {
        { &g_setup_first_gear_label, 8 },
        { &g_setup_second_gear_label, 8 },
        { &g_setup_third_gear_label, 8 },
        { &g_setup_fourth_gear_label, 8 },
        { &g_setup_final_drive_label, 8 },
        { 0, 0xffff },
    }
};

SetupPage g_race_gear_setup_5_speed = {
    RACE_TEXT(0xa9a, 0xaac, 0xa85), RACE_TEXT(0xaa4, 0xab6, 0xa8f), 0x2008c00, 3, {
        { &g_setup_first_gear_label, 8 },
        { &g_setup_second_gear_label, 8 },
        { &g_setup_third_gear_label, 8 },
        { &g_setup_fourth_gear_label, 8 },
        { &g_setup_fifth_gear_label, 8 },
        { &g_setup_final_drive_label, 8 },
        { 0, 0xffff },
    }
};

SetupPage g_race_gear_setup_6_speed = {
    RACE_TEXT(0xa9a, 0xaac, 0xa85), RACE_TEXT(0xaa4, 0xab6, 0xa8f), 0x2008c00, 3, {
        { &g_setup_first_gear_label, 8 },
        { &g_setup_second_gear_label, 8 },
        { &g_setup_third_gear_label, 8 },
        { &g_setup_fourth_gear_label, 8 },
        { &g_setup_fifth_gear_label, 8 },
        { &g_setup_sixth_gear_label, 8 },
        { &g_setup_final_drive_label, 8 },
        { 0, 0xffff },
    }
};

SetupPage g_race_gear_setup_7_speed = {
    RACE_TEXT(0xa9a, 0xaac, 0xa85), RACE_TEXT(0xaa4, 0xab6, 0xa8f), 0x2008c00, 3, {
        { &g_setup_first_gear_label, 8 },
        { &g_setup_second_gear_label, 8 },
        { &g_setup_third_gear_label, 8 },
        { &g_setup_fourth_gear_label, 8 },
        { &g_setup_fifth_gear_label, 8 },
        { &g_setup_sixth_gear_label, 8 },
        { &g_setup_seventh_gear_label, 8 },
        { &g_setup_final_drive_label, 8 },
        { 0, 0xffff },
    }
};

SetupPage g_race_gear_setup_1_speed_with_auto = {
    RACE_TEXT(0xa9a, 0xaac, 0xa85), RACE_TEXT(0xaa4, 0xab6, 0xa8f), 0x2008c00, 3, {
        { &g_setup_first_gear_label, 8 },
        { &g_setup_final_drive_label, 8 },
        { &g_setup_auto_gear_ratio_label, 9 },
        { 0, 0xffff },
    }
};

SetupPage g_race_gear_setup_2_speed_with_auto = {
    RACE_TEXT(0xa9a, 0xaac, 0xa85), RACE_TEXT(0xaa4, 0xab6, 0xa8f), 0x2008c00, 3, {
        { &g_setup_first_gear_label, 8 },
        { &g_setup_second_gear_label, 8 },
        { &g_setup_final_drive_label, 8 },
        { &g_setup_auto_gear_ratio_label, 9 },
        { 0, 0xffff },
    }
};

SetupPage g_race_gear_setup_3_speed_with_auto = {
    RACE_TEXT(0xa9a, 0xaac, 0xa85), RACE_TEXT(0xaa4, 0xab6, 0xa8f), 0x2008c00, 3, {
        { &g_setup_first_gear_label, 8 },
        { &g_setup_second_gear_label, 8 },
        { &g_setup_third_gear_label, 8 },
        { &g_setup_final_drive_label, 8 },
        { &g_setup_auto_gear_ratio_label, 9 },
        { 0, 0xffff },
    }
};

SetupPage g_race_gear_setup_4_speed_with_auto = {
    RACE_TEXT(0xa9a, 0xaac, 0xa85), RACE_TEXT(0xaa4, 0xab6, 0xa8f), 0x2008c00, 3, {
        { &g_setup_first_gear_label, 8 },
        { &g_setup_second_gear_label, 8 },
        { &g_setup_third_gear_label, 8 },
        { &g_setup_fourth_gear_label, 8 },
        { &g_setup_final_drive_label, 8 },
        { &g_setup_auto_gear_ratio_label, 9 },
        { 0, 0xffff },
    }
};

SetupPage g_race_gear_setup_5_speed_with_auto = {
    RACE_TEXT(0xa9a, 0xaac, 0xa85), RACE_TEXT(0xaa4, 0xab6, 0xa8f), 0x2008c00, 3, {
        { &g_setup_first_gear_label, 8 },
        { &g_setup_second_gear_label, 8 },
        { &g_setup_third_gear_label, 8 },
        { &g_setup_fourth_gear_label, 8 },
        { &g_setup_fifth_gear_label, 8 },
        { &g_setup_final_drive_label, 8 },
        { &g_setup_auto_gear_ratio_label, 9 },
        { 0, 0xffff },
    }
};

SetupPage g_race_gear_setup_6_speed_with_auto = {
    RACE_TEXT(0xa9a, 0xaac, 0xa85), RACE_TEXT(0xaa4, 0xab6, 0xa8f), 0x2008c00, 3, {
        { &g_setup_first_gear_label, 8 },
        { &g_setup_second_gear_label, 8 },
        { &g_setup_third_gear_label, 8 },
        { &g_setup_fourth_gear_label, 8 },
        { &g_setup_fifth_gear_label, 8 },
        { &g_setup_sixth_gear_label, 8 },
        { &g_setup_final_drive_label, 8 },
        { &g_setup_auto_gear_ratio_label, 9 },
        { 0, 0xffff },
    }
};

SetupPage g_race_gear_setup_7_speed_with_auto = {
    RACE_TEXT(0xa9a, 0xaac, 0xa85), RACE_TEXT(0xaa4, 0xab6, 0xa8f), 0x2008c00, 3, {
        { &g_setup_first_gear_label, 8 },
        { &g_setup_second_gear_label, 8 },
        { &g_setup_third_gear_label, 8 },
        { &g_setup_fourth_gear_label, 8 },
        { &g_setup_fifth_gear_label, 8 },
        { &g_setup_sixth_gear_label, 8 },
        { &g_setup_seventh_gear_label, 8 },
        { &g_setup_final_drive_label, 8 },
        { &g_setup_auto_gear_ratio_label, 9 },
        { 0, 0xffff },
    }
};

SetupPage g_race_downforce_setup_page = {
    RACE_TEXT(0xa73, 0xa85, 0xa5e), RACE_TEXT(0xac6, 0xad9, 0xab2), 0x2de0000, 8, {
        { &g_setup_downforce_label, 16 },
        { 0, 0xffff },
    }
};

SetupPage g_race_misc_setup_page = {
    RACE_TEXT(0x7ba, 0x7cc, 0x790), RACE_TEXT(0xaf9, 0xb0c, 0xae5), 0x29a9a9a, 7, {
        { &g_setup_ayc_label, 13 },
        { &g_setup_lsd_initial_torque_label, 10 },
        { &g_setup_lsd_acceleration_label, 11 },
        { &g_setup_lsd_deceleration_label, 12 },
        { &g_setup_asc_label, 14 },
        { &g_setup_tcs_label, 15 },
        { 0, 0xffff },
    }
};

SetupPage *g_race_gear_setup_by_count[] = {
    &g_race_gear_setup_1_speed, &g_race_gear_setup_1_speed, &g_race_gear_setup_2_speed, &g_race_gear_setup_3_speed,
    &g_race_gear_setup_4_speed, &g_race_gear_setup_5_speed, &g_race_gear_setup_6_speed, &g_race_gear_setup_7_speed,
};

SetupPage *g_race_auto_gear_setup_by_count[] = {
    &g_race_gear_setup_1_speed_with_auto, &g_race_gear_setup_1_speed_with_auto, &g_race_gear_setup_2_speed_with_auto, &g_race_gear_setup_3_speed_with_auto,
    &g_race_gear_setup_4_speed_with_auto, &g_race_gear_setup_5_speed_with_auto, &g_race_gear_setup_6_speed_with_auto, &g_race_gear_setup_7_speed_with_auto,
};

SetupPage *g_race_active_setup_pages[] = {
    0, &g_race_brake_setup_page, 0, &g_race_downforce_setup_page,
    &g_race_misc_setup_page,
};

unsigned int g_race_setup_menu_layout[] = {
    4, 4, 0x240080, 0xa060004, 0xf400c8,
    RACE_TIMING(0x810008, 0x810006), 0, 0, 0, 0,
    0, 0, 0,
};

short g_race_setup_bar_layout[14] = {
    352, 32, RACE_TIMING(8, 6), 0, 0x5ab4, 521, 0xc40, 10, -17220, 188, 0, 0, 0, 0
};

struct RaceSettingsPanel g_race_setup_panel = { { 0x4000de, RACE_TIMING(12, 10), 0xc0, 0, 0x909090, 0 }, 0, 0 };


extern char g_titleSaveSelectionStatusLabels[];
#if GT2_EARLY_JP_ARCADE_LAYOUT
#define PRIZE_TEXT (g_titleSaveSelectionStatusLabels + 48)
#else
#define PRIZE_TEXT (g_titleSaveSelectionStatusLabels + 42)
#endif

extern void call_late_menu(void);
extern void race_init_settings_menu_page(void);
extern int race_update_settings_menu_page(int active);
extern void race_draw_settings_menu_page(struct RaceLateHookContext *arg1, unsigned int arg2, unsigned int arg3, unsigned int arg4);
extern void race_init_setup_menu_page(void);
extern int race_update_setup_menu_page(int active);
extern void race_draw_setup_menu_page(struct RaceLateHookContext *arg1, unsigned int arg2, unsigned int arg3);
extern void race_init_result_menu_dispatch(int mode);
extern int race_update_result_menu_dispatch(void);
extern void race_draw_result_menu_dispatch(void);
extern void race_init_result_menu_page(int keep);
extern int race_update_result_menu_page(int active);
extern void race_draw_result_menu_page(TailPage *page);
extern void race_init_retry_menu_page(int keep);
extern int race_update_retry_menu_page(int active);
extern void race_draw_retry_menu_page(TailPage *page);
extern int race_update_late_menu_page(int active);
extern void race_draw_late_menu_page(TailPage *page);
extern void race_init_prize_entry_page(void);
extern int gt_update_result_prize_entry_page(void);
extern int gt_update_post_race_prize_entry_page(void);
extern int gt_update_alternate_result_prize_entry_page(void);
extern void race_draw_prize_entry_page(void);
extern void gt_init_result_prize_page(void);
extern void gt_init_post_race_prize_page(void);
extern void gt_init_alternate_result_prize_page(void);
extern int race_update_prize_results_page(int active);
extern int race_draw_prize_results_page(TailPage *page);

RacePage g_race_settings_menu_page = {
    race_init_settings_menu_page, race_update_settings_menu_page, race_draw_settings_menu_page, 0, RACE_TEXT(0x502, 0x50b, 0x4ec)
};
RacePage g_race_setup_menu_page = {
    race_init_setup_menu_page, race_update_setup_menu_page, race_draw_setup_menu_page, 0, RACE_TEXT(0x517, 0x521, 0x502)
};

int g_race_result_color_black = 0x2000000;

RaceTextBox g_race_result_body_text_box = {
    { RACE_TIMING(0xc0640, 0xa0640), RACE_TIMING(0x2d0020, 0x250020), RACE_TIMING(0x18020028, 0x18020021), 97 }, &g_race_font_body, 0x707070, 0xd7d7ff
};
int g_race_result_text_layout[] = {
    0x1c00b4, RACE_TIMING(0xc, 0xa), 0x2401610, 0x10101, 0x949494,
    0, 0,
};

RaceMenuLink g_race_result_menu_links[] = {
    { RACE_TEXT(0x201, 0x204, 0x1f0), 1 },
    { RACE_TEXT(0xc9a, 0xcb0, 0xc71), 0x101 },
    { RACE_TEXT(0xba1, 0xbb5, 0xb79), 0xfd01 },
    { RACE_TEXT(0x23d, 0x240, 0x22c), 0xfe01 },
    { RACE_TEXT(0xc59, 0xc6f, 0xc30), 0x401 },
    { RACE_TEXT(0xbb2, 0xbc6, 0xb8a), 0xfb01 },
    { RACE_TEXT(0x1a2, 0x1a6, 0x1a5), 0x201 },
};
char g_race_result_menu_item_offsets[] = { 0, 0, 0, 0, 8, 8, 16, 0 };

unsigned int g_race_result_menu_layout[] = {
    0x40007, 7, 0x200080, 0xa060004, 0xa00030,
    RACE_TIMING(0x10, 0xd), 0, 0, 0, 0,
    0, 0, 0,
};

RaceMenuLink g_race_retry_menu_links[] = {
    { RACE_TEXT(0x201, 0x204, 0x1f0), 1 },
    { RACE_TEXT(0x20e, 0x211, 0x1fd), 0x101 },
    { RACE_TEXT(0xba1, 0xbb5, 0xb79), 0xfd01 },
    { RACE_TEXT(0x451, 0x458, 0x440), 0xfc01 },
    { RACE_TEXT(0x23d, 0x240, 0x22c), 0xfe01 },
    { RACE_TEXT(0x1a2, 0x1a6, 0x1a5), 0x201 },
};
char g_race_retry_menu_item_offsets[] = { 0, 0, 0, 0, 8, 16, 0, 0 };

unsigned int g_race_retry_menu_layout[] = {
    0x40006, 6, 0x200080, 0xa060004, 0xa00030,
    RACE_TIMING(0x64, 0x53), 0, 0, 0, 0,
    0, 0, 0,
};

#if GT2_EARLY_JP_ARCADE_LAYOUT
extern char g_race_early_jp_type_1_label[], g_race_early_jp_type_2_label[], g_race_early_jp_type_3_label[];
char *g_race_type_labels[] = { RACE_TEXT(0x18fe, 0x192c, 0x1544), g_race_early_jp_type_1_label, g_race_early_jp_type_2_label, g_race_early_jp_type_3_label };
#elif GT2_US_ARCADE
char *g_race_type_labels[] = {
    (char *)&g_race_text_table + 0x192c, (char *)&g_race_text_table + 0x18aa, (char *)&g_race_text_table + 0x18b1, (char *)&g_race_text_table + 0x18b8
};
#else
char *g_race_type_labels[] = {
    RACE_TEXT(0x18fe, 0x192c, 0x1544),
    (char *)&g_race_text_table + 0x187e,
    (char *)&g_race_text_table + 0x1885,
    (char *)&g_race_text_table + 0x188c
};
#endif
int g_race_result_color_brown = 0x3060;
int g_race_result_color_olive = 0x2005050;
int g_race_result_color_dark_gray = 0x2505050;
int g_race_result_color_navy = 0x2502c1a;
int g_race_result_color_blue = 0x8c280c;

RacePage g_race_result_menu_dispatch_page = {
    race_init_result_menu_dispatch, race_update_result_menu_dispatch, race_draw_result_menu_dispatch, 0, 0
};
RacePage g_race_result_menu_page = {
    race_init_result_menu_page, race_update_result_menu_page, race_draw_result_menu_page, 0xf4be73, RACE_TEXT(0xc8e, 0xca4, 0xc65)
};
RacePage g_race_retry_menu_page = {
    race_init_retry_menu_page, race_update_retry_menu_page, race_draw_retry_menu_page, 0xf4be73, RACE_TEXT(0xdd5, 0xdf9, 0xd95)
};
RacePage g_race_late_menu_page = {
    call_late_menu, race_update_late_menu_page, race_draw_late_menu_page, 0xf07800, RACE_TEXT(0x3be, 0x3c5, 0x3ad)
};
RacePageLabel g_race_prize_auxiliary_label = {
    0x1018b6, 0x10115, RACE_TEXT(0x297, 0x29a, 0x283), 0x7d7d7d, g_race_page_empty_text, 0x636363, 0, RACE_TIMING(0xc0070, 0xa0070)
};
RaceTextBox g_race_prize_text_box = {
    { RACE_TIMING(0xc0140, 0xa0140), RACE_TIMING(0x500030, 0x420030), RACE_TIMING(0x3002003c, 0x30020032), 0xc8 }, &g_race_font_large, 0xc0c0c0, 0xd7d7d7
};
RacePageLabel g_race_prize_heading_label = {
    0x29c7c66, 0x10101, RACE_TEXT(0xce6, 0xcfd, 0xcbe), 0x737373, g_race_page_empty_text, 0x2165266, 4, RACE_TIMING(0xc0070, 0xa0070)
};
RacePageLabel g_race_prize_text_label = {
    0x2105eb6, 0x10101, PRIZE_TEXT, 0x737373, g_race_page_empty_text, 0x2165266, 4, RACE_TIMING(0xc0070, 0xa0070)
};
short g_race_prize_bar_layout[14] = {
    352, 32, RACE_TIMING(16, 13), 0, 0x2828, 40, 0x1414, 20, -16192, 192, 0, 0, 0, 0
};

struct RaceNotice g_race_prize_notice = {
    0x1a400b0, { RACE_TEXT(0x1aa, 0x1ae, 0x1ad), RACE_TEXT(0x1c2, 0x1c6, 0x1c5), RACE_TEXT(0x1ce, 0x1d2, 0x1d1) },
    { 0x20c82aa, 0x2c8c8c8, 0x280400c, 0x2a08c78 },
    0x10004, 16, &g_race_font_medium, 5
};

struct RacePrompt g_race_prize_prompt = {
    0x1a400b0, RACE_TEXT(0x1ce, 0x1d2, 0x1d1), { 0x20c82aa, 0x280400c, 0x2a08c78 },
    0x100104, &g_race_font_medium
};
unsigned int g_race_prize_icon_data[] = {
    0x60280000, 0x800080, 26,
};

RacePage g_gt_result_prize_entry_page = {
    race_init_prize_entry_page, gt_update_result_prize_entry_page, race_draw_prize_entry_page, 0, 0
};
RacePage g_gt_result_prize_page = {
    gt_init_result_prize_page, race_update_prize_results_page, (void (*)()) race_draw_prize_results_page, 0xbdef4, RACE_TEXT(0xce6, 0xcfd, 0xcbe)
};
RacePage g_gt_post_race_prize_entry_page = {
    race_init_prize_entry_page, gt_update_post_race_prize_entry_page, race_draw_prize_entry_page, 0, 0
};
RacePage g_gt_post_race_prize_page = {
    gt_init_post_race_prize_page, race_update_prize_results_page, (void (*)()) race_draw_prize_results_page, 0xd3de90, RACE_TEXT(0xce6, 0xcfd, 0xcbe)
};
RacePage g_gt_alternate_result_prize_entry_page = {
    race_init_prize_entry_page, gt_update_alternate_result_prize_entry_page, race_draw_prize_entry_page, 0, 0
};
RacePage g_gt_alternate_result_prize_page = {
    gt_init_alternate_result_prize_page, race_update_prize_results_page, (void (*)()) race_draw_prize_results_page, 0xbdef4, RACE_TEXT(0xce6, 0xcfd, 0xcbe)
};
