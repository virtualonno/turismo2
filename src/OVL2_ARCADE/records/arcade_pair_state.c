#include "arcade/arcade_entry.h"
#include "arcade/arcade_pair_state.h"


#include "arcade/arcade_image.h"
#include "../arcade_internal.h"

enum {
    ARCADE_PAIR_STATE_IDLE = 0,
    ARCADE_PAIR_STATE_REQUESTED = 1,
    ARCADE_PAIR_STATE_READING = 2,
    ARCADE_PAIR_STATE_POLLING = 3,
    ARCADE_PAIR_POLL_WAITING = 0,
    ARCADE_PAIR_POLL_COMPLETE = 2
};

static void arcade_upload_pair_image(ArcadePairState *pair, int slot, int index)
{
    int row = slot * 128;
    int page = pair->id;
    int x, y;
    char *image;
    struct ArcadeImageBlock *block, *pixels;
    ArcadeImageRect rect;
    if (index < 0)
        image = pair->buffer;
    else
        image = (char *)pair->data + ((struct PairDirectory *)pair->data)->offsets[index];
    x = (page & 15) * 64;
    y = (page & 16) * 16;
    rect.x = x;
    rect.y = y + row;
    block = (struct ArcadeImageBlock *)(8 + image);
    rect.w = block->rect.w;
    rect.h = block->rect.h;
    tim_upload_clut_to_rect(image, &rect);
    pixels = (struct ArcadeImageBlock *)((char *)block + block->size);
    rect.x = x;
    rect.y = y + (short)(row + 1);
    rect.w = pixels->rect.w;
    rect.h = pixels->rect.h;
    tim_upload_pixels_to_rect(image, &rect);
    pair->width[slot] = (unsigned short)pixels->rect.w * 4;
    pair->height[slot] = pixels->rect.h;
    pair->valid[slot] = 1;
    pair->pending[slot] = 0;
}

void arcade_upload_pending_pair_images(ArcadePairState *pair, int force)
{
    int i;
    for (i = 0; i < 2; i++) {
        if (pair->pending[i]) {
            int index = pair->index[i];
            if (index < 0)
                force = 1;
            if (force)
                arcade_upload_pair_image(pair, i, index);
        }
    }
}

void arcade_init_image_pair(ArcadePairState *pair, int id, char *data, char *buffer)
{
    pair->id = id;
    pair->data = data;
    pair->buffer = buffer;
    pair->active = 0;
    pair->cancel = 0;
    arcade_reset_image_pair(pair);
}

void arcade_reset_image_pair(ArcadePairState *pair)
{
    int i;
    for (i = 0; i < 2; i++) {
        pair->keys[i] = 0;
        pair->valid[i] = 0;
        pair->pending[i] = 0;
    }
    pair->slot = 0;
    if (pair->active)
        pair->cancel = 1;
    pair->state = ARCADE_PAIR_STATE_IDLE;
}

static void arcade_cancel_pair_image_read(ArcadePairState *pair);

/* Alternate the selected slot before checking its cached key. Nonnegative indices refer to images in the supplied directory; negative indices request a volume read. */
void arcade_request_pair_image(ArcadePairState *pair, int index, int key)
{
    int slot = (pair->slot + 1) & 1;
    pair->slot = slot;
    if ((pair->valid[slot] != 0) & (pair->keys[slot] == key))
        return;
    arcade_cancel_pair_image_read(pair);
    pair->valid[slot] = 0;
    pair->keys[slot] = key;
    if (index < 0) {
        pair->state = ARCADE_PAIR_STATE_REQUESTED;
        pair->index[slot] = -1;
    } else {
        pair->pending[slot] = 1;
        pair->index[slot] = index;
    }
}

static void arcade_cancel_pair_image_read(ArcadePairState *pair)
{
    if (pair->active)
        pair->cancel = 1;
    pair->state = ARCADE_PAIR_STATE_IDLE;
}

void arcade_update_pair_image_read(ArcadePairState *pair, signed char *context)
{
    signed char *loader = context + 548;
    int entry, result, remaining;
    unsigned int sector;

    if (pair->active & pair->cancel) {
        loader[0] = 0;
        loader[1] = 0;
        pair->cancel = 0;
        context[550] = 0;
        pair->active = 0;
    }
    switch (pair->state) {
    case ARCADE_PAIR_STATE_REQUESTED:
        if (!pair->cancel && !context[550]) {
            context[550] = 1;
            pair->active = 1;
            pair->state++;
        }
        break;
    case ARCADE_PAIR_STATE_READING:
        entry = ((unsigned short *)volume_find_pair_by_key(pair->keys[pair->slot]))[3] + 1;
        sector = g_volume_base_lba + volume_entry_sector(entry);
        if (arcade_start_buffer_read_if_idle(loader, pair->buffer, sector, volume_entry_size(entry)))
            pair->state++;
        break;
    case ARCADE_PAIR_STATE_POLLING:
        result = arcade_poll_loader(loader, &remaining);
        switch (result) {
        case ARCADE_PAIR_POLL_WAITING:
            pair->state = ARCADE_PAIR_STATE_READING;
            break;
        case ARCADE_PAIR_POLL_COMPLETE:
            context[550] = 0;
            pair->active = 0;
            pair->pending[pair->slot] = 1;
            pair->state++;
        }
        break;
    default:
        pair->state = ARCADE_PAIR_STATE_IDLE;
    }
}

/* Find the first valid slot with the requested key. Nonpositive scale uses a sprite; positive scale uses a textured quad. */
void arcade_draw_pair_image(ArcadePairState *pair, unsigned long *draw, int key, int x, int y, int shade, int center, int scale)
{
    int i, slot = -1;
    int id = pair->id;
    int row, w, h;
    unsigned short clut;

    for (i = 0; i < 2; i++) {
        if ((pair->keys[i] == key) & (pair->valid[i] == 1)) {
            slot = i;
            break;
        }
    }
    if (slot < 0)
        return;
    row = slot * 128;
    w = pair->width[slot];
    h = pair->height[slot];
    clut = ((id & 16) << 10) | (((id & 15) << 2) + (slot << 13));
    if (scale <= 0) {
        struct PairSprite *s = (struct PairSprite *)ot_alloc_sprite(draw, shade | (shade << 8) | (shade << 16));
        s->x = x - (w >> 1);
        s->y = y + 2;
        if (center)
            s->y = y - (h >> 1);
        s->clut = clut;
        s->u = 0;
        s->v = row + 1;
        s->w = w;
        s->h = h;
        gpu_alloc_draw_mode(draw, id);
    } else {
        struct PairQuad *q;
        w = w * scale >> 8;
        h = h * scale >> 7;
        q = allocSpritePrim(draw, shade | (shade << 8) | (shade << 16));
        q->x0 = q->x2 = x - w;
        q->x1 = q->x3 = x + w;
        if (center) {
            q->y0 = q->y1 = y - (h >> 1);
            q->y2 = q->y3 = y + (h >> 1);
        } else {
            q->y0 = q->y1 = y + 2;
            q->y2 = q->y3 = y + 2 + h;
        }
        q->u0 = q->u2 = 0;
        q->u1 = q->u3 = pair->width[slot] - 1;
        q->v0 = q->v1 = row + 1;
        q->v2 = q->v3 = pair->height[slot] + row;
        q->clut = clut;
        q->tpage = id;
    }
}

/* Arcade display context, immediately before the movie player pointer. */
int g_arcade_title_ctx_ptr __attribute__((section(".bss")));
int g_title_ctx_ptr __attribute__((section(".bss")));
