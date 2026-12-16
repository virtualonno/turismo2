#include "title_context.h"
#include "gt2_config.h"
#include "title.h"
#include "title_select_list.h"
#include "title_choice_events.h"
#include "title_entry_callbacks.h"
#include "title_selection_state.h"
#include "title_entries.h"


#include "gt2_timing.h"
#include "title_page_data.h"
#include "title_key_helpers.h"
#include "title_selection.h"
struct TitleSelectOption {
    short id, value, count, x, y, reserved;
    char *label;
    char **choices;
};
static short s_title_choice_menu_record[14];
struct TitleRecord;
static struct TitleSelectOption s_title_select_list_a_options[8], s_title_select_list_b_options[7];
extern char g_title_slot_cursor_state[], g_title_choice_menu_p1[], g_title_choice_menu_p2[];
struct TitleListItem;
int title_option_row_event(int event, struct TitleListItem *item, int index);
void initMenuList(short *, int (*)(), int);
void startMenuListOpen(short *);
void set_mode_flag__8BaseMenu(void *);

static void title_selection_page_init(void)
{
    int none;
    short *selected;
    title_record_set_callback((struct TitleRecord *)s_title_choice_menu_record, title_handle_choice_menu_event, 0);
    title_record_start_fade_in((struct TitleRecord *)s_title_choice_menu_record);
    initMenuList(g_title_select_list_a.fields, title_option_row_event, (int)s_title_select_list_a_options);
    g_title_select_list_a.layout = g_title_select_list_a_data;
    startMenuListOpen(g_title_select_list_a.fields);
    none = -1;
    g_title_select_list_a.fields[3] = none;
    g_title_select_list_a_entry_0.index = -1;
    g_title_select_list_a_entry_1.index = -1;
    g_title_select_list_a_entry_2.index = -1;
    g_title_select_list_a_entry_0.index = 0;
    g_title_select_list_a_entry_1.index = 0;
    g_title_select_list_a_entry_2.index = 0;
    initMenuList(g_title_select_list_b.fields, title_option_row_event, (int)s_title_select_list_b_options);
    g_title_select_list_b.layout = g_title_select_list_b_data;
    startMenuListOpen(g_title_select_list_b.fields);
    selected = &g_title_select_list_b.fields[3];
    *selected = none;
    g_title_select_list_b_entry_0.index = none;
    g_title_select_list_b_entry_1.index = none;
    title_reset_selection_state(g_title_slot_cursor_state);
    title_choice_menu_init(g_title_choice_menu_p1, 0);
    title_choice_menu_init(g_title_choice_menu_p2, 1);
    set_mode_flag__8BaseMenu((void *)6);
}

void play_menu_sfx(int index);

static int title_selection_page_handle_input(void)
{
    char *ctx = (char *)g_title_menu_ptr;
    int ret = 0;

    switch (title_record_handle_input((struct TitleRecord *)s_title_choice_menu_record, ctx + 420, ctx + 436,
                          ((char *)s_title_choice_menu_record)[9] != 4)) {
    case -2:
        break;
    case -3:
        play_menu_sfx(7);
        break;
    case -1:
        title_record_start_fade_out((struct TitleRecord *)s_title_choice_menu_record);
        play_menu_sfx(4);
        ret = 2;
        break;
    }
    return ret;
}

static void title_selection_page_forward_entry_param(int *entry)
{
    int param = entry[2];

    title_record_draw(s_title_choice_menu_record, param);
}

static void title_selection_transition_init(int param)
{
    struct TitleTask *task = ((struct TitleEntryContext *)g_title_menu_ptr)->task;

    task->state = GT2_FADE_OUT_FRAMES;
    task->param = param;
}

static struct TitlePageData s_title_selection_page;
extern void push_page__8BaseMenuP12BaseMenuPage(void *menu, void *page);

static int title_selection_transition_update(void)
{
    struct TitleTask *task = ((struct TitleEntryContext *)g_title_menu_ptr)->task;
    int ret = 0;

    if (task->state > 0) {
        if (--task->state == 0) {
            ret = 4;
            if (task->param != 1) {
                push_page__8BaseMenuP12BaseMenuPage((void *)g_title_menu_ptr, &s_title_selection_page);
                ret = 1;
            }
        }
    }
    return ret;
}

static void title_selection_transition_noop(void)
{
}

void base_menu_stop_cd_stream(int param);

static void title_selection_sound_transition_init(int param)
{
    ((struct TitleEntryContext *)g_title_menu_ptr)->task->state = GT2_FADE_OUT_FRAMES;
    base_menu_stop_cd_stream(param);
}

static int title_selection_sound_transition_update(void)
{
    struct TitleTask *task = ((struct TitleEntryContext *)g_title_menu_ptr)->task;
    int ret = 0;

    if (task->state > 0) {
        if (--task->state == 0)
            ret = 4;
    }
    return ret;
}

static char *s_title_option_choice_labels[19] = {
    TITLE_LABEL(0x50d, 0x510, 0x50b),
    TITLE_LABEL(0x516, 0x519, 0x514),
    TITLE_LABEL(0x51f, 0x522, 0x51d),
    TITLE_LABEL(0x53b, 0x53e, 0x539),
    TITLE_LABEL(0x542, 0x545, 0x540),
    TITLE_LABEL(0x54e, 0x553, 0x54c),
    TITLE_LABEL(0x64a, 0x660, 0x664),
    TITLE_LABEL(0x651, 0x667, 0x66b),
    TITLE_LABEL(0x56d, 0x574, 0x56b),
    TITLE_LABEL(0x575, 0x57c, 0x573),
    TITLE_LABEL(0x57f, 0x586, 0x57d),
    TITLE_LABEL(0x56d, 0x574, 0x56b),
    TITLE_LABEL(0x658, 0x66e, 0x672),
    TITLE_LABEL(0x661, 0x677, 0x67b),
    TITLE_LABEL(0x56d, 0x574, 0x56b),
    TITLE_LABEL(0x658, 0x66e, 0x672),
    TITLE_LABEL(0x661, 0x677, 0x67b),
    TITLE_LABEL(0x5a1, 0x5a8, 0x59f),
    TITLE_LABEL(0x59c, 0x5a3, 0x59a),
};
static struct TitleSelectOption s_title_select_list_a_options[8] = {
    { 8, 0, 3, -124, -16, 0, TITLE_LABEL(0x526, 0x529, 0x524), s_title_option_choice_labels + 3 },
    { 9, 0, 2, -124, -16, 0, TITLE_LABEL(0x636, 0x640, 0x644), s_title_option_choice_labels + 6 },
    { 10, 0, 2, -124, -16, 0, TITLE_LABEL(0x589, 0x590, 0x587), s_title_option_choice_labels + 17 },
    { 7, 0, 3, -124, -16, 0, TITLE_LABEL(0x55a, 0x561, 0x558), s_title_option_choice_labels + 8 },
    { 11, 0, 3, -124, -16, 0, TITLE_LABEL(0x5a6, 0x5ad, 0x5a4), s_title_option_choice_labels + 0 },
    { 268, 0, 255, -124, -16, 0, TITLE_LABEL(0x5b8, 0x5bf, 0x5b8), s_title_option_choice_labels + 3 },
    { 269, 0, 255, -124, -16, 0, TITLE_LABEL(0x5c7, 0x5ce, 0x5c7), s_title_option_choice_labels + 3 },
    { 14, 0, 2, -124, -16, 0, TITLE_LABEL(0x5d8, 0x5df, 0x5e2), s_title_option_choice_labels + 17 },
};
struct TitleSelectList g_title_select_list_a = {
    { 8, 4, 8, 0, 256, 20, 4, 2566, 0, 0, GT2_FADE_FRAMES, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    0,
};
char g_title_select_list_a_data[36] = {
    0, 0, 0, 0, 24, 0, 24, 0, 24, 0, 24, 0, 24, 0, 56, 0, 56, 0, 88, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
};
struct TitleSelectEntry g_title_select_list_a_entry_0 = {
    { 128, 28, GT2_REFRESH_HZ * 2 / 15, 0, -21824, 512, 2580, 0, -27500, 148, 0, 0 },
    0,
    0,
};
struct TitleSelectEntry g_title_select_list_a_entry_1 = {
    { 128, 28, GT2_REFRESH_HZ * 2 / 15, 0, -16354, 577, 2580, 0, -27500, 148, 0, 0 },
    0,
    0,
};
struct TitleSelectEntry g_title_select_list_a_entry_2 = {
    { 128, 28, GT2_REFRESH_HZ * 2 / 15, 0, -29681, 722, 2580, 0, -27500, 148, 0, 0 },
    0,
    0,
};
static struct TitleSelectOption s_title_select_list_b_options[7] = {
    { 769, 1, 100, -124, -16, 0, TITLE_LABEL(0x5f4, 0x5fe, 0x602), s_title_option_choice_labels + 17 },
    { 0, 0, 2, -124, -16, 0, TITLE_LABEL(0x604, 0x60e, 0x612), s_title_option_choice_labels + 17 },
    { 772, 1, 100, -124, -16, 0, TITLE_LABEL(0x615, 0x61f, 0x623), s_title_option_choice_labels + 17 },
    { 3, 0, 2, -124, -16, 0, TITLE_LABEL(0x625, 0x62f, 0x633), s_title_option_choice_labels + 17 },
    { 2, 0, 3, -124, -16, 0, TITLE_LABEL(0x5e3, 0x5ea, 0x5ed), s_title_option_choice_labels + 11 },
    { 517, -100, 101, -124, -16, 0, TITLE_LABEL(0x669, 0x67f, 0x683), s_title_option_choice_labels + 11 },
    { 6, 0, 3, -124, -16, 0, TITLE_LABEL(0x68c, 0x6a2, 0x6a6), s_title_option_choice_labels + 14 },
};
struct TitleSelectList g_title_select_list_b = {
    { 7, 4, 7, 0, 256, 20, 4, 2566, 0, 0, GT2_FADE_FRAMES, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    0,
};
char g_title_select_list_b_data[36] = {
    0, 0, 0, 0, 24, 0, 24, 0, 56, 0, 56, 0, 56, 0, 56, 0, 80, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
};
struct TitleSelectEntry g_title_select_list_b_entry_0 = {
    { 128, 28, GT2_REFRESH_HZ * 2 / 15, 0, 0x0ec2, 0x0200, 2580, 0, -27500, 148, 0, 0 }, 0, 0
};
struct TitleSelectEntry g_title_select_list_b_entry_1 = {
    { 128, 28, GT2_REFRESH_HZ * 2 / 15, 0, 0x5ec2, 0x020a, 2580, 0, -27500, 148, 0, 0 }, 0, 0
};
char *g_title_choice_headings[5] = {
    TITLE_LABEL(0x460, 0x461, 0x45f),
    TITLE_LABEL(0x472, 0x473, 0x471),
    TITLE_LABEL(0xaa4, 0xaca, 0xac4),
    TITLE_LABEL(0xb96, 0xbbc, 0xb69),
    TITLE_LABEL(0xbb2, 0xbda, 0xb7c),
};
static short s_title_choice_menu_record[14] = { 176, 130, 200, 32, 5, 0, 0, 0, 0, 0, 0, 0, 0, 0 };

struct TitlePageData g_title_selection_transition_pages[2] = {
    { title_selection_transition_init, title_selection_transition_update, title_selection_transition_noop },
    { title_selection_sound_transition_init, title_selection_sound_transition_update, title_selection_sound_transition_draw }
};
static struct TitlePageData s_title_selection_page = {
    title_selection_page_init, title_selection_page_handle_input, title_selection_page_forward_entry_param, 0x6ed23c, TITLE_LABEL(0x486, 0x487, 0x485)
};
