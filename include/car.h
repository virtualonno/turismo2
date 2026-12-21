#ifndef CAR_H
#define CAR_H

struct CarSetup {
    unsigned char no_countdown;
    unsigned char lap_count;
    unsigned char pad_02[62];
};

struct CarSpec {
    unsigned short name_row;
    unsigned short maker_row;
    unsigned int model;
    unsigned char pad_08[60];
    struct CarSetup setup;
    unsigned char pad_84[16];
    unsigned short label_row;
};

#endif
