#ifndef CARPREP_SETUP_H
#define CARPREP_SETUP_H

#include "car_prep_entry.h"
#include "race.h"

struct PackedTableDirectory;
struct StrideTable;
struct TableDirectory;

typedef struct {
    int count;
    unsigned int entry[1];
} ModelList;

typedef struct {
    unsigned short name_id;
    unsigned short desc_id;
    unsigned char _unk_0x04[64];
    RaceOpts opts;
    unsigned char _unk_0x84[16];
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
    unsigned char _unk_0x5b[1];
    CarPrepEntry entries[6];
    char record_car_name[64];
    short event_index;
    unsigned char arcade_course_options[2];
    unsigned char is_gtw_event;
    unsigned char _unk_0x581[1];
    short garage_slot_a, garage_slot_b, power_limit;
    unsigned int flags;
} RaceSetup;

typedef struct {
    unsigned char _unk_0x00[2];
    char mode;
    unsigned char _unk_0x03[3];
    short first, second;
    unsigned char _unk_0x0a[14];
    char car_flag;
    unsigned char _unk_0x19[135];
    short slot_first[2];
    short slot_second[2];
    unsigned char _unk_0xa8[14];
    char slot_flag[2];
    unsigned char _unk_0xb8[240];
    unsigned char _unk_0x1a8[240];
    unsigned char _unk_0x298[48];
    int active;
    int force_parts;
    unsigned char _unk_0x2d0[4];
} CarPrepState;

typedef struct {
    unsigned char _unk_0x00[92];
    CarPrepEntry entries[1];
} CarPrepList;

typedef struct {
    unsigned char _unk_0x00[5];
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
