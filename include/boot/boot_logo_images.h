#ifndef BOOT_LOGO_IMAGES_H
#define BOOT_LOGO_IMAGES_H

struct BootImage {
    const char *data;
    unsigned short duration;
    unsigned char fade_out;
    unsigned char shift;
};

#ifdef __cplusplus
extern "C" {
#endif

void boot_show_logo_sequence(void);

#ifdef __cplusplus
}
#endif

#endif
