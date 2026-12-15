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

/* Canonical edition / feature subsets */
#if GT2_LOCALE_JP && GT2_DISC_ARCADE
#define GT2_EARLY_JP_ARCADE_LAYOUT 1
#else
#define GT2_EARLY_JP_ARCADE_LAYOUT 0
#endif

#if GT2_LOCALE_JP && GT2_DISC_GT_MODE
#define GT2_JP_GT_MODE 1
#else
#define GT2_JP_GT_MODE 0
#endif

#if GT2_LOCALE_US && GT2_DISC_ARCADE
#define GT2_US_ARCADE 1
#else
#define GT2_US_ARCADE 0
#endif

#if GT2_LOCALE_US && GT2_DISC_GT_MODE
#define GT2_US_GT_MODE 1
#else
#define GT2_US_GT_MODE 0
#endif

#if GT2_VIDEO_PAL && GT2_DISC_ARCADE
#define GT2_PAL_ARCADE 1
#else
#define GT2_PAL_ARCADE 0
#endif

#if GT2_VIDEO_PAL && GT2_DISC_GT_MODE
#define GT2_PAL_GT_MODE 1
#else
#define GT2_PAL_GT_MODE 0
#endif

#if GT2_DISC_ARCADE && GT2_VIDEO_NTSC
#define GT2_NTSC_ARCADE 1
#else
#define GT2_NTSC_ARCADE 0
#endif

#if GT2_DISC_GT_MODE || GT2_VIDEO_PAL
#define GT2_EXTENDED_EVENT_SET 1
#else
#define GT2_EXTENDED_EVENT_SET 0
#endif

#if !GT2_EARLY_JP_ARCADE_LAYOUT
#define GT2_STANDARD_LAYOUT 1
#else
#define GT2_STANDARD_LAYOUT 0
#endif

#if !GT2_US_GT_MODE
#define GT2_NON_US_GT_MODE 1
#else
#define GT2_NON_US_GT_MODE 0
#endif

/* Display unit and currency conventions */
#define GT2_POWER_UNIT_PS GT2_LOCALE_JP
#define GT2_POWER_UNIT_HP GT2_LOCALE_WEST
#define GT2_WEIGHT_UNIT_LBS GT2_LOCALE_US
#define GT2_TORQUE_UNIT_LBFT GT2_LOCALE_US
#define GT2_CREDITS_SCALE_YEN GT2_LOCALE_JP

#endif /* GT2_CONFIG_H */
