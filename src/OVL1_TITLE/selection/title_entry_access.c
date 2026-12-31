#include "race/race_game_state.h"
#include "title/title_entry_access.h"
#include "../title_internal.h"


int title_entry_get_slot_code(int index)
{
    return ((struct TitleSlotSettingsEntry *)(unsigned char *)&g_game_state)[index].slot_code;
}

int title_entry_get_flag(int index)
{
    return ((struct TitleSlotSettingsEntry *)(unsigned char *)&g_game_state)[index].flag;
}

int title_entry_get_binding_code(int index)
{
    return ((struct TitleSlotSettingsEntry *)(unsigned char *)&g_game_state)[index].binding_code;
}

/* Decode entry codes 128 through 131 as slots 0 through 3. Return -1 for any other code. */
int title_entry_get_slot(int index)
{
    int value = title_entry_get_slot_code(index);
    unsigned int slot;

    if (value < 128)
        return -1;
    slot = value - 128;
    if (slot >= 4)
        return -1;
    return slot;
}
