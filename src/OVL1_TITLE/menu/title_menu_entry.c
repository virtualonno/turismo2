#include "../title_storage.h"
#include "../title_context.h"
#include "gt2_config.h"
#include "gt2_timing.h"
#include "title/title_hooks.h"

#include "title/title.h"
#include "title_ui/title_row_context.h"
#include "title_ui/title_fade.h"
#include "title/title_setup.h"
#include "title_ui/title_menu_data.h"
#include "title_ui/title_menu_display.h"
#include "render/vector_copy.h"
#include "title_ui/title_row_state.h"
#include "../title_internal.h"
#include "title_ui/title_font_slot.h"

enum {
    TITLE_ENTRY_STATE_IDLE = 0,
    TITLE_ENTRY_PARAM_DEFAULT = 0,
    TITLE_HOOK_EVENT_INIT = 0,
    TITLE_HOOK_EVENT_REVEAL = 1,
    TITLE_HOOK_EVENT_FADE_OUT = 2,
    TITLE_HOOK_EVENT_ADVANCE = 3,
    TITLE_HOOK_EVENT_DRAW = 4,
    TITLE_HOOK_EVENT_HIGHLIGHT = 6,
    TITLE_HOOK_EVENT_QUERY = 8,
    TITLE_HOOK_INPUT_IDLE = -4,
    TITLE_HOOK_INPUT_PREVIOUS = -3,
    TITLE_HOOK_INPUT_NEXT = -2,
    TITLE_HOOK_INPUT_CANCEL = -1
};

void title_init_hook_menu_entry(int param)
{
    struct TitleTask *task = ((struct TitleEntryContext *)g_title_menu_ptr)->task;

    task->state = GT2_THIRD_SECOND_FRAMES;
    task->param = param;
    if (param == TITLE_ENTRY_PARAM_DEFAULT) {
        title_load_read_selected_file(g_title_font_end);
    }
    set_mode_flag__8BaseMenu(0);
}

int title_update_hook_menu_entry(void)
{
    struct TitleTask *task = ((struct TitleEntryContext *)g_title_menu_ptr)->task;
    int ret = 0;

    if (task->state > 0) {
        if (--task->state == TITLE_ENTRY_STATE_IDLE) {
            ret = 4;
            if (task->param != 1) {
                push_page__8BaseMenuP12BaseMenuPage(g_title_menu_ptr, &g_title_hook_menu_page_data);
                ret = 1;
            }
        }
    }
    return ret;
}

void title_hook_menu_entry_exit_noop(void)
{
}

void title_init_transition_mode1_next_page(unsigned int stream_flag)
{
    struct TitleTask *task = ((struct TitleEntryContext *)g_title_menu_ptr)->task;

    task->state = GT2_THIRD_SECOND_FRAMES;
    base_menu_stop_cd_stream(stream_flag);
}

int title_update_transition_mode1_next_page(void)
{
    struct TitleTask *task = ((struct TitleEntryContext *)g_title_menu_ptr)->task;
    int ret = 0;

    if (task->state > 0) {
        if (--task->state == 0)
            ret = 4;
    }
    return ret;
}

void title_transition_mode1_next_exit_noop(void)
{
}


struct TitleRowState g_title_row_states[4] TITLE_BSS;
static char s_title_hook_row_entries[4][12] = {
    { 0, 0, 56, 63, 0, 1, 63, 0, 14, 0, 0, 0 },
    { 0, 63, 57, 63, 0, 1, 63, 0, 14, 0, 0, 0 },
    { 0, 126, 58, 63, 0, 1, 63, 0, 14, 0, 0, 0 },
    { 0, 189, 59, 63, 0, 1, 63, 0, 14, 0, 0, 0 },
};
char g_title_row_menu_data[3][12] = {
    { 0, 0, 60, 63, 0, 1, 63, 0, 15, 0, 0, 0 },
    { 0, 63, 61, 63, 0, 1, 63, 0, 15, 0, 0, 0 },
    { 0, 126, 62, 63, 0, 1, 63, 0, 15, 0, 0, 0 },
};
static struct TitleRowStyle s_title_hook_row_style;

/* Dispatches title hook events. The handled selectors are 0, 1, 2, 3, 4, 6 and 8. */
static int title_handle_hook_event(int event, struct TitleRowContext *ctx_ptr, int index)
{
    struct TitleRowContext *ctx = ctx_ptr;
    struct TitleRowState *row = &g_title_row_states[index];
    int x, y;

    switch (event) {
    case TITLE_HOOK_EVENT_INIT:
        title_init_row_from_style(row, &s_title_hook_row_style);
        row->entry = s_title_hook_row_entries[index];
        break;
    case TITLE_HOOK_EVENT_REVEAL:
        row->timer = TITLE_ENTRY_STATE_IDLE;
        break;
    case TITLE_HOOK_EVENT_FADE_OUT:
        row->timer = GT2_DIALOG_CLOSE_DELAY_FRAMES;
        break;
    case TITLE_HOOK_EVENT_ADVANCE:
        title_advance_row_animation(row);
        break;
    case TITLE_HOOK_EVENT_DRAW:
        x = ctx->x;
        y = ctx->y;
        row->x = x;
        row->y = y;
        title_draw_animated_row(row, ctx->draw, 0);
        break;
    case TITLE_HOOK_EVENT_HIGHLIGHT:
        row->timer = GT2_FADE_FRAMES;
        break;
    case TITLE_HOOK_EVENT_QUERY:
        break;
    }
    return 1;
}

void title_init_hook_menu(int param)
{
    struct TitleTask *task = ((struct TitleEntryContext *)g_title_menu_ptr)->task;
    task->state = GT2_THIRD_SECOND_FRAMES;
    initMenuList(g_title_hook_menu_list, (MenuListCallback)title_handle_hook_event, 0);
    g_title_hook_menu_list[3] = 0;
    if (param) {
        int selected = task->param;
        g_title_hook_menu_list[3] = selected;
    }
}

static struct TitlePageData *s_title_hook_menu_pages[4] = {
    &g_title_transition_mode1_page_data, &g_title_transition_mode2_page_data, &g_title_third_hook_page_data, &g_title_setup_page_data,
};
static struct TitleRowStyle s_title_hook_row_style = { 0x0e, 0x80, 64 };

int title_update_hook_menu(int active)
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
            startMenuListOpen(g_title_hook_menu_list);
    }
    task->state = timer;
    sel = handleMenuListInput(g_title_hook_menu_list, input);
    switch (sel) {
    case TITLE_HOOK_INPUT_IDLE:
        break;
    case TITLE_HOOK_INPUT_PREVIOUS:
        play_menu_sfx(5);
        break;
    case TITLE_HOOK_INPUT_NEXT:
        break;
    case TITLE_HOOK_INPUT_CANCEL:
        play_menu_sfx(4);
        startMenuListClose(g_title_hook_menu_list);
        result = 2;
        break;
    default:
        play_menu_sfx(3);
        task->param = sel;
        startMenuListClose(g_title_hook_menu_list);
        push_page__8BaseMenuP12BaseMenuPage(g_title_menu_ptr, s_title_hook_menu_pages[sel]);
        result = 1;
        break;
    }
    return result;
}

struct TitleFontSlot g_title_font_0;
