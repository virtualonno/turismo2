#ifndef RACE_ENTRIES_H
#define RACE_ENTRIES_H

struct RaceViewValues {
    int words[3];
};

struct RaceViewState {
    int word;
    struct RaceViewValues values;
};

struct RaceEntry {
    char unknown[24];
    unsigned char flag;
    char pad[391];
    struct InputStream *stream;
    signed char replay_record_index;
    char reserved_after_replay_record[3];
    int value;
    char gap[2444 - 428];
    struct RaceViewState view_state;
    char tail[2556 - 2460];
    unsigned int field_9fc;
    char tail2[2880 - 2560];
};
struct RaceEntries {
    int header;
    struct RaceEntry entries[6];
    char pad[17672 - 4 - 6 * sizeof(struct RaceEntry)];
    void *sorted;
    char gap[23846 - 17676];
    short field;
    char tail[10];
    unsigned char enabled;
    unsigned char pad_5d34[0x11d703 - 0x5d34];
};
extern struct RaceEntries g_race_context;

#endif
