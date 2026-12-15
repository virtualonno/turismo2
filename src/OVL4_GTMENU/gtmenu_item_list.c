#include "gt2_config.h"
#include "gt2_volume_ids.h"
#include <memory.h>
#include "gtmenu_music.h"
#include "gtmenu_state_accessor.h"
#include "gtmenu_storage.h"
#include "sound_driver.h"

struct MenuSequence {
    char *buffer;
    char pad4[8];
    struct GtosSequence seq;
    struct SeqBank *bank;
    unsigned char playing;
    char pad_2b9[3];
};

void volume_read_file(int index, void *data);

static void gtmenu_stop_sequence_if_playing(struct MenuSequence *seq);

void init_sequence_buffer(struct MenuSequence *seq, char *buffer, int size);

unsigned short *GTMenuGetItemCountPtr(unsigned int table, int index);

extern unsigned int g_gtmenu_car_list_table_buffer[GTMENU_ITEM_BUFFER_WORDS];

struct MenuFile {
    int unk0;
    int unk4;
    int offsets[1];
};

struct MenuItem {
    int id;
    int data;
};

void volume_read_file_alt(int index, char *buffer);
int is_car_available_in_current_region(int id);

/* Selects a file section using number modulo 60. Compacts each of the 39 car lists in place, preserving the order of retained entries and updating its count. */
void gtmenu_load_and_filter_car_lists(unsigned int section_number, char *buffer)
{
    struct MenuFile *file = (struct MenuFile *)buffer;
    unsigned int car_list_table;
    int list_index;
    unsigned int section_index = section_number % 60;

    int file_index = GT2_VOL_GTMENU_ITEM_LIST;

    volume_read_file_alt(file_index, buffer);
    bcopy(buffer + file->offsets[section_index], (char *)&g_gtmenu_car_list_table_buffer, file->offsets[section_index + 1] - file->offsets[section_index]);
    car_list_table = GTMenuGetItemTable();
    for (list_index = 0;; list_index++) {
        struct MenuItem *entries;
        unsigned short *count;
        int retained_count;
        int entry_index;

        if (list_index >= 39)
            break;
        entries = (struct MenuItem *)GTMenuGetItemTableEntry(car_list_table, list_index);
        count = GTMenuGetItemCountPtr(car_list_table, list_index);
        retained_count = 0;
        for (entry_index = 0; entry_index < *count; entry_index++) {
            if (is_car_available_in_current_region(entries[entry_index].id)) {
                if (entry_index != retained_count)
                    entries[retained_count] = entries[entry_index];
                retained_count++;
            }
        }
        *count = retained_count;
    }
}

void gtmenu_get_car_list(int list_index, unsigned int *out_count, unsigned int *out_entries)
{
    unsigned int car_list_table = GTMenuGetItemTable();

    *out_count = *GTMenuGetItemCountPtr(car_list_table, list_index);
    *out_entries = GTMenuGetItemTableEntry(car_list_table, list_index);
}

static void gtmenu_init_sequence(struct MenuSequence *seq, char *buffer, int size)
{
    memset(seq, 0, sizeof(*seq));
    init_sequence_buffer(seq, buffer, size);
}

void gtmenu_stop_sequence(struct MenuSequence *seq)
{
    gtmenu_stop_sequence_if_playing(seq);
}

int load_sequence_buffer_file(struct MenuSequence *seq, int index, int arg, int mode);

static void gtmenu_load_sequence_buffer(struct MenuSequence *seq, int file_index)
{
    int loaded_size = load_sequence_buffer_file(seq, file_index, 0, 1);
    seq->bank = (struct SeqBank *)(seq->buffer + ((loaded_size + 3) & ~3));
}

static void gtmenu_load_sequence_bank(struct MenuSequence *seq, int bank_file_index)
{
    volume_read_file(bank_file_index, seq->bank);
    seq_bank_relocate(seq->bank);
}

extern unsigned char sequence_master_volume_setting;

static void gtmenu_play_sequence_entry(struct MenuSequence *seq, int entry_index)
{
    gtmenu_stop_sequence_if_playing(seq);
    seq_set_master_volume((sequence_master_volume_setting << 14) / 255);
    seq_open(&seq->seq, &seq->bank->entries[entry_index], seq->buffer);
    seq_play(&seq->seq);
    seq->playing = 1;
}

static void gtmenu_stop_sequence_if_playing(struct MenuSequence *seq)
{
    if (seq->playing)
        seq_stop(&seq->seq);
    seq->playing = 0;
}

static int s_gtmenu_music_index = -1;
struct MenuSequence g_gtmenu_music_sequence GTMENU_BSS;
char g_gtmenu_music_sequence_buffer[30720] GTMENU_BSS8;
extern int sound_buffer_state;

void spu_wait_for_voice_silence(void);
int set_sound_buffer_state(int value);

unsigned int gtmenu_init_music(void)
{
    int seq_file = GT2_VOL_GTMENU_SEQ;
    int saved_state = sound_buffer_state;

    spu_wait_for_voice_silence();
    gtmenu_init_sequence(&g_gtmenu_music_sequence, g_gtmenu_music_sequence_buffer, 30720);
    gtmenu_load_sequence_buffer(&g_gtmenu_music_sequence, seq_file);
    return set_sound_buffer_state(saved_state);
}

static int s_gtmenu_music_bank_files[9] = {
    GT2_VOL_GTMENU_FIRST_BANK,     GT2_VOL_GTMENU_FIRST_BANK + 1, GT2_VOL_GTMENU_FIRST_BANK + 2,
    GT2_VOL_GTMENU_FIRST_BANK + 3, GT2_VOL_GTMENU_FIRST_BANK + 4, GT2_VOL_GTMENU_FIRST_BANK + 5,
    GT2_VOL_GTMENU_FIRST_BANK + 6, GT2_VOL_GTMENU_FIRST_BANK + 7, GT2_VOL_GTMENU_FIRST_BANK + 8
};

void gtmenu_select_music(int music_index)
{
    if (s_gtmenu_music_index != music_index) {
        s_gtmenu_music_index = music_index;
        gtmenu_load_sequence_bank(&g_gtmenu_music_sequence, s_gtmenu_music_bank_files[music_index]);
        gtmenu_play_sequence_entry(&g_gtmenu_music_sequence, 0);
    }
}

void gtmenu_stop_music(void)
{
    s_gtmenu_music_index = -1;
    gtmenu_stop_sequence_if_playing(&g_gtmenu_music_sequence);
}
