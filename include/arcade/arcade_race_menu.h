#ifndef ARCADE_RACE_MENU_H
#define ARCADE_RACE_MENU_H

#include "car/car_prep_entry.h"

/* Each garage page has 100 fixed-size car records, including unoccupied slots. */
typedef struct {
    int garage_id, value;
    CarRecord rec;
    int car_id;
    char reserved[20];
} ArcadeGarageCar;

typedef struct {
    short count;
    ArcadeGarageCar cars[100];
    char reserved[20];
} ArcadeGaragePage;

typedef struct {
    unsigned char options[182];
    unsigned char options_align[2];
    unsigned char career[352];
    unsigned char course_records[128][36];
    unsigned char license_records[6][10][164];
    unsigned char machine_tests[3][164];
    ArcadeGaragePage slots[2];
} ArcadeGarageSave;

/* Selection menus fill this snapshot before dispatch copies it to the race block.
 * A negative garage page selects a preset car instead of a saved slot. */
typedef struct {
    char row, column, mode;
    short level, page, slot;
    int garage_id, id;
    char channel;
    short color;
    char flags;
    CarRecord record;
    short pages[2], slots[2];
    int ids[2];
    char channels[2];
    short colors[2];
    char carFlags[2];
    char name[256];
    int course;
    short option;
    CarRecord records[2];
    int reserved, setting, course_image;
} ArcadeRaceMenu;

extern ArcadeRaceMenu g_arcade_race_menu_snapshot;

#endif
