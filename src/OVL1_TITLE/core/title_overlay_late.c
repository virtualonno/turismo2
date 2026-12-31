#include "gt2_config.h"
#include "title_ui/title_cursor_draw.h"
#include "../title_internal.h"

#if !GT2_QUIRK_TITLE_CURSOR_BINDING
void draw_cursor_at(short *cursor, unsigned long *ot, int x, int y, int alpha)
{
    title_draw_control_bindings(ot, x, y, alpha, cursor[0], cursor[1], cursor[2]);
}
#endif
