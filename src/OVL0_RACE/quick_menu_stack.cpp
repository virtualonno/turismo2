#include "arcade_race_loop.h"

void QuickMenu::replace_page(BaseMenuPage *page)
{
    m_prev_page = m_page_stack[m_page_sp];
    m_page_stack[m_page_sp] = page;
}

void QuickMenu::push_page(BaseMenuPage *page)
{
    m_prev_page = m_page_stack[m_page_sp];
    m_page_sp++;
    m_page_stack[m_page_sp] = page;
}

int QuickMenu::pop_page()
{
    if (m_page_sp <= 0) {
        return -1;
    }
    m_prev_page = m_page_stack[m_page_sp];
    return --m_page_sp;
}

extern "C" const char g_race_decimal_format[] = "%d";
