#include "gt2_config.h"
#include "gt2_boot_config.h"
#include "boot/boot_logo_images.h"
#include "render/view_buffers.h"

#if GT2_LOCALE_EU
static char boot_notice_eu[] = {
#include "content/boot_notice_eu.inc"
};
#else
static char boot_notice[] = {
#include "content/boot_notice.inc"
};
#endif

#if GT2_LOCALE_JP
static char boot_logo_scei[] = {
#include "content/boot_logo_scei.inc"
};
static char boot_logo_pdi[] = {
#include "content/boot_logo_pdi.inc"
};
#elif GT2_LOCALE_US
static char boot_logo_scea[] = {
#include "content/boot_logo_scea.inc"
};
#else
static char boot_logo_scee[] = {
#include "content/boot_logo_scee.inc"
};
#endif

struct BootImage boot_images[] = {
    GT2_BOOT_IMAGES_INIT,
    { 0, 0, 0, 0 }
};

ViewRect boot_logo_framebuffer_rect = { 0, 0, 640, 512 };
short boot_logo_clut_rect[4] = { 768, 511, 256, 1 };
short boot_logo_texture_rect[4] = { 640, 0, 160, 511 };
