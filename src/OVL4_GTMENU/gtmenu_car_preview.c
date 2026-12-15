/*
 * GT Mode 3D car preview loader, CLUT paint/wheel variant binding,
 * turntable camera state, and VRAM texture-page staging.
 */
#include "gtmenu_hooks_internal.h"

unsigned int GTMenuGetPreviewCarVariantCode(CarPaletteState *preview)
{
    int values;
    char *codes;
    int code = 45;

    if (preview->loaded) {
        get_car_variant_values_and_codes(preview->car_id, &values, &codes);
        code = codes[preview->color];
    }
    return code;
}

void GTMenuCopyPreviewCarVariantText(CarPaletteState *preview, unsigned int dest)
{
    *(short *)dest = 0;
    if (preview->loaded) {
        unsigned int code = GTMenuGetPreviewCarVariantCode(preview);
        GTMenuCopyCarVariantText(dest, preview->car_id, code);
    }
}

static int GTMenuGetPreviewCarColorCount(CarPaletteState *preview)
{
    if (!preview->loaded)
        return -1;
    return *(unsigned short *)preview->palette;
}

void GTMenuCyclePreviewCarColor(CarPaletteState *preview, int step)
{
    int count = GTMenuGetPreviewCarColorCount(preview);
    if (!preview->loaded)
        return;
    step += preview->color;
    while (step < 0)
        step += count;
    while (step >= count)
        step -= count;
    preview->color = step;
    preview->refresh = 1;
}

void transfer_texture_page_clut_bank(unsigned int data, unsigned int page, unsigned int bank);
void blend_masked_clut_256(unsigned short *dst, unsigned short *src, unsigned int rgb, unsigned int weight);

static void GTMenuApplyPreviewCarColor(CarPaletteState *preview, int color)
{
    unsigned short clut[256];

    if (preview->loaded) {
        int offset = color * 576 + 32;
        preview->color = color;
        blend_masked_clut_256(clut, (unsigned short *)(preview->palette + offset), 0, 0);
        transfer_texture_page_clut_bank((unsigned int)clut, preview->texture_page, 0);
    }
}

void GTMenuApplyPendingPreviewColor(CarPaletteState *preview)
{
    GTMenuApplyPreviewCarColor(preview, preview->color);
    preview->refresh = 0;
}

typedef struct {
    short x, y;
    unsigned char u, v;
    unsigned short clut, width, height;
} GTMenuCenteredSprite;

unsigned long *gpu_alloc_draw_mode(unsigned long *ot, int mode);
struct PanelSprite *ot_alloc_sprite(void *ot, unsigned int color);

unsigned int gtmenu_draw_centered_car_preview_sprite(CarPaletteState *preview, unsigned int ot, int center_x, int center_y)
{
    int width = (int)(unsigned short)preview->width << 16;
    int height = (int)(unsigned short)preview->height << 16;
    GTMenuCenteredSprite *sprite = (GTMenuCenteredSprite *)ot_alloc_sprite((void *)ot, 0x808080);
    int x = center_x - (width >> 17);
    int y = center_y - (height >> 17);

    sprite->x = x;
    sprite->y = y;
    sprite->clut = 0x2924;
    sprite->u = 0;
    sprite->v = 165;
    sprite->width = width >> 16;
    sprite->height = height >> 16;
    return (unsigned int)gpu_alloc_draw_mode((unsigned long *)ot, 9);
}

int initArcadeRingGeometry(void *ring, int size);

extern void drawSemiTransparentGradientRect(unsigned int, void *);
extern void *gpu_alloc_flat_polyline5(unsigned int, unsigned int);

void gtmenu_draw_car_color_swatches(CarPaletteState * const preview, unsigned int ot, int x, int y)
{
    struct GradientSwatch {
        short x;
        short y;
        short w;
        short h;
        unsigned int c0;
        unsigned int c1;
    };
    struct SwatchRect {
        short x;
        short y;
        short w;
        short h;
    };
    struct PolyLineBox {
        unsigned int tag;
        short x0, y0;
        short x1, y1;
        short x2, y2;
        short x3, y3;
        short x4, y4;
    };
    struct GradientSwatch grad;
    unsigned short *colors;
    unsigned int dummy;
    int count;
    int i;

    if (preview->loaded == 0) {
        return;
    }
    count = get_car_variant_values_and_codes(preview->car_id, &colors, &dummy);
    i = 0;
    while (1) {
        unsigned int c;
        struct SwatchRect *rect;
        struct PolyLineBox *line;
        int shade;

        if (i >= count) {
            break;
        }
        x -= 12;
        c = *colors++;
        grad.x = x;
        grad.y = y;
        grad.w = 10;
        grad.h = 8;
        grad.c0 = 0;
        grad.c1 = ((c & 0x1f) << 3) | ((c & 0x3e0) << 6) | ((c & 0xf800) << 9);
        drawSemiTransparentGradientRect(ot, &grad);

        rect = (struct SwatchRect *)menu_alloc_clip((void *)ot, 0);
        rect->x = x;
        rect->y = y;
        rect->w = 10;
        rect->h = 8;

        shade = (i == preview->color) ? 180 : 70;
        line = (struct PolyLineBox *)gpu_alloc_flat_polyline5(ot, shade | (shade << 8) | (shade << 16));
        line->x0 = line->x3 = line->x4 = x - 1;
        line->x1 = line->x2 = x + 10;
        line->y0 = line->y1 = line->y4 = y - 1;
        line->y2 = line->y3 = y + 8;
        i++;
    }
    gpu_alloc_draw_mode(ot, 544);
}

extern void *matrix_set_identity(void *);
extern void *matrix_rotate_local_y(void *, int);
extern void *matrix_rotate_local_x(void *, int);
extern void *matrix_translate_local(void *, void *);
extern void projection_set_bounds(void *, int, int, int, int, int, int);
extern void camera_setup_render_target(void *, void *, void *, int);
extern int compute_scaled_front_wheel_height_delta(void *);
extern void initialize_four_wheel_transforms(void *);
extern void render_vehicle_model_lod(void *, void *, int);
extern void drawArcadeRing(void *, unsigned long *, void *, int, unsigned long);

/* Sets up the GT Mode garage/dealer viewport projection and turntable matrix,
 * updates four-wheel transforms, renders vehicle LOD geometry, and draws the ring. */
void gtmenu_render_car_preview(void *state, void *draw, void *camera)
{
    struct Vector3 {
        long x, y, z;
    };
    struct Matrix {
        short m[3][3];
        long t[3];
    };
    struct Model {
        unsigned char active, flag1, flag2, flag3, shade;
        unsigned short tpage, clut;
        void *data;
        struct Matrix coord;
        unsigned char work[64];
        struct Matrix local;
    };
    struct Preview {
        unsigned short tpage, clut;
        char pad4[16];
        int fade;
        char pad24[4];
        signed char active;
        void *data;
        char pad36[8];
        char ring[312];
    } *preview = state;
    struct Draw {
        char pad[8];
        unsigned long *ot;
    } *ctx = draw;
    struct View {
        short x, y, w, h;
        char work[148];
        struct Vector3 position;
        short angle1, angle2;
        char pad172[16];
        short left, top, width, height;
        short x0, x1, y0, y1, distance, far_clip;
        signed char show_ring, blend;
        unsigned long color;
    } *view = camera;
    struct Matrix transform;
    struct Vector3 v;
    struct Model model;
    int fade;
    int height;
    void *p;

    if (!preview->active)
        return;

    matrix_set_identity(&transform);
    matrix_rotate_local_y(&transform, -view->angle2);
    matrix_rotate_local_x(&transform, -view->angle1);
    {
        struct Matrix *m = &transform;
        int x = view->position.x;
        int y = view->position.y;
        int z = view->position.z;
        int left, top, w, h;

        v.x = x;
        v.y = y;
        v.z = z;
        matrix_translate_local(m, &v);
        left = view->left;
        top = view->top;
        w = view->width;
        h = view->height;
        view->x = left;
        view->y = top;
        view->w = w;
        view->h = h;
        projection_set_bounds(view, view->x0, view->x1, view->y0, view->y1,
                      view->distance, view->far_clip);
        camera_setup_render_target(view, m, ctx->ot, 16);
    }

    model.active = 1;
    model.flag1 = 0;
    model.flag2 = 0;
    model.flag3 = 1;
    model.data = preview->data;
    model.tpage = preview->tpage;
    model.clut = preview->clut;
    model.shade = 64;
    if (preview->fade >= 0) {
        fade = preview->fade;
        if (fade > 4096)
            fade = 4096;
        model.shade = (4096 - fade) / 64;
    }

    matrix_set_identity(&model.coord);
    height = compute_scaled_front_wheel_height_delta(model.data);
    v.x = 0;
    v.y = height;
    v.z = 0;
    p = &v;
    matrix_translate_local(&model.coord, p);
    p = &model;
    initialize_four_wheel_transforms(p);
    matrix_set_identity(&model.local);
    render_vehicle_model_lod(view, p, 0);

    if (view->show_ring) {
        matrix_set_identity(&transform);
        matrix_rotate_local_x(&transform, -view->angle1);
        {
            struct Matrix *m = &transform;
            int x = view->position.x;
            int y = view->position.y;
            int z = view->position.z;

            v.x = x;
            v.y = y;
            v.z = z;
            matrix_translate_local(m, &v);
            camera_setup_render_target(view, m, ctx->ot, 16);
        }
        drawArcadeRing(preview->ring, ctx->ot + 40, view, view->blend != 0, view->color);
    }
}

unsigned int gtmenu_init_car_preview(unsigned char *state, const GTMenuCarPreviewConfig *config)
{
    struct Triple {
        unsigned int words[3];
    };

    state[29] = 0;
    *(unsigned short *)state = config->clut;
    *(unsigned short *)(state + 2) = config->page;
    state[16] = config->texture_page;
    *(struct Triple *)(state + 32) = *(const struct Triple *)config;
    state[28] = 0;
    state[17] = 0;
    state[356] = 0;
    return initArcadeRingGeometry(state + 44, 0x60000);
}

void GTMenuDeactivateCarPreview(char *arg0)
{
    *(unsigned char *)((char *)arg0 + 28) = 0;
}

typedef struct {
    unsigned char pad_0x0[10];
    unsigned short field_0xa;
    unsigned short field_0xc;
    unsigned short field_0xe;
    unsigned char pad_0x10[12];
    unsigned short field_0x1c;
} GTMenuPreviewGarageSetupView;
typedef struct {
    unsigned short field_0x0;
    unsigned short field_0x2;
    unsigned short field_0x4;
    unsigned short field_0x6;
} GTMenuPreviewSpecRecordView;
typedef struct {
    unsigned char pad_0x0[8];
    unsigned short field_0x8;
    unsigned short field_0xa;
} GTMenuPreviewTable3Row;
typedef struct {
    unsigned char pad_0x0[4];
    unsigned short field_0x4;
    unsigned short field_0x6;
    unsigned short field_0x8;
    unsigned char pad_0xa[34];
    unsigned short field_0x2c;
} GTMenuPreviewTable6Row;
extern int g_gtmenu_panel_record_value_format;

void gtmenu_ensure_current_garage_car_preview(void *data)
{
    struct Preview {
        char pad[29];
        signed char current;
    };
    struct Preview *preview = data;
    unsigned char *base = &g_race_block_base;
    GarageSlot *garage = (GarageSlot *)(base + 15476);
    int selected = garage->selected;

    if (selected >= 0 && !preview->current) {
        GarageEntry *entry = &garage->entries[selected];
        unsigned int car_id = entry->model_id;
        int color = GTMenuFindCarVariantIndex(car_id, entry->variant);
        unsigned int arg = entry->finish_time;
        GTMenuLoadCarPreview(preview, car_id, color, selected, 1, entry->setup.id, arg);
    }
}

extern unsigned short *volume_find_pair_by_key(unsigned int);
extern void volume_read_entry(int, void *);
extern void volume_read_entry_alt(int, void *);
extern void *tim_upload_clut_to_rect(void *, void *);
extern void *tim_upload_pixels_to_rect(void *, void *);
extern void relocate_car_model_and_set_texture_page(void *, int);
extern void get_default_wheel_geometry_params(void *, void *, void *);
extern void build_front_and_rear_wheel_geometry(void *, void *, void *);
extern void processTextureRect(void *, void *, int);
extern unsigned int load_wheel_file_by_code(unsigned int, void *);
extern unsigned int place_tim_on_texture_page(void *, int, int);
extern unsigned int set_palette_entry_from_rgb555(unsigned int *, int, unsigned int);
static void gtmenu_build_stock_car_preview_info(void *, unsigned int);
static void gtmenu_build_garage_car_preview_info(unsigned int, unsigned int, GTMenuPreviewGarageSetupView *, unsigned int, GTMenuPreviewSpecRecordView *);

void GTMenuLoadCarPreview(void *data, unsigned int id, int color, int index, int use_source, unsigned int source, int arg)
{
    struct Preview {
        int pad, model, texture;
        unsigned int id;
        signed char page, color;
        short pad2;
        int value;
        short width, height;
        char ready, current;
        short pad3;
        unsigned int *palette;
        unsigned char *images;
        unsigned short *work;
        char pad4[314];
        unsigned char spec[448];
        unsigned char record[110];
        unsigned char info[1];
    };
    short front[4], rear[4];
    struct { short x, y, w, h; } rect;
    unsigned short settings[66];
    unsigned short *key = volume_find_pair_by_key(id);
    unsigned int *palette = ((struct Preview *)data)->palette;
    unsigned char *images = ((struct Preview *)data)->images;
    unsigned short *work = ((struct Preview *)data)->work;
    unsigned int *block, *pixels;
    int page;

    ((struct Preview *)data)->model = key[2];
    ((struct Preview *)data)->texture = key[3];
    ((struct Preview *)data)->id = id;
    ((struct Preview *)data)->color = color;
    page = ((struct Preview *)data)->page;
    ((struct Preview *)data)->current = 0;
    ((struct Preview *)data)->value = arg;

    volume_read_entry(((struct Preview *)data)->texture, palette);
    block = palette + 2;
    rect.x = 576;
    rect.y = 164;
    rect.w = ((unsigned short *)block)[4];
    rect.h = ((unsigned short *)block)[5];
    tim_upload_clut_to_rect(palette, &rect);

    pixels = (unsigned int *)((char *)block + palette[2]);
    rect.x = 576;
    rect.y = 165;
    rect.w = ((unsigned short *)pixels)[4];
    rect.h = ((unsigned short *)pixels)[5];
    tim_upload_pixels_to_rect(palette, &rect);
    ((struct Preview *)data)->width = ((unsigned short *)pixels)[4] * 4;
    ((struct Preview *)data)->height = ((unsigned short *)pixels)[5];

    volume_read_entry_alt(((struct Preview *)data)->model, palette);
    volume_read_entry_alt(((struct Preview *)data)->model + 1, images);
    relocate_car_model_and_set_texture_page(palette, page);
    get_default_wheel_geometry_params(palette, front, rear);
    build_front_and_rear_wheel_geometry(palette + 16, front, rear);
    rect.x = ((unsigned int)page % 16) << 6;
    rect.y = ((page >> 4) & 1) << 8;
    rect.w = 64;
    rect.h = 224;
    processTextureRect(&rect, images + 17312, 0);
    ((struct Preview *)data)->ready = 1;
    GTMenuApplyPreviewCarColor((CarPaletteState *)data, ((struct Preview *)data)->color);

    if (use_source && (source & ~0x1f00)) {
        load_wheel_file_by_code(source, work);
        place_tim_on_texture_page(work, page, 1);
        set_palette_entry_from_rgb555(palette, 0, work[10]);
    }

    if (index < 0) {
        initialize_car_record_from_id(id, settings);
        buildCarSettingsFromRecord(settings, ((struct Preview *)data)->spec);
        compute_car_max_power(((struct Preview *)data)->spec, ((struct Preview *)data)->record);
        gtmenu_build_stock_car_preview_info(((struct Preview *)data)->info, id);
    } else {
        unsigned char *base = &g_race_block_base;
        GarageSlot *garage = (GarageSlot *)(base + 15476);
        GarageEntry *entry = &garage->entries[index];
        unsigned char *spec = ((struct Preview *)data)->spec;
        GTMenuPreviewSpecRecordView *record;
        unsigned int car_id;

        buildCarSettingsFromRecord(&entry->setup, spec);
        record = (GTMenuPreviewSpecRecordView *)((struct Preview *)data)->record;
        compute_car_max_power(spec, record);
        car_id = entry->car_id;
        gtmenu_build_garage_car_preview_info((unsigned int)((struct Preview *)data)->info, car_id,
                      (GTMenuPreviewGarageSetupView *)&entry->setup, (unsigned int)spec, record);
        if (index == garage->selected)
            ((struct Preview *)data)->current = 1;
    }
}

extern short race_wheel_offsets_by_car_flags[];

static void gtmenu_update_preview_wheels(void *arg1, unsigned int source, int index)
{
    struct Preview {
        char pad[16];
        signed char slot;
        char pad2[15];
        unsigned int *palette;
        int pad3;
        unsigned short *work;
    };
    struct Preview *preview = arg1;
    unsigned short *work = preview->work;
    unsigned int *palette = preview->palette;
    short front[4], rear[4];
    int offset;

    load_wheel_file_by_code(source, work);
    place_tim_on_texture_page(work, preview->slot, 1);
    set_palette_entry_from_rgb555(palette, 0, work[10]);
    offset = race_wheel_offsets_by_car_flags[index];
    get_default_wheel_geometry_params(palette, front, rear);
    front[3] = rear[3] = offset;
    build_front_and_rear_wheel_geometry(palette + 16, front, rear);
}

static void gtmenu_build_stock_car_preview_info(void *dest, unsigned int car_id)
{
    struct CarInfo {
        unsigned short type;
        unsigned int values[9];
        unsigned int id;
        unsigned int extra[4];
    } *info = dest;
    unsigned short settings[66];
    struct PanelInfo *panel;
    unsigned short *row3, *row5, *row6;
    unsigned char *row13;

    panel = (struct PanelInfo *)table_directory_find_entry_by_key(get_car_data_table_directory(), 30, car_id);
    initialize_car_record_from_id(car_id, settings);
    row3 = table_lookup_row(3, settings[5]);
    row5 = table_lookup_row(5, settings[14]);
    row6 = table_lookup_row(6, settings[6]);
    row13 = table_lookup_row(13, settings[7]);

    info->type = panel->type;
    info->values[0] = row3[4];
    info->values[1] = row3[5];
    info->values[2] = row5[13];
    info->values[3] = row3[7];
    info->values[4] = row6[22];
    info->values[5] = row13[8];
    info->values[6] = row6[2];
    info->values[7] = row6[4];
    info->values[8] = row6[3];
    info->extra[0] = row6[23];
    info->extra[1] = row6[24] * 10;
    info->extra[2] = row6[25];
    info->extra[3] = row6[26];
    info->id = panel->id;
}

static void gtmenu_build_garage_car_preview_info(unsigned int arg1, unsigned int arg2, GTMenuPreviewGarageSetupView *arg3, unsigned int arg4, GTMenuPreviewSpecRecordView *record)
{
    unsigned int var2;
    struct PanelInfo *var3;
    unsigned int var4;
    GTMenuPreviewTable3Row *var5;
    unsigned int var6;
    unsigned int var7;
    unsigned int var8;
    GTMenuPreviewTable6Row *var9;
    unsigned int var10;
    unsigned int var11;
    unsigned short var12;
    unsigned int var13;
    unsigned int var14;
    unsigned int var15;
    unsigned int var16;
    unsigned int var17;
    unsigned int var18;
    unsigned int var19;
    unsigned int var20;
    unsigned int var21;
    unsigned int var22;
    unsigned int var23;
    unsigned int var24;
    unsigned int var25;
    int var26;
    unsigned int var27;
    int var28;
    unsigned short var29;
    unsigned int var30;
    unsigned char text[64];

    var2 = get_car_data_table_directory();
    var3 = (struct PanelInfo *)table_directory_find_entry_by_key(var2, 30, arg2);
    var4 = arg3->field_0xa;
    var5 = (GTMenuPreviewTable3Row *)table_lookup_row(3, var4);
    var6 = arg3->field_0x1c;
    var7 = table_lookup_row(5, var6);
    var8 = arg3->field_0xc;
    var9 = (GTMenuPreviewTable6Row *)table_lookup_row(6, var8);
    var10 = arg3->field_0xe;
    var11 = table_lookup_row(13, var10);
    var12 = var3->type;
    *(unsigned short *)(void *)arg1 = var12;
    var13 = var5->field_0x8;
    *(unsigned int *)(void *)(arg1 + 4) = var13;
    var14 = var5->field_0xa;
    *(unsigned int *)(void *)(arg1 + 8) = var14;
    var15 = *(unsigned short *)(void *)(var7 + 26);
    *(unsigned int *)(void *)(arg1 + 12) = var15;
    var16 = var9->field_0x2c;
    *(unsigned int *)(void *)(arg1 + 20) = var16;
    var17 = *(unsigned char *)(void *)(var11 + 8);
    *(unsigned int *)(void *)(arg1 + 24) = var17;
    var18 = var9->field_0x4;
    *(unsigned int *)(void *)(arg1 + 28) = var18;
    var19 = var9->field_0x8;
    *(unsigned int *)(void *)(arg1 + 32) = var19;
    var20 = var9->field_0x6;
    *(unsigned int *)(void *)(arg1 + 36) = var20;
    var21 = (unsigned int)(int)*(short *)(void *)(arg4 + 90);
    *(unsigned int *)(void *)(arg1 + 16) = var21;
    var22 = record->field_0x0;
    *(unsigned int *)(void *)(arg1 + 44) = var22;
    var23 = record->field_0x2;
    *(unsigned int *)(void *)(arg1 + 48) = var23;
    var24 = record->field_0x4;
    *(unsigned int *)(void *)(arg1 + 56) = 0xffffffff;
    *(unsigned int *)(void *)(arg1 + 52) = var24;
    var25 = record->field_0x6;
    crt_sprintf_gtos_alias(text, &g_gtmenu_panel_record_value_format, var25);
    var26 = 0;
    var27 = arg1;
    for (;;) {
        var28 = crt_strlen(text);
        if (var26 >= var28) {
            break;
        }
        var29 = (unsigned short)(short)(char)text[var26];
        *(unsigned short *)(void *)(var27 + 60) = var29;
        var26 += 1;
        var27 += 2;
    }
    *(unsigned short *)(void *)(arg1 + ((unsigned int)var26 << 1) + 60) = 0;
    var30 = var3->id;
    *(unsigned int *)(void *)(arg1 + 40) = var30;
}

static int s_gtmenu_car_preview_empty_text = 0;

unsigned int gtmenu_get_preview_engine_text_first(CarPaletteState *preview)
{
    unsigned int result;

    if (preview->loaded)
        result = get_loaded_packed_text_entry(preview->engine_text[0]);
    else
        result = (unsigned int)&s_gtmenu_car_preview_empty_text;
    return result;
}


unsigned int GTMenuGetPreviewEngineTextSecond(CarPaletteState *preview)
{
    unsigned int result;

    if (preview->loaded)
        result = get_loaded_packed_text_entry(preview->engine_text[1]);
    else
        result = (unsigned int)&s_gtmenu_car_preview_empty_text;
    return result;
}


unsigned int gtmenu_get_preview_engine_text_third(CarPaletteState *preview)
{
    unsigned int result;

    if (preview->loaded)
        result = get_loaded_packed_text_entry(preview->engine_text[2]);
    else
        result = (unsigned int)&s_gtmenu_car_preview_empty_text;
    return result;
}

unsigned int gtmenu_get_preview_torque_rpm_text(CarPaletteState *preview)
{
    int index = preview->torque_text_index;
    if (index < 0)
        return (unsigned int)preview->torque_text;
    return get_loaded_packed_text_entry(index);
}

extern int frame_timer_read(void);
extern void on_pre_update__11psxViewLoop(void *);
extern short g_title_ctx_ptr;
extern struct GTMenuStateBox g_gtmenu_box_b;

void on_pre_update__6GTMenu(void *arg0)
{
    struct MenuContext {
        unsigned char pad0[64];
        int field_40;
        unsigned char pad1[46];
        short field_72;
        signed char cb_active;
        unsigned char pad2[3];
        int (*cb)(void *, int, int);
        void *cb_arg;
        unsigned char pad3[24];
        unsigned int field_98;
        unsigned char pad4[260];
        unsigned int field_1a0;
        unsigned int field_1a4;
        unsigned int field_1a8;
        unsigned int field_1ac;
        signed char field_1b0;
        signed char field_1b1;
        short pad_1b2;
        unsigned int field_1b4;
        unsigned int field_1b8;
        int field_1bc;
        unsigned int field_1c0;
        signed char state;
        unsigned char pad_1c5[3];
        unsigned int field_1c8;
        signed char field_1cc;
        signed char field_1cd;
        short field_1ce;
        unsigned char field_1d0[300];
        unsigned char panel[40];
        unsigned char preview[1328];
        unsigned int field_854;
        unsigned int field_858;
    };
    struct MenuContext *self = arg0;
    int dirty;

    self->field_854 = frame_timer_read();
    on_pre_update__11psxViewLoop(self);
    dirty = 0;

    if (self->cb_active) {
        self->cb_active = self->cb(self->cb_arg, 1, 0);
    }

    GTMenuDrawCurrentEventPanels(self->panel, self->field_98);

    if (self->field_1cc == 1) {
        gtmenu_update_preview_wheels(self->preview, self->field_1c8, self->field_1cd);
        dirty = 1;
    }

    if (self->state == 1) {
        unsigned int first;
        unsigned int second;
        int has_first;
        int has_second;
        int cond;

        GTMenuSwitchPanelEvent((struct GtMenuEventPanel *)self->panel, self->field_1bc, self->field_1c0);
        first = GTMenuFindEntryPanelCursorTarget(self->panel);
        second = GTMenuFindItemPanelCursorTarget(self->panel);

        has_first = g_title_ctx_ptr > 0;
        cond = first ? (self->field_1c0 & has_first) : 0;
        if (cond) {
            self->field_1ce = 1;
            gtmenu_set_cursor_target(self->field_1d0, (void *)first);
        } else {
            has_second = g_gtmenu_box_b.count > 0;
            cond = second ? (self->field_1c0 & has_second) : 0;
            if (cond) {
                self->field_1ce = 2;
                gtmenu_set_cursor_target(self->field_1d0, (void *)second);
            } else {
                gtmenu_refresh_cursor_target(self->field_1d0);
            }
        }

        dirty = 1;
        self->state = 0;
        if (self->field_1b0 > 0) {
            gtmenu_configure_panel(self->panel, self->field_1a0, self->field_1a4, self->field_1a8,
                          self->field_1ac, self->field_1b1 != 0, self->field_1b4, self->field_1b8);
        }
        self->field_1b0 = 0;
    }

    if (self->state == 0) {
        switch (self->field_1b0) {
        case 0:
            break;
        case 1:
            gtmenu_configure_panel(self->panel, self->field_1a0, self->field_1a4, self->field_1a8,
                          self->field_1ac, self->field_1b1 != 0, self->field_1b4, self->field_1b8);
            dirty = 1;
            self->field_1b0 = 0;
            break;
        default:
            self->field_1b0--;
            break;
        }
    }

    if (dirty) {
        self->field_72 = 4;
    }
    if (self->field_72 > 0) {
        self->field_40 = 0;
    }
    self->field_858 = frame_timer_read();
}

unsigned int GTMenuTryRegisterUpdateCallback(unsigned int arg1, unsigned int arg2, unsigned int arg3)
{
    unsigned int var1;
    unsigned char var2;

    var1 = arg1 + 116;
    var2 = *(signed char *)(void *)var1 != 0;
    if (var2) {
        return 0;
    }
    *(unsigned char *)(void *)var1 = 1;
    *(unsigned int *)(void *)(arg1 + 120) = arg2;
    *(unsigned int *)(void *)(arg1 + 124) = arg3;
    return 1;
}

void GTMenuStopUpdateCallback(unsigned int arg1, unsigned int arg2)
{
    unsigned int entry1;
    unsigned int var1;
    char var2;
    unsigned int var3;
    unsigned int var4;
    unsigned int var5;

    var1 = arg1 + 116;
    var2 = *(char *)(void *)var1;
    if (var2 != 0) {
        var3 = *(unsigned int *)(void *)(arg1 + 120);
        var4 = *(unsigned int *)(void *)(arg1 + 124);
        var5 = ((int (*)())var3)(var4, 0, 2, entry1);
        *(unsigned char *)(void *)var1 = 0;
    }
}
