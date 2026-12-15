#include "base_menu.h"

struct TitleTimerPage : BaseMenuPage {
    int timer;
    int mode;
};


#include "title_page_data.h"
extern "C" {
    void title_start_card_menu_transition(void);
    unsigned int title_update_card_menu(unsigned int, unsigned int, unsigned int, unsigned int);
    void title_draw_entry_transition_labels_and_items(struct TitleEntry *);
}
struct TitlePageData g_title_card_menu_page_data = {
    (void *)title_start_card_menu_transition, (void *)title_update_card_menu, (void *)title_draw_entry_transition_labels_and_items,
    0xf20000, TITLE_LABEL(0xe2d, 0xe52, 0xd96)
};
extern "C" int title_choice4_root_update(int active)
{
    BaseMenu *menu = g_title_menu_ptr;
    TitleTimerPage *page = (TitleTimerPage *)menu->m_cur_page;
    int result = 0;
    if (page->timer > 0 && --page->timer == 0) {
        result = 4;
        if (page->mode != 1) {
            menu->push_page((BaseMenuPage *)&g_title_card_menu_page_data);
            result = 1;
        }
    }
    return result;
}
