#include "psx_thunks.h"
#include "boot/resident_boot_common.h"
#include "gt2_config.h"
#include "gt2_volume_ids.h"
#include "cd/cd_stream_seek.h"
#include "cd/load_gtzip_tim.h"
#include "cd/volume_directory.h"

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

void resident_read_volume_data(void *dest, unsigned int sector, unsigned int size);
void resident_inflate_volume_data(void *dest, unsigned int sector, unsigned int size);

/* Sector arguments are widened in place before falling into the byte-offset reader. */
PSX_ENTRY_resident_read_volume_data();

int volume_read_at_offset(void *dest, unsigned int byte_offset, unsigned int size)
{
    unsigned int sector = g_volume_base_lba + ((int)byte_offset >> 11);
    return cd_stream_seek_bytes((int)dest, (sector << 11) | (byte_offset & 0x7ff), size);
}

/* Sector arguments are widened in place before falling into the gzip reader. */
PSX_ENTRY_resident_inflate_volume_data();

int volume_inflate_at_offset(void *dest, unsigned int byte_offset, unsigned int size)
{
    unsigned int sector = g_volume_base_lba + ((int)byte_offset >> 11);
    return InflateCdStream(dest, (sector << 11) | (byte_offset & 0x7ff), size);
}

static void volume_dispatch_entry_read(int index, void *read_context, void (*read_callback)(void *, unsigned int, unsigned int))
{
    unsigned int offset = g_volume_directory.offsets[index];
    unsigned int end = g_volume_directory.offsets[index + 1];
    read_callback(read_context, offset >> 11, (end & ~2047U) - offset);
}

void volume_read_file(unsigned int file_id, void *dest)
{
    volume_read_entry(g_volume_file_indices[file_id], dest);
}

void volume_inflate_file(unsigned int file_id, void *dest)
{
    volume_inflate_entry(g_volume_file_indices[file_id], dest);
}

void volume_read_entry(int index, void *dest)
{
    volume_dispatch_entry_read(index, dest, resident_read_volume_data);
}

void volume_inflate_entry(int index, void *dest)
{
    volume_dispatch_entry_read(index, dest, resident_inflate_volume_data);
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
