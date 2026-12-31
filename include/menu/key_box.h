#ifndef KEY_BOX_H
#define KEY_BOX_H

#include "render/view_buffers.h"

typedef ViewRect KeyRect;

typedef struct { KeyRect rect; int dark, light; } KeyBox;
void drawAnimatedKeyBoxHighlight(void *, KeyBox *, int);

#endif
