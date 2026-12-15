#include "texture_state.h"
#include "card_manager.h"
#include "gpu_ports.h"
#include <memory.h>
#include "card_sector_info.h"
#include "font_glyph.h"
#include "runtime_hooks.h"

unsigned char *texture_pixel_address_4bpp(struct TextureState *state, int x, int y)
{
    int stride = state->glyphsPerRow * 8;
    return (unsigned char *)state->pixelBuffer + y * stride + (x >> 1);
}

static unsigned short glyph_nibble_coverage[16] = {
    0x0000, 0x0c00, 0x0440, 0x1040, 0x0041, 0x0c41, 0x0481, 0x1081, 0x0003, 0x0c03, 0x0443, 0x1043,
    0x0044, 0x0c44, 0x0484, 0x1084,
};

struct TextureGlyph {
    unsigned char pad[8];
    unsigned short x, y, code;
    unsigned char ready;
};

/* Six 5-bit coverage values become three bytes; clamp full coverage to 15. */
static inline void pack_glyph_half(unsigned char *dst, int start, unsigned int pixels)
{
    unsigned int lo, hi;

    lo = pixels & 31;
    if (lo == 16)
        lo = 15;
    hi = (pixels >> 1) & 0x1f0;
    if (hi == 0x100)
        hi = 0xf0;
    dst[start] = lo | hi;

    lo = (pixels >> 10) & 31;
    if (lo == 16)
        lo = 15;
    hi = (pixels >> 11) & 0x1f0;
    if (hi == 0x100)
        hi = 0xf0;
    dst[start + 1] = lo | hi;

    lo = (pixels >> 20) & 31;
    if (lo == 16)
        lo = 15;
    hi = (pixels >> 21) & 0x1f0;
    if (hi == 0x100)
        hi = 0xf0;
    dst[start + 2] = lo | hi;
}

static inline void clear_glyph_row(unsigned char *dst)
{
    ((unsigned int *)dst)[0] = 0;
    ((unsigned int *)dst)[1] = 0;
}

void glyph_rasterize_4bpp(struct TextureState *state, struct TextureGlyph *entry)
{
    struct TextureGlyph *glyph = entry;
    unsigned int code = glyph->code;
    const unsigned short *row;
    unsigned char *dst;
    unsigned int prevRight, prevLeft;
    int phase, rows, stride;

    code &= 0x7f7f;
    if (glyph->ready)
        return;

    row = (const unsigned short *)getJisGlyphBitmap(code);
    dst = texture_pixel_address_4bpp(state, glyph->x, glyph->y);
    stride = state->glyphsPerRow;
    stride *= 4;

    prevRight = 0;
    prevLeft = 0;
    phase = 2;
    rows = 15;
    do {
        unsigned int bits = *row++;
        int weight = 4 - phase;
        unsigned int left, right, a, b;

        if (rows == 0)
            bits = 0;
        a = glyph_nibble_coverage[bits & 15];
        b = glyph_nibble_coverage[(bits >> 4) & 15];
        left = (a << 15) | b;
        a = glyph_nibble_coverage[(bits >> 8) & 15];
        b = glyph_nibble_coverage[bits >> 12];
        right = (a << 15) | b;

        /* Blend adjacent rows with weights phase and 4 - phase, skipping one in four. */
        if (phase != 0) {
            int n = phase;

            b = 0;
            a = prevLeft;
            if (--n != 0) {
                a += prevLeft;
                b += prevRight;
                --n;
            }
            b += prevRight;
            if (n != 0) {
                a += prevLeft;
                b += prevRight;
            }

            n = weight - 1;
            a += left;
            if (n != 0) {
                a += left;
                b += right;
                n = weight - 2;
            }
            b += right;
            if (n != 0) {
                a += left;
                b += right;
            }

            pack_glyph_half(dst, 0, a);
            pack_glyph_half(dst, 3, b);
            *(unsigned short *)(dst + 6) = 0;
            dst += stride * 2;
        }
        phase = (phase - 1) & 3;
        prevLeft = left;
        prevRight = right;
    } while (--rows >= 0);

    clear_glyph_row(dst);
    dst += stride * 2;
    clear_glyph_row(dst);
    dst += stride * 2;
    clear_glyph_row(dst);
    dst += stride * 2;
    clear_glyph_row(dst);
    glyph->ready = 1;
}

struct CardOpState {
    struct InputSlot *slot;
    char pad4[20];
    short formatStep;
    char pad1a[20];
    unsigned char mode;
};

extern struct CardOpState g_card_op_state;
extern int card_format_slot_step(int, int *, int *);

int card_begin_format(int port)
{
    int savedIrqState = irq_critical_lock(0);
    int result = 5;
    struct InputState *mc = &g_card_manager_state;
    struct InputSlot *slot = &mc->slots[port];
    unsigned char type = slot->type;

    if (type == 0 || type == 3) {
        if (slot->handler != 0) {
            result = 1;
        } else {
            struct CardOpState *op = (struct CardOpState *)&g_card_op_state;
            result = 0;
            op->slot = slot;
            op->formatStep = 0;
            op->mode = 5;
            slot->handler = card_format_slot_step;
        }
    }
    irq_critical_lock(savedIrqState);
    return result;
}

typedef struct {
    unsigned short signature;
    unsigned char pad_0x2[125];
    unsigned char checksum;
} CardHeaderSector;
extern unsigned int card_sector_checksum(const unsigned int *words);

static void card_init_header_sector(CardHeaderSector *header)
{
    unsigned int checksum;

    memset(header, 0, 128);
    header->signature = 0x434d;
    checksum = card_sector_checksum(header);
    header->checksum = checksum;
}

void card_init_bad_sector_record(CardBadSectorRecord *record, unsigned int sectorNumber)
{
    unsigned int checksum;

    memset(record, 0, 128);
    record->sectorNumber = sectorNumber;
    checksum = card_sector_checksum(record);
    record->checksum = checksum;
}

__asm__(".text\n"
        ".align 2\n"
        ".globl card_format_slot_step\n"
        "card_format_slot_step:\n"
        "\tmove $7, $6\n"
        "\tmove $6, $5\n"
        "\tmove $5, $4\n"
        "\tlui $4, %hi(g_card_op_state)\n"
        "\taddiu $4, $4, %lo(g_card_op_state)\n");
static int card_format_step(struct CardOpState *, int, int *, int *)
    __asm__(".L_card_format_slot_step_body");
static int card_format_step(struct CardOpState *op, int error, int *sector, int *data)
{
    struct InputSlot *slot = op->slot;
    int step = op->formatStep;

    if (!error) {
        unsigned int *buf = g_card_manager_state.buf;
        int recordIndex;
        *data = (int)buf;
        op->formatStep = step + 1;
        *sector = 0;
        if (!step) {
            memset(buf, 0, 128);
            slot->unk606 = 0;
            card_reset_directory(slot);
            return 7;
        }
        *sector = step;
        recordIndex = step - 1;
        if (recordIndex < 15) {
            card_encode_directory_sector(slot->entries[recordIndex], buf);
            return 7;
        }
        recordIndex = step - 16;
        if (recordIndex < 20) {
            card_init_bad_sector_record((void *)buf, -1);
            return 7;
        }
        *sector = 0;
        recordIndex = step - 36;
        if (recordIndex <= 0) {
            card_init_header_sector((void *)buf);
            return 7;
        }
        card_validate_directory_and_rebuild_free_list(slot);
        slot->unk606 = 1;
        slot->unk607 = 1;
        op->mode = 0;
    }
    slot->handler = 0;
    return 0;
}

extern unsigned long *g_prim_buf_ptr;

unsigned long *gpu_alloc_flat_line_vertices(unsigned long *ot, unsigned long rgb)
{
    unsigned long *linePacket;
    unsigned long previousLink;

    __asm__ ("lwl %0, 2(%1)" : "=r"(previousLink) : "r"(ot), "m"(*ot));
    linePacket = g_prim_buf_ptr;
    ((unsigned char *)linePacket)[3] = 3;
    __asm__ ("swl %1, 2(%2)" : "=m"(*linePacket) : "r"(previousLink), "r"(linePacket));
    __asm__ ("swl %1, 2(%2)" : "=m"(*ot) : "r"((unsigned long)linePacket << 8), "r"(ot));
    linePacket[1] = rgb ^ 0x40000000;
    g_prim_buf_ptr = linePacket + 4;
    return linePacket + 2;
}

void gpu_set_display_disable(unsigned disableDisplay)
{
    ((volatile struct GpuPorts *)0x1f801810)->status = disableDisplay | 0x03000000;
}
