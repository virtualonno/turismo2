#include "resident_boot_common.h"
#include "gt2_config.h"
#include "gt2_volume_ids.h"
#include "cd_stream_seek.h"
#include "load_gtzip_tim.h"
#include "volume_directory.h"

#define VOLUME_DIRECTORY_SIZE GT2_VOLUME_DIRECTORY_SIZE

struct VolumeDirectory {
    char signature[8];
    unsigned short offset_count;
    unsigned short entry_count;
    unsigned int reserved;
    unsigned int offsets[(VOLUME_DIRECTORY_SIZE - 16) / 4];
};

struct VolumeDirectory g_volume_directory;


unsigned int volume_file_sector(int id)
{
    return volume_entry_sector(g_volume_file_indices[id]);
}

unsigned int volume_entry_sector(int index)
{
    return g_volume_directory.offsets[index] >> 11;
}

#define VOLUME_DIRECTORY_SIZE GT2_VOLUME_DIRECTORY_SIZE
unsigned int get_asset_pack_size(int id)
{
    return volume_entry_size(g_volume_file_indices[id]);
}

unsigned int volume_entry_size(int index)
{
    unsigned int offset = g_volume_directory.offsets[index];
    unsigned int end = g_volume_directory.offsets[index + 1];
    return (end & ~2047U) - offset;
}

extern unsigned int g_volume_base_lba;
void resident_read_volume_data(void *arg1, unsigned int arg2, unsigned int arg3);
void resident_inflate_volume_data(void *arg1, unsigned int arg2, unsigned int arg3);

__asm__(
    ".text\n"
    ".align 2\n"
    ".globl resident_read_volume_data\n"
    "resident_read_volume_data:\n"
    "\tsll $5, $5, 11\n"
);

int volume_read_at_offset(int file, int offset, int mode)
{
    unsigned int sector = g_volume_base_lba + (offset >> 11);
    return cd_stream_seek_bytes(file, (sector << 11) | (offset & 0x7ff), mode);
}

__asm__(
    ".text\n"
    ".align 2\n"
    ".globl resident_inflate_volume_data\n"
    "resident_inflate_volume_data:\n"
    "\tsll $5, $5, 11\n"
);

int volume_read_at_offset_alt(unsigned char *dest, int offset, unsigned int size)
{
    unsigned int sector = g_volume_base_lba + (offset >> 11);
    return InflateCdStream(dest, (sector << 11) | (offset & 0x7ff), size);
}

static void volume_dispatch_entry_read(int index, void *read_context, void (*read_callback)(void *, unsigned int, unsigned int))
{
    unsigned int offset = g_volume_directory.offsets[index];
    unsigned int end = g_volume_directory.offsets[index + 1];
    read_callback(read_context, offset >> 11, (end & ~2047U) - offset);
}

void volume_read_file(unsigned int file_id, unsigned int destination)
{
    extern void volume_read_entry(int, void *);
    volume_read_entry(g_volume_file_indices[file_id], (void *)destination);
}

void volume_read_file_alt(unsigned int file_id, unsigned int destination)
{
    extern void volume_read_entry_alt(int, void *);
    volume_read_entry_alt(g_volume_file_indices[file_id], (void *)destination);
}

void volume_read_entry(int index, void *destination)
{
    volume_dispatch_entry_read(index, destination, resident_read_volume_data);
}

void volume_read_entry_alt(int index, void *destination)
{
    volume_dispatch_entry_read(index, destination, resident_inflate_volume_data);
}

short g_volume_range_table_count;
unsigned int *volume_find_pair_by_key(unsigned int key)
{
    unsigned int (*table)[2] = g_volume_range_table;
    int lo = 0, hi = g_volume_range_table_count;
    for (;;) {
        int mid = (lo + hi) >> 1;
        if (key == table[mid][0]) return table[mid];
        if (lo >= hi) return 0;
        if (table[mid][0] < key) lo = mid + 1;
        else hi = mid;
    }
}
