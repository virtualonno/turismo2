#include "gt2_config.h"
#include "title_cursor_draw.h"

#if !GT2_QUIRK_TITLE_CURSOR_BINDING
extern void title_draw_control_bindings(unsigned long *, int, int, int, int, int, int);

void draw_cursor_at(short *cursor, unsigned long *ot, int x, int y, int alpha)
{
    title_draw_control_bindings(ot, x, y, alpha, cursor[0], cursor[1], cursor[2]);
}
#endif
