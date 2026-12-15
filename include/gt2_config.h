#ifndef GT2_CONFIG_H
#define GT2_CONFIG_H

/*
 * Gran Turismo 2 build capability configuration.
 *
 * Raw region, video-standard, and disc-role defines are translated once here
 * into orthogonal 0/1 capability macros tested with `#if` in source files.
 */

/* Video standard */
#if defined(REGION_PAL) || defined(VERSION_EU)
#define GT2_VIDEO_PAL 1
#define GT2_VIDEO_NTSC 0
#else
#define GT2_VIDEO_PAL 0
#define GT2_VIDEO_NTSC 1
#endif

/* Territory / localization */
#if defined(VERSION_JP)
#define GT2_LOCALE_JP 1
#define GT2_LOCALE_US 0
#define GT2_LOCALE_EU 0
#define GT2_LOCALE_WEST 0
#elif defined(VERSION_EU)
#define GT2_LOCALE_JP 0
#define GT2_LOCALE_US 0
#define GT2_LOCALE_EU 1
#define GT2_LOCALE_WEST 1
#else
#define GT2_LOCALE_JP 0
#define GT2_LOCALE_US 1
#define GT2_LOCALE_EU 0
#define GT2_LOCALE_WEST 1
#endif

/* Disc role */
#if defined(DISC_ARCADE)
#define GT2_DISC_ARCADE 1
#define GT2_DISC_GT_MODE 0
#else
#define GT2_DISC_ARCADE 0
#define GT2_DISC_GT_MODE 1
#endif

/* Display units, currency and media conventions */
#define GT2_POWER_UNIT_PS GT2_LOCALE_JP
#define GT2_POWER_UNIT_HP GT2_LOCALE_WEST
#define GT2_WEIGHT_UNIT_LBS GT2_LOCALE_US
#define GT2_TORQUE_UNIT_LBFT GT2_LOCALE_US
#define GT2_CREDITS_SCALE_YEN GT2_LOCALE_JP
#define GT2_HAS_GTMENU_LANGUAGE_TIM GT2_LOCALE_EU
#define GT2_HAS_SECOND_ENDING (!GT2_LOCALE_EU)
#define GT2_CD_DOUBLE_SPEED GT2_LOCALE_JP

/* The first volume has four-column car file sets, raw license files and
 * a single set of title images. Later volumes index assets by language. */
#if GT2_LOCALE_JP && GT2_DISC_ARCADE
#define GT2_HAS_COMPACT_MENU_TEXT 1
#define GT2_HAS_EMBEDDED_RACE_LABELS 1
#define GT2_HAS_TINY_FONT 1
#define GT2_HAS_AMPERSAND_AND_PLUS 0
#define GT2_HAS_LOCALIZED_CAR_TABLES 0
#define GT2_COMPRESSED_LICENSE_FILES 0
#define GT2_HAS_LOCALIZED_DIRT_FILES 0
#define GT2_HAS_LOCALIZED_RALLY_INTRO 0
#define GT2_HAS_LOCALIZED_TITLE_FILES 0
#define GT2_HAS_REGIONAL_DEMOS 0
#define GT2_HAS_LANGUAGE_SPRITES 0
#define GT2_HAS_LICENSE_INSTRUCTION_TEXT 0
#define GT2_HAS_SINGLE_ROUND_TITLE 0
#define GT2_HAS_RECORD_LIST_CAPTION 0
#else
#define GT2_HAS_COMPACT_MENU_TEXT 0
#define GT2_HAS_EMBEDDED_RACE_LABELS 0
#define GT2_HAS_TINY_FONT 0
#define GT2_HAS_AMPERSAND_AND_PLUS 1
#define GT2_HAS_LOCALIZED_CAR_TABLES 1
#define GT2_COMPRESSED_LICENSE_FILES 1
#define GT2_HAS_LOCALIZED_DIRT_FILES 1
#define GT2_HAS_LOCALIZED_RALLY_INTRO 1
#define GT2_HAS_LOCALIZED_TITLE_FILES 1
#define GT2_HAS_REGIONAL_DEMOS 1
#define GT2_HAS_LANGUAGE_SPRITES 1
#define GT2_HAS_LICENSE_INSTRUCTION_TEXT 1
#define GT2_HAS_SINGLE_ROUND_TITLE 1
#define GT2_HAS_RECORD_LIST_CAPTION 1
#endif

/* Changes after SCPS-10116. The pad state gains a connection byte at
 * offset 3; the fourth arcade car buffer moves from .bss to .data. */
#if GT2_LOCALE_JP && GT2_DISC_ARCADE
#define GT2_HAS_RACE_TIME_SCALE 1
#define GT2_LOCK_RECORD_OPTIONS 1
#define GT2_QUIRK_CAR_BUFFERS_IN_BSS 1
#define GT2_PAD_TRACKS_CONNECTION 0
#define GT2_HAS_ROSTER_VARIANT 0
#define GT2_RESET_DRIVING_MODE_UNCONDITIONALLY 0
#define GT2_RECORD_BEFORE_START_RESET 0
#define GT2_GARAGE_ONLY_TIRE_UPDATE 0
#define GT2_EXPAND_GEAR_SLIDER_LIMITS 0
#define GT2_MARK_COPIED_REPLAY 0
#define GT2_ABORT_SCAN_ON_CARD_SWAP 0
#define GT2_SPU_DMA_FLUSH_BLOCK 0
#else
#define GT2_HAS_RACE_TIME_SCALE 0
#define GT2_LOCK_RECORD_OPTIONS 0
#define GT2_QUIRK_CAR_BUFFERS_IN_BSS 0
#define GT2_PAD_TRACKS_CONNECTION 1
#define GT2_HAS_ROSTER_VARIANT 1
#define GT2_RESET_DRIVING_MODE_UNCONDITIONALLY 1
#define GT2_RECORD_BEFORE_START_RESET 1
#define GT2_GARAGE_ONLY_TIRE_UPDATE 1
#define GT2_EXPAND_GEAR_SLIDER_LIMITS 1
#define GT2_MARK_COPIED_REPLAY 1
#define GT2_ABORT_SCAN_ON_CARD_SWAP 1
#define GT2_SPU_DMA_FLUSH_BLOCK 1
#endif

/* The wide menu bank has 816-byte arcade records. SCUS-94455 binds
 * the cursor as title_draw_cursor and emits the timer draw stub beside
 * title_choice5_root_update, not in the standalone C unit. */
#if GT2_LOCALE_US && GT2_DISC_ARCADE
#define GT2_HAS_WIDE_MENU_TEXT 1
#define GT2_QUIRK_TITLE_CURSOR_BINDING 1
#define GT2_QUIRK_TIMER_DRAW_IN_PAGE 1
#define GT2_MAP_LANGUAGE_SELECTION 0
#else
#define GT2_HAS_WIDE_MENU_TEXT 0
#define GT2_QUIRK_TITLE_CURSOR_BINDING 0
#define GT2_QUIRK_TIMER_DRAW_IN_PAGE 0
#define GT2_MAP_LANGUAGE_SELECTION 1
#endif

/* The late December discs cap ranking lists at eight entries and
 * ship the extra European arcade images (including on NTSC GT Mode). */
#if GT2_DISC_GT_MODE || GT2_VIDEO_PAL
#define GT2_BOUNDED_RANKING_SLOTS 1
#define GT2_MUTE_GHOST_CAR 1
#define GT2_HAS_EU_ARCADE_ASSETS 1
#define GT2_CLAMP_LOGO_HEIGHT 1
#define GT2_SMALL_SAVE_STATUS_FONT 1
#define GT2_INLINE_TITLE_RECORD_LOAD 0
#else
#define GT2_BOUNDED_RANKING_SLOTS 0
#define GT2_MUTE_GHOST_CAR 0
#define GT2_HAS_EU_ARCADE_ASSETS 0
#define GT2_CLAMP_LOGO_HEIGHT 0
#define GT2_SMALL_SAVE_STATUS_FONT 0
#define GT2_INLINE_TITLE_RECORD_LOAD 1
#endif

/* SCPS-10117 also excludes the n/o car-logo suffixes and checks
 * the other car when there is no recorded best time. */
#if GT2_LOCALE_JP && GT2_DISC_GT_MODE
#define GT2_FILTER_LOGO_SUFFIX_NO 1
#define GT2_CHECK_EMPTY_BEST_LAP 1
#else
#define GT2_FILTER_LOGO_SUFFIX_NO 0
#define GT2_CHECK_EMPTY_BEST_LAP 0
#endif

#define GT2_FILTER_LOGO_SUFFIX_PQ (GT2_LOCALE_US || GT2_FILTER_LOGO_SUFFIX_NO)

#endif /* GT2_CONFIG_H */
