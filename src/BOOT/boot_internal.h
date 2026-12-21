#ifndef BOOT_INTERNAL_H
#define BOOT_INTERNAL_H

#include "gt2_config.h"
#include "gt2_volume_ids.h"
#include "game_state.h"

struct BootCourseTableHeader {
    unsigned char _unk_0x00[6];
    unsigned short count;
};

struct BootControllerBinding {
    char bytes[11];
};

struct BootCalibrationData {
    char bytes[20];
};

struct BootPlayerOptionLayout {
    struct BootControllerBinding bindings[4];
    unsigned char _unk_0x2c[18];
    struct BootCalibrationData settings;
};

struct BootOverlayTransitionState {
    char a, b, c;
    unsigned char _unk_0x03[5];
    int value;
    short index, count;
    char flag;
};

struct BootIsoDirRecord {
    unsigned char length, attrLength;
    unsigned int extent;
    unsigned char _unk_0x06[19];
    unsigned char flags;
} __attribute__((packed));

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
extern struct BootCourseTableHeader g_course_table;
extern GameState g_game_state;
extern struct BootControllerBinding g_title_default_bindings_kind0;
extern struct BootControllerBinding g_title_default_bindings_kind1;
extern struct BootControllerBinding g_title_default_bindings_kind2;
extern struct BootControllerBinding g_title_default_bindings_kind3;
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
extern unsigned char g_race_options[64];
extern short pad_axis_ranges[4];
extern struct VolumeKey g_volume_range_table[];
extern unsigned int g_sorted_entry_codes[];
extern short g_wheel_key_table_count __attribute__((section(".sbss")));
extern short g_sorted_lookup_values[];
extern short g_engine_id_table_count __attribute__((section(".sbss")));

unsigned int compute_name_key(const unsigned char *s);
void volume_read_file(unsigned int file_id, void *destination);
void spu_init_hardware(void);
void gpu_reset(void);
char *crt_strcat(char *dest, const char *src);
void cd_stream_seek_sector(char *dst, unsigned sector, unsigned size);
unsigned int crt_memcpy(void *dst, const void *src, unsigned int size);
void init_sequence_buffer(void *state, void *buf, int size);
void load_sequence_buffer_file(void *state, int id, int a, int b);
unsigned int encode_five_character_code(const char *s);
struct VolumeKey *volume_find_pair_by_key(unsigned int key);
void resident_read_volume_data(void *dst, unsigned int offset, unsigned int size);

#endif
