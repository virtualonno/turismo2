#include <string.h>
#include "title/title_bytes.h"
#include "title_ui/title_selection_types.h"
#include "title_ui/title_selection_state.h"
#include "../title_internal.h"
#include "../title_bss_externs.h"

void title_reset_selection_state(short *state)
{
    state[0] = -1;
    state[1] = -1;
    state[2] = 0;
    title_mark_selection_inactive(&g_title_player1_selection);
    title_mark_selection_inactive(&g_title_player2_selection);
    state[3] = -1;
}

void title_activate_slot_cursor(short *p)
{
    p[0] = p[1] = 10;
    p[3] = 4;
}

