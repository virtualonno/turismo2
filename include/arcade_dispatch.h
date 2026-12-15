#ifndef ARCADE_DISPATCH_H
#define ARCADE_DISPATCH_H
#include "car_prep_entry.h"

typedef struct {
    unsigned char pad[92];
    CarPrepEntry entries[6];
    unsigned char pad_53c[70];
    short field_582, field_584;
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
