#ifndef GT2_BOOT_CONFIG_H
#define GT2_BOOT_CONFIG_H

#include "gt2_config.h"

#if GT2_LOCALE_JP
#define GT2_DEFAULT_OPTION_REGION 0
#define GT2_DEFAULT_OPTION_179 192
#elif GT2_LOCALE_EU
#define GT2_DEFAULT_OPTION_REGION 2
#define GT2_DEFAULT_OPTION_179 240
#else
#define GT2_DEFAULT_OPTION_REGION 1
#define GT2_DEFAULT_OPTION_179 240
#endif

#if GT2_LOCALE_JP && GT2_DISC_ARCADE
#define GT2_DEFAULT_OPTION_5 1
#else
#define GT2_DEFAULT_OPTION_5 0
#endif

#if GT2_LOCALE_JP
#define GT2_BOOT_IMAGES_INIT \
    { boot_notice,    152, 1, 1 }, \
    { boot_logo_scei, 152, 1, 0 }, \
    { boot_logo_pdi,  152, GT2_DISC_GT_MODE, 0 }
#elif GT2_LOCALE_US
#define GT2_BOOT_IMAGES_INIT \
    { boot_logo_scea, 152, 1, 0 }, \
    { boot_notice,    152, GT2_DISC_GT_MODE, 1 }
#else
#define GT2_BOOT_IMAGES_INIT \
    { boot_logo_scee, 152, 1, 0 }, \
    { boot_notice_eu, 152, GT2_DISC_GT_MODE, 1 }
#endif

#endif /* GT2_BOOT_CONFIG_H */
