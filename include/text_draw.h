#ifndef TEXT_DRAW_H
#define TEXT_DRAW_H

int truncateSpacedTextToWidth(void *font, char *s, int spacing, int max_width);
void drawTextWithFixedWidthDigitsCentered(void *font, char *s, int x, int y, int spacing, int style, int mode);

#endif
