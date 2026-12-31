#ifndef ARCADE_RENDER_IO_H
#define ARCADE_RENDER_IO_H

#include "arcade/arcade_buffers.h"
#include "render/view_buffers.h"
#include "render/resident_render_api.h"
#include "race_ui/race_key_text.h"
#include "car/front_wheel_height.h"

struct ArcadeRacingVector;
struct ArcadeRacingMatrix;
struct ArcadeRacingText;
struct ArcadeRacingBox;
struct ArcadeRacingModel;
struct ArcadeRacingView;
struct ArcadeRacingImage;
struct ArcadeRacingState;

#ifdef __cplusplus
extern "C" {
#endif

extern unsigned char g_arcade_racing_texture_data[];
extern struct ArcadeRacingState g_arcadeRaceRoster;
void loadFontTexturePage(unsigned int page);
struct CarModelResource;
void relocate_car_model_and_set_texture_page(struct CarModelResource *model_address, unsigned int page);
int processTextureRect(RECT *, u_short *, int);
void blend_masked_clut_256(unsigned short *, unsigned short *, unsigned int, unsigned int);
void transfer_texture_page_clut_bank(unsigned int clut_data, unsigned int texture_page, unsigned int clut_bank_index);
struct TimBlock *tim_upload_clut_to_rect(struct TimHeader *, RECT *);
struct TimBlock *tim_upload_pixels_to_rect(struct TimHeader *, RECT *);
MATRIX *matrix_postmultiply_transform(MATRIX *, MATRIX *);
MatrixRow *MultiplyRotationMatrices3x3(MatrixRow *, MatrixRow *, MatrixRow *);
void SetupModelClipParameters(struct Frustum *, unsigned int, unsigned int, unsigned int);
unsigned int TestModelBoundsClip(struct Frustum *, SVECTOR *, SVECTOR *);
void render_visible_model_part(void *, void *);
MATRIX *matrix_rotate_local_z(MATRIX *, int);
MATRIX *matrix_rotate_local_x(MATRIX *, int);
MATRIX *matrix_rotate_local_y(MATRIX *, int);
struct ProjectionBounds;
void projection_set_bounds(struct ProjectionBounds *, int, int, int, int, int, ...);
int abs(int);
extern Vec3 race_pause_font_style;
extern Vec3 g_arcade_caption_font_table;
extern unsigned short g_arcade_car_load_parameters[];
extern char g_arcade_pair_car_selection_heading[];

void initKeyText(KeyText *text, int style);
void applyFontStyle(Vec3 *dst, Vec3 *src);
unsigned int get_car_variant_trailing_data(unsigned int car_code);
void menu_draw_gradient_box(unsigned long *draw, short *box, int alpha);
unsigned long *gpu_alloc_draw_mode(unsigned long *draw, int mode);
void DrawRoundedEndBox(unsigned long *draw, RoundedEndBox *rect, int alpha);
long *matrix_set_identity(long *m);
void camera_setup_render_target(struct DrawArea *, MATRIX *, u_long *, int);
int compute_scaled_front_wheel_height_delta(struct FrontWheelHeightRecord *data);
MATRIX *matrix_translate_local(MATRIX *m, long *local_translation);
void initialize_four_wheel_transforms(struct ArcadeRacingModel *model);
int render_vehicle_model_lod(unsigned char *view, unsigned char *model, int mode);
void arcade_render_car_shadow(struct ArcadeRacingView *view, struct ArcadeRacingModel *model);

#ifdef __cplusplus
}
#endif

#endif
