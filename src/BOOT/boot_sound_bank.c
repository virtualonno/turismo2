#include "boot/boot_startup.h"
#include "gt2_volume_ids.h"
#include "boot_internal.h"

void boot_init_sound_bank(void)
{
    init_sequence_buffer((struct SequenceBufferEntry *)g_panned_sound_data, g_panned_sound_sequence_buffer, 512);
    load_sequence_buffer_file(g_panned_sound_data, GT2_BOOT_SOUND_BANK_ID, 0, 1);
}
