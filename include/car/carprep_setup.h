#ifndef CARPREP_SETUP_H
#define CARPREP_SETUP_H

#include "car/car_prep_entry.h"
#include "race/race.h"

struct PackedTableDirectory;
struct StrideTable;
struct TableDirectory;

struct ModelListEntry {
    unsigned char model_list_entry_state[4];
    void *model;
};

typedef struct ModelList {
    int count;
    union ModelListData {
        unsigned int entry[1];
        struct ModelListEntry entries[1];
    } data;
} ModelList;

typedef struct {
    unsigned short name_id;
    unsigned short desc_id;
    unsigned short event_header[6];
    unsigned short opponent_car_ids[26];
    RaceOpts opts;
    unsigned short prize_table[8];
    unsigned short title_id;
} RaceDef;

typedef struct {
    RaceTag tag;
    unsigned char kind[4];
    unsigned char b12, b13, b14, b15;
    char name[52];
    char title[20];
    short initial_dirt_q12;
    unsigned char count;
    CarPrepEntry entries[6];
    char record_car_name[64];
    short event_index;
    unsigned char arcade_course_options[2];
    unsigned char is_gtw_event;
    short garage_slot_a, garage_slot_b, power_limit;
    unsigned int flags;
} RaceSetup;

typedef struct {
    char row, column, mode;
    short level, first, second;
    int garage_id, car_id;
    char channel;
    short color;
    char car_flag;
    CarRecord record;
    short slot_first[2];
    short slot_second[2];
    int slot_ids[2];
    char slot_channels[2];
    short slot_colors[2];
    char slot_flag[2];
    char course_name[256];
    int course;
    short option;
    CarRecord slot_records[2];
    int active;
    int force_parts;
    int course_image;
} CarPrepState;

typedef struct {
    RaceTag tag;
    unsigned char kind[4];
    unsigned char b12, b13, b14, b15;
    char name[52];
    char title[20];
    short initial_dirt_q12;
    unsigned char count;
    CarPrepEntry entries[6];
    char record_car_name[64];
    short event_index;
    unsigned char arcade_course_options[2];
    unsigned char is_gtw_event;
    short garage_slot_a, garage_slot_b;
} CarPrepEntryList;

typedef struct {
    RaceTag tag;
    unsigned char kind[4];
    unsigned char b12, b13, b14, b15;
    char name[52];
    char title[20];
    short initial_dirt_q12;
    unsigned char count;
    CarPrepEntry entries[1];
} CarPrepList;

typedef struct {
    int car_id;
    signed char entry_flags;
    unsigned char color_id;
    unsigned short color_val;
} CarColorDst;

typedef struct {
    int car_id;
    signed char entry_flags;
    unsigned char color_id;
    unsigned short color_val;
    unsigned short model;
} CarPick;

#endif
