#include "arcade_car_loader.h"
#include "arcade_entry.h"
#include "arcade_ring.h"
#include "boot_volume_key.h"
#include "cd_stream.h"
#include "rect.h"
#include "inflate_resume.h"
#include "arcade_internal.h"

void arcade_notify_and_deactivate_callback(struct ArcadeCallback *cb)
{
    if (cb->active) {
        cb->notify(cb->context, 0, 2);
        cb->active = 0;
    }
}

void arcade_push_stack_entry(struct ArcadeStack *s, int entry)
{
    s->previous = s->entries[s->top];
    s->entries[++s->top] = entry;
}

int arcade_pop_stack_entry(unsigned int state)
{
    if ((*(char *)(528 + state)) <= 0)
        return -1;
    else {
        *(int *)(state + 460) = *(int *)(state + ((unsigned int)*(char *)(state + 528) << 2) + 464);
        return --(*(char *)(state + 528));
    }
}

void arcade_init_menu_loader(ArcadeMenuLoaderState *loader)
{
    loader->active = 0;
    loader->pending = 0;
}

int arcade_start_buffer_read_if_idle(void *loader, char *buffer, unsigned int offset, unsigned int size)
{
    struct ArcadeBufferReadState *state = (struct ArcadeBufferReadState *)(loader);
    if (state->active)
        return 0;
    else {
        cd_stream_prepare_buffer_read((int)buffer, offset, size, 0);
        state->active = 1;
        state->pending = 3;
        return 1;
    }
}

int arcade_poll_menu_loader_completion(char *loader)
{
    int result = 0;

    switch (loader[1]) {
    case 5:
        if (cd_stream_poll_completion() != 1)
            break;
        loader[1]++;
    case 6:
        result = 1;
        loader[1] = 0;
        loader[0] = 0;
        break;
    default:
        if (!loader[0] && !cd_stream_is_busy(&g_cd_stream_state)) {
            loader[1] = 0;
            return 1;
        }
        loader[0] = 1;
        loader[1] = 5;
        break;
    }
    return result;
}

int arcade_poll_loader(struct ArcadeLoader *state, int *remaining)
{
    int result;

    *remaining = -1;
    result = 1;
    switch (state->pending) {
    case 1:
        if (cd_stream_is_busy(&g_cd_stream_state)) {
            if (cd_stream_poll_completion() != 1)
                break;
            state->pending++;
    case 2:
            state->pending++;
        }
    case 3:
        cd_stream_reset();
        if (cd_stream_cmd(7))
            state->pending = 4;
        break;
    case 4: {
        CdStreamDriverContext *stream = &g_cd_stream_state;

        *remaining = stream->active.size;
        if (stream->busy)
            break;
        if (cd_stream_get_status()) {
            state->pending = 3;
            break;
        }
        result = 2;
        state->pending = 0;
        state->active = 0;
        break;
    }
    case 5: {
        if (cd_stream_poll_completion() != 1)
            break;
        state->pending++;
    }
    case 6:
        result = 2;
        state->pending = 0;
        state->active = 0;
        break;
    case 0:
        result = 0;
        state->active = 0;
        break;
    }
    return result;
}

unsigned int arcade_car_model_inflate_chunk_size = 0x17d0;
unsigned int arcade_car_texture_inflate_chunk_size = 0x27d0;
static int arcade_apply_car_variant_palette(struct ArcadeCarPaletteState *, int);

int arcade_car_loader_callback(void *context, int ready, int mode)
{
    struct ArcadeCarLoaderCtx *s = context;
    struct ArcadeCarLoaderBuffers *b = &s->buffers;
    int next;
    int page = s->page;
    unsigned int end, size;
    short front[4], rear[4];
    int offset;
    struct Rect rect;

    if (!ready) {
        s->active = 0;
        return 0;
    }
    switch (s->stage) {
    case 0:
        if (!mode) return 1;
        end = 2048;
        size = s->size0;
        if (size < end) end = size;
        next = 1;
        if (s->count0 < end) return next;
        s->stage = next;
        inflate_stream_start(b->src0, b->palette, arcade_car_model_inflate_chunk_size, b->scratch);
        s->offset = 0;
        break;
    case 1:
        if (!mode) return 1;
        end = s->offset + arcade_car_model_inflate_chunk_size;
        size = s->size0;
        if (size < end) end = size;
        if (s->count0 < end) return 1;
        if (inflate_stream_step()) s->stage = 2;
        s->offset = end;
        break;
    case 2:
        if (!mode) return 1;
        relocate_car_model_and_set_texture_page(b->palette, page);
        offset = race_wheel_offsets_by_car_flags[s->index];
        get_default_wheel_geometry_params(b->palette, front, rear);
        front[3] = rear[3] = offset;
        build_front_and_rear_wheel_geometry(b->palette + 64, front, rear);
        s->stage = 3;
        break;
    case 3:
        if (!mode) return 1;
        end = 2048;
        size = s->size1;
        if (size < end) end = size;
        if (s->count1 < end) return 1;
        inflate_stream_start(b->src1, b->images, arcade_car_texture_inflate_chunk_size, b->scratch);
        s->stage = 4;
        s->offset = 0;
        break;
    case 4:
        if (!mode) return 1;
        end = s->offset + arcade_car_texture_inflate_chunk_size;
        size = s->size1;
        if (size < end) end = size;
        if (s->count1 < end) return 1;
        if (inflate_stream_step()) s->stage = 5;
        s->offset = end;
        break;
    case 5:
        if (mode == 1) break;
        rect.x = (page & 15) << 6;
        rect.y = (page << 4) & 256;
        rect.w = 64;
        rect.h = 224;
        processTextureRect(&rect, b->images + 0x43a0, 0);
        if (s->loaded) {
            s->stage = 6;
            break;
        }
        arcade_apply_car_variant_palette((struct ArcadeCarPaletteState *)s, -1);
        s->done = 1;
        s->active = 0;
        return 0;
    case 6:
        if (!mode || !s->available) return 1;
        set_palette_entry_from_rgb555(b->palette, 0, b->work[10]);
        arcade_apply_car_variant_palette((struct ArcadeCarPaletteState *)s, -1);
        s->done = 1;
        s->active = 0;
        return 0;
    }
    return 1;
}

static int arcade_apply_car_variant_palette(struct ArcadeCarPaletteState *state, int index)
{
    unsigned char work[512];
    int offset;
    if (index < 0)
        index = state->variant_index;
    state->variant_index = index;
    offset = index * 576 + 32;
    blend_masked_clut_256(work, state->texture_buffer + offset, 0, 0);
    transfer_texture_page_clut_bank(work, state->texture_page_index, 0);
    if (state->has_custom_wheels)
        return place_tim_on_texture_page(state->wheel_tim, state->texture_page_index, 1);
}

unsigned int arcade_refresh_car_variant_palette(ArcadeCarVariantSelection *selection)
{
    unsigned int variant;
    unsigned int palette_result;

    variant = (unsigned int)(int)selection->variant_index;
    palette_result = arcade_apply_car_variant_palette((struct ArcadeCarPaletteState *)selection, variant);
    selection->changed = 0;
    return palette_result;
}

static int arcade_get_selection_count(struct ArcadeEntryView *selection)
{
    if (!selection->active)
        return -1;
    return *selection->entry;
}

void arcade_step_selection(struct ArcadeEntryView *selection, int delta)
{
    int count = arcade_get_selection_count(selection);
    if (selection->active) {
        delta += selection->index;
        while (delta < 0)
            delta += count;
        while (delta >= count)
            delta -= count;
        selection->index = delta;
        selection->changed = 1;
    }
}

static void arcade_prepare_car_load_by_id(struct ArcadeCarView *, struct ArcadeCallback *, int);

/* Builds the camera and turntable transforms for an arcade 3D car preview,
 * positions all four wheels, renders LOD body geometry, and draws the floor ring. */
void arcade_render_car_preview(unsigned int entry_addr, unsigned int draw_addr, unsigned int mirror_addr, unsigned int preview_settings)
{
    struct ArcadePreviewMatrix light, *matrix;
    struct ArcadePreviewEntry *entry = (struct ArcadePreviewEntry *)entry_addr;
    struct ArcadePreviewDrawTarget *draw = (struct ArcadePreviewDrawTarget *)draw_addr;
    struct ArcadePreviewDrawTarget *mirror = (struct ArcadePreviewDrawTarget *)mirror_addr;
    struct ArcadePreviewSettings *s = (struct ArcadePreviewSettings *)preview_settings;
    struct Rect *view;
    struct ArcadePreviewVector offset;
    auto void translate(struct ArcadePreviewMatrix *, struct ArcadePreviewVector *);
    inline void translate(struct ArcadePreviewMatrix *m, struct ArcadePreviewVector *v) { matrix_translate_local(m, v); }
    struct ArcadePreviewModel model;
    int x, y, w, h;

    if (!entry->active)
        return;
    matrix_set_identity(&light);
    matrix_rotate_local_y(&light, -s->tilt);
    matrix_rotate_local_x(&light, -s->angle);
    {
        int x, y, z;
        x = s->position.x;
        y = s->position.y;
        z = s->position.z;
        offset.x = x;
        offset.y = y;
        offset.z = z;
    }
    matrix = &light;
    translate(matrix, &offset);
    x = s->rect.x;
    y = s->rect.y;
    w = s->rect.w;
    h = s->rect.h;
    view = &s->view;
    view->x = x;
    view->y = y;
    view->w = w;
    view->h = h;
    projection_set_bounds(view, s->left, s->right, s->top, s->bottom, s->nearZ, s->farZ);
    camera_setup_render_target(view, matrix, draw->ot, 16);
    model.active = 1;
    model.flag1 = 0;
    model.flag2 = 0;
    model.flag3 = 1;
    model.data = entry->data;
    model.tpage = entry->tpage;
    model.clut = entry->clut;
    model.flag4 = 64;
    matrix_set_identity(&model.coord);
    {
        int y = compute_scaled_front_wheel_height_delta(model.data);
        offset.x = 0;
        offset.y = y;
        offset.z = 0;
        translate(&model.coord, &offset);
    }
    initialize_four_wheel_transforms(&model);
    matrix_set_identity(&model.local);
    render_vehicle_model_lod(view, &model, 0);
    if (s->ring) {
        matrix_set_identity(matrix);
        matrix_rotate_local_x(matrix, -s->angle);
        {
            int x, y, z;
            x = s->position.x;
            y = s->position.y;
            z = s->position.z;
            offset.x = x;
            offset.y = y;
            offset.z = z;
        }
        translate(matrix, &offset);
        camera_setup_render_target(view, matrix, draw->ot, 16);
        drawArcadeRing(entry->ring, draw->ot + 160, view, s->blend != 0, s->color);
    }
    if (mirror) {
        model.flag3 = 0;
        model.active = 2;
        model.flag1 = 0;
        matrix_set_identity(matrix);
        matrix_rotate_local_y(matrix, -s->tilt);
        matrix_rotate_local_x(matrix, s->angle);
        {
            int x, y, z;
            x = s->position.x;
            y = s->position.y;
            z = s->position.z;
            offset.x = x;
            offset.y = y;
            offset.z = z;
        }
        translate(matrix, &offset);
        light.m[0][1] = -light.m[0][1];
        light.m[1][1] = -light.m[1][1];
        light.m[2][1] = -light.m[2][1];
        camera_setup_render_target(view, matrix, mirror->ot, 16);
        matrix_set_identity(&model.coord);
        {
            int y = compute_scaled_front_wheel_height_delta(model.data);
            offset.x = 0;
            offset.y = y;
            offset.z = 0;
            translate(&model.coord, &offset);
        }
    }
}

void arcade_init_car_load_state(unsigned int state_addr, ArcadeCarLoadBuffers *buffers, int texture_slot, unsigned short texture_page, unsigned int stack_arg_10)
{
    unsigned int clut_value;

    clut_value = stack_arg_10;
    *(unsigned short *)(void *)state_addr = texture_page;
    *(unsigned char *)(void *)(12 + state_addr) = texture_slot;
    *(unsigned short *)(void *)(state_addr + 2) = clut_value;
    *(ArcadeCarLoadBuffers *)(state_addr + 64) = *buffers;
    *(unsigned char *)(void *)(state_addr + 14) = 0;
    *(unsigned char *)(void *)(state_addr + 15) = 0;
    *(unsigned char *)(void *)(state_addr + 16) = 0;
    *(unsigned char *)(void *)(state_addr + 24) = 0;
    *(unsigned char *)(void *)(state_addr + 25) = 0;
    *(unsigned char *)(void *)(state_addr + 28) = 0;
    *(unsigned char *)(void *)(state_addr + 29) = 0;
    *(unsigned short *)(void *)(state_addr + 4) = 0;
    *(unsigned char *)(void *)(state_addr + 33) = 0;
    *(unsigned char *)(void *)(state_addr + 13) = 0;
    ((void (*)(void *, int))initArcadeRingGeometry)((void *)(state_addr + 88), 0xa0000);
}

static void arcade_prepare_car_load_by_id(struct ArcadeCarView *view, struct ArcadeCallback *cb, int id)
{
    struct VolumeKey *key = volume_find_pair_by_key(id);

    arcade_cancel_car_load((struct ArcadeFlags *)view, cb);
    view->selection.volume_entry = key->index;
    view->selection.id = id;
    view->selection.model_ready = 0;
    view->selection.texture_ready = 0;
    view->selection.wheel_data_available = 0;
    view->selection.model_bytes_available = 0;
    view->selection.texture_bytes_available = 0;
    view->selection.wheel_bytes_available = 0;
    view->selection.size0 = volume_entry_size(view->selection.volume_entry);
    view->selection.size1 = volume_entry_size(view->selection.volume_entry + 1);
    view->selection.wheel_file_size = 0;
    view->selection.loading = 1;
    view->selection.loaded = 0;
}

void arcade_set_selection_from_group_entry(struct ArcadeCarView *view, struct ArcadeCallback *cb, int group, int index)
{
    unsigned char *base = &g_race_block_base;
    ArcadeGarageCarList *list = (ArcadeGarageCarList *)(base + (group * 16424 + 15476));
    ArcadeGarageCarRecord *record = &list->records[index];
    int id = record->id;
    int color = record->color;
    unsigned int key = record->model.words[0];
    unsigned short *hs;
    unsigned char *bs;
    int n, i;

    arcade_prepare_car_load_by_id(view, cb, id);
    view->selection.index = 0;
    n = get_car_variant_values_and_codes(id, &hs, &bs);
    for (i = 0; i < n; i++) {
        if ((char)bs[i] == color)
            view->selection.index = i;
    }
    {
        ArcadeGarageCarModel *dest = (ArcadeGarageCarModel *)view->model;
        ArcadeGarageCarRecord *src = &list->records[index];
        *dest = src->model;
    }
    view->phase = 2;
    {
        ArcadeGarageCarRecord *details = &list->records[index];
        view->display[138] = details->flags >> 13;
        *(short *)(90 + view->display) = details->flags & 0x1fff;
        *(short *)(view->display + 450) = 0;
        *(short *)(view->display + 448) = details->code & 0x3fff;
        *(short *)(view->display + 454) = 0;
        *(short *)(view->display + 452) = details->value;
        view->state = 0;
    }
    if (key & ~0x1f00) {
        view->selection.loaded = 1;
        view->selection.wheel_volume_file_index = find_wheel_volume_file_index(key & ~0x1f00);
        view->selection.wheel_file_size = volume_entry_size(view->selection.wheel_volume_file_index);
        view->phase = (key & 0x1f00) >> 8;
    }
}

void arcade_set_selection_from_name(struct ArcadeCarView *view, struct ArcadeCallback *cb, const char *name, int index)
{
    unsigned short *hs;
    unsigned char *bs;
    int id = encode_five_character_code(name);
    arcade_prepare_car_load_by_id(view, cb, id);
    view->selection.index = index % (int)get_car_variant_values_and_codes(id, &hs, &bs);
    initialize_car_record_from_id(id, view->model);
    buildCarSettingsFromRecord(view->model, view->display);
    view->phase = 2;
    view->state = 1;
}
