#ifndef BOOT_STARTUP_H
#define BOOT_STARTUP_H

#include "boot/boot_entry.h"
#include "boot/boot_logo_images.h"
#include "render/view_buffers.h"
#include "render/resident_render_api.h"
#include <sys/types.h>
#include <libgte.h>
#include <libgpu.h>

#ifdef __cplusplus
extern "C" {
#endif

extern struct BootEntry g_boot_volume_work_entries[0xc0000 / sizeof(struct BootEntry)];
extern struct BootImage boot_images[];
extern ViewRect boot_logo_framebuffer_rect;
extern short boot_logo_clut_rect[], boot_logo_texture_rect[];

void load_overlay_with_callback(const char *src, char *dest);
struct TimBlock *upload_tim_to_vram(struct TimHeader *, RECT *, RECT *);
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
void boot_init_car_info_count(void);
void boot_clear_vram(void);
int boot_parse_decimal_prefix(char *s);
int boot_set_iso_current_directory(unsigned char *ctx, char *path);
int boot_init_iso_root_directory(unsigned char *ctx);
void boot_init_sound_bank(void);
void boot_clear_state_and_set_range(void);
unsigned int boot_pack_wheel_filename_key(char *s);
void boot_resource_init_noop(void);
void boot_build_case_insensitive_char_map(void);
void boot_set_default_byte_to_96(void);
void boot_reset_indexed_state(void);
void boot_build_archive_path_indices(void);

#ifdef __cplusplus
}
#endif

#endif
