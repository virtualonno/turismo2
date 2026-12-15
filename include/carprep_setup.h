#ifndef CARPREP_SETUP_H
#define CARPREP_SETUP_H

#include "car_prep_entry.h"
#include "race.h"

typedef struct {
    int count;
    unsigned int entry[1];
} ModelList;

typedef struct {
    unsigned short name_id;
    unsigned short desc_id;
    unsigned char pad_04[64];
    RaceOpts opts;
    unsigned char pad_84[16];
    unsigned short title_id;
} RaceDef;

typedef struct {
    RaceTag tag;
    unsigned char kind[4];
    unsigned char b12, b13, b14, b15;
    char name[52];
    char title[20];
    short field_58;
    unsigned char count;
    unsigned char pad_5b;
    CarPrepEntry entries[6];
    unsigned char pad_53c[64];
    short field_57c;
    unsigned char pad_57e[2];
    unsigned char field_580;
    unsigned char pad_581;
    short field_582, field_584, field_586;
    unsigned int flags;
} RaceSetup;

#endif
