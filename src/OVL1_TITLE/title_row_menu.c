#include "title_storage.h"
#include "title_context.h"
#include "gt2_timing.h"
#include "title_fade.h"
#include "title.h"
#include "title_hooks.h"
#include "title_menu_data.h"
#include "title_row_context.h"

struct TitleRowState {
    char pad0[4];
    short x;
    short y;
    char pad8[4];
    char *entry;
    short timer;
    short pad12;
};

typedef struct {
    int pad[2];
    char *body;
} TitleHolder;

struct TitleRowState g_title_row_menu_states[3] TITLE_BSS;
/* Preserves the original 64-byte .bss contribution of this split unit before title_menu_data. */
static unsigned int s_title_row_menu_bss_pad TITLE_BSS;
static char s_title_row_menu_style[4];
static void *s_title_row_menu_pages[3] = { (void *)&g_title_menu_page_data_a, (void *)&g_title_menu_page_data_b, (void *)&g_title_menu_page_data_c };
static char s_title_row_menu_style[4] = { 0x0e, 0x80, 0x40, 0x00 };


static short s_title_row_menu_list[26] = {
    3, 12, 3, 0, 256, 63, 8, 2566, 176, 140, GT2_FADE_FRAMES, 128, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
};

extern void initMenuList(short *list, int (*callback)(), int arg);
extern void startMenuListOpen(short *list);
extern int handleMenuListInput(short *list, void *input);
extern void startMenuListClose(short *list);
extern void set_sound_mode(int index);
extern void push_page__8BaseMenuP12BaseMenuPage(void *menu, void *page);
extern void draw_ui_list(void *menu, void *body);

void title_menu_noop_callback(void)
{
}

/* Handles the title row menu's event callbacks using the same selector set as the title hook dispatcher. */
static int title_handle_row_menu_event(int event, struct TitleRowContext *ctx, int index)
{
    struct TitleRowState *row = &g_title_row_menu_states[index];
    int x, y;

    switch (event) {
    case 0:
        title_init_row_from_style(row, s_title_row_menu_style);
        row->entry = g_title_row_menu_data[index];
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

void title_init_row_menu(int param)
{
    struct TitleTask *task = ((struct TitleEntryContext *)g_title_menu_ptr)->task;
    task->state = GT2_THIRD_SECOND_FRAMES;
    initMenuList(s_title_row_menu_list, title_handle_row_menu_event, 0);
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
    void *input = (char *)ctx + 420;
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
        set_sound_mode(5);
        break;
    case -2:
        break;
    case -1:
        set_sound_mode(4);
        startMenuListClose(s_title_row_menu_list);
        result = 2;
        break;
    default:
        set_sound_mode(3);
        task->param = sel;
        startMenuListClose(s_title_row_menu_list);
        push_page__8BaseMenuP12BaseMenuPage((void *)g_title_menu_ptr, s_title_row_menu_pages[sel]);
        result = 1;
        break;
    }
    return result;
}

void title_draw_row_menu(TitleHolder* h)
{
    char *body = h->body;

    draw_ui_list(s_title_row_menu_list, body + 16);
}
