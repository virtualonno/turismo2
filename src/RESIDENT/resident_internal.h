#ifndef RESIDENT_INTERNAL_H
#define RESIDENT_INTERNAL_H

#include "level_range.h"
#include "vector_copy.h"

struct LevelCalibration {
    char header[8];
    struct LevelRange range[3];
};

struct TrackName {
    char *name;
};

struct KeyboardLayoutWords {
    int w[5];
};

struct KeyboardGaugeWords {
    int w[7];
};

struct KeyboardListWords {
    int w[13];
};

struct VsyncList;
struct VsyncHook;
struct StreamDriver;

extern unsigned char pad_analog_button_bit_map[32];
extern struct LevelCalibration pad_level_calibrations[2];

extern unsigned char cd_bcd_to_binary_table[];
extern unsigned char cd_binary_to_bcd_table[];
extern unsigned int cd_stream_ring_sector_callback(unsigned int sector);
extern unsigned char *cd_stream_wait_for_sector(void);
extern void cd_stream_pop_sector(void);
extern void cd_stream_reset_ring(void);

extern unsigned long *g_prim_buf_ptr;
extern unsigned int *g_prim_buf_end;
extern short gt_sin_tbl[];
extern char _edata[];
extern char _fbss[];

extern unsigned short *get_course_entry(int course_id);
extern unsigned int card_sector_checksum(const unsigned int *words);
extern unsigned long *allocGradientQuad(unsigned long *ot);
extern unsigned long *gpu_alloc_draw_mode(unsigned long *ot, int mode);
extern unsigned long *gpu_alloc_flat_line_vertices(unsigned long *ot, unsigned long rgb);
extern unsigned long *gpu_alloc_flat_quad(unsigned long *ot, unsigned long rgb);
extern void *gpu_alloc_flat_triangle(void *ot, long color);
extern unsigned int menu_interpolate_color(const unsigned char *start, const unsigned char *end, int step, int total);
extern void vsync_list_add(void *list, void *hook);

extern int crt_sprintf_gtos_alias(char *dst, const char *fmt, ...);
extern void drawSpacedTextCentered(void *font, char *s, int x, int y, int spacing);
extern int drawTextWithFixedWidthDigits(void *font, char *s, int x, int y, int spacing, int offset, int mode);
extern int measureTextWithFixedWidthDigits(void *font, char *s, int spacing, int mode);
extern int measureSpacedText(void *font, char *s, int spacing);
extern void drawFontGlyph(void *font, int c, int x, int y);
extern void initKeyText(void *text, int style);
extern void applyFontStyle(void *destination, void *source);
extern void play_menu_sfx(int index);

extern void menu_reset_meter_slots(void *meter);
extern void level_meter_update(void *meter, int remaining);
extern void level_meter_draw(void *meter, void *ot);
extern void menu_draw_transition_gauge(void *gauge, unsigned long *draw, int x, int top);
extern int menu_get_gauge_transition_level(void *gauge);
extern void startMenuListOpen(void *state);
extern void initMenuList(void *state, int (*callback)(int, void *, int), int arg);
extern int handleMenuListInput(void *list, unsigned int *input);
extern void menu_advance_gauge_transition(void *p);
extern void setMenuListCursor(void *state, int index);
extern void draw_ui_list(void *list, unsigned long *ot);

extern unsigned int card_has_replay_file(void *unused, int port);
extern unsigned char *card_find_dir_entry(int port, const char *name);
extern unsigned int card_begin_file_transfer(int command, int port, void *name, void *buffer, int offset, int size, void *arg);

extern void process_gear_ratio_bounds(void *spec, unsigned short *lo, unsigned short *hi, unsigned short *out);
extern void SetupModelClipParameters(unsigned int context, unsigned int scale, unsigned int precision, unsigned int shift);

extern const unsigned char g_empty_menu_text[];

#ifndef RESIDENT_MENU_HANDLERS_BSS_OWNER
extern char g_single_car_replay_loaded __attribute__((section(".bss")));
extern Vec3 g_screen_transition_third_vec __attribute__((section(".bss"), aligned(8)));
#endif

#endif
