#include "menu_draw.h"
#include "race_key_text.h"
#include "gradient_rect.h"
#include "text_draw.h"
unsigned long *g_prim_buf_ptr;
extern void applyTextStyle(void *font, int texturePageIndex);

void initKeyText(KeyText *text, int style)
{
    applyTextStyle(text, style);
    *(unsigned char *)&text->rest[1] = 0;
}

int getGlyphAdvance(void *font, int c, int next);
extern void drawFontGlyph(void *font, int c, int x, int y);
int drawSpacedText(void *font, char *s, int x, int y, int spacing)
{
    int startX = x;
    for (;;) {
        int c = *s++;
        if (!c)
            break;
        drawFontGlyph(font, c & 255, x, y);
        x += getGlyphAdvance(font, c, *s) + spacing;
    }
    return x - startX - spacing;
}

int measureSpacedText(void *font, char *s, int spacing)
{
    int width = 0;
    char c;

    while ((c = *s++) != 0) {
        width += getGlyphAdvance(font, c, *s) + spacing;
    }
    return width - spacing;
}

void drawSpacedTextCentered(void *font, char *s, int x, int y, int spacing)
{
    x -= measureSpacedText(font, s, spacing) >> 1;
    drawSpacedText(font, s, x, y, spacing);
}

void drawSpacedTextRightAligned(void *font, char *s, int x, int y, int spacing)
{
    x -= measureSpacedText(font, s, spacing);
    drawSpacedText(font, s, x, y, spacing);
}

int truncateSpacedTextToWidth(void *font, char *s, int spacing, int max_width)
{
    int width = 0;
    char c;

    while ((c = *s) != 0) {
        width += getGlyphAdvance(font, c, s[1]) + spacing;
        if (width > max_width) {
            *s = 0;
            return 1;
        }
        s++;
    }
    return 0;
}


int drawTextWithFixedWidthDigits(void *font, char *s, int x, int y, int spacing, int offset, int mode)
{
    int startX = x;
    int digitWidth = ((unsigned char *)font)[8];
    int halfDigitWidth = digitWidth >> 1;
    int c;

    for (;;) {
        unsigned int ch = (unsigned char)*s;
        c = *s++;
        if (!c)
            break;
        if (ch >= '0' && ch <= '9') {
            drawFontGlyph(font, (c & 255) | 256, x + offset - halfDigitWidth, y);
            x = x + spacing + digitWidth + mode;
        } else {
            drawFontGlyph(font, c & 255, x, y);
            x += getGlyphAdvance(font, c, *s) + spacing;
        }
    }
    return x - startX - spacing;
}

int measureTextWithFixedWidthDigits(void *font, char *s, int spacing, int mode)
{
    int width = 0;
    int c;

    for (;;) {
        unsigned int ch = (unsigned char)*s;
        c = *s++;
        if (!c)
            break;
        if (ch >= '0' && ch <= '9')
            width += spacing + ((unsigned char *)font)[8] + mode;
        else
            width += getGlyphAdvance(font, c, *s) + spacing;
    }
    return width - spacing;
}

void drawTextWithFixedWidthDigitsCentered(void *font, char *s, int x, int y, int spacing, int digitXOffset, int mode)
{
    x -= measureTextWithFixedWidthDigits(font, s, spacing, mode) >> 1;
    drawTextWithFixedWidthDigits(font, s, x, y, spacing, digitXOffset, mode);
}

void drawTextWithFixedWidthDigitsRightAligned(void *font, char *s, int x, int y, int spacing, int digitXOffset, int mode)
{
    x -= measureTextWithFixedWidthDigits(font, s, spacing, mode);
    drawTextWithFixedWidthDigits(font, s, x, y, spacing, digitXOffset, mode);
}

int drawNumericText(int font, char *s, int x, int y, int normalAdvance, int separatorAdvance, int addSignPadding, int decimalPointXOffset)
{
    int nextIsSeparator = 0;
    int startX = x;
    int c;

    int glyphWidth = ((unsigned char *)font)[8];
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
        drawFontGlyph((void *)font, (c & 255) | 256, pos, y);
        currentIsSeparator = nextIsSeparator;
        nextIsSeparator = (*s == ':') | (*s == '.');
        x += normalAdvance;
        if (currentIsSeparator | nextIsSeparator)
            x = x - normalAdvance + separatorAdvance;
        if (addSignPadding && ((c == '+') | (c == '-') | (c == 'O')))
            x++;
    }
    return (x - startX) + (normalAdvance - separatorAdvance);
}

int measureNumericText(int unused, char *s, int normalAdvance, int separatorAdvance, int addSignPadding)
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
        if (addSignPadding && ((c == '+') | (c == '-')))
            width++;
    }
    return width;
}

void drawNumericTextRightAligned(int font, char *s, int x, int y, int normalAdvance, int separatorAdvance, int addSignPadding, int decimalPointXOffset)
{
    x -= measureNumericText(font, s, normalAdvance, separatorAdvance, addSignPadding);
    drawNumericText(font, s, x, y, normalAdvance, separatorAdvance, addSignPadding, decimalPointXOffset);
}

void drawNumericTextCentered(int font, char *s, int x, int y, int normalAdvance, int separatorAdvance, int addSignPadding, int decimalPointXOffset)
{
    x -= measureNumericText(font, s, normalAdvance, separatorAdvance, addSignPadding) >> 1;
    drawNumericText(font, s, x, y, normalAdvance, separatorAdvance, addSignPadding, decimalPointXOffset);
}
