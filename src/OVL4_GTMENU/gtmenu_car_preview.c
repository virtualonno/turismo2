/*
 * GT Mode 3D car preview loader, CLUT paint/wheel variant binding,
 * turntable camera state, and VRAM texture-page staging.
#include "volume_directory.h"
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

void gtmenu_draw_car_color_swatches(CarPaletteState * const preview, unsigned int ot, int x, int y)
{
    struct GTMenuGradientSwatch grad;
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
        RowRect *rect;
        struct GTMenuPolyLineBox *line;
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

        rect = (RowRect *)menu_alloc_clip((void *)ot, 0);
        rect->x = x;
        rect->y = y;
        rect->w = 10;
        rect->h = 8;

        shade = (i == preview->color) ? 180 : 70;
        line = (struct GTMenuPolyLineBox *)gpu_alloc_flat_polyline5(ot, shade | (shade << 8) | (shade << 16));
        line->x0 = line->x3 = line->x4 = x - 1;
        line->x1 = line->x2 = x + 10;
        line->y0 = line->y1 = line->y4 = y - 1;
        line->y2 = line->y3 = y + 8;
        i++;
    }
    gpu_alloc_draw_mode((unsigned long *)ot, 544);
}

/* Sets up the GT Mode garage/dealer viewport projection and turntable matrix,
 * updates four-wheel transforms, renders vehicle LOD geometry, and draws the ring. */
void gtmenu_render_car_preview(void *state, void *draw, void *camera)
{
    struct GTMenuPreviewRenderState *preview = state;
    struct GTMenuPreviewDrawCtx *ctx = draw;
    struct GTMenuPreviewCameraView *view = camera;
    struct GTMenuPreviewMatrix transform;
    struct GTMenuPreviewVector v;
    struct GTMenuPreviewModel model;
    int fade;
    int height;
    void *p;

    if (!preview->active)
        return;

    matrix_set_identity(&transform);
    matrix_rotate_local_y(&transform, -view->angle2);
    matrix_rotate_local_x(&transform, -view->angle1);
    {
        struct GTMenuPreviewMatrix *m = &transform;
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
            struct GTMenuPreviewMatrix *m = &transform;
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
    state[29] = 0;
    *(unsigned short *)state = config->clut;
    *(unsigned short *)(state + 2) = config->page;
    state[16] = config->texture_page;
    *(struct GTMenuPreviewTriple *)(state + 32) = *(const struct GTMenuPreviewTriple *)config;
    state[28] = 0;
    state[17] = 0;
    state[356] = 0;
    return initArcadeRingGeometry(state + 44, 0x60000);
}

void GTMenuDeactivateCarPreview(char *preview_state)
{
    preview_state[28] = 0;
}

void gtmenu_ensure_current_garage_car_preview(void *data)
{
    struct GTMenuPreviewLoadState *preview = data;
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

static void gtmenu_build_stock_car_preview_info(struct GTMenuCarInfo *, unsigned int);
static void gtmenu_build_garage_car_preview_info(unsigned int, unsigned int, GTMenuPreviewGarageSetupView *, unsigned int, GTMenuPreviewSpecRecordView *);

void GTMenuLoadCarPreview(void *data, unsigned int id, int color, int index, int use_source, unsigned int source, int arg)
{
    short front[4], rear[4];
    RowRect rect;
    unsigned short settings[66];
    unsigned short *key = volume_find_pair_by_key(id);
    unsigned int *palette = ((struct GTMenuPreviewLoadState *)data)->palette;
    unsigned char *images = ((struct GTMenuPreviewLoadState *)data)->images;
    unsigned short *work = ((struct GTMenuPreviewLoadState *)data)->work;
    unsigned int *block, *pixels;
    int page;

    ((struct GTMenuPreviewLoadState *)data)->model = key[2];
    ((struct GTMenuPreviewLoadState *)data)->texture = key[3];
    ((struct GTMenuPreviewLoadState *)data)->id = id;
    ((struct GTMenuPreviewLoadState *)data)->color = color;
    page = ((struct GTMenuPreviewLoadState *)data)->page;
    ((struct GTMenuPreviewLoadState *)data)->current = 0;
    ((struct GTMenuPreviewLoadState *)data)->value = arg;

    volume_read_entry(((struct GTMenuPreviewLoadState *)data)->texture, palette);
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
    ((struct GTMenuPreviewLoadState *)data)->width = ((unsigned short *)pixels)[4] * 4;
    ((struct GTMenuPreviewLoadState *)data)->height = ((unsigned short *)pixels)[5];

    volume_inflate_entry(((struct GTMenuPreviewLoadState *)data)->model, palette);
    volume_inflate_entry(((struct GTMenuPreviewLoadState *)data)->model + 1, images);
    relocate_car_model_and_set_texture_page(palette, page);
    get_default_wheel_geometry_params(palette, front, rear);
    build_front_and_rear_wheel_geometry(palette + 16, front, rear);
    rect.x = ((unsigned int)page % 16) << 6;
    rect.y = ((page >> 4) & 1) << 8;
    rect.w = 64;
    rect.h = 224;
    processTextureRect(&rect, images + 17312, 0);
    ((struct GTMenuPreviewLoadState *)data)->ready = 1;
    GTMenuApplyPreviewCarColor((CarPaletteState *)data, ((struct GTMenuPreviewLoadState *)data)->color);

    if (use_source && (source & ~0x1f00)) {
        load_wheel_file_by_code(source, work);
        place_tim_on_texture_page(work, page, 1);
        set_palette_entry_from_rgb555(palette, 0, work[10]);
    }

    if (index < 0) {
        initialize_car_record_from_id(id, settings);
        buildCarSettingsFromRecord(settings, ((struct GTMenuPreviewLoadState *)data)->spec);
        compute_car_max_power(((struct GTMenuPreviewLoadState *)data)->spec, (unsigned short *)((struct GTMenuPreviewLoadState *)data)->record);
        gtmenu_build_stock_car_preview_info(((struct GTMenuPreviewLoadState *)data)->info, id);
    } else {
        unsigned char *base = &g_race_block_base;
        GarageSlot *garage = (GarageSlot *)(base + 15476);
        GarageEntry *entry = &garage->entries[index];
        unsigned char *spec = ((struct GTMenuPreviewLoadState *)data)->spec;
        GTMenuPreviewSpecRecordView *record;
        unsigned int car_id;

        buildCarSettingsFromRecord(&entry->setup, spec);
        record = (GTMenuPreviewSpecRecordView *)((struct GTMenuPreviewLoadState *)data)->record;
        compute_car_max_power(spec, (unsigned short *)record);
        car_id = entry->car_id;
        gtmenu_build_garage_car_preview_info((unsigned int)((struct GTMenuPreviewLoadState *)data)->info, car_id,
                      (GTMenuPreviewGarageSetupView *)&entry->setup, (unsigned int)spec, record);
        if (index == garage->selected)
            ((struct GTMenuPreviewLoadState *)data)->current = 1;
    }
}

static void gtmenu_update_preview_wheels(void *preview_ptr, unsigned int source, int index)
{
    struct GTMenuPreviewLoadState *preview = preview_ptr;
    unsigned short *work = preview->work;
    unsigned int *palette = preview->palette;
    short front[4], rear[4];
    int offset;

    load_wheel_file_by_code(source, work);
    place_tim_on_texture_page(work, preview->page, 1);
    set_palette_entry_from_rgb555(palette, 0, work[10]);
    offset = race_wheel_offsets_by_car_flags[index];
    get_default_wheel_geometry_params(palette, front, rear);
    front[3] = rear[3] = offset;
    build_front_and_rear_wheel_geometry(palette + 16, front, rear);
}

static void gtmenu_build_stock_car_preview_info(struct GTMenuCarInfo *dest, unsigned int car_id)
{
    struct GTMenuCarInfo *info = dest;
    unsigned short settings[66];
    struct PanelInfo *panel;
    unsigned short *row3, *row5, *row6;
    unsigned char *row13;

    panel = (struct PanelInfo *)table_directory_find_entry_by_key((struct TableDirectory *)get_car_data_table_directory(), 30, car_id);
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

static void gtmenu_build_garage_car_preview_info(unsigned int info_addr, unsigned int car_id, GTMenuPreviewGarageSetupView *setup, unsigned int spec_addr, GTMenuPreviewSpecRecordView *record)
{
    unsigned int table_dir;
    struct PanelInfo *panel_info;
    unsigned int dim_id;
    GTMenuPreviewTable3Row *dim_row;
    unsigned int rmod_id;
    unsigned int rmod_row;
    unsigned int eng_id;
    GTMenuPreviewTable6Row *eng_row;
    unsigned int drv_id;
    unsigned int drv_row;
    unsigned short car_type;
    unsigned int length_mm;
    unsigned int width_mm;
    unsigned int height_mm;
    unsigned int displacement_cc;
    unsigned int drivetrain_code;
    unsigned int engine_type_text;
    unsigned int valvetrain_text;
    unsigned int aspiration_text;
    unsigned int weight_kg;
    unsigned int max_power;
    unsigned int power_rpm;
    unsigned int max_torque;
    unsigned int torque_rpm;
    int char_idx;
    unsigned int dst_addr;
    int text_len;
    unsigned short wide_ch;
    unsigned int panel_id;
    unsigned char text[64];

    table_dir = get_car_data_table_directory();
    panel_info = (struct PanelInfo *)table_directory_find_entry_by_key((struct TableDirectory *)table_dir, 30, car_id);
    dim_id = setup->dimensions_id;
    dim_row = (GTMenuPreviewTable3Row *)table_lookup_row(3, dim_id);
    rmod_id = setup->racing_mod_id;
    rmod_row = (unsigned int)table_lookup_row(5, rmod_id);
    eng_id = setup->engine_id;
    eng_row = (GTMenuPreviewTable6Row *)table_lookup_row(6, eng_id);
    drv_id = setup->drivetrain_id;
    drv_row = (unsigned int)table_lookup_row(13, drv_id);
    car_type = panel_info->type;
    *(unsigned short *)(void *)info_addr = car_type;
    length_mm = dim_row->length_mm;
    *(unsigned int *)(void *)(info_addr + 4) = length_mm;
    width_mm = dim_row->width_mm;
    *(unsigned int *)(void *)(info_addr + 8) = width_mm;
    height_mm = *(unsigned short *)(void *)(rmod_row + 26);
    *(unsigned int *)(void *)(info_addr + 12) = height_mm;
    displacement_cc = eng_row->displacement_cc;
    *(unsigned int *)(void *)(info_addr + 20) = displacement_cc;
    drivetrain_code = *(unsigned char *)(void *)(drv_row + 8);
    *(unsigned int *)(void *)(info_addr + 24) = drivetrain_code;
    engine_type_text = eng_row->engine_type_text;
    *(unsigned int *)(void *)(info_addr + 28) = engine_type_text;
    valvetrain_text = eng_row->valvetrain_text;
    *(unsigned int *)(void *)(info_addr + 32) = valvetrain_text;
    aspiration_text = eng_row->aspiration_text;
    *(unsigned int *)(void *)(info_addr + 36) = aspiration_text;
    weight_kg = (unsigned int)(int)*(short *)(void *)(spec_addr + 90);
    *(unsigned int *)(void *)(info_addr + 16) = weight_kg;
    max_power = record->max_power;
    *(unsigned int *)(void *)(info_addr + 44) = max_power;
    power_rpm = record->power_rpm;
    *(unsigned int *)(void *)(info_addr + 48) = power_rpm;
    max_torque = record->max_torque;
    *(unsigned int *)(void *)(info_addr + 56) = 0xffffffff;
    *(unsigned int *)(void *)(info_addr + 52) = max_torque;
    torque_rpm = record->torque_rpm;
    crt_sprintf_gtos_alias((char *)text, (const char *)&g_gtmenu_panel_record_value_format, torque_rpm);
    char_idx = 0;
    dst_addr = info_addr;
    for (;;) {
        text_len = crt_strlen((const char *)text);
        if (char_idx >= text_len) {
            break;
        }
        wide_ch = (unsigned short)(short)(char)text[char_idx];
        *(unsigned short *)(void *)(dst_addr + 60) = wide_ch;
        char_idx += 1;
        dst_addr += 2;
    }
    *(unsigned short *)(void *)(info_addr + ((unsigned int)char_idx << 1) + 60) = 0;
    panel_id = panel_info->id;
    *(unsigned int *)(void *)(info_addr + 40) = panel_id;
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

void on_pre_update__6GTMenu(void *menu_ptr)
{
    struct GTMenuPreUpdateContext *self = menu_ptr;
    int dirty;

    self->pre_update_start_tick = frame_timer_read();
    on_pre_update__11psxViewLoop(self);
    dirty = 0;

    if (self->cb_active) {
        self->cb_active = self->cb(self->cb_arg, 1, 0);
    }

    GTMenuDrawCurrentEventPanels(self->panel, self->ot);

    if (self->wheel_update_pending == 1) {
        gtmenu_update_preview_wheels(self->preview, self->pending_wheel_source, self->wheel_offset_index);
        dirty = 1;
    }

    if (self->state == 1) {
        unsigned int first;
        unsigned int second;
        int has_first;
        int has_second;
        int cond;

        GTMenuSwitchPanelEvent((struct GtMenuEventPanel *)self->panel, self->pending_event_index, self->pending_event_keep);
        first = GTMenuFindEntryPanelCursorTarget(self->panel);
        second = GTMenuFindItemPanelCursorTarget(self->panel);

        has_first = g_title_ctx_ptr > 0;
        cond = first ? (self->pending_event_keep & has_first) : 0;
        if (cond) {
            self->active_list_mode = 1;
            gtmenu_set_cursor_target(self->cursor, (void *)first);
        } else {
            has_second = g_gtmenu_box_b.count > 0;
            cond = second ? (self->pending_event_keep & has_second) : 0;
            if (cond) {
                self->active_list_mode = 2;
                gtmenu_set_cursor_target(self->cursor, (void *)second);
            } else {
                gtmenu_refresh_cursor_target(self->cursor);
            }
        }

        dirty = 1;
        self->state = 0;
        if (self->pending_configure_countdown > 0) {
            gtmenu_configure_panel((struct GtMenuPanel *)self->panel, self->pending_model_id, self->pending_base_car_id, self->pending_color,
                          self->pending_garage_index, self->pending_use_wheels != 0, self->pending_wheel_code, self->pending_garage_value);
        }
        self->pending_configure_countdown = 0;
    }

    if (self->state == 0) {
        switch (self->pending_configure_countdown) {
        case 0:
            break;
        case 1:
            gtmenu_configure_panel((struct GtMenuPanel *)self->panel, self->pending_model_id, self->pending_base_car_id, self->pending_color,
                          self->pending_garage_index, self->pending_use_wheels != 0, self->pending_wheel_code, self->pending_garage_value);
            dirty = 1;
            self->pending_configure_countdown = 0;
            break;
        default:
            self->pending_configure_countdown--;
            break;
        }
    }

    if (dirty) {
        self->dirty_frames = 4;
    }
    if (self->dirty_frames > 0) {
        self->frame_skip_counter = 0;
    }
    self->pre_update_end_tick = frame_timer_read();
}

unsigned int GTMenuTryRegisterUpdateCallback(unsigned int menu_addr, unsigned int callback, unsigned int callback_arg)
{
    unsigned int active_addr;
    unsigned char is_active;

    active_addr = menu_addr + 116;
    is_active = *(signed char *)(void *)active_addr != 0;
    if (is_active) {
        return 0;
    }
    *(unsigned char *)(void *)active_addr = 1;
    *(unsigned int *)(void *)(menu_addr + 120) = callback;
    *(unsigned int *)(void *)(menu_addr + 124) = callback_arg;
    return 1;
}

void GTMenuStopUpdateCallback(unsigned int menu_addr, unsigned int unused_arg)
{
    unsigned int extra_arg;
    unsigned int active_addr;
    char is_active;
    unsigned int callback_fn;
    unsigned int callback_arg;
    unsigned int callback_result;

    active_addr = menu_addr + 116;
    is_active = *(char *)(void *)active_addr;
    if (is_active != 0) {
        callback_fn = *(unsigned int *)(void *)(menu_addr + 120);
        callback_arg = *(unsigned int *)(void *)(menu_addr + 124);
        callback_result = ((int (*)())callback_fn)(callback_arg, 0, 2, extra_arg);
        *(unsigned char *)(void *)active_addr = 0;
    }
}
