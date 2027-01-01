#include "menu/menu_draw.h"
#include "race_ui/race_key_text.h"
#include "render/gradient_rect.h"
#include "render/bitmap_font.h"
#include "render/text_draw.h"
#include "render/resident_render_api.h"
#include "render/font_and_prim_render.h"
unsigned long *g_prim_buf_ptr;

void initKeyText(KeyText *text, int style)
{
    applyTextStyle((struct GlyphText *)text, style);
    text->mode = 0;
}

int drawSpacedText(KeyText *font, char *s, int x, int y, int spacing)
{
    int startX = x;
    for (;;) {
        int c = *s++;
        if (!c)
            break;
        drawFontGlyph((struct GlyphText *)font, c & 255, x, y);
        x += getGlyphAdvance((struct GlyphText *)font, c, *s) + spacing;
    }
    return x - startX - spacing;
}

int measureSpacedText(KeyText *font, char *s, int spacing)
{
    int width = 0;
    char c;

    while ((c = *s++) != 0) {
        width += getGlyphAdvance((struct GlyphText *)font, c, *s) + spacing;
    }
    return width - spacing;
}

void drawSpacedTextCentered(KeyText *font, const char *s, int x, int y, int spacing)
{
    x -= measureSpacedText(font, s, spacing) >> 1;
    drawSpacedText(font, s, x, y, spacing);
}

int drawSpacedTextRightAligned(KeyText *font, char *s, int x, int y, int spacing)
{
    x -= measureSpacedText(font, s, spacing);
    return drawSpacedText(font, s, x, y, spacing);
}

int truncateSpacedTextToWidth(KeyText *font, char *s, int spacing, int max_width)
{
    int width = 0;
    char c;

    while ((c = *s) != 0) {
        width += getGlyphAdvance((struct GlyphText *)font, c, s[1]) + spacing;
        if (width > max_width) {
            *s = 0;
            return 1;
        }
        s++;
    }
    return 0;
}


int drawTextWithFixedWidthDigits(KeyText *font, char *s, int x, int y, int spacing, int offset, int mode)
{
    int startX = x;
    int digitWidth = ((struct GlyphText *)font)->advance;
    int halfDigitWidth = digitWidth >> 1;
    int c;

    for (;;) {
        unsigned int ch = (unsigned char)*s;
        c = *s++;
        if (!c)
            break;
        if (ch >= '0' && ch <= '9') {
            drawFontGlyph((struct GlyphText *)font, (c & 255) | 256, x + offset - halfDigitWidth, y);
            x = x + spacing + digitWidth + mode;
        } else {
            drawFontGlyph((struct GlyphText *)font, c & 255, x, y);
            x += getGlyphAdvance((struct GlyphText *)font, c, *s) + spacing;
        }
    }
    return x - startX - spacing;
}

int measureTextWithFixedWidthDigits(KeyText *font, char *s, int spacing, int mode)
{
    int width = 0;
    int c;

    for (;;) {
        unsigned int ch = (unsigned char)*s;
        c = *s++;
        if (!c)
            break;
        if (ch >= '0' && ch <= '9')
            width += spacing + ((struct GlyphText *)font)->advance + mode;
        else
            width += getGlyphAdvance((struct GlyphText *)font, c, *s) + spacing;
    }
    return width - spacing;
}

void drawTextWithFixedWidthDigitsCentered(KeyText *font, char *s, int x, int y, int spacing, int digitXOffset, int mode)
{
    x -= measureTextWithFixedWidthDigits(font, s, spacing, mode) >> 1;
    drawTextWithFixedWidthDigits(font, s, x, y, spacing, digitXOffset, mode);
}

void drawTextWithFixedWidthDigitsRightAligned(KeyText *font, char *s, int x, int y, int spacing, int digitXOffset, int mode)
{
    x -= measureTextWithFixedWidthDigits(font, s, spacing, mode);
    drawTextWithFixedWidthDigits(font, s, x, y, spacing, digitXOffset, mode);
}

int drawNumericText(KeyText *font, char *s, int x, int y, int normalAdvance, int separatorAdvance, int sign_adjust, int decimalPointXOffset)
{
    int nextIsSeparator = 0;
    int startX = x;
    int c;

    int glyphWidth = ((struct GlyphText *)font)->advance;
    x -= glyphWidth >> 1;
    for (;;) {
        int currentIsSeparator, pos;
        c = *s++;
        if (!c)
            break;
        if (c == ' ') {
            x += normalAdvance;
            continue;
        }
        pos = x;
        if (c == '.')
            pos += decimalPointXOffset;
        drawFontGlyph((struct GlyphText *)font, (c & 255) | 256, pos, y);
        currentIsSeparator = nextIsSeparator;
        nextIsSeparator = (*s == ':') | (*s == '.');
        x += normalAdvance;
        if (currentIsSeparator | nextIsSeparator)
            x = x - normalAdvance + separatorAdvance;
        if (sign_adjust && ((c == '+') | (c == '-') | (c == 'O')))
            x++;
    }
    return (x - startX) + (normalAdvance - separatorAdvance);
}

int measureNumericText(KeyText *unused, char *s, int normalAdvance, int separatorAdvance, int sign_adjust)
{
    int width = 0;
    int nextIsSeparator = 0;
    char c;

    while ((c = *s++) != 0) {
        int currentIsSeparator = nextIsSeparator;
        nextIsSeparator = (*s == ':') | (*s == '.');
        width += normalAdvance;
        if (currentIsSeparator | nextIsSeparator)
            width = width - normalAdvance + separatorAdvance;
        if (sign_adjust && ((c == '+') | (c == '-')))
            width++;
    }
    return width;
}

int drawNumericTextRightAligned(KeyText *font, char *s, int x, int y, int normalAdvance, int separatorAdvance, int sign_adjust, int decimalPointXOffset)
{
    x -= measureNumericText(font, s, normalAdvance, separatorAdvance, sign_adjust);
    drawNumericText(font, s, x, y, normalAdvance, separatorAdvance, sign_adjust, decimalPointXOffset);
}

void drawNumericTextCentered(KeyText *font, char *s, int x, int y, int normalAdvance, int separatorAdvance, int sign_adjust, int decimalPointXOffset)
{
    x -= measureNumericText(font, s, normalAdvance, separatorAdvance, sign_adjust) >> 1;
    drawNumericText(font, s, x, y, normalAdvance, separatorAdvance, sign_adjust, decimalPointXOffset);
}
