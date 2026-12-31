#ifndef ARCADE_DISPATCH_H
#define ARCADE_DISPATCH_H
#include "car/car_prep_entry.h"
#include "car/carprep_setup.h"
#include "race/race.h"
#include "car/packed_table_directory.h"

typedef struct {
    char header[6];
    unsigned short selector;
    struct StrideTable tables[32];
    int chan0[2];
    int chan1[2];
} ArcadeDispatchContext;

extern ArcadeDispatchContext *g_arcade_dispatch_ctx;
unsigned int stride_table_find_row_by_key(unsigned int tableAddress, unsigned int searchKey);

#endif
