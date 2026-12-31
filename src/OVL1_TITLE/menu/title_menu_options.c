#include "../title_context.h"
#include "gt2_config.h"
#include "gt2_timing.h"
#include "title_ui/title_fade.h"
#include "title/title_setup.h"
#include "title_ui/title_page_data.h"
#include "render/vector_copy.h"
#include "../title_internal.h"
#include "title_ui/title_font_slot.h"
#include "../title_bss_externs.h"

enum {
    TITLE_CARD_UPDATE_IDLE = 0,
    TITLE_CARD_UPDATE_CLOSE = 1,
    TITLE_CARD_UPDATE_OPEN = 2,
    TITLE_OPTION_INPUT_CANCEL = -1,
    TITLE_OPTION_INPUT_NEXT = -2,
    TITLE_OPTION_INPUT_PREVIOUS = -3,
    TITLE_OPTION_INPUT_IDLE = -4
};

struct TitleTextCtx g_title_text_ctx;

short g_title_hook_menu_list[26] = {
    4, 12, 4, 0, 256, 63, 8, 2566, 176, 140, GT2_FADE_FRAMES, 128, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
};
static void title_submenu_list_draw(struct TitleEntry *h)
{
    char *body = h->data;

    draw_ui_list(g_title_hook_menu_list, (unsigned long *)(body + 16));
}

struct TitleSetup g_title_menu_handler_data = { 0, 0, 0, { &g_title_font_3, &g_title_font_2, &g_title_font_1 }, 30 };

static void title_transition_mode1_enter(void)
{
    struct TitleSetup *setup = &g_title_menu_handler_data;

    setup->state = g_title_ctx_state;
    setup->data = g_title_font_end + 0x40000;
    setup->textures = g_title_overlay_head.work.textures;
    g_title_transition_mode1_state = card_menu_bind_transition_state((struct TransitionSetup *)setup);
    startScreenTransitionMode1();
}

static unsigned int title_transition_mode1_update(int active)
{
    unsigned int result = 0;
    char *input = (char *)g_title_menu_ptr + 420;
    if (!active)
        input = 0;
    switch (card_menu_update((unsigned int *)input)) {
    case TITLE_CARD_UPDATE_IDLE:
        break;
    case TITLE_CARD_UPDATE_CLOSE:
        play_menu_sfx(4);
        result = 2;
        break;
    case TITLE_CARD_UPDATE_OPEN:
        ((char *)g_title_menu_ptr)[540] = 1;
        play_menu_sfx(3);
        push_page__8BaseMenuP12BaseMenuPage(g_title_menu_ptr, &g_title_transition_mode1_next_page_data);
        result = 1;
        break;
    }
    return result;
}

static void title_transition_mode1_draw(struct TitleEntry *h)
{
    drawScreenTransitionLabelsAndItems((unsigned long *)(h->data + 16));
}

static void title_transition_mode2_enter(void)
{
    struct TitleSetup *setup = &g_title_menu_handler_data;

    setup->state = g_title_ctx_state;
    setup->data = g_title_font_end + 0x40000;
    setup->textures = g_title_overlay_head.work.textures;
    g_title_transition_mode2_state = card_menu_bind_transition_state((struct TransitionSetup *)setup);
    startScreenTransitionMode2();
}

static unsigned int title_transition_mode2_update(unsigned int active)
{
    unsigned int ret = 0;
    unsigned int inputAddress;
    unsigned int transitionResult;

    inputAddress = *(unsigned int *)&g_title_menu_ptr + 420;
    if (active == 0) {
        inputAddress = 0;
    }
    transitionResult = card_menu_update((unsigned int *)inputAddress);
    switch (transitionResult) {
    case 0:
        break;
    case 1:
        play_menu_sfx(4);
        ret = 2;
        break;
    }
    return ret;
}

static void title_transition_mode2_draw(struct TitleEntry *h)
{
    drawScreenTransitionLabelsAndItems((unsigned long *)(h->data + 16));
}

static struct TitleSetup g_title_third_hook_page_setup = { 0, 0, 0, { &g_title_font_3, &g_title_font_2, &g_title_font_1 }, 30 };

static void title_third_hook_enter(void)
{
    struct TitleSetup *setup = &g_title_third_hook_page_setup;
    unsigned int result;

    setup->state = g_title_ctx_state;
    setup->data = g_title_font_end + 0x40000;
    setup->textures = g_title_overlay_head.work.textures;
    result = title_setup_menu_controls(setup);
    g_title_third_hook_controls_state = result;
    title_start_menu_controls();
}

static unsigned int title_third_hook_update(unsigned int active, unsigned int unused_a, unsigned int unused_b, unsigned int unused_c)
{
    unsigned int result = 0;
    unsigned int data = *(unsigned int *)&g_title_menu_ptr + 420;

    if (!active)
        data = 0;
    switch (title_update_menu_controls((unsigned int *)data)) {
    case 0:
        break;
    case 1:
        play_menu_sfx(4);
        result = 2;
        break;
    }
    return result;
}

static void title_third_hook_draw(struct TitleEntry *h)
{
    title_draw_menu_controls((unsigned long *)(h->data + 16));
}

static short g_title_options_data[26] = {
    3, 12, 3, 0, 288, 84, 4, 2566, 176, 140, GT2_FADE_FRAMES, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
};
static TitleEventPanelStyle g_title_options_event_panel_style = { &g_title_font_1, 24, 1, &g_title_font_2, 16, 1, 0x5a4a3e, 6, 5 };

static int title_options_draw_item(int event, TitleOptionDrawArgs *input, int index)
{
    enum { TITLE_EVENT_PANEL_MODE_DEFAULT = 0 };
    TitleOptionDrawArgs *args = input;
    short *menu = args->menu;
    unsigned long *draw = args->ot + 1;
    int x = args->x;
    int y = args->y;
    signed char *item = g_title_font_end + (index * 92 + 2440);
    unsigned char text[32];
    int result;
    unsigned char *style;
    initKeyText(text, 30);
    result = 1;
    style = text;
    style[28] = 1;
    switch (event) {
    case 4: {
        int state = menu[19];
        int active = state >= 0;
        int leaving = state < -1;
        if (active | leaving) {
            int progress = (menu[18] << 7) / menu[10];
            int scaled = progress * args->alpha >> 7;
            if (scaled) {
                int offset = 128 - progress;
                if (offset < 0) {
                    offset = 0;
                }
                offset = offset * 176 >> 7;
                if (state < -1) {
                    offset = 0;
                }
                drawEventPanel(&g_title_options_event_panel_style, draw, (struct TitleTextDraw *)style, item, x + offset, y, scaled, TITLE_EVENT_PANEL_MODE_DEFAULT);
            }
        }
        break;
    }
    }
    return result;
}

static void title_options_enter(unsigned int skipInitialization, unsigned int unused)
{
    if (!skipInitialization) {
        int selection;
        g_title_options_open_delay = GT2_MENU_DELAY_FRAMES;
        selection = ((signed char *)g_title_font_end)[512];
        g_title_options_data[0] = selection;
        initMenuList(g_title_options_data, (MenuListCallback)title_options_draw_item, 0);
    }
}

struct TitlePageData g_title_setup_page_data = {
    title_options_enter, title_options_update, title_options_draw, 0x1428de, TITLE_LABEL(0xe39, 0xe5c, 0xda0)
};
static struct TitlePageData g_title_option_selection_page_data = { title_option_selection_enter, title_option_selection_update, title_option_selection_draw };
struct TitlePageData g_title_hook_menu_entry_page_data = { title_init_hook_menu_entry, title_update_hook_menu_entry, title_hook_menu_entry_exit_noop };
struct TitlePageData g_title_transition_mode1_next_page_data = { title_init_transition_mode1_next_page, title_update_transition_mode1_next_page, title_transition_mode1_next_exit_noop };
struct TitlePageData g_title_hook_menu_page_data = {
    title_init_hook_menu, title_update_hook_menu, title_submenu_list_draw, 0xd67890, TITLE_LABEL(0x384, 0x384, 0x386)
};
struct TitlePageData g_title_transition_mode1_page_data = {
    title_transition_mode1_enter, title_transition_mode1_update, title_transition_mode1_draw, 0xd63b54, TITLE_LABEL(0x397, 0x398, 0x398)
};
struct TitlePageData g_title_transition_mode2_page_data = {
    title_transition_mode2_enter, title_transition_mode2_update, title_transition_mode2_draw, 0x288dc0, TITLE_LABEL(0x3c0, 0x3c1, 0x3c1)
};
struct TitlePageData g_title_third_hook_page_data = {
    title_third_hook_enter, title_third_hook_update, title_third_hook_draw, 0x2878f2, TITLE_LABEL(0x3aa, 0x3ab, 0x3ab)
};
struct TitlePageData g_title_choice3_root_page = { title_choice3_root_enter, title_choice3_root_update, title_choice3_root_draw };

int title_options_update(int active)
{
    int result = 0;
    unsigned int *input = (unsigned int *)((char *)g_title_menu_ptr + 420);
    int sel;

    if (g_title_options_open_delay > 0) {
        if (--g_title_options_open_delay == 0) {
            play_menu_sfx(7);
            startMenuListOpen(g_title_options_data);
        }
    }
    if (!active)
        input = 0;
    sel = handleMenuListInput(g_title_options_data, input);
    switch (sel) {
    case TITLE_OPTION_INPUT_CANCEL:
        play_menu_sfx(4);
        startMenuListClose(g_title_options_data);
        result = 2;
        break;
    case TITLE_OPTION_INPUT_NEXT:
        break;
    case TITLE_OPTION_INPUT_PREVIOUS:
        play_menu_sfx(6);
        break;
    case TITLE_OPTION_INPUT_IDLE:
        play_menu_sfx(0);
        break;
    default:
        play_menu_sfx(3);
        startMenuListClose(g_title_options_data);
        g_title_selected_option_index = sel;
        push_page__8BaseMenuP12BaseMenuPage(g_title_menu_ptr, &g_title_option_selection_page_data);
        result = 1;
        break;
    }
    return result;
}

void title_options_draw(struct TitleEntry *h)
{
    char *body = h->data;

    draw_ui_list(g_title_options_data, (unsigned long *)(body + 16));
}

struct TitleFontSlot g_title_font_1;
