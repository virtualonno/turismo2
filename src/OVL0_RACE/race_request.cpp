#include "arcade_race_loop.h"

extern void *g_race_ctx_ptr;

void QuickMenu::on_pre_update()
{
    psxViewLoop::on_pre_update();
    if (m_cb_active) {
        m_cb_active = m_cb(m_cb_arg, 1, 0);
    }
    title_ctx_pre_update(g_race_ctx_ptr);
}

struct RaceRequest {
    char unk0[112];
    char active;
    int first, second;
};

extern "C" int race_quick_menu_set_callback(RaceRequest *request, int first, int second)
{
    if (request->active) return 0;
    request->active = 1;
    request->first = first;
    request->second = second;
    return 1;
}

void QuickMenu::cancel_callback()
{
    if (m_cb_active) {
        m_cb(m_cb_arg, 0, 2);
        m_cb_active = 0;
    }
}
