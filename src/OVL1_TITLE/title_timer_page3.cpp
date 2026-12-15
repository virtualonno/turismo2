#include "gt2_config.h"
#include "base_menu.h"

struct TitleTimerPage : BaseMenuPage {
    int timer;
    int mode;
};

extern struct TitlePageData g_title_menu_labeled_page;

extern "C" int title_choice5_root_update(int active)
{
    BaseMenu *menu = g_title_menu_ptr;
    TitleTimerPage *page = (TitleTimerPage *)menu->m_cur_page;
    int result = 0;
    if (page->timer > 0 && --page->timer == 0) {
        result = 4;
        if (page->mode != 1) {
            menu->push_page((BaseMenuPage *)&g_title_menu_labeled_page);
            result = 1;
        }
    }
    return result;
}

#if GT2_QUIRK_TIMER_DRAW_IN_PAGE
extern "C" void title_choice5_root_draw(void)
{
}
#endif
