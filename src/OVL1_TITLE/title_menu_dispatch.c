#include "title_storage.h"
#include "title_menu_select.h"
#include "title_internal.h"

/* The shared transition code operates on this menu's control block. */
unsigned char *g_title_load_state_ptr TITLE_BSS;
__asm__(".globl g_screen_transition_state\ng_screen_transition_state = g_title_load_state_ptr");
TitleMenuRecord g_title_menu_record_a TITLE_BSS8;
TitleMenuRecord g_title_menu_record_b TITLE_BSS8;
TitleMenuRecord g_title_menu_record_c TITLE_BSS8;

static int title_menu_fallback_handler(int unused_first_arg, int unused_second_arg)
{
    return -1;
}

/* A negative index installs the handler that returns -1. Store the index before calling the selected handler with (0, 0). */
void title_menu_select_handler(int index)
{
    struct TitleMenuControl *menu = (struct TitleMenuControl *)g_title_load_state_ptr;
    if (index < 0)
        menu->handler = title_menu_fallback_handler;
    else
        menu->handler = g_title_menu_handlers[index];
    menu->index = index;
    menu->handler(0, 0);
}
