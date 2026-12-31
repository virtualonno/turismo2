#ifndef INCLUDE_RESIDENT_RENDER_H
#define INCLUDE_RESIDENT_RENDER_H

typedef struct draw_state {
    MATRIX transform;
    long eye[3];
    short horizontal[3][3], pad_horizontal, vertical[3][3];
    int center_x, center_y;
    short focal, width, height, half_focal;
    unsigned int *ot;
} VehicleDrawState;

typedef struct level_entry { int threshold; unsigned char *model; } VehicleLodEntry;

typedef struct levels { int count; struct level_entry entries[1]; } VehicleLodTable;

typedef struct materials { unsigned int flags; unsigned int count; unsigned int values[4]; } VehicleMaterials;

typedef struct model_header {
    unsigned int header_words[5];
    unsigned int stream_offsets[2];
    unsigned int geometry_words[9];
    unsigned int texture;
    unsigned short z[2];
} VehicleWheelModelHeader;

typedef struct quad {
    unsigned int tag, color, xy0;
    unsigned short uv0, clut;
    unsigned int xy1;
    unsigned short uv1, tpage;
    unsigned int xy2;
    unsigned short uv2;
    unsigned int xy3;
    unsigned short uv3;
} VehicleTexturedQuad;

typedef struct VehicleWheelScratch {
    struct draw_state state;
    struct quad *next, *limit;
    unsigned int clip_state[10];
    unsigned short shift;
    MATRIX matrix;
    /* opaque-witness: PlayStation R3000 scratchpad vertex projection and clip workspace consumed by hand-written GTE assembly routine render_shaded_quad_strip_gte. */
    unsigned char gte_wheel_workspace[732];
    signed char mode;
    unsigned int texture;
} VehicleWheelScratch;

typedef struct VehicleModelScratch {
    struct draw_state state;
    unsigned long *next;
    unsigned int *limit;
    unsigned int data[2];
    /* opaque-witness: PlayStation R3000 scratchpad 4x200-byte GTE vertex transform banks consumed by hand-written assembly routine model_render_gte. */
    unsigned char gte_transform_workspace[800];
    signed char mode, lit;
    unsigned int texture, shade, tri, quad;
    unsigned short clut, page;
    unsigned int material;
} VehicleModelScratch;

void render_packed_model_gte(unsigned char *model, short (*matrix)[3]);
void render_visible_model_part(void *model, void *matrix);
void render_shaded_quad_strip_gte(VehicleWheelScratch *context, const unsigned int *stream);
void render_vehicle_model_with_clip_parameters(void *model);

#endif /* INCLUDE_RESIDENT_RENDER_H */
