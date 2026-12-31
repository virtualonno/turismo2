#include "arcade/arcade_ring.h"

/*
 * GT Mode 3D car preview loader, CLUT paint/wheel variant binding,
 * turntable camera state, and VRAM texture-page staging.
#include "cd/volume_directory.h"
 */
#include "gtmenu_hooks_internal.h"
#include "render/projection_api.h"
#include "race/race_session.h"

struct GTMenuPreviewSpecValues {
    short car_spec_values[45];
    short weight_kg;
};

struct GTMenuPreviewRacingModRow {
    short racing_mod_parameters[13];
    unsigned short ride_height;
};

struct GTMenuPreviewDrivetrainRow {
    unsigned short drivetrain_parameters[4];
    unsigned char drivetrain_code;
};

struct GTMenuUpdateCallbackState {
    unsigned int view_loop_words[28];
    signed char phase;
    signed char exit_flag;
    short fade_timer;
    signed char callback_active;
    unsigned int callback;
    unsigned int callback_argument;
};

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

void transfer_texture_page_clut_bank(unsigned int clut_data, unsigned int texture_page, unsigned int clut_bank_index);
void blend_masked_clut_256(unsigned short *dst, unsigned short *src, unsigned int target_rgb, unsigned int blend_weight);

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
    GTMenuCenteredSprite *sprite = (GTMenuCenteredSprite *)ot_alloc_sprite(ot, 0x808080);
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

        rect = (RowRect *)menu_alloc_clip(ot, 0);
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
    gpu_alloc_draw_mode((unsigned long *)ot, 544);
}

/* Sets up the GT Mode garage/dealer viewport projection and turntable matrix,
 * updates four-wheel transforms, renders vehicle LOD geometry, and draws the ring. */
void gtmenu_render_car_preview(CarPaletteState *preview, struct GTMenuPreviewDrawCtx *ctx, GTMenuPreviewCamera *view)
{
    struct GTMenuPreviewMatrix transform;
    struct GTMenuPreviewVector v;
    struct GTMenuPreviewModel model;
    int fade;
    int height;
    char *p;

    if (!preview->loaded)
        return;

    matrix_set_identity((long *)&transform);
    matrix_rotate_local_y((MATRIX *)&transform, -view->yaw);
    matrix_rotate_local_x((MATRIX *)&transform, -view->pitch);
    {
        struct GTMenuPreviewMatrix *m = &transform;
        int x = view->pos_x;
        int y = view->pos_y;
        int z = view->pos_z;
        int left, top, w, h;

        v.x = x;
        v.y = y;
        v.z = z;
        matrix_translate_local((MATRIX *)m, (long *)&v);
        left = view->left;
        top = view->top;
        w = view->width;
        h = view->height;
        view->area.rect.x = left;
        view->area.rect.y = top;
        view->area.rect.w = w;
        view->area.rect.h = h;
        projection_set_bounds((struct ProjectionBounds *)view, view->x0, view->x1, view->y0, view->y1,
                      view->distance, view->far_clip);
        camera_setup_render_target(&view->area, (MATRIX *)m, ctx->ot, 16);
    }

    model.active = 1;
    model.material_variant = 0;
    model.brake_lights = 0;
    model.draw_shadow = 1;
    model.data = preview->model_buf;
    model.tpage = preview->clut;
    model.clut = preview->page;
    model.shade = 64;
    if (preview->anim_timer >= 0) {
        fade = preview->anim_timer;
        if (fade > 4096)
            fade = 4096;
        model.shade = (4096 - fade) / 64;
    }

    matrix_set_identity((long *)&model.coord);
    height = compute_scaled_front_wheel_height_delta(model.data);
    v.x = 0;
    v.y = height;
    v.z = 0;
    p = (char *)&v;
    matrix_translate_local((MATRIX *)&model.coord, (long *)p);
    p = (char *)&model;
    initialize_four_wheel_transforms((struct ArcadeRacingModel *)p);
    matrix_set_identity((long *)&model.local);
    render_vehicle_model_lod(view, p, 0);

    if (view->show_ring) {
        matrix_set_identity((long *)&transform);
        matrix_rotate_local_x((MATRIX *)&transform, -view->pitch);
        {
            struct GTMenuPreviewMatrix *m = &transform;
            int x = view->pos_x;
            int y = view->pos_y;
            int z = view->pos_z;

            v.x = x;
            v.y = y;
            v.z = z;
            matrix_translate_local((MATRIX *)m, (long *)&v);
            camera_setup_render_target(&view->area, (MATRIX *)m, ctx->ot, 16);
        }
        drawArcadeRing(&preview->ring, ctx->ot + 40, (struct RingModel *)view, view->blend != 0, view->color);
    }
}

void gtmenu_init_car_preview(CarPaletteState *state, const GTMenuCarPreviewConfig *config)
{
    state->current = 0;
    state->clut = config->clut;
    state->page = config->page;
    state->texture_page = config->tex.texture_page;
    *(struct GTMenuPreviewTriple *)&state->model_buf = *(const struct GTMenuPreviewTriple *)config;
    state->loaded = 0;
    state->color = 0;
    state->refresh = 0;
    initArcadeRingGeometry(&state->ring, 0x60000);
}

void GTMenuDeactivateCarPreview(CarPaletteState *preview_state)
{
    preview_state->loaded = 0;
}

void gtmenu_ensure_current_garage_car_preview(CarPaletteState *preview)
{
    unsigned char *base = g_race_block_base;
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

void GTMenuLoadCarPreview(CarPaletteState *data, unsigned int id, int color, int index, int use_source, unsigned int source, int arg)
{
    short front[4], rear[4];
    RowRect rect;
    unsigned short settings[66];
    unsigned short *key = volume_find_pair_by_key(id);
    unsigned int *palette = data->model_buf;
    unsigned char *images = data->palette;
    unsigned short *work = data->work;
    unsigned int *block, *pixels;
    int page;

    data->model = key[2];
    data->texture = key[3];
    data->car_id = id;
    data->color = color;
    page = data->texture_page;
    data->current = 0;
    data->anim_timer = arg;

    volume_read_entry(data->texture, palette);
    block = palette + 2;
    rect.x = 576;
    rect.y = 164;
    rect.w = ((unsigned short *)block)[4];
    rect.h = ((unsigned short *)block)[5];
    tim_upload_clut_to_rect((struct TimHeader *)palette, (RECT *)&rect);

    pixels = (unsigned int *)((char *)block + palette[2]);
    rect.x = 576;
    rect.y = 165;
    rect.w = ((unsigned short *)pixels)[4];
    rect.h = ((unsigned short *)pixels)[5];
    tim_upload_pixels_to_rect((struct TimHeader *)palette, (RECT *)&rect);
    data->width = ((unsigned short *)pixels)[4] * 4;
    data->height = ((unsigned short *)pixels)[5];

    volume_inflate_entry(data->model, palette);
    volume_inflate_entry(data->model + 1, images);
    relocate_car_model_and_set_texture_page((struct CarModelResource *)palette, page);
    get_default_wheel_geometry_params((CarModelWheelDimensions *)palette,
                                      (WheelGeometryParams *)front,
                                      (WheelGeometryParams *)rear);
    build_front_and_rear_wheel_geometry((unsigned int)(palette + 16), front, rear);
    rect.x = ((unsigned int)page % 16) << 6;
    rect.y = ((page >> 4) & 1) << 8;
    rect.w = 64;
    rect.h = 224;
    processTextureRect((RECT *)&rect, (u_short *)(images + 17312), 0);
    data->loaded = 1;
    GTMenuApplyPreviewCarColor(data, data->color);

    if (use_source && (source & ~0x1f00)) {
        load_wheel_file_by_code(source, (unsigned int)work);
        place_tim_on_texture_page((unsigned int)work, page, 1);
        set_palette_entry_from_rgb555(palette, 0, work[10]);
    }

    if (index < 0) {
        initialize_car_record_from_id(id, (CarRecord *)settings);
        buildCarSettingsFromRecord((CarRecord *)settings, &data->spec);
        compute_car_max_power(&data->spec, (unsigned short *)&data->dyno);
        gtmenu_build_stock_car_preview_info((struct GTMenuCarInfo *)&data->info, id);
    } else {
        unsigned char *base = g_race_block_base;
        GarageSlot *garage = (GarageSlot *)(base + 15476);
        GarageEntry *entry = &garage->entries[index];
        CarSettingsSpec *spec = &data->spec;
        GTMenuPreviewSpecRecordView *record;
        unsigned int car_id;

        buildCarSettingsFromRecord(&entry->setup, spec);
        record = (GTMenuPreviewSpecRecordView *)&data->dyno;
        compute_car_max_power(spec, (unsigned short *)record);
        car_id = entry->car_id;
        gtmenu_build_garage_car_preview_info((unsigned int)&data->info, car_id,
                      (GTMenuPreviewGarageSetupView *)&entry->setup, (unsigned int)spec, record);
        if (index == garage->selected)
            data->current = 1;
    }
}

static void gtmenu_update_preview_wheels(CarPaletteState *preview, unsigned int source, int index)
{
    unsigned short *work = preview->work;
    unsigned int *palette = preview->model_buf;
    short front[4], rear[4];
    int offset;

    load_wheel_file_by_code(source, (unsigned int)work);
    place_tim_on_texture_page((unsigned int)work, preview->texture_page, 1);
    set_palette_entry_from_rgb555(palette, 0, work[10]);
    offset = race_wheel_offsets_by_car_flags[index];
    get_default_wheel_geometry_params((CarModelWheelDimensions *)palette,
                                      (WheelGeometryParams *)front,
                                      (WheelGeometryParams *)rear);
    front[3] = rear[3] = offset;
    build_front_and_rear_wheel_geometry((unsigned int)(palette + 16), front, rear);
}

static void gtmenu_build_stock_car_preview_info(struct GTMenuCarInfo *dest, unsigned int car_id)
{
    struct GTMenuCarInfo *info = dest;
    unsigned short settings[66];
    struct PanelInfo *panel;
    unsigned short *drivetrain_row, *power_row, *suspension_row;
    unsigned char *wheel_row;

    panel = (struct PanelInfo *)table_directory_find_entry_by_key((struct TableDirectory *)get_car_data_table_directory(), 30, car_id);
    initialize_car_record_from_id(car_id, (CarRecord *)settings);
    drivetrain_row = table_lookup_row(3, settings[5]);
    power_row = table_lookup_row(5, settings[14]);
    suspension_row = table_lookup_row(6, settings[6]);
    wheel_row = table_lookup_row(13, settings[7]);

    info->type = panel->type;
    info->values[0] = drivetrain_row[4];
    info->values[1] = drivetrain_row[5];
    info->values[2] = power_row[13];
    info->values[3] = drivetrain_row[7];
    info->values[4] = suspension_row[22];
    info->values[5] = wheel_row[8];
    info->values[6] = suspension_row[2];
    info->values[7] = suspension_row[4];
    info->values[8] = suspension_row[3];
    info->extra[0] = suspension_row[23];
    info->extra[1] = suspension_row[24] * 10;
    info->extra[2] = suspension_row[25];
    info->extra[3] = suspension_row[26];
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
    *(unsigned short *)info_addr = car_type;
    length_mm = dim_row->length_mm;
    ((struct GTMenuPreviewCarInfo *)info_addr)->length_mm = length_mm;
    width_mm = dim_row->width_mm;
    ((struct GTMenuPreviewCarInfo *)info_addr)->width_mm = width_mm;
    height_mm = ((struct GTMenuPreviewRacingModRow *)rmod_row)->ride_height;
    ((struct GTMenuPreviewCarInfo *)info_addr)->height_mm = height_mm;
    displacement_cc = eng_row->displacement_cc;
    ((struct GTMenuPreviewCarInfo *)info_addr)->displacement_cc = displacement_cc;
    drivetrain_code = ((struct GTMenuPreviewDrivetrainRow *)drv_row)->drivetrain_code;
    ((struct GTMenuPreviewCarInfo *)info_addr)->drivetrain_code = drivetrain_code;
    engine_type_text = eng_row->engine_type_text;
    ((struct GTMenuPreviewCarInfo *)info_addr)->engine_text[0] = engine_type_text;
    valvetrain_text = eng_row->valvetrain_text;
    ((struct GTMenuPreviewCarInfo *)info_addr)->engine_text[1] = valvetrain_text;
    aspiration_text = eng_row->aspiration_text;
    ((struct GTMenuPreviewCarInfo *)info_addr)->engine_text[2] = aspiration_text;
    weight_kg = (unsigned int)(int)((struct GTMenuPreviewSpecValues *)spec_addr)->weight_kg;
    ((struct GTMenuPreviewCarInfo *)info_addr)->weight_kg = weight_kg;
    max_power = record->max_power;
    ((struct GTMenuPreviewCarInfo *)info_addr)->max_power = max_power;
    power_rpm = record->power_rpm;
    ((struct GTMenuPreviewCarInfo *)info_addr)->power_rpm = power_rpm;
    max_torque = record->max_torque;
    ((struct GTMenuPreviewCarInfo *)info_addr)->torque_text_index = -1;
    ((struct GTMenuPreviewCarInfo *)info_addr)->max_torque = max_torque;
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
        ((struct GTMenuPreviewCarInfo *)info_addr)->torque_text[char_idx] = wide_ch;
        char_idx += 1;
        dst_addr += 2;
    }
    ((struct GTMenuPreviewCarInfo *)info_addr)->torque_text[char_idx] = 0;
    panel_id = panel_info->id;
    ((struct GTMenuPreviewCarInfo *)info_addr)->panel_id = panel_id;
}

static int s_gtmenu_car_preview_empty_text = 0;

unsigned int gtmenu_get_preview_engine_text_first(CarPaletteState *preview)
{
    unsigned int result;

    if (preview->loaded)
        result = get_loaded_packed_text_entry(preview->info.engine_text[0]);
    else
        result = (unsigned int)&s_gtmenu_car_preview_empty_text;
    return result;
}


unsigned int GTMenuGetPreviewEngineTextSecond(CarPaletteState *preview)
{
    unsigned int result;

    if (preview->loaded)
        result = get_loaded_packed_text_entry(preview->info.engine_text[1]);
    else
        result = (unsigned int)&s_gtmenu_car_preview_empty_text;
    return result;
}


unsigned int gtmenu_get_preview_engine_text_third(CarPaletteState *preview)
{
    unsigned int result;

    if (preview->loaded)
        result = get_loaded_packed_text_entry(preview->info.engine_text[2]);
    else
        result = (unsigned int)&s_gtmenu_car_preview_empty_text;
    return result;
}

unsigned int gtmenu_get_preview_torque_rpm_text(CarPaletteState *preview)
{
    int index = preview->info.torque_text_index;
    if (index < 0)
        return (unsigned int)preview->info.torque_text;
    return get_loaded_packed_text_entry(index);
}

void on_pre_update__6GTMenu(struct GTMenuPreUpdateContext *self)
{
    int dirty;

    self->pre_update_start_tick = frame_timer_read();
    on_pre_update__11psxViewLoop(self);
    dirty = 0;

    if (self->cb_active) {
        self->cb_active = self->cb(self->cb_arg, 1, 0);
    }

    GTMenuDrawCurrentEventPanels(&self->scene, (unsigned int)self->layers[1].ot);

    if (self->wheel_update_pending == 1) {
        gtmenu_update_preview_wheels(&self->scene.preview, self->pending_wheel_source, self->wheel_offset_index);
        dirty = 1;
    }

    if (self->state == 1) {
        unsigned int first;
        unsigned int second;
        int has_first;
        int has_second;
        int cond;

        GTMenuSwitchPanelEvent(&self->scene, self->pending_event_index, self->pending_event_keep);
        first = GTMenuFindEntryPanelCursorTarget(&self->scene);
        second = GTMenuFindItemPanelCursorTarget(&self->scene);

        has_first = g_title_ctx_ptr > 0;
        cond = first ? (self->pending_event_keep & has_first) : 0;
        if (cond) {
            self->active_list_mode = 1;
            gtmenu_set_cursor_target((MenuCursor *)self->cursor, (short *)first);
        } else {
            has_second = g_gtmenu_box_b.count > 0;
            cond = second ? (self->pending_event_keep & has_second) : 0;
            if (cond) {
                self->active_list_mode = 2;
                gtmenu_set_cursor_target((MenuCursor *)self->cursor, (short *)second);
            } else {
                gtmenu_refresh_cursor_target((MenuCursor *)self->cursor);
            }
        }

        dirty = 1;
        self->state = 0;
        if (self->pending_configure_countdown > 0) {
            gtmenu_configure_panel(&self->scene, self->pending_model_id, self->pending_base_car_id, self->pending_color,
                          self->pending_garage_index, self->pending_use_wheels != 0, self->pending_wheel_code, self->pending_garage_value);
        }
        self->pending_configure_countdown = 0;
    }

    if (self->state == 0) {
        switch (self->pending_configure_countdown) {
        case 0:
            break;
        case 1:
            gtmenu_configure_panel(&self->scene, self->pending_model_id, self->pending_base_car_id, self->pending_color,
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
        self->ot_pool.active_count = 0;
    }
    self->pre_update_end_tick = frame_timer_read();
}

unsigned int GTMenuTryRegisterUpdateCallback(unsigned int menu_addr, unsigned int callback, unsigned int callback_arg)
{
    struct GTMenuUpdateCallbackState *menu = (struct GTMenuUpdateCallbackState *)menu_addr;

    if (menu->callback_active != 0) {
        return 0;
    }
    menu->callback_active = 1;
    menu->callback = callback;
    menu->callback_argument = callback_arg;
    return 1;
}

void GTMenuStopUpdateCallback(unsigned int menu_addr, unsigned int unused_arg)
{
    unsigned int extra_arg;
    struct GTMenuUpdateCallbackState *menu = (struct GTMenuUpdateCallbackState *)menu_addr;
    unsigned int callback_fn;
    unsigned int callback_arg;
    unsigned int callback_result;

    if (menu->callback_active != 0) {
        callback_fn = menu->callback;
        callback_arg = menu->callback_argument;
        callback_result = ((int (*)())callback_fn)(callback_arg, 0, 2, extra_arg);
        menu->callback_active = 0;
    }
}
