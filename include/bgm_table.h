#ifndef BGM_TABLE_H
#define BGM_TABLE_H

#ifdef __cplusplus
extern "C" {
#endif

struct BgmTrack {
    const char *name;
    int start;
    int end;
};

extern struct BgmTrack g_music_data_table[];
void cd_stream_set_track_table(struct BgmTrack *table, int base);
int cd_stream_get_track_key(int index);
int cd_stream_play_track(int index, int loop);
unsigned int cd_stream_get_track_duration_seconds(int index);
void cd_stream_reset(void);
int cd_stream_cmd(int command);

#ifdef __cplusplus
}
#endif

#endif
