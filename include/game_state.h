#ifndef GAME_STATE_H
#define GAME_STATE_H

#include "car/car_prep_entry.h"

/* A garage keeps the original car ID even when a racing modification
 * changes the model used for the preview and the race entry. */
typedef struct {
    unsigned int car_id;
    unsigned int variant;
    CarRecord setup;
    unsigned int model_id;
    unsigned int total_cost;
    unsigned short weight_and_drive;
    unsigned short torque;
    unsigned short power; /* low 14 bits: PS; bit 15: racing modification */
    unsigned char part_flags[8];
    unsigned short finish_time;
} GarageEntry;

typedef struct {
    short count;
    short reserved;
    GarageEntry entries[100];
    int credits;
    short selected;
    char car_flags;
    char player_name[13];
} GarageSlot;

/* The memory card payload ends after the home garage (0x7c9c bytes).
 * The in-memory save area also has a second player's garage. */
typedef struct {
    unsigned char options[182];
    unsigned char padding[2];
    unsigned char career[352];
    unsigned char course_records[128][36];
    unsigned char license_records[6][10][164];
    unsigned char machine_tests[3][164];
    GarageSlot garages[2];
} SaveData;

typedef struct {
    SaveData save;
    unsigned char session[0x14fda - sizeof(SaveData)];
    unsigned char entry_records[6][448];
} GameState;

#endif
