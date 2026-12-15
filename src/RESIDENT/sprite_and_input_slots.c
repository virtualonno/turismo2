#include "card_manager.h"
#include "sprite_prim.h"

struct SpriteDesc { unsigned char u, v; unsigned short clut; short w, h; unsigned short tpage; };
unsigned long *allocSpritePrim(unsigned long *ot, unsigned long color);

void sprite_draw_centered_scaled(unsigned long *ot, struct SpriteDesc *desc, int x, int y, unsigned long color, int scale)
{
    int scaled_width = desc->w * scale;
    int scaled_height = desc->h * scale;
    struct SpritePrim *prim = (struct SpritePrim *)allocSpritePrim(ot, color);
    prim->x0 = prim->x2 = x - (scaled_width >> 8);
    prim->x1 = prim->x3 = x + (scaled_width >> 8);
    prim->y0 = prim->y1 = y - (scaled_height >> 8);
    prim->y2 = prim->y3 = y + (scaled_height >> 8);
    prim->u0 = prim->u2 = desc->u;
    prim->u1 = prim->u3 = desc->u + desc->w - 1;
    prim->v0 = prim->v1 = desc->v;
    prim->v2 = prim->v3 = desc->v + desc->h - 1;
    prim->clut = desc->clut;
    prim->tpage = desc->tpage;
}

void init_input_slot_codes(short *slot_codes)
{
    slot_codes[0] = 2;
    slot_codes[1] = 2;
}

void update_input_slot_codes(short *slot_codes)
{
    int slot_index = 0;
    for (; ; ++slot_index) {
        int value;
        struct CardSlotState *slot;
        struct CardManagerState *state = &g_card_manager_state;
        if (slot_index >= 2) return;
        value = *slot_codes;
        slot = &state->slots[slot_index];
        switch (slot->type) {
        case 0: value = 0; break;
        case 2: value = 1; break;
        case 3: value = 3; break;
        case 4: value = 2; break;
        case 5: value = 4; break;
        }
        *slot_codes++ = value;
    }
}
