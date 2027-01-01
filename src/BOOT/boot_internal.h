#ifndef BOOT_INTERNAL_H
#define BOOT_INTERNAL_H

#include "gt2_config.h"
#include "gt2_volume_ids.h"
#include "race/race.h"
#include "game_state.h"
#include "boot/boot_course_table.h"
#include "boot/boot_iso_record.h"
#include "boot/boot_volume_key.h"
#include "title/title_bytes.h"


struct BootCalibrationData {
    char bytes[20];
};

struct BootPlayerOptionLayout {
    struct TitleBytes bindings[4];
    unsigned char binding_reserved[18];
    struct BootCalibrationData settings;
};

struct BootOverlayTransitionState {
    char a, b, c;
    unsigned char transition_reserved[5];
    int value;
    short index, count;
    char flag;
};

struct PadPorts;
struct OverlayArchive;
struct VolumeKey;

extern unsigned short g_archive_file_offset_indices[];
extern char *g_archive_paths[];
extern int g_car_info_entry_count __attribute__((section(".sbss")));
extern int g_five_character_decode_table[16];
extern unsigned char g_car_code_ascii_lookup[96];
extern unsigned short g_course_map_base_file_index;
extern unsigned short g_course_map_entry_count;
extern unsigned int g_asset_file_codes[];
extern struct BootCourseTable g_course_table;
extern GameState g_game_state;
extern struct TitleBytes g_title_default_bindings_kind0;
extern struct TitleBytes g_title_default_bindings_kind1;
extern struct TitleBytes g_title_default_bindings_kind2;
extern struct TitleBytes g_title_default_bindings_kind3;
extern struct BootCalibrationData pad_default_level_calibration;
extern int g_race_tick_offset;
extern struct PadPorts g_pad_ports_state;
extern unsigned g_volume_base_lba;
extern unsigned g_overlay_archive_sector;
extern unsigned g_overlay_archive_size;
extern struct OverlayArchive g_overlay_archive_table;
extern unsigned char g_boot_default_byte __attribute__((section(".sbss"), aligned(4)));
extern unsigned char g_overlay_transition_state[32];
extern unsigned char g_panned_sound_data[];
extern unsigned char g_panned_sound_sequence_buffer[];
extern RaceOpts g_race_options;
extern short pad_axis_ranges[4];
extern struct VolumeKey g_volume_range_table[];
extern unsigned int g_sorted_entry_codes[];
extern short g_wheel_key_table_count __attribute__((section(".sbss")));
extern short g_sorted_lookup_values[];
extern short g_engine_id_table_count __attribute__((section(".sbss")));

struct VolumeDirectory {
    char signature[8];
    unsigned short offset_count;
    unsigned short entry_count;
    unsigned int reserved;
    unsigned int offsets[(GT2_VOLUME_DIRECTORY_SIZE - 16) / 4];
};
extern struct VolumeDirectory g_volume_directory;

unsigned int compute_name_key(const unsigned char *s);
void volume_read_file(unsigned int file_id, void *destination);
void spu_init_hardware(void);
void gpu_reset(void);
char *crt_strcat(char *dest, const char *src);
void cd_stream_seek_sector(char *dst, unsigned sector, unsigned size);
unsigned int crt_memcpy(void *dst, const void *src, unsigned int size);
struct SequenceBufferEntry;
void init_sequence_buffer(struct SequenceBufferEntry *entry, unsigned int data_addr, unsigned int remaining_bytes);
unsigned int load_sequence_buffer_file(unsigned int *entry, unsigned int file_key, unsigned int stream_mode, unsigned int mode);
unsigned int encode_five_character_code(const char *s);
unsigned int *volume_find_pair_by_key(unsigned int key);
void resident_read_volume_data(void *dst, unsigned int offset, unsigned int size);

#endif
