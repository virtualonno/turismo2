#ifndef FRONT_WHEEL_HEIGHT_H
#define FRONT_WHEEL_HEIGHT_H

struct FrontWheelHeightRecord {
    unsigned char pad_0x0[24];
    short front_radius;
    unsigned char pad_0x1a[8];
    short front_wheel_y;
};

#endif
