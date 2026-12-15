#include "title_storage.h"
#include <string.h>
#include "title_bytes.h"
#include "title_selection_types.h"
#include "title_selection_state.h"











struct TitleSelection g_title_player1_selection TITLE_BSS8;
struct TitleSelection g_title_player2_selection TITLE_BSS8;
/* Preserves the original 48-byte .bss contribution of this split unit before title_entries. */
static unsigned int s_title_selection_bss_pad TITLE_BSS;
void title_reset_selection_state(short *state)
{
    state[0] = -1;
    state[1] = -1;
    state[2] = 0;
    title_mark_selection_inactive(&g_title_player1_selection);
    title_mark_selection_inactive(&g_title_player2_selection);
    state[3] = -1;
}

/* Set elements 0 and 1 to 10 and element 3 to 4, leaving element 2 unchanged. */
void title_activate_slot_cursor(short *p)
{
    p[0] = p[1] = 10;
    p[3] = 4;
}

