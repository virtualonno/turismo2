#ifndef KEY_BOX_H
#define KEY_BOX_H

typedef struct { short x, y, w, h; } KeyRect;
typedef struct { KeyRect rect; int dark, light; } KeyBox;
void drawAnimatedKeyBoxHighlight(void *, KeyBox *, int);

#endif
