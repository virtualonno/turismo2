#ifndef KEY_BOX_H
#define KEY_BOX_H

#include "menu/key_rect.h"

typedef struct { KeyRect rect; int dark, light; } KeyBox;
void drawAnimatedKeyBoxHighlight(void *, KeyBox *, int);

#endif
