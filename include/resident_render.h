#ifndef INCLUDE_RESIDENT_RENDER_H
#define INCLUDE_RESIDENT_RENDER_H

typedef struct draw_state { MATRIX transform; unsigned char _unk_0x20[68]; unsigned int *ot; } VehicleDrawState;

typedef struct level_entry { int threshold; unsigned char *model; } VehicleLodEntry;

typedef struct levels { int count; struct level_entry entries[1]; } VehicleLodTable;

typedef struct materials { unsigned char _unk_0x00[8]; unsigned int values[4]; } VehicleMaterials;

typedef struct model_header { unsigned char _unk_0x00[64]; unsigned int texture; unsigned short z[2]; } VehicleWheelModelHeader;

typedef struct quad { unsigned int tag, color, xy0; unsigned short uv0, clut; unsigned int xy1; unsigned short uv1, tpage; unsigned int xy2; unsigned short uv2; unsigned char _unk_0x22[2]; unsigned int xy3; unsigned short uv3; unsigned char _unk_0x2a[2]; } VehicleTexturedQuad;

typedef struct VehicleWheelScratch { struct draw_state state; struct quad *next, *limit; unsigned char _unk_0x60[40]; unsigned short shift; unsigned char _unk_0x8a[2]; MATRIX matrix; unsigned char _unk_0xac[732]; signed char mode; unsigned int texture; } VehicleWheelScratch;

typedef struct VehicleModelScratch { struct draw_state state; unsigned long *next; unsigned int *limit; unsigned int data[2]; unsigned char _unk_0x68[800]; signed char mode, lit; unsigned int texture, shade, tri, quad; unsigned short clut, page; unsigned int material; } VehicleModelScratch;

#endif /* INCLUDE_RESIDENT_RENDER_H */
