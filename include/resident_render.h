#ifndef INCLUDE_RESIDENT_RENDER_H
#define INCLUDE_RESIDENT_RENDER_H

typedef struct draw_state { MATRIX transform; unsigned char pad[68]; unsigned int *ot; } VehicleDrawState;

typedef struct level_entry { int threshold; unsigned char *model; } VehicleLodEntry;

typedef struct levels { int count; struct level_entry entries[1]; } VehicleLodTable;

typedef struct materials { int pad[2]; unsigned int values[4]; } VehicleMaterials;

typedef struct model_header { unsigned char pad[64]; unsigned int texture; unsigned short z[2]; } VehicleWheelModelHeader;

typedef struct quad { unsigned int tag, color, xy0; unsigned short uv0, clut; unsigned int xy1; unsigned short uv1, tpage; unsigned int xy2; unsigned short uv2, pad2; unsigned int xy3; unsigned short uv3, pad3; } VehicleTexturedQuad;

typedef struct VehicleWheelScratch { struct draw_state state; struct quad *next, *limit; unsigned char pad[40]; unsigned short shift, pad2; MATRIX matrix; unsigned char pad3[732]; signed char mode; unsigned int texture; } VehicleWheelScratch;

typedef struct VehicleModelScratch { struct draw_state state; unsigned long *next; unsigned int *limit; unsigned int data[2]; unsigned char pad[800]; signed char mode, lit; unsigned int texture, shade, tri, quad; unsigned short clut, page; unsigned int material; } VehicleModelScratch;

#endif /* INCLUDE_RESIDENT_RENDER_H */
