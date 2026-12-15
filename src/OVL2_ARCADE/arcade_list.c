#include "gt2_config.h"
#include "volume_directory.h"
#include "movie_loop.h"
#include "arcade_image.h"
#include "arcade_entry.h"
#include "arcade_load_owner.h"
#include "arcade_list.h"

typedef struct {
    int key;
    int size;
    int offset;
    int name;
} ArcadeListEntry;

typedef struct {
    int count;
    ArcadeListEntry entries[1];
} ArcadeListData;

struct ArcadeCallback;

typedef struct ArcadeListState {
    short page;
    char pad2[2];
    ArcadeListData *data;
    unsigned char *packed;
    unsigned char *image;
    short active;
    char pad12[2];
    int requestedKey;
    char drawEnabled, packedReadComplete, notify, callbackRegistrationPending;
    char loaded, phase;
    char ownsLoaderLock, loaderCancelPending;
    int keys[1];
} ArcadeList;


/* Wait for the packed read, decompress past the 16-byte header, then upload the palette and pixels on consecutive texture-page rows. Returning zero stops the callback. */
static int arcade_list_image_callback(struct ArcadeListState *state, int enabled, int step)
{
    int page = state->page;
    unsigned char *image = state->image;
    struct ArcadeImageBlock *block;
    struct ArcadeImageRect rect;
    int x, y;

    x = (signed char)page;
    if (!enabled) {
        state->notify = 0;
        return 0;
    }
    switch (state->phase) {
    case 0:
        if (!step)
            return 1;
        if (state->packedReadComplete)
            state->phase = 1;
        break;
    case 1:
        if (!step)
            return 1;
        gtzip_decompress(image, state->packed + 16, 0x49b0);
        state->phase = 2;
        break;
    case 2:
        if (step != 1) {
            x &= 15;
            x *= 64;
            y = (signed char)page;
            y *= 16;
            y &= 256;
            block = (struct ArcadeImageBlock *)(8 + image);
            rect.x = x;
            rect.y = y;
            rect.w = block->rect.w;
            rect.h = block->rect.h;
            tim_upload_clut_to_rect(image, &rect);
            block = (struct ArcadeImageBlock *)((char *)block + block->size);
            rect.x = x;
            ++y;
            rect.y = y;
            rect.w = block->rect.w;
            rect.h = block->rect.h;
            tim_upload_pixels_to_rect(image, &rect);
            state->loaded = 1;
            state->notify = 0;
            return 0;
        }
        break;
    }
    return 1;
}

extern unsigned int compute_name_key(const unsigned char *s);

void arcade_init_list_images(struct ArcadeListState *state, short page, ArcadeListData *data, unsigned char *packed, unsigned char *image)
{
    int i;

    state->page = page;
    state->data = data;
    state->packed = packed;
    state->active = 0;
    state->drawEnabled = 0;
    state->notify = 0;
    state->callbackRegistrationPending = 0;
    state->ownsLoaderLock = 0;
    state->loaderCancelPending = 0;
    state->image = image;
    for (i = 0; ; i++) {
        if (i >= data->count)
            return;
        state->keys[i] = compute_name_key((const unsigned char *)data + data->entries[i].name);
    }
}

static void arcade_begin_list_image_load(struct ArcadeListState *state, struct ArcadeCallback *cb, int value)
{
    arcade_cancel_list_image_load(state, cb);
    state->requestedKey = value;
    state->active = 1;
    state->packedReadComplete = 0;
    state->drawEnabled = 0;
}

void arcade_request_list_image(unsigned int arg1, unsigned int arg2, unsigned int arg3)
{
    arcade_begin_list_image_load(arg1, arg2, arg3);
}

void arcade_cancel_list_image_load(struct ArcadeListState *state, struct ArcadeCallback *cb)
{
    state->drawEnabled = 0;
    if (state->notify)
        arcade_notify_and_deactivate_callback(cb);
    state->callbackRegistrationPending = 0;
    if (state->ownsLoaderLock)
        state->loaderCancelPending = 1;
    state->active = 0;
}

/* A missing key resolves to index zero, the same result as a match on the first entry. */
static int arcade_list_find_key_or_first(ArcadeList *list, int key)
{
    int i = 0;
    int count = list->data->count;

    for (;;) {
        if (i < count) {
            if (list->keys[i] == key)
                return i;
            i++;
        } else {
            return 0;
        }
    }
}

extern unsigned int g_volume_base_lba;
typedef struct ArcadeSlot ArcadeSlot;
int arcade_try_register_callback(ArcadeSlot *slot, int arg0, int arg1);

/* Release the loader when the packed read completes. Drawing remains disabled until the image callback finishes and the subsequent delay states expire. */
void arcade_update_list_image_load(struct ArcadeListState *state, struct ArcadeLoadOwner *owner)
{
#if GT2_US_ARCADE
    enum { listFile = 28 };
#elif GT2_EARLY_JP_ARCADE_LAYOUT
    enum { listFile = 23 };
#else
    enum { listFile = 33 };
#endif
    struct ArcadeLoader *loader = &owner->loader;
    int index;
    int remaining;

    if (state->ownsLoaderLock & state->loaderCancelPending) {
        owner->loader.active = 0;
        loader->pending = 0;
        state->loaderCancelPending = 0;
        owner->loader.locked = 0;
        state->ownsLoaderLock = 0;
        return;
    }
    if (state->callbackRegistrationPending) {
        if (arcade_try_register_callback((ArcadeSlot *)owner, (int)arcade_list_image_callback, (int)state)) {
            state->notify = 1;
            state->callbackRegistrationPending = 0;
        }
    }
    switch (state->active) {
    case 1:
        if (state->loaderCancelPending)
            break;
        if (owner->loader.locked)
            break;
        owner->loader.locked = 1;
        state->ownsLoaderLock = 1;
        state->callbackRegistrationPending = 1;
        state->loaded = 0;
        state->phase = 0;
        state->active++;
        break;
    case 2:
        index = arcade_list_find_key_or_first(state, state->requestedKey);
        {
            unsigned int off = volume_file_sector(listFile);
            if (!arcade_start_buffer_read_if_idle(loader, (char *)state->packed, g_volume_base_lba + off + state->data->entries[index].offset, state->data->entries[index].size))
                break;
        }
        state->active++;
    case 3:
        switch (arcade_poll_loader(loader, &remaining)) {
        case 0:
            state->active = 2;
            break;
        case 2:
            owner->loader.locked = 0;
            state->ownsLoaderLock = 0;
            state->packedReadComplete = 1;
            state->active++;
            break;
        }
        break;
    case 4:
        if (!state->loaded)
            break;
    case 5:
    case 6:
    case 7:
    case 8:
    case 9:
    case 10:
        state->active++;
        break;
    case 11:
        state->drawEnabled = 1;
    default:
        state->active = 0;
        break;
    }
}

typedef struct {
    unsigned short x;
    unsigned short y;
    unsigned char u;
    unsigned char v;
    unsigned short clut;
    unsigned short width;
    unsigned short height;
} ArcadeListImageSprite;
unsigned long * gpu_alloc_draw_mode();
extern void *ot_alloc_sprite(void *, unsigned);

void arcade_draw_list_image(struct ArcadeListState *state, void *draw, int x, int y, int level)
{
    ArcadeListImageSprite *sprite;
    int page = state->page;

    if (!state->drawEnabled)
        return;

    sprite = (ArcadeListImageSprite *)ot_alloc_sprite(draw, level | level << 8 | level << 16);
    sprite->x = x - 28;
    sprite->y = y - 100;
    sprite->clut = (page & 16) << 10 | (page & 15) << 2;
    sprite->v = 1;
    sprite->u = 0;
    sprite->width = 188;
    sprite->height = 200;
    gpu_alloc_draw_mode(draw, page);
}

unsigned int arcade_list_get_entry_word_by_key(unsigned int arg1, unsigned int arg2)
{
    unsigned int entryIndex;
    unsigned int entryOffset;

    entryIndex = arcade_list_find_key_or_first(arg1, arg2);
    entryOffset = *(unsigned int *)((char *)*(void * *)(void *)(4 + arg1) + (entryIndex << 4) + 12);
    return entryOffset;
}

int arcade_list_get_size_by_key(ArcadeList *list, int key)
{
    int index = arcade_list_find_key_or_first(list, key);
    return list->data->entries[index].size;
}

/* Round the section after deferred jump tables and type information. */
