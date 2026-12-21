#ifndef ARCADE_CAR_LOADER_H
#define ARCADE_CAR_LOADER_H

struct ArcadeCallback;

struct ArcadeCarLoadFlags {
    unsigned char _unk_0x00[14];
    char loadComplete;
    char loadInitialized;
    char loadPhase;
    unsigned char _unk_0x11[7];
    char callbackRegistered;
    char callbackRegistrationPending;
    unsigned char _unk_0x1a[2];
    char ownsLoader;
    char cancelPending;
};

void arcade_cancel_car_load(void *flags, struct ArcadeCallback *cb);

#endif
