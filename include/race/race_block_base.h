#ifndef RACE_BLOCK_BASE_H
#define RACE_BLOCK_BASE_H

#include "game_state.h"
#include "race/race.h"

struct RaceBlockBase {
    unsigned char useSpacedText;
    RaceTag tag;
    unsigned char race_options_tail;
    unsigned char player_controllers[2][82];
    unsigned char replay_info_level;
    unsigned char camera_position;
    unsigned char chase_view_type;
    unsigned char show_course_map;
    unsigned char view_angle;
    unsigned char music_volume;
    unsigned char sfx_volume;
    unsigned char default_race_type;
    unsigned char options_align[2];
    unsigned char career[352];
    unsigned char course_records[128][36];
    unsigned char license_records[6][10][164];
    unsigned char machine_tests[3][164];
    short first;
    short first_reserved;
    GarageEntry first_entries[100];
    int first_credits;
    short first_selected;
    char first_car_flags;
    char first_player_name[13];
    short second;
    short second_reserved;
    GarageEntry second_entries[100];
    int second_credits;
    short second_selected;
    char second_car_flags;
    char second_player_name[13];
    char selection[8];
};

#endif