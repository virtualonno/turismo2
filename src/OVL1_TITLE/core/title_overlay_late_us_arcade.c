#include "gt2_config.h"
#include "title/title_overlay_late_us_arcade.h"
#include "../title_internal.h"

#if GT2_QUIRK_TITLE_CURSOR_BINDING
void title_draw_cursor(short *cursor, unsigned long *ot, int x, int y, int alpha)
{
    title_draw_control_bindings(ot, x, y, alpha, cursor[0], cursor[1], cursor[2]);
}
#endif
