#ifndef RACE_GAME_STATE_H
#define RACE_GAME_STATE_H

struct RaceRecordGroup {
    short record_flag;
    unsigned char pad_02[252];
    short index;
    unsigned char records[4][4348];
    unsigned char pad_44f0[40];
};

struct RaceEventState {
    unsigned char pad_00[140];
    unsigned char event_param_a;
    unsigned char event_param_b;
    unsigned char event_param_c;
    unsigned char pad_8f;

#ifdef __cplusplus
    void set(int a, int b, int c)
    {
        event_param_a = a;
        event_param_b = b;
        event_param_c = c;
    }
#endif
};

struct RaceSessionSeed {
    unsigned char bytes[8];
};

struct RaceSessionCar {
    int body;
    int color;
    int paint[7];
    unsigned short wheel;
    unsigned char pad_26[102];
    unsigned char active;
    unsigned char field_8d;
    unsigned char field_8e;
    unsigned char field_8f;
    unsigned char pad_90[64];
};

struct RaceSessionConfig {
    struct RaceSessionSeed seed;
    unsigned char frame_interval;
    unsigned char mode_dispatch;
    unsigned char race_type;
    unsigned char car_maker;
    unsigned char car_number;
    unsigned char has_countdown;
    unsigned char field_0e;
    unsigned char field_0f;
    unsigned char pad_10[52];
    char car_name[22];
    unsigned char car_count;
    unsigned char pad_5b;
    struct RaceSessionCar car;
    struct RaceEventState event;
    unsigned char pad_1bc[960];
    short field_57c;
    unsigned char pad_57e[2];
    signed char field_580;
    unsigned char pad_581;
    short garage_slot_a;
    short garage_slot_b;
    short field_586;
    unsigned int flags;

#ifdef __cplusplus
    int get_race_type() { return race_type; }
    RaceSessionCar *get_car(int i) { return &car + i; }
    void set_countdown(int v) { has_countdown = v; }
    void set_car_count(int v) { car_count = v; }
    void set_field_0f(int v) { field_0f = v; }
#endif
};

struct RaceSeriesGrid {
    short index;
    short count;
    int course[6];
    short field_1c[6];
    signed char names[6][16];
    unsigned char field_88[6];
    unsigned char points[6];
};

struct RaceGarageEntry {
    unsigned char pad_00[2];
    short field_02;
    unsigned char pad_04[152];
    unsigned short flags;
    unsigned char pad_9e[6];
};

struct RaceGaragePage {
    struct RaceGarageEntry entries[100];
    unsigned char pad_4010[24];
};

struct RaceGameState {
    unsigned char language_id;
    struct RaceSessionSeed seed;
    unsigned char reserved_options_tail[0xaf];
    unsigned char career[0x3bbc];
    struct RaceGaragePage pages[2];
    unsigned char pad_bcc4[0x2b8];
    struct RaceSessionConfig config;
    unsigned char pad_c508[0xc];
    struct RaceSeriesGrid grid;
    struct RaceRecordGroup records_1p;
    struct RaceRecordGroup records_2p;
    short player_car_dirt_q12;
    unsigned char carSettings;

#ifdef __cplusplus
    RaceSessionConfig *get_config() { return &config; }
    RaceEventState *get_event_state() { return &config.event; }
    short *get_record_flag_1p() { return &records_1p.record_flag; }
    short *get_record_flag_2p() { return &records_2p.record_flag; }
#endif
};

extern struct RaceGameState g_game_state;

#endif
