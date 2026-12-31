#include "gt2_config.h"
#include "gt2_volume_ids.h"
#include "cd/volume_directory.h"
#include "movie/movie_loop.h"
#include "menu/menu_draw.h"
#include "arcade/arcade_car_menu_api.h"
#include "arcade/arcade_image.h"
#include "arcade/arcade_entry.h"
#include "arcade/arcade_load_owner.h"
#include "arcade/arcade_list.h"

enum {
    ARCADE_LIST_GROUP_CARS = 3,
    ARCADE_LIST_PHASE_INIT = 0,
    ARCADE_LIST_PHASE_ACTIVE = 1,
    ARCADE_LIST_PHASE_DONE = 2,
    ARCADE_LIST_ACTIVE = 1,
    ARCADE_LIST_ACTIVE_LOADING = 2,
    ARCADE_LIST_ACTIVE_COMPLETE = 4,
    ARCADE_LIST_ACTIVE_ERROR = 5,
    ARCADE_LIST_ACTIVE_RETRY = 6,
    ARCADE_LIST_ACTIVE_WAIT = 7,
    ARCADE_LIST_ACTIVE_FINAL = 8,
    ARCADE_LIST_ACTIVE_ABORT = 9,
    ARCADE_LIST_ACTIVE_DONE = 10,
    ARCADE_LIST_ACTIVE_TIMEOUT = 11,
    ARCADE_LIST_PHASE_UPDATE = 1,
    ARCADE_LIST_PHASE_DRAW = 2,
    ARCADE_LIST_SELECTION_CANCEL = -1,
    ARCADE_LIST_SELECTION_PRIMARY = 0,
    ARCADE_LIST_SELECTION_SECONDARY = 1,
    ARCADE_LIST_INDEX_FIRST = 0,
    ARCADE_LIST_INDEX_SECOND = 1,
    ARCADE_LIST_INDEX_THIRD = 2
};

enum {
    ARCADE_LIST_INACTIVE = 0
};

/* Wait for the packed read, decompress past the 16-byte header, then upload the palette and pixels on consecutive texture-page rows. Returning zero stops the callback. */
static int arcade_list_image_callback(struct ArcadeListState *state, int enabled, int step)
{
    int page = state->page;
    unsigned char *image = state->image;
    struct ArcadeImageBlock *block;
    ArcadeImageRect rect;
    int x, y;

    x = (signed char)page;
    if (!enabled) {
        state->notify = 0;
        return 0;
    }
    switch (state->phase) {
    case ARCADE_LIST_INDEX_FIRST:
        if (!step)
            return 1;
        if (state->packedReadComplete)
            state->phase = ARCADE_LIST_PHASE_ACTIVE;
        break;
    case ARCADE_LIST_INDEX_SECOND:
        if (!step)
            return 1;
        gtzip_decompress(image, state->packed + 16, 0x49b0);
        state->phase = ARCADE_LIST_PHASE_DONE;
        break;
    case ARCADE_LIST_INDEX_THIRD:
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

void arcade_init_list_images(struct ArcadeListState *state, short page, ArcadeListData *data, unsigned char *packed, unsigned char *image)
{
    int i;

    state->page = page;
    state->data = data;
    state->packed = packed;
    state->active = ARCADE_LIST_INACTIVE;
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
    state->active = ARCADE_LIST_ACTIVE;
    state->packedReadComplete = 0;
    state->drawEnabled = 0;
}

void arcade_request_list_image(struct ArcadeListState *state, struct ArcadeCallback *cb, int value)
{
    arcade_begin_list_image_load(state, cb, value);
}

void arcade_cancel_list_image_load(struct ArcadeListState *state, struct ArcadeCallback *cb)
{
    state->drawEnabled = 0;
    if (state->notify)
        arcade_notify_and_deactivate_callback(cb);
    state->callbackRegistrationPending = 0;
    if (state->ownsLoaderLock)
        state->loaderCancelPending = 1;
    state->active = ARCADE_LIST_INACTIVE;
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

/* Release the loader when the packed read completes. Drawing remains disabled until the image callback finishes and the subsequent delay states expire. */
void arcade_update_list_image_load(struct ArcadeListState *state, struct ArcadeLoadOwner *owner)
{
    enum { listFile = GT2_VOL_ARCADE_LIST };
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
        if (arcade_try_register_callback((struct ArcadeCallbackSlot *)owner, (int)arcade_list_image_callback, (int)state)) {
            state->notify = 1;
            state->callbackRegistrationPending = 0;
        }
    }
    switch (state->active) {
    case ARCADE_LIST_INDEX_SECOND:
        if (state->loaderCancelPending)
            break;
        if (owner->loader.locked)
            break;
        owner->loader.locked = 1;
        state->ownsLoaderLock = 1;
        state->callbackRegistrationPending = 1;
        state->loaded = 0;
        state->phase = ARCADE_LIST_PHASE_INIT;
        state->active++;
        break;
    case ARCADE_LIST_INDEX_THIRD:
        index = arcade_list_find_key_or_first(state, state->requestedKey);
        {
            unsigned int off = volume_file_sector(listFile);
            if (!arcade_start_buffer_read_if_idle(loader, (char *)state->packed, g_volume_base_lba + off + state->data->entries[index].offset, state->data->entries[index].size))
                break;
        }
        state->active++;
    case ARCADE_LIST_GROUP_CARS:
        switch (arcade_poll_loader(loader, &remaining)) {
        case ARCADE_LIST_INDEX_FIRST:
            state->active = ARCADE_LIST_ACTIVE_LOADING;
            break;
        case ARCADE_LIST_INDEX_THIRD:
            owner->loader.locked = 0;
            state->ownsLoaderLock = 0;
            state->packedReadComplete = 1;
            state->active++;
            break;
        }
        break;
    case ARCADE_LIST_ACTIVE_COMPLETE:
        if (!state->loaded)
            break;
    case ARCADE_LIST_ACTIVE_ERROR:
    case ARCADE_LIST_ACTIVE_RETRY:
    case ARCADE_LIST_ACTIVE_WAIT:
    case ARCADE_LIST_ACTIVE_FINAL:
    case ARCADE_LIST_ACTIVE_ABORT:
    case ARCADE_LIST_ACTIVE_DONE:
        state->active++;
        break;
    case ARCADE_LIST_ACTIVE_TIMEOUT:
        state->drawEnabled = 1;
    default:
        state->active = ARCADE_LIST_INACTIVE;
        break;
    }
}

void arcade_draw_list_image(struct ArcadeListState *state, unsigned long *draw, int x, int y, int level)
{
    struct MenuSpritePrim *sprite;
    int page = state->page;

    if (!state->drawEnabled)
        return;

    sprite = (struct MenuSpritePrim *)ot_alloc_sprite(draw, level | level << 8 | level << 16);
    sprite->x = x - 28;
    sprite->y = y - 100;
    sprite->clut = (page & 16) << 10 | (page & 15) << 2;
    sprite->v = 1;
    sprite->u = 0;
    sprite->width = 188;
    sprite->height = 200;
    gpu_alloc_draw_mode(draw, page);
}

unsigned int arcade_list_get_entry_word_by_key(ArcadeList *list, int key)
{
    int index = arcade_list_find_key_or_first(list, key);
    return list->data->entries[index].offset;
}

int arcade_list_get_size_by_key(ArcadeList *list, int key)
{
    int index = arcade_list_find_key_or_first(list, key);
    return list->data->entries[index].size;
}
