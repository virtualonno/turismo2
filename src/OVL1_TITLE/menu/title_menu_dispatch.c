#include "../title_storage.h"
#include "title_ui/title_menu_controller.h"
#include "../title_internal.h"
#include "menu/screen_transition.h"

/* The shared transition code operates on this menu's control block. */
struct ScreenTransitionState;
struct ScreenTransitionState *g_screen_transition_state TITLE_BSS = 0;
TitleMenuRecord g_title_menu_record_a TITLE_BSS8;
TitleMenuRecord g_title_menu_record_b TITLE_BSS8;
TitleMenuRecord g_title_menu_record_c TITLE_BSS8;

static int title_menu_fallback_handler(int unused_first_arg, int unused_second_arg)
{
    return -1;
}

/* A negative index installs the handler that returns -1. Store the index before calling the selected handler with (0, 0). */
int title_menu_select_handler(int index)
{
    struct TitleMenuControl *menu = (struct TitleMenuControl *)g_screen_transition_state;
    if (index < 0)
        menu->handler = title_menu_fallback_handler;
    else
        menu->handler = g_title_menu_handlers[index];
    menu->index = index;
    return menu->handler(0, 0);
}
