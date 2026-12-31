#ifndef RESIDENT_RENDER_API_H
#define RESIDENT_RENDER_API_H

#include <sys/types.h>
#include <libgte.h>
#include <libgpu.h>
#include "render/view_buffers.h"
#include "render/matrix_row.h"
#include "render/vector_copy.h"
#include "render/gradient_rect.h"
#include "render/rounded_end_box.h"
#include "race_ui/race_key_text.h"

struct ViewSettings {
    short rotation[3][3];
    unsigned char rotation_reserved[2];
    RECT view;
    short distance;
};

struct DrawArea {
    RECT rect;
    MATRIX transform;
    long eye[3];
    short horizontal[3][3], pad_horizontal, vertical[3][3];
    int center_x, center_y;
    short focal, width, height, half_focal;
    u_long *base, *cursor, *ot;
    int scale;
    struct ViewSettings view;
};

struct Frustum {
    MATRIX transform;
    long eye[3];
    u_long horizontal[5], vertical[5];
    int center_x, center_y;
    u_short focal, width, height, near_z;
    char reserved[20];
    long scaled_t[3];
    u_long scaled_m[5];
    short tshift, mshift;
    SVECTOR corners[8 + 1];
};

struct TimBlock {
    int size;
    RECT rect;
    u_short data[1];
};

struct TimHeader {
    u_long id;
    u_long pmode : 3;
    u_long cf : 1;
    u_long : 28;
};

struct SpriteTile {
    unsigned char sprite_tile_state[15];
    unsigned char tall;
    unsigned short clut;
    unsigned short tpage;
    unsigned short uv;
};

struct DrawFont {
    unsigned char draw_font_state[8];
    unsigned char digit_width;
    unsigned char draw_font_reserved[3];
    unsigned int :21;
    unsigned int mode:2;
    unsigned long *ot;
    int color;
    unsigned char draw_font_context[4];
    unsigned char thick;
};

struct SlotItem;
struct TextureState;

#ifdef __cplusplus
extern "C" {
#endif

void DrawColoredBox(unsigned long *ot, int color, ViewRect *rect);
void DrawRoundedEndBox(unsigned long *ot, RoundedEndBox *box, int end_cap_scale);
void drawOpaqueGradientRect(unsigned long *ot, struct GradientRect *rect);
struct TimBlock *tim_upload_clut_to_rect(struct TimHeader *tim, RECT *rect);
struct TimBlock *tim_upload_pixels_to_rect(struct TimHeader *tim, RECT *rect);
int processTextureRect(RECT *rect, u_short *data, int read);
unsigned long *ot_alloc_sprite(unsigned long *ot, unsigned long rgb);
unsigned long *enqueueTextureGlyphQuad(struct SpriteTile *tile, unsigned long *ot, unsigned long rgb);
void resetTextureGlyphCache(struct TextureState *state);
void applyFontStyle(Vec3 *destination, Vec3 *source);
void drawSpacedTextCentered(KeyText *font, const char *s, int x, int y, int spacing);
void drawTextSlot(struct SlotItem *slot, unsigned long *ot, int x, int y, struct DrawFont *ctx);

MatrixRow *MultiplyRotationMatrices3x3(MatrixRow *dst, MatrixRow *left, MatrixRow *right);
void SetupModelClipParameters(struct Frustum *context, unsigned int scale, unsigned int precision, unsigned int shift);
unsigned int TestModelBoundsClip(struct Frustum *frustum, SVECTOR *min, SVECTOR *max);
void camera_setup_render_target(struct DrawArea *area, MATRIX *camera, u_long *base, int margin);
MATRIX *matrix_rotate_local_x(MATRIX *m, int angle);
MATRIX *matrix_rotate_local_y(MATRIX *m, int angle);
MATRIX *matrix_rotate_local_z(MATRIX *m, int angle);
MATRIX *matrix_postmultiply_transform(MATRIX *m, MATRIX *rhs);

#ifdef __cplusplus
}
#endif

#endif
