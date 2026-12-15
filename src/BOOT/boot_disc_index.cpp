#include "gt2_config.h"

extern "C" {
#include "boot_iso_reader.h"
#include "boot_iso_root_directory.h"
#include "boot_iso_path.h"
#include "boot_iso_current_directory.h"
#include "boot_disc_index.h"
}

static struct IsoReader iso_reader;

void *boot_find_disc_file_record(char *path)
{
    return boot_resolve_iso_path((unsigned char *)&iso_reader, path);
}

extern unsigned g_volume_base_lba, g_movie_base_lba;
extern struct TableEntry g_music_data_table[];
extern "C" void cd_stream_set_track_table(struct TableEntry *, int);

void boot_init_disc_file_index(const char *path)
{
    struct Record {
        unsigned char length, attrLength;
        unsigned int extent;
    } __attribute__((packed));
    struct Record *record;

    boot_init_iso_root_directory((unsigned char *)&iso_reader);
    boot_set_iso_current_directory((unsigned char *)&iso_reader, (char *)path);

    record = (Record *)boot_resolve_iso_path((unsigned char *)&iso_reader, "gt2.vol");
    {
        unsigned *dest = &g_volume_base_lba;
        unsigned extent;
        __asm__ ("lwl %0,5(%1)" : "=r"(extent) : "r"(record), "m"(*record));
        __asm__ ("lwr %0,2(%1)" : "=r"(*dest) : "r"(record), "m"(*record), "0"(extent));
    }

    record = (Record *)boot_resolve_iso_path((unsigned char *)&iso_reader, "music.dat");
    if (record)
        cd_stream_set_track_table(g_music_data_table, record->extent);
    else
        cd_stream_set_track_table(g_music_data_table, 0);

    record = (Record *)boot_resolve_iso_path((unsigned char *)&iso_reader, "stream.dat");
    if (record) {
        unsigned *dest = &g_movie_base_lba;
        unsigned extent;
        __asm__ ("lwl %0,5(%1)" : "=r"(extent) : "r"(record), "m"(*record));
        __asm__ ("lwr %0,2(%1)" : "=r"(*dest) : "r"(record), "m"(*record), "0"(extent));
    }
}
