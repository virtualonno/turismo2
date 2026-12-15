#include "arcade_car_loader.h"
#include "arcade_entry.h"
#include "arcade_ring.h"
#include "boot_volume_key.h"

struct ArcadeEntryView {
    char pad0[4];
    unsigned short volume_entry;
    char pad6[2];
    int id;
    char pad12;
    char index;
    char active;
    char pad15;
    char loading;
    char loaded;
    char pad18[12];
    char unk1E;
    char unk1F;
    char wheel_data_available;
    char changed;
    char pad34[2];
    int model_bytes_available;
    int size0;
    int texture_bytes_available;
    int size1;
    int wheel_bytes_available;
    int wheel_file_size;
    char pad60[8];
    unsigned short *entry;
};

struct ArcadeStack {
    char pad[460];
    int previous;
    int entries[16];
    char top;
};

struct ArcadeCallback {
    char pad[112];
    char active;
    void (*notify)(void *, int, int);
    void *context;
};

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

typedef struct {
    unsigned char active;
    unsigned char pending;
} ArcadeMenuLoaderState;

void arcade_init_menu_loader(ArcadeMenuLoaderState *arg1)
{
    arg1->active = 0;
    arg1->pending = 0;
}

extern void cd_stream_prepare_buffer_read(int file, int sector, int size, int flags);
struct ArcadeBufferReadState {
    char active;
    char pending;
};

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

extern struct StreamDriver g_cd_stream_state;
extern int cd_stream_poll_completion(void);

int arcade_poll_menu_loader_completion(char *loader)
{
    struct StreamStatus {
        char pad[0x166];
        volatile unsigned char busy;
    };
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
        if (!loader[0] && !((struct StreamStatus *)&g_cd_stream_state)->busy) {
            loader[1] = 0;
            return 1;
        }
        loader[0] = 1;
        loader[1] = 5;
        break;
    }
    return result;
}

int transfer_texture_page_clut_bank();
int place_tim_on_texture_page();
int blend_masked_clut_256();

extern void cd_stream_reset(void);
extern int cd_stream_get_status(void);
extern int cd_stream_cmd(int);

int arcade_poll_loader(struct ArcadeLoader *state, int *remaining)
{
    struct StreamStatus {
        char pad[0x54];
        int remaining;
        char rest[0x166 - 0x58];
        unsigned char busy;
    };
    int result;

    *remaining = -1;
    result = 1;
    switch (state->pending) {
    case 1:
        if (((volatile struct StreamStatus *)&g_cd_stream_state)->busy) {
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
        struct StreamStatus *stream = (struct StreamStatus *)&g_cd_stream_state;

        *remaining = stream->remaining;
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
extern short race_wheel_offsets_by_car_flags[];
extern void inflate_stream_start(void *, void *, unsigned int, void *);
extern int inflate_stream_step(void);
extern void relocate_car_model_and_set_texture_page(void *, int);
extern void get_default_wheel_geometry_params(void *, void *, void *);
extern void build_front_and_rear_wheel_geometry(void *, void *, void *);
extern int processTextureRect(void *, void *, int);
extern unsigned int set_palette_entry_from_rgb555(void *, int, unsigned int);
struct ArcadeCarPaletteState;
static int arcade_apply_car_variant_palette(struct ArcadeCarPaletteState *, int);

int arcade_car_loader_callback(void *context, int ready, int mode)
{
    struct Buffers {
        char *palette, *images;
        void *src0, *src1;
        unsigned short *work;
        void *scratch;
    };
    struct Load {
        char pad0[12], page, pad13[4], loaded, pad18[6];
        char active, pad25, done, stage, pad28[4], available, pad33[3];
        unsigned int count0, size0, count1, size1;
        char pad52[8];
        unsigned int offset;
        struct Buffers buffers;
        char pad88[1004];
        short index;
    } *s = context;
    struct Buffers *b = &s->buffers;
    int next;
    int page = s->page;
    unsigned int end, size;
    short front[4], rear[4];
    int offset;
    struct { short x, y, w, h; } rect;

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

struct ArcadeCarPaletteState {
    unsigned char pad_00[12];
    char texture_page_index;
    char variant_index;
    unsigned char pad_0e[3];
    char has_custom_wheels;
    unsigned char pad_12[50];
    char *texture_buffer;
    unsigned char pad_48[8];
    int wheel_tim;
};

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

unsigned int arcade_refresh_car_variant_palette(ArcadeCarVariantSelection *arg1)
{
    unsigned int var1;
    unsigned int palette_result;

    var1 = (unsigned int)(int)arg1->variant_index;
    palette_result = arcade_apply_car_variant_palette(arg1, var1);
    arg1->changed = 0;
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

struct ArcadeCarView {
    struct ArcadeEntryView selection;
    char pad72[328];
    char model[132];
    char display[556];
    int state;
    short phase;
};
extern int encode_five_character_code(const char *);
static void arcade_prepare_car_load_by_id(struct ArcadeCarView *, struct ArcadeCallback *, int);
extern unsigned int get_car_variant_values_and_codes(int, unsigned short **, unsigned char **);
extern void initialize_car_record_from_id(int, void *);
extern void buildCarSettingsFromRecord(void *, void *);
extern void matrix_set_identity(void *);
extern void matrix_rotate_local_y(void *, int);
extern void matrix_rotate_local_x(void *, int);
extern void matrix_translate_local(void *, void *);
extern void projection_set_bounds(void *, int, int, int, int, int, int);
extern void camera_setup_render_target(void *, void *, void *, int);
extern int compute_scaled_front_wheel_height_delta(unsigned char *);
extern void initialize_four_wheel_transforms(void *arg1);
extern void render_vehicle_model_lod(void *, void *, int);

void arcade_render_car_preview(unsigned int arg1, unsigned int arg2, unsigned int arg3, unsigned int preview_settings)
{
    struct Matrix {
        short m[3][3];
        long t[3];
    } light, *matrix;
    struct Vector {
        long x, y, z;
    };
    struct Model {
        unsigned char active, flag1, flag2, flag3, flag4;
        unsigned short tpage, clut;
        unsigned char *data;
        struct Matrix coord;
        char work[64];
        struct Matrix local;
    };
    struct Entry {
        unsigned short tpage, clut;
        char pad[10], active, pad15[49];
        unsigned char *data;
        char pad68[20], ring[1];
    } *entry = (struct Entry *)arg1;
    struct Draw {
        int pad[2];
        char *ot;
    } *draw = (struct Draw *)arg2, *mirror = (struct Draw *)arg3;
    struct Rect {
        short x, y, w, h;
    };
    struct MenuDialogPartSettings {
        int pad;
        struct Rect view;
        char work[148];
        struct Vector position;
        short angle, tilt;
        char pad176[16];
        struct Rect rect;
        short left, right, top, bottom, nearZ, farZ;
        char ring, blend;
        unsigned long color;
    } *s = (struct MenuDialogPartSettings *)preview_settings;
    struct Rect *view;
    struct Vector offset;
    auto void translate(struct Matrix *, struct Vector *);
    inline void translate(struct Matrix *m, struct Vector *v) { matrix_translate_local(m, v); }
    struct Model model;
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

typedef struct {
    unsigned int model_buffer;
    unsigned int texture_buffer;
    unsigned int compressed_model;
    unsigned int compressed_textures;
    unsigned int wheel_tim;
    unsigned int inflate_scratch;
} ArcadeCarLoadBuffers;
extern void initArcadeRingGeometry(void *);

void arcade_init_car_load_state(unsigned int arg1, ArcadeCarLoadBuffers *arg2, int arg3, unsigned short texture_page, unsigned int stack_arg_10)
{
    unsigned int clut_value;

    clut_value = stack_arg_10;
    *(unsigned short *)(void *)arg1 = texture_page;
    *(unsigned char *)(void *)(12 + arg1) = arg3;
    *(unsigned short *)(void *)(arg1 + 2) = clut_value;
    *(ArcadeCarLoadBuffers *)(arg1 + 64) = *arg2;
    *(unsigned char *)(void *)(arg1 + 14) = 0;
    *(unsigned char *)(void *)(arg1 + 15) = 0;
    *(unsigned char *)(void *)(arg1 + 16) = 0;
    *(unsigned char *)(void *)(arg1 + 24) = 0;
    *(unsigned char *)(void *)(arg1 + 25) = 0;
    *(unsigned char *)(void *)(arg1 + 28) = 0;
    *(unsigned char *)(void *)(arg1 + 29) = 0;
    *(unsigned short *)(void *)(arg1 + 4) = 0;
    *(unsigned char *)(void *)(arg1 + 33) = 0;
    *(unsigned char *)(void *)(arg1 + 13) = 0;
    ((void (*)(void *, int))initArcadeRingGeometry)((void *)(arg1 + 88), 0xa0000);
}

extern struct VolumeKey *volume_find_pair_by_key(unsigned int key);
extern unsigned int volume_entry_size(int index);
struct ArcadeFlags;

static void arcade_prepare_car_load_by_id(struct ArcadeCarView *view, struct ArcadeCallback *cb, int id)
{
    struct VolumeKey *key = volume_find_pair_by_key(id);

    arcade_cancel_car_load((struct ArcadeFlags *)view, cb);
    view->selection.volume_entry = key->index;
    view->selection.id = id;
    view->selection.unk1E = 0;
    view->selection.unk1F = 0;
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

extern unsigned char g_race_block_base;
extern unsigned int find_wheel_volume_file_index(unsigned int arg1);

void arcade_set_selection_from_group_entry(struct ArcadeCarView *view, struct ArcadeCallback *cb, int group, int index)
{
    typedef struct { int words[33]; } Model;
    typedef struct {
        int reserved, color;
        Model model;
        int id, unused;
        unsigned short flags, value, code;
        char pad[10];
    } Record;
    unsigned char *base = &g_race_block_base;
    typedef struct { int count; Record records[100]; } List;
    List *list = (List *)(base + (group * 16424 + 15476));
    Record *record = &list->records[index];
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
        Model *dest = (Model *)view->model;
        Record *src = &list->records[index];
        *dest = src->model;
    }
    view->phase = 2;
    {
        Record *details = &list->records[index];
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
        *(int *)(view->selection.pad18 + 2) = find_wheel_volume_file_index(key & ~0x1f00);
        view->selection.wheel_file_size = volume_entry_size(*(int *)(view->selection.pad18 + 2));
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

/* Round the section after deferred jump tables and type information. */
