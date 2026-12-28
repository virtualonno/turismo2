#include "bgm_table.h"
#include "volume_directory.h"
#include "gt2_config.h"
#include "boot_iso_reader.h"
#include "boot_iso_root_directory.h"
#include "boot_iso_path.h"
#include "boot_iso_current_directory.h"
#include "boot_disc_index.h"
#include "psx_intrinsics.h"

static struct IsoReader iso_reader;

struct BootIsoDirRecord *boot_find_disc_file_record(char *path)
{
    return boot_resolve_iso_path((unsigned char *)&iso_reader, path);
}

void boot_init_disc_file_index(const char *path)
{
    struct BootIsoDirRecord *record;

    boot_init_iso_root_directory((unsigned char *)&iso_reader);
    boot_set_iso_current_directory((unsigned char *)&iso_reader, (char *)path);

    record = boot_resolve_iso_path((unsigned char *)&iso_reader, "gt2.vol");
    {
        unsigned *dest = &g_volume_base_lba;
        PSX_READ_U32_UNALIGNED_OFF(*dest, record, 5, 2, *record);
    }

    record = boot_resolve_iso_path((unsigned char *)&iso_reader, "music.dat");
    if (record)
        cd_stream_set_track_table(g_music_data_table, record->extent);
    else
        cd_stream_set_track_table(g_music_data_table, 0);

    record = boot_resolve_iso_path((unsigned char *)&iso_reader, "stream.dat");
    if (record) {
        int *dest = &g_movie_base_lba;
        PSX_READ_U32_UNALIGNED_OFF(*dest, record, 5, 2, *record);
    }
}
