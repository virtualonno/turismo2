#ifndef GRADIENT_RECT_H
#define GRADIENT_RECT_H

struct GradientRect {
    short x, y, w, h;
    unsigned long left, right;
};
void drawSemiTransparentGradientRect(unsigned long *, struct GradientRect *);
void drawOpaqueGradientRect(unsigned long *, struct GradientRect *);

#endif
