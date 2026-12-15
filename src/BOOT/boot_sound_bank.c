#include "boot_sound_bank.h"
#include "gt2_volume_ids.h"

extern unsigned char g_panned_sound_data[];
extern unsigned char g_panned_sound_sequence_buffer[];
extern void init_sequence_buffer(void *, void *, int);
extern void load_sequence_buffer_file(void *, int, int, int);

void boot_init_sound_bank(void)
{
    init_sequence_buffer(g_panned_sound_data, g_panned_sound_sequence_buffer, 512);
    load_sequence_buffer_file(g_panned_sound_data, GT2_BOOT_SOUND_BANK_ID, 0, 1);
}
