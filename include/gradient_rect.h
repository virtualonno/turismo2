#ifndef GRADIENT_RECT_H
#define GRADIENT_RECT_H

struct GradientRect {
    short x, y, w, h;
    unsigned long left, right;
};
unsigned long *allocGradientQuad(unsigned long *ot);
unsigned int menu_interpolate_color(const unsigned char *start, const unsigned char *end, int step, int total);
void drawSemiTransparentGradientRect(unsigned long *, struct GradientRect *);
void drawOpaqueGradientRect(unsigned long *, struct GradientRect *);

#endif
