#include "../title_storage.h"
#include "../title_context.h"
#include "gt2_timing.h"
#include "title_ui/title_fade.h"
#include "title/title.h"
#include "title/title_hooks.h"
#include "title_ui/title_menu_display.h"
#include "title_ui/title_row_context.h"
#include "title_ui/title_row_state.h"
#include "../title_internal.h"

enum {
    TITLE_ROW_EVENT_INIT = 0,
    TITLE_ROW_EVENT_REVEAL = 1,
    TITLE_ROW_EVENT_FADE_OUT = 2,
    TITLE_ROW_EVENT_ADVANCE = 3,
    TITLE_ROW_EVENT_DRAW = 4,
    TITLE_ROW_EVENT_HIGHLIGHT = 6,
    TITLE_ROW_EVENT_QUERY = 8
};

struct TitleRowState g_title_row_menu_states[3] TITLE_BSS;
TitleMenuItem g_title_car_purchase_confirm_dialog TITLE_BSS8;

static struct TitleRowStyle s_title_row_menu_style;
static struct TitlePageData *s_title_row_menu_pages[3] = { &g_title_menu_page_data_a, &g_title_menu_page_data_b, &g_title_menu_page_data_c };
static struct TitleRowStyle s_title_row_menu_style = { 0x0e, 0x80, 64 };

static short s_title_row_menu_list[26] = {
    3, 12, 3, 0, 256, 63, 8, 2566, 176, 140, GT2_FADE_FRAMES, 128, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
};

void title_menu_noop_callback(void)
{
}

/* Handles the title row menu's event callbacks using the same selector set as the title hook dispatcher. */
static int title_handle_row_menu_event(int event, struct TitleRowContext *ctx_ptr, int index)
{
    enum { TITLE_ROW_TIMER_REVEAL = 0 };
    struct TitleRowContext *ctx = ctx_ptr;
    struct TitleRowState *row = &g_title_row_menu_states[index];
    int x, y;

    switch (event) {
    case TITLE_ROW_EVENT_INIT:
        title_init_row_from_style(row, &s_title_row_menu_style);
        row->entry = g_title_row_menu_data[index];
        break;
    case TITLE_ROW_EVENT_REVEAL:
        row->timer = TITLE_ROW_TIMER_REVEAL;
        break;
    case TITLE_ROW_EVENT_FADE_OUT:
        row->timer = GT2_DIALOG_CLOSE_DELAY_FRAMES;
        break;
    case TITLE_ROW_EVENT_ADVANCE:
        title_advance_row_animation(row);
        break;
    case TITLE_ROW_EVENT_DRAW:
        x = ctx->x;
        y = ctx->y;
        row->x = x;
        row->y = y;
        title_draw_animated_row(row, ctx->draw, 0);
        break;
    case TITLE_ROW_EVENT_HIGHLIGHT:
        row->timer = GT2_FADE_FRAMES;
        break;
    case TITLE_ROW_EVENT_QUERY:
        break;
    }
    return 1;
}

void title_init_row_menu(int param)
{
    struct TitleTask *task = ((struct TitleEntryContext *)g_title_menu_ptr)->task;
    task->state = GT2_THIRD_SECOND_FRAMES;
    initMenuList(s_title_row_menu_list, (MenuListCallback)title_handle_row_menu_event, 0);
    s_title_row_menu_list[3] = 0;
    if (param) {
        int selected = task->param;
        s_title_row_menu_list[3] = selected;
    }
}

int title_update_row_menu(int active)
{
    int result = 0;
    struct TitleEntryContext *ctx = (struct TitleEntryContext *)g_title_menu_ptr;
    struct TitleTask *task = ctx->task;
    unsigned int *input = (unsigned int *)((char *)ctx + 420);
    int timer;
    int sel;

    if (!active)
        input = 0;
    timer = task->state;
    if (timer > 0) {
        if (--timer == 0)
            startMenuListOpen(s_title_row_menu_list);
    }
    task->state = timer;
    sel = handleMenuListInput(s_title_row_menu_list, input);
    switch (sel) {
    case -4:
        break;
    case -3:
        play_menu_sfx(5);
        break;
    case -2:
        break;
    case -1:
        play_menu_sfx(4);
        startMenuListClose(s_title_row_menu_list);
        result = 2;
        break;
    default:
        play_menu_sfx(3);
        task->param = sel;
        startMenuListClose(s_title_row_menu_list);
        push_page__8BaseMenuP12BaseMenuPage(g_title_menu_ptr, s_title_row_menu_pages[sel]);
        result = 1;
        break;
    }
    return result;
}

void title_draw_row_menu(struct TitleEntry *h)
{
    char *body = h->data;

    draw_ui_list(s_title_row_menu_list, (unsigned long *)(body + 16));
}
