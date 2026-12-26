#ifndef BOOT_STARTUP_H
#define BOOT_STARTUP_H

#include "boot_entry.h"
#include "boot_logo_images.h"
#include "view_buffers.h"

#ifdef __cplusplus
extern "C" {
#endif

extern struct BootEntry g_boot_volume_work_entries[];
extern struct BootImage boot_images[];
extern ViewRect boot_logo_framebuffer_rect;
extern short boot_logo_clut_rect[], boot_logo_texture_rect[];
void load_overlay_with_callback(const char *src, char *dest);
void *upload_tim_to_vram(void *, void *, void *);
int processTextureRect(void *, unsigned short *, int);
void disp_init(void);
void sound_init(void);
void sound_set_rate(int rate);
void seq_driver_init(void);
void seq_set_rate(int tick_rate);
unsigned int spu_set_reverb_mode(int, ...);
void spu_set_reverb_enable(int on);
void install_sound_vsync_hook(void);
int cd_stream_init_driver(void);
void pad_ports_start(void);
void card_manager_init(void);
void boot_load_volume_directory(void);
void boot_load_global_overlay(void);
void boot_init_resources_and_game_state(void);
void spu_set_reverb_volume(int left, int right);

#ifdef __cplusplus
}
#endif

#endif
