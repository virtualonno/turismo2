#include "audio/bgm_table.h"
#include "cd/cd_stream.h"
#include "boot/resident_boot_common.h"
#include "gt2_config.h"
#include "gt2_timing.h"

static struct BgmTrack *g_cd_stream_track_table = 0;
static int g_cd_stream_base_sector = 0;

void cd_stream_set_track_table(struct BgmTrack *table, int base)
{
    g_cd_stream_track_table = table;
    g_cd_stream_base_sector = base;
}

int cd_stream_get_track_key(int index)
{
    return (int)g_cd_stream_track_table[index].name;
}

struct StreamCtl {
    unsigned char loop;
    unsigned char mode;
    unsigned char kind;
    unsigned char track;
};

struct StreamRequest {
    unsigned char request_header[0x18];
    short volume;
    unsigned char volume_reserved[6];
    struct StreamCtl ctl;
    int start;
    int end;
    int pos;
};

int cd_stream_play_track(int index, int loop)
{
    int base = g_cd_stream_base_sector;
    struct BgmTrack *entry;
    struct StreamRequest *req;
    struct StreamCtl *ctl;
    int start;
    int end;
    int level;
    long long scaled;
    unsigned char mode;
    unsigned kind;

    if (base == 0)
        return 0;
    entry = &g_cd_stream_track_table[index];
    start = entry->start + base;
    end = entry->end + base;
    cd_stream_reset();
    mode = GT2_CD_TRACK_MODE;
    kind = 1;
    level = ((int)(g_race_block_base)[0xB3] << 15) / 255;
    req = (struct StreamRequest *)&g_cd_stream_state;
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
    struct BgmTrack *entry = &g_cd_stream_track_table[index];
    int start = entry->start;
    unsigned int count = (unsigned int)(entry->end - start + 74) / 75;
#if GT2_CD_DOUBLE_SPEED
    count = (count + 1) / 2;
#endif
    return count;
}
