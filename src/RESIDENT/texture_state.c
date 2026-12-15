#include "runtime_hooks.h"
#include "texture_state.h"

struct SpriteTile {
    unsigned char pad0[15];
    unsigned char tall;
    unsigned short clut;
    unsigned short tpage;
    unsigned short uv;
};

extern unsigned long *g_prim_buf_ptr;

unsigned long *enqueueTextureGlyphQuad(struct SpriteTile *tile, unsigned long *ot, unsigned long rgb)
{
    POLY_FT4 *p;
    unsigned long previousOtLink;
    int packedVOffset;
    int uv;

    /* 24-bit ordering-table link through unaligned lwl/swl */
    __asm__ ("lwl %0, 2(%1)" : "=r"(previousOtLink) : "r"(ot), "m"(*ot));
    p = (POLY_FT4 *)g_prim_buf_ptr;
    ((unsigned char *)p)[3] = 9;
    __asm__ ("swl %1, 2(%2)" : "=m"(*p) : "r"(previousOtLink), "r"(p));
    __asm__ ("swl %1, 2(%2)" : "=m"(*ot) : "r"((unsigned long)p << 8), "r"(ot));
    packedVOffset = 0x1700;
    if (!tile->tall) {
        packedVOffset = 0x0f00;
    }
    uv = tile->uv;
    *(unsigned long *)&p->r0 = rgb ^ 0x2c000000;
    *(unsigned short *)&p->u0 = uv;
    p->clut = tile->clut;
    g_prim_buf_ptr = (unsigned long *)(1 + p);
    p->tpage = tile->tpage;
    *(unsigned short *)&p->u1 = uv + 15;
    *(unsigned short *)&p->u2 = uv + packedVOffset;
    *(unsigned short *)&p->u3 = uv + (packedVOffset | 15);
    return (unsigned long *)&p->r0;
}

void setTextureGlyphBuffers(struct TextureState *state, void *pixelBuffer, void *glyphPool, int mode)
{
    state->pixelBuffer = pixelBuffer;
    state->glyphPool = glyphPool;
    state->mode = mode;
}

void setTextureGlyphAtlasRect(struct TextureState *state, int x, int y, int width, int height)
{
    state->rect.x = x;
    state->rect.y = y;
    state->rect.w = width >> 2;
    state->glyphsPerRow = width >> 4;
    state->rect.h = height;
    state->page = (x >> 6) | ((y >> 8) << 4);
}

int processTextureRect(RECT *, unsigned short *, int);

void uploadTextureGlyphClut(struct TextureState *state)
{
    RECT rect;
    rect.x = (state->clut & 63) << 4;
    rect.y = (state->clut & 0x7fc0) >> 6;
    rect.w = 16;
    rect.h = 1;
    processTextureRect(&rect, g_texture_glyph_clut, 0);
}

void uploadTextureGlyphAtlas(struct TextureState *state)
{
    processTextureRect(&state->rect, state->pixelBuffer, 0);
}

void resetTextureGlyphCache(struct TextureState *state)
{
    state->glyphRoot = 0;
    state->cursor = state->glyphPool;
    state->nextGlyphRow = 0;
    state->nextGlyphColumn = 0;
}

struct TextureGlyph *findOrAllocateTextureGlyph(struct TextureState *state, int code)
{
    struct Node {
        struct Node *child[2];
        short x, y;
        unsigned short code;
        unsigned char ready, mode;
        short clut, page;
        unsigned char u, v, pad[2];
    } *node, *parent, **link;
    int mask, bit, col, row, u, v, columnCount, page, clut, x, y;

    node = (struct Node *)state->glyphRoot;
    parent = 0;
    bit = 0;
    for (mask = 1; node; mask <<= 1) {
        int key = node->code;
        struct Node *next;
        bit = code & mask;
        link = bit ? &node->child[1] : &node->child[0];
        next = *link;
        parent = node;
        if (code == key)
            return (struct TextureGlyph *)node;
        node = next;
    }
    node = state->cursor;
    state->cursor = node + 1;
    link = (struct Node **)&state->glyphRoot;
    if (parent) {
        link = parent->child;
        if (bit)
            link++;
    }
    *link = node;
    col = state->nextGlyphColumn;
    row = state->nextGlyphRow;
    u = state->rect.x;
    v = state->rect.y;
    columnCount = state->glyphsPerRow;
    page = state->page;
    clut = state->clut;
    x = col * 16;
    if (!state->mode)
        y = row * 16;
    else if (row < 10)
        y = row * 24;
    else
        y = (row - 10) * 24 + 256;
    u = (u & 63) * 4 + x;
    v = (v & 255) + y;
    node->child[0] = 0;
    node->child[1] = 0;
    node->code = code;
    node->x = x;
    node->y = y;
    node->ready = 0;
    node->mode = state->mode;
    node->clut = clut;
    node->page = page + (u >> 8) + ((v >> 4) & 16);
    node->u = u;
    node->v = v;
    if (++col >= columnCount) {
        col = 0;
        row++;
    }
    state->nextGlyphColumn = col;
    state->nextGlyphRow = row;
    return (struct TextureGlyph *)node;
}
