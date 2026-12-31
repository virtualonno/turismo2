#include "menu/menu_draw.h"
#include "arcade/arcade_render_io.h"
#include "gt2_config.h"
#include "gt2_text_layout.h"
#include "gt2_race_config.h"
#include "arcade/arcade_racing_menu.h"
#include "arcade/arcade_image.h"
#include "psx_scratchpad.h"
#include "render/view_clip.h"
#include "compiler.h"

struct ArcadeRacingView;
struct ArcadeRacingModel;

struct ShadowScratchCopy {
    unsigned int words[26];
};

struct ShadowScratch {
    struct ShadowScratchCopy view;
    unsigned long *prim_ptr;
    unsigned char *prim_limit;
    unsigned int stream_a;
    unsigned int stream_b;
    unsigned char shadow_transform_a[200];
    unsigned char shadow_transform_b[200];
    unsigned char shadow_transform_c[200];
    unsigned char shadow_transform_d[200];
    unsigned char flag_398;
    signed char flag_399;
    unsigned char shadow_flags_reserved[2];
    unsigned int packed_material_variant;
    unsigned int packed_brake_lights;
    unsigned int textured_triangle_command;
    unsigned int textured_quad_command;
    unsigned short tpage;
    unsigned short clut;
};

struct ShadowPart {
    unsigned char shadow_part_header[20];
    unsigned int stream_a;
    unsigned int stream_b;
    unsigned char shadow_part_state[32];
    unsigned char bbox_min[8];
    unsigned char bbox_max[8];
    unsigned short clipParameter2;
    unsigned short clipParameter1;
};

struct ShadowHeader {
    unsigned char shadow_header_state[8];
    struct ShadowPart *part;
};

struct ShadowModelLayout {
    unsigned char active;
    unsigned char material_variant;
    unsigned char brake_lights;
    unsigned char draw_shadow;
    unsigned char gloss_intensity;
    unsigned short tpage;
    unsigned short clut;
    unsigned char *data;
    short coord[16];
};

struct ShadowViewLayout {
    short rect[4];
    struct ShadowScratchCopy copy;
    unsigned long *cursor;
    unsigned long *ot;
    int scale;
    unsigned char mat_in[36];
};

extern "C" void arcade_render_car_shadow(ArcadeRacingView *view_arg, ArcadeRacingModel *model_arg)
{
    struct ShadowModelLayout *model = (struct ShadowModelLayout *)model_arg;
    struct ShadowScratch *spad = PSX_SCRATCH(struct ShadowScratch);
    short mat[12];
    unsigned char *data;
    struct ShadowHeader *hdr;
    struct ShadowPart *part;
    unsigned int f1, f2, f4, shade;
    unsigned short tpage, clut;
    unsigned int f14, f18;

    spad->view = ((struct ShadowViewLayout *)view_arg)->copy;
    data = model->data;
    f1 = model->material_variant;
    f2 = model->brake_lights;
    f4 = model->gloss_intensity;
    tpage = model->tpage;
    clut = model->clut;
    spad->flag_398 = 0;
    spad->packed_material_variant = f1 << 24;
    spad->packed_brake_lights = f2 << 16;
    shade = f4 | (f4 << 8) | (f4 << 16);
    spad->textured_triangle_command = shade | 0x26000000;
    spad->textured_quad_command = shade | 0x2e000000;
    spad->tpage = tpage;
    spad->clut = clut | 0x20;
    hdr = (struct ShadowHeader *)(2152 + data);
    if (f4 != 0) {
        spad->flag_399 = -1;
    } else {
        spad->flag_399 = 0;
    }

    matrix_postmultiply_transform((MATRIX *)spad, (MATRIX *)model->coord);
    MultiplyRotationMatrices3x3((MatrixRow *)mat, (MatrixRow *)((struct ShadowViewLayout *)view_arg)->mat_in, (MatrixRow *)model->coord);

    part = hdr->part;
    SetupModelClipParameters((struct Frustum *)GT2_ADDR(spad), part->clipParameter1, part->clipParameter2, 12);
    f14 = part->stream_a;
    spad->stream_a = f14;
    f18 = part->stream_b;
    spad->prim_ptr = g_prim_buf_ptr;
    spad->prim_limit = (unsigned char *)g_prim_buf_end - 0x2000;
    spad->stream_b = f18;
    if ((TestModelBoundsClip((struct Frustum *)spad, (SVECTOR *)part->bbox_min, (SVECTOR *)part->bbox_max) & 0x1f) == 0) {
        render_visible_model_part(part, mat);
    }
    g_prim_buf_ptr = (unsigned long *)spad->prim_ptr;
}

struct ArcadeRacingLayout {
    unsigned char base[344];
    ViewOtLayer layers[4];
    short frame;
    short timer;
    int cars[2];
    short rot_x[2];
    short rot_y[2];
};

ArcadeRacingMenu::ArcadeRacingMenu()
{
}

ArcadeRacingMenu::~ArcadeRacingMenu()
{
}

void ArcadeRacingMenu::on_start()
{
    struct State {
        unsigned int input[2];
#if !GT2_HAS_ROSTER_VARIANT
        short mode;
        unsigned char roster_car_data[160];
        unsigned char roster_display_data[160];
#else
        short variant, mode;
        unsigned char roster_car_data[162];
        unsigned char roster_display_data[162];
#endif
        char *image;
    };
    RECT storage;
    unsigned int work[128];
    State *state = (State *)&g_arcadeRaceRoster;
    ArcadeRacingLayout *layout = (ArcadeRacingLayout *)this;
    psxViewLoop::on_start();
    setup_display(1);
#if GT2_VIDEO_PAL
    m_disp_rect.y = 8;
    m_disp_rect.h = 240;
#endif
    prim_buf_init(&m_prim_buf, g_arcade_racing_prim_buffer, GT2_RACING_PRIM_BYTES);
    ot_pool_init(&m_ot_pool, g_arcade_table_dir_buffer, 0x2b000);
    layout->layers[2].min_ot = 1;
    layout->layers[2].max_ot = 4;
    layout->layers[0].min_ot = 2;
    layout->layers[0].max_ot = 4256;
    layout->layers[1].min_ot = 3;
    layout->layers[1].max_ot = 4256;
    layout->layers[3].min_ot = 4;
    layout->layers[3].max_ot = 1;
    ot_pool_reset(&m_ot_pool);
    ot_pool_add_layer(&m_ot_pool, &layout->layers[2]);
    ot_pool_add_layer(&m_ot_pool, &layout->layers[0]);
    ot_pool_add_layer(&m_ot_pool, &layout->layers[1]);
    ot_pool_add_layer(&m_ot_pool, &layout->layers[3]);
    loadFontTexturePage(28);
    relocate_car_model_and_set_texture_page((struct CarModelResource *)g_arcade_car_shadow_model_buffer, 5);
    RECT *rect = &storage;
    storage.x = 320;
    storage.y = 0;
    storage.w = 64;
    storage.h = 224;
    processTextureRect(rect, (unsigned short *)(g_arcade_racing_texture_data + 0x4380), 0);
    gpu_dma_sync();
    blend_masked_clut_256((unsigned short *)work, (unsigned short *)g_arcade_racing_texture_data, 0, 0);
    transfer_texture_page_clut_bank(GT2_ADDR(work), 5, 0);
    if (state->mode == 6) {
        char *image = state->image;
        ArcadeImageBlock *block = (ArcadeImageBlock *)(image + 8);
        storage.x = 448;
        storage.y = 256;
        storage.w = block->rect.w;
        storage.h = block->rect.h;
        tim_upload_clut_to_rect((struct TimHeader *)image, rect);
        block = (ArcadeImageBlock *)((char *)block + block->size);
        storage.x = 448;
        storage.y = 257;
        storage.w = block->rect.w;
        storage.h = block->rect.h;
        tim_upload_pixels_to_rect((struct TimHeader *)image, rect);
    }
    layout->rot_x[0] = state->input[0] & 4095;
    layout->rot_y[0] = ((state->input[0] >> 4) & 511) - 256;
    layout->cars[0] = state->input[0] & 3;
    layout->rot_x[1] = state->input[1] & 4095;
    layout->rot_y[1] = ((state->input[1] >> 4) & 511) - 256;
    layout->cars[1] = state->input[1] & 3;
    layout->frame = 16;
    layout->timer = 2;
}

void ArcadeRacingMenu::on_end()
{
    psxViewLoopDoubleBuffer::on_end();
}

int ArcadeRacingMenu::on_update()
{
    ArcadeRacingLayout *self = (ArcadeRacingLayout *)this;
    psxViewLoop::on_update();
    self->timer = 3;
    if (--self->frame < 0 && m_cur_buf == 1)
        return 0;
    return 1;
}

extern "C" void arcade_setup_car_preview_transform(ArcadeRacingView *view, ArcadeRacingMatrix *m, int car, int x, int y, int w, int h)
{
    long offset[3];
    int angle;

    matrix_set_identity((long *)m);
    h = h * 110 / 100;
    angle = (x > 2048 ? 3072 : 1024) - x;
    y = y * abs(angle) / 1024;
    angle = x > 2048 ? (x - 2048) * 1748 / 2048 + 2198 : x * 1748 / 2048 + 150;
    x = angle;

    switch (car) {
    case 0:
        matrix_rotate_local_z((MATRIX *)m, y);
        offset[0] = 0;
        offset[1] = 0;
        offset[2] = -5 * 65536;
        matrix_translate_local((MATRIX *)m, (long *)offset);
        matrix_rotate_local_x((MATRIX *)m, 150);
        matrix_rotate_local_y((MATRIX *)m, x);
        projection_set_bounds((struct ProjectionBounds *)view, -w, w, h, -h, 300, 32767);
        break;
    case 1:
        matrix_rotate_local_z((MATRIX *)m, y);
        offset[0] = 655;
        offset[1] = -6553;
        offset[2] = -6 * 65536;
        matrix_translate_local((MATRIX *)m, (long *)offset);
        matrix_rotate_local_x((MATRIX *)m, 20);
        matrix_rotate_local_y((MATRIX *)m, x);
        projection_set_bounds((struct ProjectionBounds *)view, -w, w, h, -h, 300, 32767);
        break;
    case 2:
        matrix_rotate_local_z((MATRIX *)m, y);
        offset[0] = -20316;
        offset[1] = -29491;
        offset[2] = -5 * 65536;
        matrix_translate_local((MATRIX *)m, (long *)offset);
        matrix_rotate_local_y((MATRIX *)m, x);
        projection_set_bounds((struct ProjectionBounds *)view, -w, w, h, -h, 300, 32767);
        break;
    case 3:
        matrix_rotate_local_z((MATRIX *)m, y);
        offset[0] = 0;
        offset[1] = 13107;
        offset[2] = -4 * 65536;
        matrix_translate_local((MATRIX *)m, (long *)offset);
        matrix_rotate_local_x((MATRIX *)m, 150);
        matrix_rotate_local_y((MATRIX *)m, x);
        projection_set_bounds((struct ProjectionBounds *)view, -w, w, h, -h, 200, 32767);
        break;
    }
}

struct ArcadeRacingVector {
    long vx, vy, vz;
};

struct ArcadeRacingText {
    ArcadeRacingVector font;
    unsigned int flags;
    unsigned long *draw;
    unsigned int color;
    int rest[2];
};

struct ArcadeRacingRect {
    unsigned int color;
    short x, y, w, h;
};

struct ArcadeRacingBox {
    ViewRect rect;
    unsigned int color;
    unsigned int highlight_color;
};

struct ArcadeRacingMatrix {
    short m[3][3];
    long t[3];
};

struct ArcadeRacingModel {
    unsigned char active;
    unsigned char material_variant;
    unsigned char brake_lights;
    unsigned char draw_shadow;
    unsigned char gloss_intensity;
    unsigned short tpage;
    unsigned short clut;
    unsigned char *data;
    ArcadeRacingMatrix coord;
    unsigned char work[64];
    ArcadeRacingMatrix local;
};

struct ArcadeRacingView {
    ViewRect rect;
    unsigned char work[152];
};

struct ArcadeRacingEntry {
    int car;
    unsigned short color;
};

struct ArcadeRacingState {
    unsigned int input[2];
#if !GT2_HAS_ROSTER_VARIANT
    short mode;
    unsigned char racing_selection_state[66];
#else
    short variant, mode;
    unsigned char racing_selection_state[68];
#endif
    ArcadeRacingEntry entries[6];
};

struct ArcadeRacingImage {
    unsigned int mode;
    unsigned short size[2];
    unsigned short clut;
};

struct RacingText : ArcadeRacingText {
    void set_color(unsigned int c) {
        color = c;
    }
};
struct RacingTransform {
    static void translate(ArcadeRacingMatrix *m, int x, int y, int z) {
        ArcadeRacingVector offset;
        offset.vx = x;
        offset.vy = y;
        offset.vz = z;
        matrix_translate_local((MATRIX *)m, (long *)&offset);
    }
};
enum { titleOffset = GT2_ARCADE_PAIR_TITLE_OFFSET };
struct RacingTitle {
    static char *get() {
        char *title = g_arcade_pair_car_selection_heading + titleOffset;
        switch (g_arcadeRaceRoster.mode) {
        case 4:
            break;
        case 6:
            title = g_arcade_pair_car_selection_heading + titleOffset + 19;
#if GT2_HAS_ROSTER_VARIANT
            if (g_arcadeRaceRoster.variant != 0)
                return g_arcade_pair_car_selection_heading + titleOffset + 36;
#endif
            break;
        case 0:
            return g_arcade_pair_car_selection_heading;
        }
        return title;
    }
};

/* Renders the arcade race-mode selection screen with gradient backdrop panels,
 * localized car labels, dual 3D turntable car models, and projected ground shadows. */
void ArcadeRacingMenu::on_draw()
{
    RacingText text;
    ViewRect clip;
    ArcadeRacingRect rect;
    char label[64];
    ArcadeRacingBox box;
    ArcadeRacingView view;
    ArcadeRacingMatrix light;
    ArcadeRacingModel models[2];
    ArcadeRacingModel shadow;
    unsigned long *draw;
    ViewRect *area;
    int count, scale, i;

    psxViewLoop::on_draw();
    if (((ArcadeRacingLayout *)this)->frame >= 13) {
        area = (ViewRect *)menu_alloc_clip((unsigned long *)((ArcadeRacingLayout *)this)->layers[3].ot, 0x140a00);
        area->x = 0;
        area->y = 0;
        area->w = 320;
        area->h = 240;
        return;
    }
    {
        ((ArcadeRacingLayout *)this)->timer--;
        draw = (unsigned long *)((ArcadeRacingLayout *)this)->layers[2].ot;
        initKeyText((KeyText *)&text, 28);
        RacingText *output = &text;
        output->draw = draw;
        if (((ArcadeRacingLayout *)this)->timer == 0 && g_arcadeRaceRoster.mode == 4) {
            applyFontStyle((Vec3 *)&output->font, &race_pause_font_style);
            output->color = 0x1e6fde;
            for (i = 0; i < 6; i++) {
                int y = 72 + 24 * i;
                int x = 60 + i * 4;
                int baseline = y + 7;
                label[0] = '1' + i;
                label[1] = 0;
                output->flags &= ~0x600000;
                output->set_color(0x2004670);
                drawSpacedText((KeyText *)output, label, x, baseline, -1);
                output->flags &= ~0x600000;
                output->set_color(0x2808080);
                drawSpacedText((KeyText *)output, (char *)(unsigned long)get_car_variant_trailing_data(g_arcadeRaceRoster.entries[i].car), 76 + i * 4, baseline, -1);
                box.rect.x = 40 + i * 4;
                box.rect.y = 64 + i * 24;
                box.rect.w = 16;
                box.rect.h = 16;
                box.color = g_arcadeRaceRoster.entries[i].color;
                menu_draw_gradient_box(draw, (short *)&box, 128);
                gpu_alloc_draw_mode(draw, 512);
                rect.w = 304;
                rect.h = 22;
                rect.x = 188 + i * 4;
                rect.y = y;
                rect.color = 0x2bf622c;
                DrawRoundedEndBox(draw, (RoundedEndBox *)&rect, 32);
                gpu_alloc_draw_mode(draw, 0);
            }
        }
        area = (ViewRect *)menu_alloc_clip(draw, 128);
        area->x = 0;
        area->y = 50;
        area->w = 320;
        area->h = 2;
        initKeyText((KeyText *)&text, 30);
        applyFontStyle((Vec3 *)&text.font, &g_arcade_caption_font_table);
        text.color = 0xa376f;
        drawSpacedText((KeyText *)&text, RacingTitle::get(), 20, 48, 1);
        area = (ViewRect *)menu_alloc_clip(draw, 0x2000000);
        area->x = 0;
        area->y = 0;
        area->w = 320;
        area->h = 240;
        gpu_alloc_draw_mode(draw, 0);
        unsigned int w = 320;
        unsigned int h = 240;
        scale = 128;
        if (g_arcadeRaceRoster.mode == 0) {
            clip.x = 0;
            clip.y = 50;
            clip.w = 320;
            clip.h = 91;
            ot_layer_set_clip(&((ArcadeRacingLayout *)this)->layers[0], &clip);
            clip.x = 0;
            clip.y = 141;
            clip.w = 320;
            clip.h = 91;
            ot_layer_set_clip(&((ArcadeRacingLayout *)this)->layers[1], &clip);
            count = 2;
            h = 120;
            scale = 160;
        } else {
            clip.x = 0;
            clip.y = 50;
            clip.w = 320;
            clip.h = h;
            ot_layer_set_clip(&((ArcadeRacingLayout *)this)->layers[0], &clip);
            count = 1;
        }
        for (int i = 0; i < 2; i++) {
            models[i].active = 1;
            models[i].material_variant = 0;
            models[i].brake_lights = 0;
            models[i].draw_shadow = 1;
            models[i].data = g_arcade_car_load_buffers_0[i];
            models[i].tpage = ((struct ArcadeRacingImage *)g_arcade_car_load_parameters)->mode >> 16;
            models[i].clut = ((struct ArcadeRacingImage *)g_arcade_car_load_parameters)->clut;
            models[i].gloss_intensity = 64;
        }
        shadow.active = 1;
        shadow.material_variant = 0;
        shadow.brake_lights = 0;
        shadow.draw_shadow = 0;
        shadow.gloss_intensity = 0;
        shadow.data = g_arcade_car_shadow_model_buffer;
        shadow.tpage = ((struct ArcadeRacingImage *)g_arcade_car_load_parameters)->mode >> 16;
        shadow.clut = ((struct ArcadeRacingImage *)g_arcade_car_load_parameters)->clut;
        for (i = 0; i < count; i++) {
            ArcadeRacingLayout *layout = (ArcadeRacingLayout *)this;
            view.rect.x = 0;
            view.rect.y = i * 120;
            view.rect.w = w;
            view.rect.h = h;
            ArcadeRacingModel *model = &models[i];
            arcade_setup_car_preview_transform(&view, &model->coord, layout->cars[i], layout->rot_x[i], layout->rot_y[i], (int)(w / 2 * scale) / 128, (int)(h / 2 * scale) / 128);
            shadow.coord = model->coord;
            draw = (unsigned long *)layout->layers[i].ot;
            matrix_set_identity((long *)&light);
            camera_setup_render_target((struct DrawArea *)&view, (MATRIX *)&light, draw, 16);
            RacingTransform::translate(&model->coord, 0, compute_scaled_front_wheel_height_delta((struct FrontWheelHeightRecord *)model->data), 0);
            initialize_four_wheel_transforms(model);
            model->local = model->coord;
            RacingTransform::translate(&model->local, 0, -compute_scaled_front_wheel_height_delta((struct FrontWheelHeightRecord *)model->data), 0);
            render_vehicle_model_lod((unsigned char *)&view, (unsigned char *)model, 0);
            matrix_set_identity((long *)&light);
            camera_setup_render_target((struct DrawArea *)&view, (MATRIX *)&light, draw + 64, 16);
            arcade_render_car_shadow(&view, &shadow);
        }
    }
    area = (ViewRect *)menu_alloc_clip((unsigned long *)((ArcadeRacingLayout *)this)->layers[3].ot, 0x140a00);
    area->x = 0;
    area->y = 0;
    area->w = 320;
    area->h = 240;
}
