#ifndef GT2_VOLUME_IDS_H
#define GT2_VOLUME_IDS_H

#include "gt2_config.h"

#if GT2_LOCALE_JP && GT2_DISC_ARCADE
#define GT2_VOL_LICENSE_SUFFIX ".lgf"
#define GT2_VOL_COURSE_TABLE 4
#define GT2_VOL_QUICK_MENU_IMAGE 9
#define GT2_VOL_RACE_TEXTURES 5
#define GT2_VOL_RACE_TEXT 6
#define GT2_VOL_MENU_FONT 10
#define GT2_VOL_ARCADE_STREAM 8
#define GT2_VOL_CAR_VARIANT_BYTE_TEXT 3
#define GT2_VOL_CAR_VARIANT_WIDE_TEXT 2
#define GT2_VOLUME_DIRECTORY_SIZE 0xa000
#define GT2_GTZIP_WINDOW_SECTORS 16
#else
#define GT2_VOL_LICENSE_SUFFIX ".lgf.gz"
#define GT2_VOL_COURSE_TABLE 6
#define GT2_VOL_QUICK_MENU_IMAGE 13
#define GT2_VOL_RACE_TEXTURES 7
#define GT2_VOL_RACE_TEXT 8
#define GT2_VOL_MENU_FONT 14
#define GT2_VOL_ARCADE_STREAM 12
#define GT2_VOL_CAR_VARIANT_BYTE_TEXT 5
#define GT2_VOL_CAR_VARIANT_WIDE_TEXT 4
#define GT2_VOLUME_DIRECTORY_SIZE 0xc000
#define GT2_GTZIP_WINDOW_SECTORS 8
#endif

#if GT2_LOCALE_US && GT2_DISC_ARCADE
#define GT2_VOL_RALLY_INTRO 39
#define GT2_VOL_QUICK_MENU_FIRST_IMAGE 42
#define GT2_VOL_MENU_FONT 14
#define GT2_VOL_QUICK_MENU_SECOND_IMAGE 41
#define GT2_VOL_SOLO_BANK_A 177
#define GT2_VOL_SOLO_BANK_B 178
#define GT2_VOL_FONT_TEXTURE 179
#define GT2_VOL_PACKED_TABLES { \
    { 72, 56, 81, 80, 74 }, \
    { 88, 87, 90, 91, 89 }, \
    { 88, 87, 90, 91, 89 }, \
    { 88, 87, 90, 91, 89 }, \
    { 88, 87, 90, 91, 89 }, \
    { 88, 87, 90, 91, 89 }, \
    { 88, 87, 90, 91, 89 }, \
}
#define GT2_VOL_RACE_SOUND_BANK 222
#define GT2_VOL_HUD_PACK 33
#define GT2_VOL_RESULT_TIM 27
#define GT2_VOL_RACE_SPRITES 94
#define GT2_VOL_DEFAULT_RACE 151
#define GT2_VOL_ARCADE_LIST 28
#define GT2_VOL_ARCADE_PACK_A 18
#define GT2_VOL_ARCADE_PACK_B 13
#define GT2_VOL_ARCADE_PACK_C 19
#define GT2_VOL_ARCADE_PACK_D 12
#define GT2_VOL_ARCADE_PACK_E 29
#define GT2_VOL_ARCADE_PACK_F 14
#define GT2_VOL_ARCADE_SEQ 220
#define GT2_VOL_ARCADE_SEQ_BANK 219
#define GT2_VOL_GTMENU_SEQ 221
#define GT2_VOL_GTMENU_ARC 181
#define GT2_VOL_GTMENU_ARCHIVE 180
#define GT2_VOL_GTMENU_PAGE9 34
#define GT2_VOL_GTMENU_PAGE24 35
#define GT2_VOL_GTMENU_NEXT 36
#define GT2_VOL_GTMENU_FIRST_BANK 223
#define GT2_VOL_GTMENU_PAGE_BASE 182
#define GT2_VOL_ARCADE_PAGE6 { 23, 26, 25, 20, 21, 22, 24 }
#define GT2_VOL_ARCADE_PAGE28 { 15, 16, 15, 15, 15, 15, 15 }
#define GT2_VOL_TITLE_PAGE14 { 51, 54, 53, 48, 49, 50, 52, 0 }
#elif GT2_LOCALE_JP && GT2_DISC_ARCADE
#define GT2_VOL_TITLE_LOAD_IMAGE 25
#define GT2_VOL_RALLY_INTRO 30
#define GT2_VOL_QUICK_MENU_FIRST_IMAGE 32
#define GT2_VOL_MENU_FONT 10
#define GT2_VOL_QUICK_MENU_SECOND_IMAGE 31
#define GT2_VOL_SOLO_BANK_A 81
#define GT2_VOL_SOLO_BANK_B 82
#define GT2_VOL_FONT_TEXTURE 83
#define GT2_VOL_PACKED_TABLES { { 45, 44, 49, 48, 0 } }
#define GT2_VOL_RACE_SOUND_BANK 126
#define GT2_VOL_HUD_PACK 26
#define GT2_VOL_RESULT_TIM 22
#define GT2_VOL_RACE_SPRITES 52
#define GT2_VOL_DEFAULT_RACE 55
#define GT2_VOL_ARCADE_LIST 23
#define GT2_VOL_ARCADE_PACK_A 13
#define GT2_VOL_ARCADE_PACK_B 9
#define GT2_VOL_ARCADE_PACK_C 14
#define GT2_VOL_ARCADE_PACK_D 8
#define GT2_VOL_ARCADE_PACK_E 24
#define GT2_VOL_ARCADE_PACK_F 10
#define GT2_VOL_ARCADE_SEQ 124
#define GT2_VOL_ARCADE_SEQ_BANK 123
#define GT2_VOL_GTMENU_SEQ 125
#define GT2_VOL_GTMENU_ARC 85
#define GT2_VOL_GTMENU_ARCHIVE 84
#define GT2_VOL_GTMENU_PAGE9 27
#define GT2_VOL_GTMENU_PAGE24 28
#define GT2_VOL_GTMENU_NEXT 29
#define GT2_VOL_GTMENU_FIRST_BANK 127
#define GT2_VOL_GTMENU_PAGE_BASE 86
#define GT2_VOL_ARCADE_PAGE6 { 18, 21, 20, 15, 16, 17, 19 }
#define GT2_VOL_ARCADE_PAGE28 { 11, 11, 11, 11, 11, 11, 11 }
#define GT2_VOL_TITLE_PAGE14 { 39, 42, 41, 36, 37, 38, 40, 0 }
#else
#define GT2_VOL_RALLY_INTRO 52
#define GT2_VOL_QUICK_MENU_FIRST_IMAGE 57
#define GT2_VOL_MENU_FONT 14
#define GT2_VOL_QUICK_MENU_SECOND_IMAGE 56
#define GT2_VOL_SOLO_BANK_A 192
#define GT2_VOL_SOLO_BANK_B 193
#define GT2_VOL_FONT_TEXTURE 194
#define GT2_VOL_PACKED_TABLES { \
    { 87, 71, 96, 95, 89 }, \
    { 103, 102, 105, 106, 104 }, \
    { 73, 72, 75, 76, 74 }, \
    { 78, 72, 75, 81, 79 }, \
    { 83, 72, 75, 86, 84 }, \
    { 91, 72, 75, 94, 92 }, \
    { 98, 72, 75, 101, 99 }, \
}
#define GT2_VOL_RACE_SOUND_BANK 237
#define GT2_VOL_HUD_PACK 38
#define GT2_VOL_RESULT_TIM 32
#define GT2_VOL_RACE_SPRITES 109
#define GT2_VOL_DEFAULT_RACE 166
#define GT2_VOL_ARCADE_LIST 33
#define GT2_VOL_ARCADE_PACK_A 23
#define GT2_VOL_ARCADE_PACK_B 13
#define GT2_VOL_ARCADE_PACK_C 24
#define GT2_VOL_ARCADE_PACK_D 12
#define GT2_VOL_ARCADE_PACK_E 34
#define GT2_VOL_ARCADE_PACK_F 14
#define GT2_VOL_ARCADE_SEQ 235
#define GT2_VOL_ARCADE_SEQ_BANK 234
#define GT2_VOL_GTMENU_SEQ 236
#define GT2_VOL_GTMENU_ARC 196
#define GT2_VOL_GTMENU_ARCHIVE 195
#define GT2_VOL_GTMENU_PAGE9 44
#define GT2_VOL_GTMENU_PAGE24 45
#define GT2_VOL_GTMENU_NEXT 46
#define GT2_VOL_GTMENU_FIRST_BANK 238
#define GT2_VOL_GTMENU_PAGE_BASE 197
#define GT2_VOL_ARCADE_PAGE6 { 28, 31, 30, 25, 26, 27, 29 }
#define GT2_VOL_ARCADE_PAGE28 { 18, 21, 20, 15, 16, 17, 19 }
#define GT2_VOL_TITLE_PAGE14 { 66, 69, 68, 63, 64, 65, 67, 0 }
#endif

#if GT2_LOCALE_US && GT2_DISC_ARCADE
#define GT2_VOL_TITLE_PAGE29 17
#define GT2_VOL_TITLE_PAGE12 47
#define GT2_VOL_TITLE_CLUT_IMAGE 37
#define GT2_VOL_TITLE_PAGE28 38
#define GT2_VOL_RALLY_INTROS { 39, 40, 39, 39, 39, 39, 39, 0 }
#define GT2_VOL_TITLE_LOAD { 31, 32, 30, 30, 30, 30, 30 }
#define GT2_VOL_TITLE_PAGE6_ARCADE { 43, 44, 43, 43, 43, 43, 43, 45, 46, 45, 45, 45, 45, 45 }
#else
#define GT2_VOL_TITLE_PAGE29 22
#define GT2_VOL_TITLE_PAGE12 62
#define GT2_VOL_TITLE_CLUT_IMAGE 47
#define GT2_VOL_TITLE_PAGE28 48
#define GT2_VOL_RALLY_INTROS { 52, 55, 54, 49, 50, 51, 53, 0 }
#define GT2_VOL_TITLE_LOAD { 36, 37, 35, 35, 35, 35, 35 }
#define GT2_VOL_TITLE_PAGE6_ARCADE { 58, 59, 58, 58, 58, 58, 58, 60, 61, 60, 60, 60, 60, 60 }
#endif

#if GT2_LOCALE_JP && GT2_DISC_ARCADE
#define GT2_VOL_GTMENU_ITEM_LIST 7
#elif GT2_LOCALE_JP
#define GT2_VOL_GTMENU_ITEM_LIST 10
#elif GT2_LOCALE_EU
#define GT2_VOL_GTMENU_ITEM_LIST 9
#else
#define GT2_VOL_GTMENU_ITEM_LIST 11
#endif

#if GT2_LOCALE_JP && GT2_DISC_GT_MODE
#define GT2_VOL_REGIONAL_CAR_TABLE 3
#elif GT2_LOCALE_EU
#define GT2_VOL_REGIONAL_CAR_TABLE 2
#else
#define GT2_VOL_REGIONAL_CAR_TABLE 1
#endif

#if GT2_LOCALE_JP && GT2_DISC_ARCADE
#define GT2_BOOT_SOUND_BANK_ID 136
#define GT2_VOL_PATH_COUNT 138
#define GT2_VOL_CARWHEEL 50
#define GT2_VOL_LICENSE_A 116
#define GT2_VOL_CAR_INFO_START 121
#define GT2_VOL_CAR_INFO_END 122
#elif GT2_LOCALE_US && GT2_DISC_ARCADE
#define GT2_BOOT_SOUND_BANK_ID 232
#define GT2_VOL_PATH_COUNT 234
#define GT2_VOL_CARWHEEL 92
#define GT2_VOL_LICENSE_A 210
#define GT2_VOL_CAR_INFO_START 213
#define GT2_VOL_CAR_INFO_END 214
#elif GT2_LOCALE_JP && GT2_DISC_GT_MODE
#define GT2_BOOT_SOUND_BANK_ID 247
#define GT2_VOL_PATH_COUNT 249
#define GT2_VOL_CARWHEEL 107
#define GT2_VOL_LICENSE_A 227
#define GT2_VOL_CAR_INFO_START 232
#define GT2_VOL_CAR_INFO_END 233
#elif GT2_LOCALE_EU
#define GT2_BOOT_SOUND_BANK_ID 247
#define GT2_VOL_PATH_COUNT 249
#define GT2_VOL_CARWHEEL 107
#define GT2_VOL_LICENSE_A 226
#define GT2_VOL_CAR_INFO_START 230
#define GT2_VOL_CAR_INFO_END 231
#else
#define GT2_BOOT_SOUND_BANK_ID 247
#define GT2_VOL_PATH_COUNT 249
#define GT2_VOL_CARWHEEL 107
#define GT2_VOL_LICENSE_A 225
#define GT2_VOL_CAR_INFO_START 228
#define GT2_VOL_CAR_INFO_END 229
#endif

#if GT2_LOCALE_US && GT2_DISC_ARCADE
#define GT2_RACE_FILE_BASE 95
#elif GT2_LOCALE_JP && GT2_DISC_ARCADE
#define GT2_RACE_FILE_BASE 53
#elif GT2_LOCALE_JP
#define GT2_RACE_FILE_BASE 164
#elif GT2_LOCALE_EU
#define GT2_RACE_FILE_BASE 137
#else
#define GT2_RACE_FILE_BASE 110
#endif

#if !GT2_HAS_LOCALIZED_CAR_TABLES
#define GT2_VOL_PATHS_CARINFO "/.carinfo",
#define GT2_VOL_PATHS_USEDCAR
#define GT2_VOL_PATHS_CARPARAM_ENG_GER
#define GT2_VOL_PATHS_CARPARAM_ITA
#define GT2_VOL_PATHS_CARPARAM_SPA_USA
#else
#define GT2_VOL_PATHS_CARINFO "/.carinfoa", "/.carinfoe", "/.carinfoj",
#define GT2_VOL_PATHS_USEDCAR "/.usedcar_jpn", "/.usedcar_usa",
#define GT2_VOL_PATHS_CARPARAM_ENG_GER \
    "/carparam/eng_arcade_data.dat.gz", \
    "/carparam/eng_gtmode_data.dat.gz", \
    "/carparam/eng_gtmode_race.dat.gz", \
    "/carparam/eng_license_data.dat.gz", \
    "/carparam/eng_unistrdb.dat.gz", \
    "/carparam/fra_arcade_data.dat.gz", \
    "/carparam/fra_gtmode_data.dat.gz", \
    "/carparam/fra_gtmode_race.dat.gz", \
    "/carparam/fra_license_data.dat.gz", \
    "/carparam/fra_unistrdb.dat.gz", \
    "/carparam/ger_arcade_data.dat.gz", \
    "/carparam/ger_gtmode_data.dat.gz", \
    "/carparam/ger_gtmode_race.dat.gz", \
    "/carparam/ger_license_data.dat.gz", \
    "/carparam/ger_unistrdb.dat.gz",
#define GT2_VOL_PATHS_CARPARAM_ITA \
    "/carparam/ita_arcade_data.dat.gz", \
    "/carparam/ita_gtmode_data.dat.gz", \
    "/carparam/ita_gtmode_race.dat.gz", \
    "/carparam/ita_license_data.dat.gz", \
    "/carparam/ita_unistrdb.dat.gz",
#define GT2_VOL_PATHS_CARPARAM_SPA_USA \
    "/carparam/spa_arcade_data.dat.gz", \
    "/carparam/spa_gtmode_data.dat.gz", \
    "/carparam/spa_gtmode_race.dat.gz", \
    "/carparam/spa_license_data.dat.gz", \
    "/carparam/spa_unistrdb.dat.gz", \
    "/carparam/usa_arcade_data.dat.gz", \
    "/carparam/usa_gtmode_data.dat.gz", \
    "/carparam/usa_gtmode_race.dat.gz", \
    "/carparam/usa_license_data.dat.gz", \
    "/carparam/usa_unistrdb.dat.gz",
#endif

#if GT2_HAS_EU_ARCADE_ASSETS
#define GT2_VOL_PATHS_GOODIES_EU \
    "/arcade/arc_goodies_fr.tim", \
    "/arcade/arc_goodies_gr.tim", \
    "/arcade/arc_goodies_it.tim",
#define GT2_VOL_PATHS_GT_CUR_EU \
    "/arcade/gt_cur_fr.tim", \
    "/arcade/gt_cur_gr.tim", \
    "/arcade/gt_cur_it.tim", \
    "/arcade/gt_cur_sp.tim", \
    "/arcade/gt_cur_uk.tim",
#else
#define GT2_VOL_PATHS_GOODIES_EU
#define GT2_VOL_PATHS_GT_CUR_EU
#endif

#if GT2_HAS_LOCALIZED_TITLE_FILES && GT2_HAS_EU_ARCADE_ASSETS
#define GT2_VOL_PATHS_GOODIES_WEST \
    "/arcade/arc_goodies_sp.tim", \
    "/arcade/arc_goodies_uk.tim", \
    "/arcade/arc_goodies_us.tim",
#define GT2_VOL_PATHS_LICENSE_WEST \
    "/arcade/license_info_sp", \
    "/arcade/license_info_uk", \
    "/arcade/license_info_us",
#elif GT2_HAS_LOCALIZED_TITLE_FILES
#define GT2_VOL_PATHS_GOODIES_WEST "/arcade/arc_goodies_us.tim",
#define GT2_VOL_PATHS_LICENSE_WEST "/arcade/license_info_us",
#else
#define GT2_VOL_PATHS_GOODIES_WEST
#define GT2_VOL_PATHS_LICENSE_WEST
#endif

#if !GT2_HAS_REGIONAL_DEMOS
#define GT2_VOL_PATHS_DEMOS "/arcade/demofile.gmr.gz",
#else
#define GT2_VOL_PATHS_DEMOS \
    "/arcade/demofile_eu.gmr.gz", \
    "/arcade/demofile_jp.gmr.gz", \
    "/arcade/demofile_us.gmr.gz",
#endif

#if GT2_HAS_LANGUAGE_SPRITES && GT2_HAS_EU_ARCADE_ASSETS
#define GT2_VOL_PATHS_LANG_SEL \
    "/arcade/l-sel.tim.gz", \
    "/arcade/langsel.tim.gz", \
    "/arcade/license_info_fr", \
    "/arcade/license_info_gr", \
    "/arcade/license_info_it",
#elif GT2_HAS_LANGUAGE_SPRITES
#define GT2_VOL_PATHS_LANG_SEL \
    "/arcade/l-sel.tim.gz", \
    "/arcade/langsel.tim.gz",
#else
#define GT2_VOL_PATHS_LANG_SEL
#endif

#if !GT2_HAS_LOCALIZED_TITLE_FILES
#define GT2_VOL_PATHS_TITLE_TIM \
    "/arcade/title_arcade.tim.gz", \
    "/arcade/title_gtmode.tim.gz",
#else
#define GT2_VOL_PATHS_TITLE_TIM \
    "/arcade/title_arcade_jp.tim.gz", \
    "/arcade/title_arcade_us.tim.gz", \
    "/arcade/title_gtmode_jp.tim.gz", \
    "/arcade/title_gtmode_us.tim.gz",
#endif

#if !GT2_HAS_LOCALIZED_DIRT_FILES
#define GT2_VOL_PATHS_DIRT \
    "/dirt/ia_nn_dirt_2.dgf", "/dirt/ia_nn_dirt_3.dgf", "/dirt/ia_no_name_dirt.dgf", \
    "/dirt/ia_no_name_dirt_rev.dgf", "/dirt/ia_pikes.dgf", "/dirt/ia_pikes_rev.dgf", \
    "/dirt/ia_tahiti_d_new.dgf", "/dirt/ia_tahiti_d_new_rev.dgf", "/dirt/ia_tahiti_test7.dgf", \
    "/dirt/ib_nn_dirt_2.dgf", "/dirt/ib_nn_dirt_3.dgf", "/dirt/ib_no_name_dirt.dgf", \
    "/dirt/ib_no_name_dirt_rev.dgf", "/dirt/ib_pikes.dgf", "/dirt/ib_pikes_rev.dgf", \
    "/dirt/ib_tahiti_d_new.dgf", "/dirt/ib_tahiti_d_new_rev.dgf", "/dirt/ib_tahiti_test7.dgf", \
    "/dirt/ic_nn_dirt_2.dgf", "/dirt/ic_nn_dirt_3.dgf", "/dirt/ic_no_name_dirt.dgf", \
    "/dirt/ic_no_name_dirt_rev.dgf", "/dirt/ic_pikes.dgf", "/dirt/ic_pikes_rev.dgf", \
    "/dirt/ic_tahiti_d_new.dgf", "/dirt/ic_tahiti_d_new_rev.dgf", "/dirt/ic_tahiti_test7.dgf",
#else
#define GT2_VOL_PATHS_DIRT \
    "/dirt/aa_nn_dirt_2", "/dirt/aa_nn_dirt_3", "/dirt/aa_no_name_dirt", \
    "/dirt/aa_no_name_dirt_rev", "/dirt/aa_pikes", "/dirt/aa_pikes_rev", \
    "/dirt/aa_tahiti_d_new", "/dirt/aa_tahiti_d_new_rev", "/dirt/aa_tahiti_test7", \
    "/dirt/ab_nn_dirt_2", "/dirt/ab_nn_dirt_3", "/dirt/ab_no_name_dirt", \
    "/dirt/ab_no_name_dirt_rev", "/dirt/ab_pikes", "/dirt/ab_pikes_rev", \
    "/dirt/ab_tahiti_d_new", "/dirt/ab_tahiti_d_new_rev", "/dirt/ab_tahiti_test7", \
    "/dirt/ac_nn_dirt_2", "/dirt/ac_nn_dirt_3", "/dirt/ac_no_name_dirt", \
    "/dirt/ac_no_name_dirt_rev", "/dirt/ac_pikes", "/dirt/ac_pikes_rev", \
    "/dirt/ac_tahiti_d_new", "/dirt/ac_tahiti_d_new_rev", "/dirt/ac_tahiti_test7", \
    "/dirt/ea_nn_dirt_2", "/dirt/ea_nn_dirt_3", "/dirt/ea_no_name_dirt", \
    "/dirt/ea_no_name_dirt_rev", "/dirt/ea_pikes", "/dirt/ea_pikes_rev", \
    "/dirt/ea_tahiti_d_new", "/dirt/ea_tahiti_d_new_rev", "/dirt/ea_tahiti_test7", \
    "/dirt/eb_nn_dirt_2", "/dirt/eb_nn_dirt_3", "/dirt/eb_no_name_dirt", \
    "/dirt/eb_no_name_dirt_rev", "/dirt/eb_pikes", "/dirt/eb_pikes_rev", \
    "/dirt/eb_tahiti_d_new", "/dirt/eb_tahiti_d_new_rev", "/dirt/eb_tahiti_test7", \
    "/dirt/ec_nn_dirt_2", "/dirt/ec_nn_dirt_3", "/dirt/ec_no_name_dirt", \
    "/dirt/ec_no_name_dirt_rev", "/dirt/ec_pikes", "/dirt/ec_pikes_rev", \
    "/dirt/ec_tahiti_d_new", "/dirt/ec_tahiti_d_new_rev", "/dirt/ec_tahiti_test7", \
    "/dirt/ia_nn_dirt_2", "/dirt/ia_nn_dirt_3", "/dirt/ia_no_name_dirt", \
    "/dirt/ia_no_name_dirt_rev", "/dirt/ia_pikes", "/dirt/ia_pikes_rev", \
    "/dirt/ia_tahiti_d_new", "/dirt/ia_tahiti_d_new_rev", "/dirt/ia_tahiti_test7", \
    "/dirt/ib_nn_dirt_2", "/dirt/ib_nn_dirt_3", "/dirt/ib_no_name_dirt", \
    "/dirt/ib_no_name_dirt_rev", "/dirt/ib_pikes", "/dirt/ib_pikes_rev", \
    "/dirt/ib_tahiti_d_new", "/dirt/ib_tahiti_d_new_rev", "/dirt/ib_tahiti_test7", \
    "/dirt/ic_nn_dirt_2", "/dirt/ic_nn_dirt_3", "/dirt/ic_no_name_dirt", \
    "/dirt/ic_no_name_dirt_rev", "/dirt/ic_pikes", "/dirt/ic_pikes_rev", \
    "/dirt/ic_tahiti_d_new", "/dirt/ic_tahiti_d_new_rev", "/dirt/ic_tahiti_test7",
#endif

#endif /* GT2_VOLUME_IDS_H */
