#ifndef WHEEL_GEOMETRY_H
#define WHEEL_GEOMETRY_H

typedef struct CarModelWheelDimensions {
    unsigned char pad_0x0[24];
    unsigned short front_radius;
    unsigned short front_width;
    unsigned short rear_radius;
    unsigned short rear_width;
} CarModelWheelDimensions;

typedef struct WheelGeometryParams {
    short outer_radius;
    unsigned short width;
    short inner_radius_scale;
    unsigned short width_offset;
} WheelGeometryParams;

#endif
