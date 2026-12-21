#ifndef ARCADE_DISPATCH_H
#define ARCADE_DISPATCH_H
#include "car_prep_entry.h"

typedef struct {
    unsigned char _unk_0x00[92];
    CarPrepEntry entries[6];
    unsigned char _unk_0x53c[70];
    short garage_slot_a, garage_slot_b;
} CarPrepEntryList;

typedef struct {
    int garage_id, value;
    CarRecord rec;
    int car_id;
} CarPrepEntrySource;

typedef struct {
    unsigned char pad0[264];
    int chan0[2];
    int chan1[2];
} ArcadeDispatchContext;

extern ArcadeDispatchContext *g_arcade_dispatch_ctx;
void *stride_table_find_row_by_key(void *channel, void *arg);

#endif
