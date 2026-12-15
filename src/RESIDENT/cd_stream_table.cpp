#include "resident_boot_common.h"
#include "gt2_config.h"
struct TableEntry {
    int key;
    int start_sector_offset;
    int end_sector_offset;
};

TableEntry *g_cd_stream_track_table = 0;
int g_cd_stream_base_sector = 0;

extern "C" void cd_stream_set_track_table(TableEntry *table, int base)
{
    g_cd_stream_track_table = table;
    g_cd_stream_base_sector = base;
}

int cd_stream_get_track_key(int index)
{
    return g_cd_stream_track_table[index].key;
}

struct StreamCtl {
    unsigned char loop;
    unsigned char mode;
    unsigned char kind;
    unsigned char track;
};

struct StreamRequest {
    unsigned char pad0[0x18];
    short volume;
    unsigned char pad1a[6];
    StreamCtl ctl;
    int start;
    int end;
    int pos;
};

struct StreamDriver;
extern struct StreamDriver g_cd_stream_state;

extern "C" {
void cd_stream_reset();
int cd_stream_cmd(int);
}

extern "C" int cd_stream_play_track(int index, int loop)
{
    int base = g_cd_stream_base_sector;
    TableEntry *entry;
    StreamRequest *req;
    StreamCtl *ctl;
    int start;
    int end;
    int level;
    long long scaled;

    if (base == 0)
        return 0;
    entry = &g_cd_stream_track_table[index];
    start = entry->start_sector_offset + base;
    end = entry->end_sector_offset + base;
    cd_stream_reset();
#if GT2_LOCALE_JP
    unsigned char mode = 192;
#else
    unsigned char mode = 64;
#endif
    unsigned kind = 1;
    level = ((int)(g_race_block_base)[0xB3] << 15) / 255;
    req = (StreamRequest *)&g_cd_stream_state;
    scaled = (long long)level * 2252;
    req->ctl.mode = mode;
    ctl = &req->ctl;
    ctl->kind = kind;
    ctl->track = (unsigned char)index + kind;
    req->start = start;
    req->end = end;
    req->ctl.loop = loop != 0;
    req->pos = 0;
    req->volume = scaled >> 12;
    return cd_stream_cmd(5);
}

unsigned int cd_stream_get_track_duration_seconds(int index)
{
    TableEntry *entry = &g_cd_stream_track_table[index];
    int start = entry->start_sector_offset;
    unsigned int count = (unsigned int)(entry->end_sector_offset - start + 74) / 75;
#if GT2_LOCALE_JP
    count = (count + 1) / 2;
#endif
    return count;
}
