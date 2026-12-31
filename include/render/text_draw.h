#ifndef TEXT_DRAW_H
#define TEXT_DRAW_H

struct KeyText;

int truncateSpacedTextToWidth(struct KeyText *font, char *s, int spacing, int max_width);
void drawTextWithFixedWidthDigitsCentered(struct KeyText *font, char *s, int x, int y, int spacing, int style, int mode);

#endif
