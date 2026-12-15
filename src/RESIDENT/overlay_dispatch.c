/*
 * Overlay loader and setjmp/longjmp trampoline between RESIDENT and overlays
 * 0..5 (OVL0_RACE, OVL1_TITLE, OVL2_ARCADE, OVL3_CARPREP, OVL4_GTMENU, OVL5_MOVIE).
 */
#include "gt2_config.h"
#include "gt2_race_config.h"
#include "overlay_dispatch.h"
#include "sound_driver.h"
#include <setjmp.h>
#include <libapi.h>

/* Default overlay entry addresses indexed by overlay id 0..5. */
static unsigned int s_overlay_default_entries[6] = {
    0x80012254,
    GT2_TITLE_ENTRY,
    GT2_ARCADE_ENTRY,
    0x80012c00,
    0x80013628,
    GT2_MOVIE_ENTRY,
};

void overlay_switch_to_entry(int, int, ...);
static jmp_buf s_overlay_dispatch_context;
static int s_overlay_entry_args[4];
typedef void (*OverlayEntry)(int, int, int, int);
void overlay_dispatch_entry(void)
{
    OverlayEntry entry = (OverlayEntry)setjmp(s_overlay_dispatch_context);
    if (entry)
        entry(s_overlay_entry_args[0], s_overlay_entry_args[1], s_overlay_entry_args[2], s_overlay_entry_args[3]);
}

void overlay_switch_to_default_entry(int mode)
{
    overlay_switch_to_entry(mode, s_overlay_default_entries[mode], 0, 0, 0, 0);
}

struct OverlayRecord { unsigned offset, size; };
struct OverlayArchive { int header[2]; char *base; struct OverlayRecord entries[6]; };
struct OverlayArchive g_overlay_archive_table;
extern char boot_load_gt2_overlay[], _edata[];
unsigned g_overlay_archive_sector;
extern unsigned g_overlay_archive_size;
void spu_wait_for_voice_silence(void);
void cd_stream_seek_sector(char *, unsigned, unsigned);
void load_overlay_with_callback(const char *src, char *dest);
void overlay_clear_edata_to_fbss(void);
void overlay_switch_to_entry(int mode, int entry, ...)
{
    extern void overlay_load_by_index(int);
    int *args = __builtin_next_arg(entry);
    s_overlay_entry_args[0] = *args++;
    s_overlay_entry_args[1] = *args++;
    s_overlay_entry_args[2] = *args++;
    s_overlay_entry_args[3] = *args++;
    overlay_load_by_index(mode);
    longjmp(s_overlay_dispatch_context, entry);
}

__asm__(".text\n"
        ".align 2\n"
        "overlay_load_by_index:\n"
        "move $5, $4\n"
        "la $4, g_overlay_archive_table\n");
static void overlay_load_by_index(struct OverlayArchive *, int) __asm__(".L_overlay_load_by_index_body");
static void overlay_load_by_index(struct OverlayArchive *archive, int index)
{
    struct OverlayRecord *record, *entry;
    spu_wait_for_voice_silence();
    call_voice_stop_all();
    record = &archive->entries[index];
    entry = record;
    if (archive->base)
        load_overlay_with_callback(archive->base + record->offset, boot_load_gt2_overlay);
    else {
        cd_stream_seek_sector(_edata, g_overlay_archive_sector, g_overlay_archive_size);
        load_overlay_with_callback(_edata + entry->offset, boot_load_gt2_overlay);
    }
    FlushCache();
    overlay_clear_edata_to_fbss();
}
