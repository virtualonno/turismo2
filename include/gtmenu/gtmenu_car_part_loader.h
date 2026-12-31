#ifndef GTMENU_CAR_PART_LOADER_H
#define GTMENU_CAR_PART_LOADER_H

#include <sys/types.h>
#include <memory.h>
#include "car/car_parts.h"
#include "car/packed_table.h"

/* GTMENU resets its shared work record before the loader fills it. */
static void GTMenuResetCarWork(CarSource *dst)
{
    memset(dst, -1, sizeof(CarSource));
}

#endif
