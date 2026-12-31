#include "boot/boot_disc_index.h"
#include "boot/boot_startup.h"
#include "psx_intrinsics.h"
#include "runtime/heap_block.h"
#include "boot_internal.h"

struct FilePos {
    unsigned sector;
    unsigned size;
};

struct Overlay {
    struct FilePos pos;
    char *data;
    char header[48];
};

static inline void open_file(struct FilePos *pos, char *name)
{
    struct BootIsoDirRecord *record = boot_find_disc_file_record(name);
    unsigned extent;

    PSX_READ_U32_UNALIGNED_OFF_V(extent, record, 5, 2, *record);
    pos->sector = extent - g_volume_base_lba;
    pos->size = record->size;
}

/* Loads the GT2 overlay during boot. */
void boot_load_gt2_overlay(struct Overlay *overlay)
{
    struct BootIsoDirRecord *record = boot_find_disc_file_record("gt2.ovl");
    unsigned extent;
    unsigned sector;

    PSX_READ_U32_UNALIGNED_OFF_V(extent, record, 5, 2, *record);
    overlay->pos.sector = extent - g_volume_base_lba;
    PSX_READ_U32_UNALIGNED_OFF(overlay->pos.size, record, 13, 10, *record);
    sector = g_volume_base_lba + overlay->pos.sector;
    g_overlay_archive_sector = sector;
    g_overlay_archive_size = overlay->pos.size;
    overlay->data = heap_alloc_best_fit(overlay->pos.size);
    if (!overlay->data)
        cd_stream_seek_sector(overlay->header, sector, 48);
    else
        cd_stream_seek_sector(overlay->data, sector, overlay->pos.size);
    if (overlay->data)
        crt_memcpy(overlay->header, overlay->data, 48);
}

void boot_load_global_overlay(void)
{
    boot_load_gt2_overlay((struct Overlay *)&g_overlay_archive_table);
}
