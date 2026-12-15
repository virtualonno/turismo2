#include "arcade_entry.h"
#include "arcade_pair_state.h"


#include "arcade_image.h"
struct PairDirectory { int count; int offsets[1]; };
static void arcade_upload_pair_image(ArcadePairState *pair, int slot, int index)
{
    int row = slot * 128;
    int page = pair->id;
    int x, y;
    char *image;
    struct ArcadeImageBlock *block, *pixels;
    struct ArcadeImageRect rect;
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

void arcade_init_image_pair(ArcadePairState *pair, int id, void *data, void *buffer)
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
    pair->state = 0;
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
        pair->state = 1;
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
    pair->state = 0;
}

struct PairSprite { short x, y; unsigned char u, v; unsigned short clut; short w, h; };
struct PairQuad {
    unsigned int color;
    short x0, y0; unsigned char u0, v0; unsigned short clut;
    short x1, y1; unsigned char u1, v1; unsigned short tpage;
    short x2, y2; unsigned char u2, v2; unsigned short pad1;
    short x3, y3; unsigned char u3, v3; unsigned short pad2;
};
struct PanelSprite;
extern struct PanelSprite *ot_alloc_sprite(void *, unsigned);
extern struct PairQuad *allocSpritePrim(void *, unsigned);
extern unsigned long *gpu_alloc_draw_mode(unsigned long *ot, int mode);

extern unsigned int g_volume_base_lba;
extern struct VolumeKey *volume_find_pair_by_key(unsigned int);
extern unsigned int volume_entry_sector(int index);
extern unsigned int volume_entry_size(int index);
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
    case 1:
        if (!pair->cancel && !context[550]) {
            context[550] = 1;
            pair->active = 1;
            pair->state++;
        }
        break;
    case 2:
        entry = ((unsigned short *)volume_find_pair_by_key(pair->keys[pair->slot]))[3] + 1;
        sector = g_volume_base_lba + volume_entry_sector(entry);
        if (arcade_start_buffer_read_if_idle(loader, pair->buffer, sector, volume_entry_size(entry)))
            pair->state++;
        break;
    case 3:
        result = arcade_poll_loader(loader, &remaining);
        switch (result) {
        case 0:
            pair->state = 2;
            break;
        case 2:
            context[550] = 0;
            pair->active = 0;
            pair->pending[pair->slot] = 1;
            pair->state++;
        }
        break;
    default:
        pair->state = 0;
    }
}

/* Find the first valid slot with the requested key. Nonpositive scale uses a sprite; positive scale uses a textured quad. */
void arcade_draw_pair_image(ArcadePairState *pair, void *draw, int key, int x, int y, int shade, int center, int scale)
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
