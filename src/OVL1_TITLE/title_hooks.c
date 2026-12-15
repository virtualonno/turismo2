#include "title_storage.h"
#include "title_context.h"
#include "gt2_config.h"
#include "gt2_timing.h"
#include "title_hooks.h"

#include "title.h"
#include "title_row_context.h"
#include "title_fade.h"
#include "title_setup.h"
#include "title_menu_data.h"
#include "title_menu_display.h"

extern void set_mode_flag__8BaseMenu(void *menu);

void title_init_hook_menu_entry(int param)
{
    struct TitleTask *task = ((struct TitleEntryContext *)g_title_menu_ptr)->task;

    task->state = GT2_THIRD_SECOND_FRAMES;
    task->param = param;
    if (param == 0) {
        title_load_read_selected_file(g_title_font_end);
    }
    set_mode_flag__8BaseMenu(0);
}

extern struct TitlePageData g_title_hook_menu_page_data;
extern void push_page__8BaseMenuP12BaseMenuPage(void *menu, void *page);

int title_update_hook_menu_entry(void)
{
    struct TitleTask *task = ((struct TitleEntryContext *)g_title_menu_ptr)->task;
    int ret = 0;

    if (task->state > 0) {
        if (--task->state == 0) {
            ret = 4;
            if (task->param != 1) {
                push_page__8BaseMenuP12BaseMenuPage((void *)g_title_menu_ptr, &g_title_hook_menu_page_data);
                ret = 1;
            }
        }
    }
    return ret;
}

void title_hook_menu_entry_exit_noop(void)
{
}

void base_menu_sound_hook();

void title_init_transition_mode1_next_page(unsigned int arg1)
{
    unsigned int transition_timer_address;

    transition_timer_address = *(unsigned int *)(452 + (char *)*(void * *)&g_title_menu_ptr) + 20;
    *(unsigned int *)(void *)transition_timer_address = GT2_THIRD_SECOND_FRAMES;
    base_menu_sound_hook(arg1);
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

struct TitleRowState {
    char pad0[4];
    short x;
    short y;
    char pad8[4];
    char *entry;
    short timer;
    short pad12;
};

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
static char s_title_hook_row_style[4];

/* Dispatches title hook events. The handled selectors are 0, 1, 2, 3, 4, 6 and 8. */
static int title_handle_hook_event(int event, struct TitleRowContext *ctx, int index)
{
    struct TitleRowState *row = &g_title_row_states[index];
    int x, y;

    switch (event) {
    case 0:
        title_init_row_from_style(row, s_title_hook_row_style);
        row->entry = s_title_hook_row_entries[index];
        break;
    case 1:
        row->timer = 0;
        break;
    case 2:
        row->timer = GT2_DIALOG_CLOSE_DELAY_FRAMES;
        break;
    case 3:
        title_advance_row_animation(row);
        break;
    case 4:
        x = ctx->x;
        y = ctx->y;
        row->x = x;
        row->y = y;
        title_draw_animated_row(row, ctx->draw, 0);
        break;
    case 6:
        row->timer = GT2_FADE_FRAMES;
        break;
    case 8:
        break;
    }
    return 1;
}

extern void initMenuList(short *list, int (*callback)(), int arg);
void title_init_hook_menu(int param)
{
    struct TitleTask *task = ((struct TitleEntryContext *)g_title_menu_ptr)->task;
    task->state = GT2_THIRD_SECOND_FRAMES;
    initMenuList(g_title_hook_menu_list, title_handle_hook_event, 0);
    g_title_hook_menu_list[3] = 0;
    if (param) {
        int selected = task->param;
        g_title_hook_menu_list[3] = selected;
    }
}


extern struct TitlePageData g_title_transition_mode1_page_data;
extern struct TitlePageData g_title_transition_mode2_page_data;
extern struct TitlePageData g_title_third_hook_page_data;
static void *s_title_hook_menu_pages[4] = {
    (void *)&g_title_transition_mode1_page_data, (void *)&g_title_transition_mode2_page_data, (void *)&g_title_third_hook_page_data, (void *)&g_title_setup_page_data,
};
static char s_title_hook_row_style[4] = { 0x0e, 0x80, 0x40, 0x00 };

extern void startMenuListOpen(short *list);
extern int handleMenuListInput(short *list, void *input);
extern void startMenuListClose(short *list);
extern void set_sound_mode(int index);

int title_update_hook_menu(int active)
{
    int result = 0;
    struct TitleEntryContext *ctx = (struct TitleEntryContext *)g_title_menu_ptr;
    struct TitleTask *task = ctx->task;
    void *input = (char *)ctx + 420;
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
    case -4:
        break;
    case -3:
        set_sound_mode(5);
        break;
    case -2:
        break;
    case -1:
        set_sound_mode(4);
        startMenuListClose(g_title_hook_menu_list);
        result = 2;
        break;
    default:
        set_sound_mode(3);
        task->param = sel;
        startMenuListClose(g_title_hook_menu_list);
        push_page__8BaseMenuP12BaseMenuPage((void *)g_title_menu_ptr, s_title_hook_menu_pages[sel]);
        result = 1;
        break;
    }
    return result;
}

/* Round the read-only contribution after the compiler's switch tables. */

#include "vector_copy.h"
Vec3 g_title_font_0;
