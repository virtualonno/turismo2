#ifndef RACE_GAME_STATE_H
#define RACE_GAME_STATE_H

#include "gtmenu/gtmenu_hooks.h"

struct RaceRecordGroup {
    short record_flag;
    unsigned char header_table[252];
    short index;
    unsigned char records[4][4348];
    unsigned char group_tail[40];
};

struct RaceEventState {
    unsigned char entry_prefix[140];
    unsigned char event_param_a;
    unsigned char event_param_b;
    unsigned char event_param_c;
    unsigned char event_flags;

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
    unsigned char header;
    unsigned char arcade_single_car_damage;
    unsigned char arcade_single_laps;
    unsigned char battle_tire_damage;
    unsigned char battle_car_damage;
    unsigned char battle_laps;
    signed char battle_handicap_start;
    signed char battle_slow_car_boost;
};

struct RaceSessionCar {
    int body;
    int color;
    int paint[7];
    unsigned short wheel;
    unsigned short part_fields[44];
    CarPartSettingValues derived;
    unsigned short saved_final_drive;
    unsigned short saved_front_tire;
    unsigned short saved_rear_tire;
    unsigned short record_tail;
    unsigned char active;
    unsigned char grid_slot;
    unsigned char driver_mode;
    unsigned char init_option;
    char driver_name[64];
};

struct RaceSessionConfig {
    struct RaceSessionSeed seed;
    unsigned char frame_interval;
    unsigned char mode_dispatch;
    unsigned char race_type;
    unsigned char car_maker;
    unsigned char car_number;
    unsigned char has_countdown;
    unsigned char race_submode;
    unsigned char lap_count;
    char course_name[52];
    char car_name[20];
    unsigned short initial_dirt_q12;
    unsigned char car_count;
    struct RaceSessionCar car;
    struct RaceEventState event;
    char second_car_name[64];
    struct RaceSessionCar extra_cars[4];
    char record_car_name[64];
    short event_index;
    unsigned char arcade_course_options[2];
    signed char is_gtw_event;
    short garage_slot_a;
    short garage_slot_b;
    short power_limit;
    unsigned int flags;

#ifdef __cplusplus
    int get_race_type() { return race_type; }
    RaceSessionCar *get_car(int i) { return &car + i; }
    void set_countdown(int v) { has_countdown = v; }
    void set_car_count(int v) { car_count = v; }
    void set_lap_count(int v) { lap_count = v; }
#endif
};

struct RaceSeriesGrid {
    short index;
    short count;
    int course[6];
    short laps[6];
    signed char names[6][16];
    unsigned char round_points[6];
    unsigned char points[6];
};

struct RaceGarageEntry {
    unsigned char pad_00[2];
    short dirt_q12;
    unsigned char pad_04[152];
    unsigned short flags;
    unsigned char pad_9e[6];
};

struct RaceGaragePage {
    struct RaceGarageEntry entries[100];
    unsigned char pad_4010[24];
};

struct RacePlayerControllerOptions {
    unsigned char bindings[4][11];
    unsigned char vibration_disabled;
    unsigned char aux_bindings[17];
    unsigned char analog_calibration[20];
};

struct RaceGameState {
    unsigned char language_id;
    struct RaceSessionSeed seed;
    unsigned char race_options_tail;
    struct RacePlayerControllerOptions player_controllers[2];
    unsigned char replay_info_level;
    unsigned char camera_position;
    unsigned char chase_view_type;
    unsigned char show_course_map;
    unsigned char view_angle;
    unsigned char music_volume;
    unsigned char sfx_volume;
    unsigned char default_race_type;
    unsigned char options_align[2];
    unsigned char career[0x3bbc];
    struct RaceGaragePage pages[2];
    unsigned char selection[8];
    GTMenuEventPrizes event_prizes;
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

#ifdef __cplusplus
extern "C" {
#endif
extern struct RaceGameState g_game_state;
#ifdef __cplusplus
}
#endif

#endif
