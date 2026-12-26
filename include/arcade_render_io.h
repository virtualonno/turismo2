#ifndef ARCADE_RENDER_IO_H
#define ARCADE_RENDER_IO_H

#include "arcade_buffers.h"
#include "view_buffers.h"
struct ArcadeRacingVector;
struct ArcadeRacingMatrix;
struct ArcadeRacingText;
struct ArcadeRacingBox;
struct ArcadeRacingRect;
struct ArcadeRacingModel;
struct ArcadeRacingView;
struct ArcadeRacingImage;
struct ArcadeRacingState;

#ifdef __cplusplus
extern "C" {
#endif

extern unsigned char g_arcade_racing_texture_data[];
extern struct ArcadeRacingState g_arcadeRaceRoster;
void loadFontTexturePage(int);
void relocate_car_model_and_set_texture_page(void *, int);
void processTextureRect(ViewRect *, void *, int);
void blend_masked_clut_256(void *, void *, int, int);
void transfer_texture_page_clut_bank(void *, int, int);
void tim_upload_clut_to_rect(void *, ViewRect *);
void tim_upload_pixels_to_rect(void *, ViewRect *);
void matrix_postmultiply_transform(void *, void *);
void MultiplyRotationMatrices3x3(void *, void *, void *);
void SetupModelClipParameters(void *, int, int, int);
unsigned int TestModelBoundsClip(void *, void *, void *);
void render_visible_model_part(void *, void *);
void matrix_rotate_local_z(struct ArcadeRacingMatrix *, int);
void matrix_rotate_local_x(struct ArcadeRacingMatrix *, int);
void matrix_rotate_local_y(struct ArcadeRacingMatrix *, int);
void projection_set_bounds(void *, int, int, int, int, int, int);
int abs(int);
extern struct ArcadeRacingVector race_pause_font_style;
extern struct ArcadeRacingVector g_arcade_caption_font_table;
extern struct ArcadeRacingImage g_arcade_car_load_parameters;
extern char g_arcade_pair_car_selection_heading[];

void initKeyText(struct ArcadeRacingText *text, int style);
void applyFontStyle(struct ArcadeRacingVector *dst, struct ArcadeRacingVector *src);
char *get_car_variant_trailing_data(int car);
void menu_draw_gradient_box(unsigned long *draw, struct ArcadeRacingBox *box, int alpha);
unsigned long *gpu_alloc_draw_mode(unsigned long *draw, int mode);
void DrawRoundedEndBox(unsigned long *draw, struct ArcadeRacingRect *rect, int alpha);
void matrix_set_identity(struct ArcadeRacingMatrix *m);
void camera_setup_render_target(struct ArcadeRacingView *view, struct ArcadeRacingMatrix *m, void *ot, int depth);
int compute_scaled_front_wheel_height_delta(unsigned char *data);
void matrix_translate_local(struct ArcadeRacingMatrix *m, struct ArcadeRacingVector *v);
void initialize_four_wheel_transforms(struct ArcadeRacingModel *model);
void render_vehicle_model_lod(struct ArcadeRacingView *view, struct ArcadeRacingModel *model, int mode);
void arcade_render_car_shadow(struct ArcadeRacingView *view, struct ArcadeRacingModel *model);

#ifdef __cplusplus
}
#endif

#endif
