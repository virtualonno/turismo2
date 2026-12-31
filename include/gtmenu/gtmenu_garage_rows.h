#ifndef GTMENU_GARAGE_ROWS_H
#define GTMENU_GARAGE_ROWS_H

typedef struct {
    int id, variant;
    int mods;
    char rest[117];
    unsigned char type;
    unsigned char status_flags;
    unsigned char auto_setup_level;
    unsigned short saved_final_drive;
    unsigned short saved_front_tire;
    unsigned short saved_rear_tire;
    int paint;
    unsigned int total_cost;
    unsigned short weight_and_drive;
    unsigned short torque;
    unsigned short flags;
    char tail[8];
    unsigned short value;
} RowCar;
typedef struct { int count; RowCar cars[100]; int extra; short current; char tail[14]; } RowGarage;


#endif
