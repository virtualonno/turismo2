#include "font_glyph.h"

struct { short x, y, w, h; } g_draw_bounds;

extern unsigned char *g_fontGlyphBase;
static short s_glyphRowIndexOffsets[14] = { 0, 0, -56, -73, -84, -92, -138, -166, -752, -826, -893, -960, -968, 0 };
static signed char s_glyphRow8ColumnRemap[], s_glyphRow10ColumnRemap[];

unsigned char *getJisGlyphBitmap(unsigned int code)
{
    int row, col, offset;
    int index;
    signed char *table;
    unsigned char *base;
    unsigned char *missing;
    code -= 0x2121;
    index = code & 255;
    row = (code >> 8) & 255;
    base = g_fontGlyphBase;
    missing = base;
    offset = -886;
    if (index >= 94 && code != 0xc5e)
        return missing;
    if (row < 15) {
        offset = s_glyphRowIndexOffsets[row];
        if (row >= 8) base -= 8192;
        col = index;
        switch (row) {
        case 1:
            if (col < 14) break;
            index -= 11;
            if (col < 25) return missing;
            if (col < 33) break;
            index -= 8;
            if (col < 41) return missing;
            if (col < 48) break;
            index -= 11;
            if (col < 59) return missing;
            if (col < 74) break;
            index -= 7;
            if (col < 81) return missing;
            if (col < 89) break;
            index -= 4;
            if (col < 93) return missing;
            break;
        case 2:
            if (col < 15) return missing;
            if (col < 25) break;
            index -= 7;
            if (col < 32) return missing;
            if (col < 58) break;
            index -= 6;
            if (col < 64) return missing;
            if (col >= 90) return missing;
            break;
        case 3: if (col >= 83) return missing; break;
        case 4: if (col >= 86) return missing; break;
        case 5:
            if (col < 24) break;
            index -= 8;
            if (col < 32) return missing;
            if (col >= 56) return missing;
            break;
        case 6:
            if (col < 33) break;
            index -= 15;
            if (col < 48) return missing;
            if (col >= 81) return missing;
            break;
        case 7: if (col >= 32) return missing; break;
        case 8:
            table = s_glyphRow8ColumnRemap;
            if (col < 16) goto remap;
            index -= 7;
            if (col >= 28) return missing;
            break;
        case 9:
            if (col < 1) return missing;
            if (col < 14) break;
            index -= 3;
            if (col < 17) return missing;
            if (col >= 30) return missing;
            break;
        case 10:
            table = s_glyphRow10ColumnRemap;
            if (col < 14) goto remap;
            index -= 5;
            if (col < 16) break;
            index -= 16;
            if (col < 32) return missing;
            if (col >= 48) return missing;
            break;
        case 11:
            if (col < 24) break;
            index--;
            if (col < 25) return missing;
            if (col >= 87) return missing;
            break;
        case 12:
            if (col < 27) break;
            index--;
            if (col < 28) return missing;
            if (col < 35) break;
            index--;
            if (col < 36) return missing;
            if (col < 63) break;
            if (col < 86) { index++; break; }
            if (col == 127) return base + 6630;
            return missing;
        remap:
            index = table[col];
            if (index == -1) return missing;
            break;
        case 13: case 14: return missing;
        }
    } else if (row >= 46 && (row != 46 || index >= 51)) {
        return missing;
    }
    return base + (row * 94 + index + offset) * 30;
}
static signed char s_glyphRow8ColumnRemap[16] = { 0, 1, 2, 3, 4, -1, 5, -1, 6, 7, -1, 8, -1, -1, -1, -1 };
static signed char s_glyphRow10ColumnRemap[16] = { 0, 1, -1, 2, -1, 3, -1, 4, 5, -1, 6, 7, 8, -1, 0, 0 };
