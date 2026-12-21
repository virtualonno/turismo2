#ifndef RACE_ENTRIES_H
#define RACE_ENTRIES_H

struct RaceViewValues {
    int words[3];
};

struct RaceViewState {
    int word;
    struct RaceViewValues values;
};

struct RaceSimulationCarEntry;

struct RaceEntry {
    unsigned char _unk_0x00[24];
    unsigned char flag;
    unsigned char _unk_0x19[1];
    unsigned short countdown_total;
    unsigned short countdown_current;
    unsigned short music;
    unsigned char _unk_0x20[384];
    struct InputStream *stream;
    signed char replay_record_index;
    signed char replay_index_delta;
    unsigned char _unk_0x1a6[2];
    int value;
    unsigned char _unk_0x1ac[2444 - 428];
    struct RaceViewState view_state;
    unsigned char _unk_0x99c[2880 - 2460];
};
struct RaceEntries {
    int header;
    struct RaceEntry entries[6];
    unsigned char _unk_0x4384[17672 - 4 - 6 * sizeof(struct RaceEntry)];
    struct RaceSimulationCarEntry *sorted;
    unsigned char fade_pool_bytes[23846 - 17676];
    short field;
    unsigned char _unk_0x5d28[4];
    int doppler_reference_speed;
    unsigned char course_id;
    unsigned char car_count;
    unsigned char enabled;
    unsigned char _unk_0x5d33[0x11d703 - 0x5d34];
};
extern struct RaceEntries g_race_context;

#endif
