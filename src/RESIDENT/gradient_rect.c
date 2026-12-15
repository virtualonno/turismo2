#include "gradient_rect.h"
#include "key_box.h"
unsigned int *g_prim_buf_end;
struct GradientQuad {
    unsigned long color0;
    short x0, y0;
    unsigned long color1;
    short x1, y1;
    unsigned long color2;
    short x2, y2;
    unsigned long color3;
    short x3, y3;
};
extern unsigned long *allocGradientQuad(unsigned long *ot);

unsigned int menu_interpolate_color(const unsigned char *start, const unsigned char *end, int step, int total)
{
    int r, g, b;
    if (total < step)
        step = total;
    if (step < 0)
        step = 0;
    r = start[0] + (end[0] - start[0]) * step / total;
    g = start[1] + (end[1] - start[1]) * step / total;
    b = start[2] + (end[2] - start[2]) * step / total;
    return ((unsigned int)start[3] << 24) | ((r | (g << 8) | (b << 16)) & 0xffffff);
}

void drawSemiTransparentGrayscaleGradientRect(unsigned long *ot, struct GradientRect *rect)
{
    unsigned long left = rect->left, right = rect->right;
    struct GradientQuad *quad = (struct GradientQuad *)allocGradientQuad(ot);
    quad->color0 = quad->color2 = left | (left << 8) | (left << 16) | 0x3a000000;
    quad->color1 = quad->color3 = right | (right << 8) | (right << 16);
    quad->x0 = quad->x2 = rect->x;
    quad->x1 = quad->x3 = rect->x + rect->w;
    quad->y0 = quad->y1 = rect->y;
    quad->y2 = quad->y3 = rect->y + rect->h;
}

void drawSemiTransparentGradientRect(unsigned long *ot, struct GradientRect *rect)
{
    struct GradientQuad *quad = (struct GradientQuad *)allocGradientQuad(ot);
    quad->color0 = quad->color2 = rect->left | 0x3a000000;
    quad->color1 = quad->color3 = rect->right;
    quad->x0 = quad->x2 = rect->x;
    quad->x1 = quad->x3 = rect->x + rect->w;
    quad->y0 = quad->y1 = rect->y;
    quad->y2 = quad->y3 = rect->y + rect->h;
}

void drawOpaqueGradientRect(unsigned long *ot, struct GradientRect *rect)
{
    struct GradientQuad *quad = (struct GradientQuad *)allocGradientQuad(ot);

    quad->color0 = quad->color2 = rect->left | 0x38000000;
    quad->color1 = quad->color3 = rect->right;
    quad->x0 = quad->x2 = rect->x;
    quad->x1 = quad->x3 = rect->x + rect->w;
    quad->y0 = quad->y1 = rect->y;
    quad->y2 = quad->y3 = rect->y + rect->h;
}

extern unsigned long *gpu_alloc_draw_mode(unsigned long *ot, int mode);
void drawAnimatedKeyBoxHighlight(void *ot, KeyBox *src, int time)
{
    struct GradientRect gradient;
    int width = src->rect.w;
    int left = src->rect.x - (width >> 1);
    int phaseStep = time;
    int drawRemainingGradients = 1;
    int expandedWidth, remainingWidth;
    int mode;
    unsigned long highlightColor, darkColor;
    if (phaseStep > 16) {
        drawRemainingGradients = 0;
        phaseStep = 16;
    }
    expandedWidth = width * phaseStep / 16;
    gradient.x = left;
    gradient.w = expandedWidth;
    gradient.y = src->rect.y;
    gradient.h = src->rect.h;
    mode = 512;
    phaseStep = 64 - time;
    if (phaseStep < 0) {
        phaseStep = 0;
        mode = 0;
    }
    if (phaseStep > 48) phaseStep = 48;
    highlightColor = menu_interpolate_color((unsigned char *)&src->dark, (unsigned char *)&src->light, phaseStep, 48);
    darkColor = src->dark;
    gradient.left = darkColor;
    gradient.right = highlightColor;
    drawSemiTransparentGradientRect(ot, &gradient);
    remainingWidth = width - expandedWidth;
    gradient.left = highlightColor;
    gradient.right = darkColor;
    gradient.x = left + remainingWidth;
    drawSemiTransparentGradientRect(ot, &gradient);
    if (drawRemainingGradients) {
        gradient.w = remainingWidth;
        gradient.x = left + expandedWidth;
        drawSemiTransparentGradientRect(ot, &gradient);
        gradient.x = left;
        gradient.left = darkColor;
        gradient.right = highlightColor;
        drawSemiTransparentGradientRect(ot, &gradient);
    }
    gpu_alloc_draw_mode(ot, mode | 32);
}
