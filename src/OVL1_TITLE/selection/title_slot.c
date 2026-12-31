#include "../title_context.h"
#include "gt2_hud_layout.h"
#include "title/title_entry_access.h"
#include "title/title_slot.h"

int title_entry_get_first_slot(int index)
{
    int flag = title_entry_get_flag(index);
    unsigned int slot;

    if (flag < 128)
        return -1;
    slot = flag - 128;
    if (slot > 3)
        return -1;
    return slot;
}

int title_entry_get_second_slot(int index)
{
    int flag = title_entry_get_binding_code(index);
    unsigned int slot;

    if (flag < 128)
        return -1;
    slot = flag - 128;
    if (slot > 3)
        return -1;
    return slot;
}


int title_entry_is_slot_code_enabled(int slot)
{
    int state;

    state = *GT2_TITLE_SLOT_INDEX_PTR(g_title_menu_ptr, slot);
    return state == 2 ? title_entry_get_slot_code(slot) >= 128 : 0;
}

int title_entry_is_first_slot_enabled(int slot)
{
    int state;

    state = *GT2_TITLE_SLOT_INDEX_PTR(g_title_menu_ptr, slot);
    return state == 2 ? title_entry_get_flag(slot) >= 128 : 0;
}

int title_entry_is_second_slot_enabled(int slot)
{
    int state;

    state = *GT2_TITLE_SLOT_INDEX_PTR(g_title_menu_ptr, slot);
    return state == 2 ? title_entry_get_binding_code(slot) >= 128 : 0;
}
