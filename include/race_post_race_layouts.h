#ifndef INCLUDE_RACE_POST_RACE_LAYOUTS_H
#define INCLUDE_RACE_POST_RACE_LAYOUTS_H

typedef struct RaceResultTimImageBlock { unsigned size; short x, y, w, h; } RaceResultTimImageBlock;

typedef struct RaceRecordRowBackground { unsigned color; short x, y, w, h; } RaceRecordRowBackground;

typedef struct RacePrizeEventFlagView { unsigned char _unk_0x00[0x580]; signed char flag; } RacePrizeEventFlagView;

typedef struct RaceEventRecordRow { int id; int recordData[4]; } RaceEventRecordRow;

typedef struct RaceEventRecordTable { int count; struct RaceEventRecordRow rows[8]; } RaceEventRecordTable;

#endif /* INCLUDE_RACE_POST_RACE_LAYOUTS_H */
