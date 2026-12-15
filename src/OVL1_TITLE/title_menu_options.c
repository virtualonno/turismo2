#include "title_storage.h"
#include "title_context.h"
#include "gt2_config.h"
#include "gt2_timing.h"
#include "title_fade.h"
#include "title_setup.h"


void *g_title_transition_mode1_state TITLE_BSS;
void *g_title_transition_mode2_state TITLE_BSS;
int g_title_third_hook_controls_state TITLE_BSS;
int g_title_selected_option_index TITLE_BSS;
short g_title_options_open_delay TITLE_BSS;
/* Preserves the original 24-byte .bss contribution of this unit. */
static unsigned int s_title_menu_options_bss_pad TITLE_BSS;

typedef struct {
    int pad_0x0[2];
    char *body;
} TitleHolder;

void drawScreenTransitionLabelsAndItems(unsigned long* ot);

short g_title_hook_menu_list[26] = {
    4, 12, 4, 0, 256, 63, 8, 2566, 176, 140, GT2_FADE_FRAMES, 128, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
};
void draw_ui_list(void *menu, void *body);
void title_submenu_list_draw(TitleHolder *h)
{
    char *body = h->body;

    draw_ui_list(g_title_hook_menu_list, body + 16);
}

#include "title_page_data.h"
#include "vector_copy.h"
extern Vec3 g_title_font_2, g_title_font_1;
extern char g_title_font_3[];
struct TextureState;
struct TitleSetup g_title_menu_handler_data = { 0, 0, 0, { g_title_font_3, &g_title_font_2, &g_title_font_1 }, 30 };
extern void *card_menu_bind_transition_state(struct TitleSetup *);
extern void startScreenTransitionMode1(void);

void title_transition_mode1_enter(void)
{
    struct TitleSetup *setup = &g_title_menu_handler_data;

    setup->state = g_title_ctx_state;
    setup->data = g_title_font_end + 0x40000;
    setup->textures = g_title_overlay_head.work.textures;
    g_title_transition_mode1_state = card_menu_bind_transition_state(setup);
    startScreenTransitionMode1();
}

extern int card_menu_update();
extern void set_sound_mode(int index);
extern void push_page__8BaseMenuP12BaseMenuPage(void *menu, void *page);
extern struct TitlePageData g_title_transition_mode1_next_page_data;
unsigned int title_transition_mode1_update(int active)
{
    unsigned int result = 0;
    char *input = (char *)g_title_menu_ptr + 420;
    if (!active)
        input = 0;
    switch (card_menu_update(input)) {
    case 0:
        break;
    case 1:
        set_sound_mode(4);
        result = 2;
        break;
    case 2:
        ((char *)g_title_menu_ptr)[540] = 1;
        set_sound_mode(3);
        push_page__8BaseMenuP12BaseMenuPage((void *)g_title_menu_ptr, &g_title_transition_mode1_next_page_data);
        result = 1;
        break;
    }
    return result;
}

void title_transition_mode1_draw(TitleHolder *h)
{
    drawScreenTransitionLabelsAndItems(h->body + 16);
}

int card_menu_update();
void set_sound_mode(int index);
extern void startScreenTransitionMode2(void);

void title_transition_mode2_enter(void)
{
    struct TitleSetup *setup = &g_title_menu_handler_data;

    setup->state = g_title_ctx_state;
    setup->data = g_title_font_end + 0x40000;
    setup->textures = g_title_overlay_head.work.textures;
    g_title_transition_mode2_state = card_menu_bind_transition_state(setup);
    startScreenTransitionMode2();
}

unsigned int title_transition_mode2_update(unsigned int active, unsigned int arg2, unsigned int arg3, unsigned int arg4)
{
    unsigned int ret = 0;
    unsigned int inputAddress;
    unsigned int transitionResult;

    inputAddress = *(unsigned int *)&g_title_menu_ptr + 420;
    if (active == 0) {
        inputAddress = 0;
    }
    transitionResult = card_menu_update(inputAddress, arg2, arg3, arg4);
    switch (transitionResult) {
    case 0:
        break;
    case 1:
        set_sound_mode(4);
        ret = 2;
        break;
    }
    return ret;
}

void title_transition_mode2_draw(TitleHolder *h)
{
    drawScreenTransitionLabelsAndItems(h->body + 16);
}

struct TitleSetup g_title_third_hook_page_setup = { 0, 0, 0, { g_title_font_3, &g_title_font_2, &g_title_font_1 }, 30 };

void title_third_hook_enter(void)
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

unsigned int title_third_hook_update(unsigned int active, unsigned int arg2, unsigned int arg3, unsigned int arg4)
{
    unsigned int result = 0;
    unsigned int data = *(unsigned int *)&g_title_menu_ptr + 420;

    if (!active)
        data = 0;
    switch (title_update_menu_controls(data, arg2, arg3, arg4)) {
    case 0:
        break;
    case 1:
        set_sound_mode(4);
        result = 2;
        break;
    }
    return result;
}

void title_third_hook_draw(TitleHolder *h)
{
    title_draw_menu_controls(h->body + 16);
}

short g_title_options_data[26] = {
    3, 12, 3, 0, 288, 84, 4, 2566, 176, 140, GT2_FADE_FRAMES, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
};
struct {
    void *heading;
    short headingSize, headingStyle;
    void *body;
    short bodySize, bodyStyle;
    unsigned int color;
    short x, y;
} g_title_options_event_panel_style = { &g_title_font_1, 24, 1, &g_title_font_2, 16, 1, 0x5a4a3e, 6, 5 };

extern void initKeyText(void *, int);
extern void drawEventPanel(void *, unsigned long *, void *, void *, int, int, int, int);

static unsigned int title_options_draw_item(unsigned int event, struct InputStream *input, unsigned int index, unsigned int unused)
{
    struct DrawArgs {
        short *menu;
        unsigned long *ot;
        int pad;
        short x, y, alpha;
    } *args = (struct DrawArgs *)input;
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
                drawEventPanel(&g_title_options_event_panel_style, draw, style, item, x + offset, y, scaled, 0);
            }
        }
        break;
    }
    }
    return result;
}

extern void initMenuList(short *, unsigned int (*)(), int);
void title_options_enter(unsigned int skipInitialization, unsigned int unused)
{
    if (!skipInitialization) {
        int selection;
        g_title_options_open_delay = GT2_MENU_DELAY_FRAMES;
        selection = g_title_font_end[512];
        g_title_options_data[0] = selection;
        initMenuList(g_title_options_data, title_options_draw_item, 0);
    }
}

extern int title_options_update(int);
extern void title_options_draw(TitleHolder *);
struct TitlePageData g_title_setup_page_data = {
    title_options_enter, title_options_update, title_options_draw, 0x1428de, TITLE_LABEL(0xe39, 0xe5c, 0xda0)
};
extern void title_option_selection_enter(void), title_option_selection_draw(void);
extern int title_option_selection_update(void);
struct TitlePageData g_title_option_selection_page_data = { title_option_selection_enter, title_option_selection_update, title_option_selection_draw };
extern void title_init_hook_menu_entry(int), title_hook_menu_entry_exit_noop(void);
extern int title_update_hook_menu_entry(void);
struct TitlePageData g_title_hook_menu_entry_page_data = { title_init_hook_menu_entry, title_update_hook_menu_entry, title_hook_menu_entry_exit_noop };
extern void title_init_transition_mode1_next_page(unsigned int);
extern void title_transition_mode1_next_exit_noop(void);
extern int title_update_transition_mode1_next_page(void);
struct TitlePageData g_title_transition_mode1_next_page_data = { title_init_transition_mode1_next_page, title_update_transition_mode1_next_page, title_transition_mode1_next_exit_noop };
extern void title_init_hook_menu(int);
extern int title_update_hook_menu(int);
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
extern void title_choice3_root_enter(int), title_choice3_root_draw(void);
extern int title_choice3_root_update(int);
struct TitlePageData g_title_choice3_root_page = { title_choice3_root_enter, title_choice3_root_update, title_choice3_root_draw };

extern void startMenuListOpen(short *list);
extern int handleMenuListInput(short *list, void *input);
extern void startMenuListClose(short *list);


int title_options_update(int active)
{
    int result = 0;
    void *input = (char *)g_title_menu_ptr + 420;
    int sel;

    if (g_title_options_open_delay > 0) {
        if (--g_title_options_open_delay == 0) {
            set_sound_mode(7);
            startMenuListOpen(g_title_options_data);
        }
    }
    if (!active)
        input = 0;
    sel = handleMenuListInput(g_title_options_data, input);
    switch (sel) {
    case -1:
        set_sound_mode(4);
        startMenuListClose(g_title_options_data);
        result = 2;
        break;
    case -2:
        break;
    case -3:
        set_sound_mode(6);
        break;
    case -4:
        set_sound_mode(0);
        break;
    default:
        set_sound_mode(3);
        startMenuListClose(g_title_options_data);
        g_title_selected_option_index = sel;
        push_page__8BaseMenuP12BaseMenuPage((void *)g_title_menu_ptr, &g_title_option_selection_page_data);
        result = 1;
        break;
    }
    return result;
}

void title_options_draw(TitleHolder *h)
{
    char *body = h->body;

    draw_ui_list(g_title_options_data, body + 16);
}

struct TitleTextCtx {
    unsigned int pad0[4];
    unsigned int *ot;
    unsigned int color;
    unsigned int pad1;
    unsigned char flag;
    unsigned char pad2[3];
} g_title_text_ctx;
Vec3 g_title_font_1;
