#include "gt2_config.h"
#include "base_menu.h"

struct TitleTimerPage : BaseMenuPage {
    int timer;
    int mode;
};


#include "title_page_data.h"
extern "C" {
    void title_init_menu_buffer_handler(void);
    unsigned int title_update_menu_buffer_handler(unsigned int, unsigned int, unsigned int, unsigned int);
    void title_draw_entry_transition_items(struct TitleEntry *);
}
struct TitlePageData g_title_menu_buffer_page_data = {
    (void *)title_init_menu_buffer_handler, (void *)title_update_menu_buffer_handler, (void *)title_draw_entry_transition_items,
    0xf2, TITLE_LABEL(0xe1d, 0xe47, 0xd8c)
};
extern "C" void title_start_timed_menu_task(int), title_noop_stub_b(void);
extern "C" int title_choice4_root_update(int);
struct TitlePageData g_title_choice4_root_page = {
    (void *)title_start_timed_menu_task, (void *)title_choice4_root_update, (void *)title_noop_stub_b
};

extern "C" int title_choice3_root_update(int active)
{
    BaseMenu *menu = g_title_menu_ptr;
    TitleTimerPage *page = (TitleTimerPage *)menu->m_cur_page;
    int result = 0;
    if (page->timer > 0 && --page->timer == 0) {
        result = 4;
        if (page->mode != 1) {
            menu->push_page((BaseMenuPage *)&g_title_menu_buffer_page_data);
            result = 1;
        }
    }
    return result;
}
