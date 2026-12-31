#ifndef RUNTIME_HOOKS_H
#define RUNTIME_HOOKS_H

#include <sys/types.h>
#include <libgte.h>
#include <libgpu.h>
#include "card/card_manager.h"

struct CardDirEntry;

extern unsigned short g_texture_glyph_clut[16];

int irq_critical_lock(int restore);
unsigned int GetRuntimeTicks(void);
void cd_stream_wait_command7(void);
int check_stack_heap_gap(void);
void ConfigureCdStreamWindow(unsigned char *window, int sectors, int first, int last);
void gpu_wait_command_ready(void);
void ot_set_draw_area_and_offset(unsigned long *ot, const RECT *drawRect);
short *matrix3x3_shift_right(short *dst, short *src, int shift);
int card_resolve_sector(struct CardSlotState *slot, int index);
int card_register_bad_sector(unsigned int *base, unsigned int value);
void card_validate_directory_and_rebuild_free_list(struct CardSlotState *slotData);
unsigned char *card_find_directory_entry(struct CardSlotState *slot, const char *name);
struct CardDirEntry *card_get_file_block_chain(struct CardSlotState *slot, const char *name, signed char *chain);
void card_reset_directory(struct CardSlotState *input);
struct CardDirEntry *card_allocate_file_chain(struct CardSlotState *slotData, int count);
void card_clear_directory_entry(unsigned char *entry);
void card_decode_directory_sector(unsigned char *entry, int index, unsigned int *buf);
void card_encode_directory_sector(unsigned char *entry, unsigned int *buf);
void text_set_page(unsigned int arg1);


int frame_timer_read(void);

extern short g_atan2_octant_base_angles[8];
extern signed char g_atan2_octant_masks[8];
extern short *matrix3x3_shift_left(short *dst, short *src, int shift);
extern int vec3_dot_svector(int *v, short *s);

#endif
