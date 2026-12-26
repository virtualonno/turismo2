#ifndef GTMENU_GARAGE_ROWS_H
#define GTMENU_GARAGE_ROWS_H

typedef struct { int id, variant; int mods; char rest[117]; unsigned char type; unsigned char _unk_0x82[10]; int paint; unsigned char _unk_0x94[8]; unsigned short flags; char tail[8]; unsigned short value; } RowCar;
typedef struct { int count; RowCar cars[100]; int extra; short current; char tail[14]; } RowGarage;


#endif
