#ifndef RUNTIME_HOOKS_H
#define RUNTIME_HOOKS_H

#include "card_manager.h"

extern unsigned short g_texture_glyph_clut[16];

int irq_critical_lock(int restore);
unsigned int GetRuntimeTicks(void);
void cd_stream_wait_command7(void);
int check_stack_heap_gap(void);
void ConfigureCdStreamWindow(unsigned char *window, int sectors, int first, int last);
void gpu_wait_command_ready(void);
void ot_set_draw_area_and_offset(unsigned long *ot, void *arg2);
short *matrix3x3_shift_right(short *dst, short *src, int shift);
int card_resolve_sector(void *slot, int index);
int card_register_bad_sector(unsigned int *base, unsigned int value);
void card_validate_directory_and_rebuild_free_list(void *arg1);
unsigned char *card_find_directory_entry(void *slot, const char *name);
void *card_get_file_block_chain(void *slot, const char *name, signed char *chain);
void card_reset_directory(struct CardSlotState *input);
void *card_allocate_file_chain(void *arg1, int count);
void card_clear_directory_entry(unsigned char *entry);
void card_decode_directory_sector(unsigned char *entry, int index, unsigned int *buf);
void card_encode_directory_sector(unsigned char *entry, void *buf);
void text_set_page(unsigned int arg1);


int frame_timer_read(void);
#endif
