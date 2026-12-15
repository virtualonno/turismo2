#include "title_context.h"
#include "gt2_timing.h"
#include "title_selection_types.h"
#include "title_us_arcade_variant.h"

void title_deactivate_slot_cursor(TitleSlotIds *p)
{
    p->b = -1;
    p->a = -1;
    p->d = -1;
}

struct TitleInput;
struct TitleSelection;
extern struct TitleSelection g_title_player1_selection, g_title_player2_selection;
void set_sound_mode(int index);

int title_handle_slot_buttons(TitleSlotIds *slots, TitleSlotButtons *buttons)
{
    char *ctx = (char *)g_title_menu_ptr;
    int first = 1, second = 1;
    int mask, pos;
    if (slots->d > 0) {
        buttons = 0;
        --slots->d;
    }
    if (++slots->c >= GT2_TITLE_BLINK_PERIOD)
        slots->c = 0;
    title_build_selection_from_input(&g_title_player1_selection, (struct TitleInput *)(ctx + 220), 0);
    title_build_selection_from_input(&g_title_player2_selection, (struct TitleInput *)(ctx + 320), 1);
    if (buttons) {
        first = title_handle_selection_buttons(&g_title_player1_selection, (TitleSlotButtons *)(ctx + 420), slots->a);
        second = title_handle_selection_buttons(&g_title_player2_selection, (TitleSlotButtons *)(ctx + 436), slots->b);
    }
    title_store_selection_in_settings(&g_title_player1_selection, 0);
    title_store_selection_in_settings(&g_title_player2_selection, 1);
    if ((first == 2) | (second == 2))
        return 0;
    if ((buttons != 0) & (first == 0)) {
        mask = buttons->pressed | buttons->repeat;
        pos = slots->a;
        if (mask & 1) {
            if (--pos < 0)
                pos = 10;
        }
        if (mask & 2) {
            if (++pos > 10)
                pos = 0;
        }
        if (pos != slots->a) {
            slots->a = pos;
            set_sound_mode(6);
        }
    }
    if ((buttons != 0) & (second == 0)) {
        TitleSlotButtons *other = (TitleSlotButtons *)(ctx + 436);
        mask = other->pressed | other->repeat;
        pos = slots->b;
        if (mask & 1) {
            if (--pos < 0)
                pos = 10;
        }
        if (mask & 2) {
            if (++pos > 10)
                pos = 0;
        }
        if (pos != slots->b) {
            slots->b = pos;
            set_sound_mode(6);
        }
    }
    return -1;
}
