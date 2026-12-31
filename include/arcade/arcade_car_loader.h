#ifndef ARCADE_CAR_LOADER_H
#define ARCADE_CAR_LOADER_H

#include "arcade/arcade_ring.h"
#include "car/car_prep_entry.h"
#include "car/table_hook.h"
#include "car/engine_curve.h"

struct ArcadeCallback;

struct ArcadeCarLoadFlags {
    unsigned short tpage;
    unsigned short clut;
    unsigned short entry;
    unsigned short entry_reserved;
    int car_id;
    char texture_page_index;
    signed char variant_index;
    char loadComplete;
    char loadInitialized;
    char loadPhase;
    char loadThirdEntry;
    int thirdEntryIndex;
    char callbackRegistered;
    char callbackRegistrationPending;
    char readyToComplete;
    char decodeStage;
    char ownsLoader;
    char cancelPending;
};

struct ArcadeLoadState {
    unsigned short tpage;
    unsigned short clut;
    unsigned short entry;
    unsigned short entry_reserved;
    int car_id;
    char texture_page_index;
    signed char variant_index;
    char loadComplete;
    char loadInitialized;
    char loadPhase;
    char loadThirdEntry;
    int thirdEntryIndex;
    char callbackRegistered;
    char callbackRegistrationPending;
    char readyToComplete;
    char decodeStage;
    char ownsLoader;
    char cancelPending;
    char firstReadComplete;
    char secondReadComplete;
    char thirdReadComplete;
    unsigned char palette_dirty;
    int firstBytesRead;
    int model_file_size;
    int secondBytesRead;
    int texture_file_size;
    int thirdBytesRead;
    int wheel_file_size;
    int inflateOffset;
    char *model_buffer;
    char *texture_buffer;
    char *buffers[3];
    unsigned char *inflate_scratch;
    ArcadeRing ring;
    CarRecord car_record;
    CarSettingsSpec spec;
    DynoCurve dyno;
    int computeMaxPowerOnInit;
    short wheel_offset_index;
};

void arcade_cancel_car_load(struct ArcadeCarLoadFlags *flags, struct ArcadeCallback *cb);

#endif
