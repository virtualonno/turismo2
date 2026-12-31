#ifndef GTGARAGE_H
#define GTGARAGE_H

typedef struct GTGarageEntry {
    unsigned char garage_car_data[162];
    short washDirt;
} GTGarageEntry;

typedef struct GTGarage {
    short count;
    unsigned char garage_count_reserved[2];
    GTGarageEntry entries[100];
    int credits;
    short selected;
} GTGarage;

#endif
