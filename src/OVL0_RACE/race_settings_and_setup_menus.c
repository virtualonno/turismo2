/*
 * Pre-race and in-event car settings menus, slider controls (L1/R1 10x step),
 * qualifying/practice setup screens, and event entry confirmation.
 */
#include "race_block.h"
#include "race_late_internal.h"

short g_race_settings_category_index RACE_BSS = 0;
short g_race_settings_row_index RACE_BSS = 0;
signed char g_race_settings_power_preview_enabled RACE_BSS = 0;
int g_race_settings_menu_active RACE_BSS = 0;
int g_race_settings_category_description RACE_BSS = 0;
int g_race_settings_selection_description RACE_BSS = 0;
unsigned short g_race_setup_category_index RACE_BSS = 0;
unsigned short g_race_setup_row_index RACE_BSS = 0;
unsigned short g_race_setup_slider_count RACE_BSS = 0;
int g_race_setup_menu_active RACE_BSS = 0;
int g_race_setup_category_description RACE_BSS = 0;
int g_race_setup_item_description RACE_BSS = 0;
int g_race_settings_menu_work_base RACE_BSS = 0;

extern short g_race_settings_bar_layout[], g_race_setup_bar_layout[];
extern struct Icon g_race_menu_icons[9];
extern int g_race_setup_color_slate_blue, g_race_setup_color_navy, g_race_setup_color_gray_94;
extern char g_race_setup_gear_slider_left_label[], g_race_setup_slider_endpoint_labels[];
int menu_get_gauge_transition_level(void *);
void draw_ui_list(void *, unsigned long *);
void menu_draw_fading_horizontal_arrow(void *, void *, int, int, int, int, int);
void menu_draw_fading_vertical_arrow(void *, void *, int, int, int, int, int);

extern SettingsPage *g_race_all_settings_pages[];
extern SettingsPage *g_race_settings_pages_without_na_tuning[];
extern SettingsPage *g_race_settings_pages_without_turbo[];
extern unsigned int g_race_settings_menu_layout[];
extern struct RaceWidget g_race_settings_text_widget;
extern struct RaceResultsPanel g_race_settings_panel;
extern int g_race_setup_color_gray_80;
extern int g_race_setup_color_charcoal;
extern int g_race_setup_color_blue;
static int race_settings_choice_list_callback(int command, int context, int index);
static void race_init_settings_preview_loader(unsigned int, unsigned int);

extern unsigned int g_race_settings_color_black, g_race_settings_banner_color_black, g_race_settings_color_light_gray, g_race_settings_color_dark_gray;
void *ot_alloc_sprite(void *, unsigned int);
int get_car_part_group_value(void *parts, int kind, int index);
void drawTextWithFixedWidthDigitsRightAligned(void *, char *, int, int, int, int, int);
void drawEngineGraphCurve(void *graph, unsigned int draw, void *curve, int series, int level);
void drawEngineGraphAxes(void *graph, unsigned int draw);
int drawSpacedTextRightAligned(void *, char *, int, int, int);
/* Store the category description and refresh both description strings in the active double-byte glyph cache. */
static void race_settings_set_category_description(int description)
{
    int obj;

    g_race_settings_category_description = description;
    if (g_race_settings_menu_active == 0 || g_race_block_base != 0)
        return;
    obj = g_race_double_byte_font;
    resetTextureGlyphCache(obj);
    texture_loader_rasterize_glyph_codes(obj, description);
    texture_loader_rasterize_glyph_codes(obj, g_race_settings_selection_description);
}

/* Store the selected item description and refresh both description strings in the active double-byte glyph cache. */
static void race_settings_set_item_description(int description)
{
    int obj;

    g_race_settings_selection_description = description;
    if (g_race_settings_menu_active == 0 || g_race_block_base != 0)
        return;
    obj = g_race_double_byte_font;
    resetTextureGlyphCache(obj);
    texture_loader_rasterize_glyph_codes(obj, g_race_settings_category_description);
    texture_loader_rasterize_glyph_codes(obj, description);
}

/* Applies the selected variant to its part group and returns the selection result. */
static unsigned int race_apply_settings_part_choice(int part_group, unsigned int variant, unsigned int parts)
{
    unsigned int result;

    result = apply_car_part_selection(parts, part_group, variant);
    return result;
}

/* Count consecutive labeled settings rows, stopping at the first empty slot or eight rows. */
static int race_settings_count_rows(unsigned int page)
{
    int i;

    for (i = 0; i < 8; i++) {
        if (*(void **)(void *)(page + 16 + i * 16) == 0)
            return i;
    }
    return 8;
}

/* Count the selected row's part choices up to the null label terminator. */
static int race_settings_count_choices(unsigned int page, int row)
{
    int n = 0;
    void **p = *(void ***)(void *)(page + ((row << 4) + 24));

    for (;;) {
        if (*p == 0)
            return n;
        p += 3;
        n++;
    }
}

/* Draw the category's labeled rows and installed part choices, fading the selected banner according to its highlight timer. */
static void race_settings_draw_rows(void *menu, void *draw, int selected, int x, int y, int fade, int timer, int settings)
{
    struct RaceSettingsPartChoice { char *label; int pad[2]; };
    struct Row { char *label; int recordData; struct RaceSettingsPartChoice *choices; short id; unsigned char pad2, flags; };
    struct Menu { int pad[4]; struct Row rows[8]; };
    enum { HIGHLIGHT_FRAMES = GT2_REPLAY_TIMER_TICKS };
    KeyText buf, *text;
    unsigned int color;
    int n = race_settings_count_rows((unsigned)menu);
    int i, shade;

    initKeyText(&buf, 6);
    {
        KeyText *p = &buf;
        p->flags = (p->flags & ~0x600000) | 0x200000;
        p->orderingTable = draw;
    }
    i = 0;
    while (1) {
        struct RaceSettingsPartChoice *choices;
        int choice, dy;
        unsigned int *sprite;
        typeof(g_race_settings_banner_icon) *tile;
        unsigned int ink;
        char *label;

        if (i >= n)
            break;
        choices = ((struct Menu *)menu)->rows[i].choices;
        choice = ((short *)(settings + 0x17b0))[((struct Menu *)menu)->rows[i].id];
        dy = 0;
        color = 0x278500a;
        if ((((struct Menu *)menu)->rows[i].flags >> 6) & 1) {
            color = 0x20c3060;
            dy = 8;
        }

        applyFontStyle(&buf.font, (Vec3 *)&g_race_font_medium);
        ink = menu_interpolate_color((unsigned char *)&g_race_settings_banner_color_black, (unsigned char *)&color, fade, 128);
        text = &buf;
        text->color = ink;
        label = ((struct Menu *)menu)->rows[i].label;
        drawSpacedText(text, label, x + 4, y + dy, 1);

        applyFontStyle(&text->font, &g_race_font_body);
        text->color = menu_interpolate_color((unsigned char *)&g_race_settings_banner_color_black, (unsigned char *)&g_race_settings_color_dark_gray, fade, 128);
        label = choices[choice].label;
        drawSpacedText(text, label, x + 148, y + dy, 1);

        tile = &g_race_settings_banner_icon;
        if (i == selected) {
            int t = HIGHLIGHT_FRAMES - timer;
            if (t < 0)
                t = 0;
            color = menu_interpolate_color((unsigned char *)&g_race_settings_color_black, (unsigned char *)menu + 8, fade, 384);
            color = menu_interpolate_color((unsigned char *)&color, (unsigned char *)&g_race_settings_color_light_gray, t, HIGHLIGHT_FRAMES);
            sprite = (unsigned int *)ot_alloc_sprite(draw, color);
            sprite[0] = x - 8 + ((y + dy - 24) << 16);
            sprite[1] = tile->uv;
            sprite[2] = tile->size;
        } else {
            shade = fade / 6;
            sprite = (unsigned int *)ot_alloc_sprite(draw, shade | shade << 8 | shade << 16);
            sprite[0] = x - 8 + ((y + dy - 24) << 16);
            sprite[1] = tile->uv;
            sprite[2] = tile->size;
        }
        gpu_alloc_draw_mode(draw, tile->page | 544);
        i++;
        x += 4;
        y += 32;
    }
}

/* Resolve a category index against the settings page table available for the current car. */
static SettingsPage *race_settings_get_category_page(int category)
{
    unsigned int offset = 0xc5394 + 3;
    void *work = (void *)(((unsigned long)&g_race_context + offset) & ~3);
    if (has_turbo_upgrade_entries(work)) {
        if (has_suspension_upgrade_entries(work))
            return g_race_all_settings_pages[category];
        else
            return g_race_settings_pages_without_na_tuning[category];
    } else
        return g_race_settings_pages_without_turbo[category];
}

/* Return the category count for the current car's turbo upgrade availability. */
static unsigned int race_settings_get_category_count(void)
{
    unsigned int offset = 0xc5394 + 3;
    void *work = (void *)(((unsigned long)&g_race_context + offset) & ~3);

    return has_turbo_upgrade_entries(work) ? 8 : 7;
}

static unsigned int race_settings_get_preview_power_ps(unsigned int, unsigned int);

/* Handles part-list queries and row rendering for the pre-race settings menu,
 * showing ownership badges, power-limit compliance, and selection highlights. */
static int race_settings_choice_list_callback(int command, int context, int index)
{
    extern unsigned int g_race_settings_color_dark_red, g_race_settings_color_brown, g_race_settings_color_gray;
    extern unsigned int GetCarPartOwnershipStatus(void *, int);

    struct RaceSettingsPartChoice {
        char *label;
        unsigned char *desc;
        short flag;
        short pad;
    };
    struct Row {
        char *label;
        int recordData;
        struct RaceSettingsPartChoice *choices;
        short id;
        signed char icon;
        signed char pad2;
    };
    struct Page {
        int pad0[2];
        unsigned int color;
        int pad1;
        struct Row rows[8];
    };
    struct Menu {
        short pad0[3];
        short selected;
        short pad1[5];
        short base_y;
        short fade_max;
        short pad2[7];
        short fade;
        short state;
        int pad3;
        void *extra;
    };
    struct RaceSettingsChoiceDrawContext {
        struct Menu *menu;
        void *draw;
        int input;
        short x;
        short y;
        short alpha;
        short row_idx;
        signed char enabled;
    };

    KeyText text;
    unsigned int page_color;
    unsigned int fill_color;
    unsigned int text_color;
    int ret;
    unsigned int offset;
    void *work;
    struct Menu *menu;
    void *extra;
    struct Page *page;
    int x;
    struct RaceSettingsPartChoice *choice;
    int y;
    void *draw;

    ret = 0;
    offset = 0xc5394 + 3;
    work = (void *)(((unsigned long)&g_race_context + offset) & ~3);
    menu = ((struct RaceSettingsChoiceDrawContext *)context)->menu;
    extra = menu->extra;
    page = race_settings_get_category_page(g_race_settings_category_index);
    page_color = page->color;
    x = ((struct RaceSettingsChoiceDrawContext *)context)->x - 48;
    choice = &page->rows[g_race_settings_row_index].choices[index];
    y = ((struct RaceSettingsChoiceDrawContext *)context)->y + 8;
    draw = ((struct RaceSettingsChoiceDrawContext *)context)->draw;
    initKeyText(&text, 6);
    {
        KeyText *tp = &text;
        tp->flags = (tp->flags & ~0x600000) | 0x200000;
        tp->orderingTable = draw;
        applyFontStyle(&tp->font, &g_race_font_medium);
    }

    switch ((int)command) {
    case 0:
        break;
    case 6:
    case 7:
        race_settings_set_item_description(choice->desc);
        break;
    case 8:
        ret = 0;
        if (menu->state < 0)
            break;
        {
            int id = page->rows[g_race_settings_row_index].id;
            int limit;
            int max;

            ret = (get_car_part_group_value(work, id, index) >= 0);
            if (index > 0) {
                unsigned char *base = &g_race_block_base;
                unsigned char *setup = base + RACE_SETUP_OFFSET;
                int slot = *(short *)(setup + 1410);
                int idx = *(short *)(setup + 1412);
                unsigned char *tbl = base + 31900;
                if (!slot)
                    tbl = base + 15476;

                {
                    int valid = GetCarPartOwnershipStatus(tbl + (idx * 164 + 4), choice->flag) == 1;
                    if (!valid)
                        ret = 0;
                }
            }
            max = *(short *)(get_race_setup_block() + 1414);
            limit = max;
            if (max > 0) {
                int flags = g_race_settings_power_preview_enabled;
                if (flags & 1) {
                    if ((int)race_settings_get_preview_power_ps((unsigned int)extra + 56, index + 1) < 0)
                        ret = 0;
                    if ((int)race_settings_get_preview_power_ps((unsigned int)extra + 56, index + 1) > limit)
                        ret = 0;
                }
            }
            if (id == 3 || id == 4) {
                if (*(unsigned int *)(get_race_setup_block() + 1416) & 1) {
                    if (index == 7)
                        ret = 0;
                } else {
                    if (index != 7)
                        ret = 0;
                }
            }
        }
        break;
    case 4:
        if (menu->state >= 0 && index == menu->selected && g_race_settings_menu_active != 0) {
            if (g_race_block_base == 0) {
                unsigned char *desc = choice->desc;
                race_draw_double_byte_text((unsigned int)draw, desc, 176, 420,
                              (menu->fade << 7) / menu->fade_max, g_race_settings_color_gray, 1);
            } else {
                applyFontStyle(&text.font, &g_race_font_body);
                {
                    unsigned int color = menu_interpolate_color(&g_race_settings_color_black, &g_race_settings_color_dark_gray,
                                                       (menu->fade << 7) / menu->fade_max, 128);
                    KeyText *tp = &text;
                    unsigned char *desc;
                    tp->color = color;
                    desc = choice->desc;
                    drawSpacedTextCentered(tp, desc, 176, 444, 1);
                }
            }
        }
        applyFontStyle(&text.font, &g_race_font_medium);
        {
            int open = menu->state >= 0;
            int closing = menu->state < -1;
            if (open | closing) {
                int fade = (menu->fade << 7) / menu->fade_max;
                if (fade > 0) {
                    int id = page->rows[g_race_settings_row_index].id;
                    int timer = ((short *)extra)[8];
                    int avail = (get_car_part_group_value(work, id, index) >= 0);
                    unsigned int border_color;
                    short *rect;
                    short *line;

                    text_color = g_race_settings_color_dark_gray;
                    if (menu->state >= 0) {
                        int dx = fade - 128;
                        x -= dx;
                    }
                    if (((struct RaceSettingsChoiceDrawContext *)context)->row_idx == 0) {
                        struct RaceIcon *icon = &g_race_setting_choice_icons[page->rows[g_race_settings_row_index].icon];
                        int base_y = menu->base_y;
                        unsigned int *sprite = (unsigned int *)ot_alloc_sprite(draw, fade | (fade << 8) | (fade << 16) | 0x02000000);

                        int pos = (base_y << 16) - 44;
                        sprite[0] = x + pos;
                        sprite[1] = icon->uv;
                        sprite[2] = icon->size;
                        gpu_alloc_draw_mode(draw, icon->page | 544);
                        line = (short *)gpu_alloc_flat_polyline5(draw, menu_interpolate_color(&g_race_settings_color_black, &page_color, fade, 256));
                        line[2] = line[8] = line[10] = x - 45;
                        line[4] = line[6] = x - 6;
                        line[3] = line[5] = line[11] = base_y - 1;
                        line[7] = line[9] = base_y + 66;
                        gpu_alloc_draw_mode(draw, 544);
                    }
                    fade = (fade * ((struct RaceSettingsChoiceDrawContext *)context)->alpha) >> 7;
                    if (!((struct RaceSettingsChoiceDrawContext *)context)->enabled)
                        text_color = g_race_settings_color_brown;
                    if (!avail)
                        text_color = g_race_settings_color_dark_red;
                    fill_color = menu_interpolate_color(&g_race_settings_color_black, &page_color, fade, 768);
                    border_color = menu_interpolate_color(&g_race_settings_color_black, &page_color, fade, 384);
                    if (index == menu->selected) {
                        int t = RACE_FADE_FRAMES * 2 - timer;
                        if (t < 0)
                            t = 0;
                        fill_color = menu_interpolate_color(&g_race_settings_color_black, &page_color, fade, 384);
                        fill_color = menu_interpolate_color(&fill_color, &g_race_settings_color_light_gray, t, RACE_FADE_FRAMES * 2);
                    }
                    {
                        unsigned int color = menu_interpolate_color(&g_race_settings_color_black, &text_color, fade, 128);
                        KeyText *tp = &text;
                        char *label;
                        tp->color = color;
                        label = choice->label;
                        drawSpacedText(tp, label, x + 4, y, 1);
                    }
                    rect = (short *)menu_alloc_clip(draw, fill_color);
                    rect[0] = x + 2;
                    rect[1] = y - 20;
                    rect[2] = 93;
                    rect[3] = 23;
                    line = (short *)gpu_alloc_flat_polyline5(draw, border_color);
                    line[2] = line[8] = line[10] = x;
                    line[4] = line[6] = x + 96;
                    line[3] = line[5] = line[11] = y - 22;
                    line[7] = line[9] = y + 4;
                    gpu_alloc_draw_mode(draw, 544);
                    rect = (short *)menu_alloc_clip(draw, 0x02000000);
                    rect[0] = x;
                    rect[1] = y - 22;
                    rect[2] = 96;
                    rect[3] = 26;
                    gpu_alloc_draw_mode(draw, 512);
                }
            }
        }
        break;
    }
    return ret;
}

typedef struct {
    int max_rpm;
    int max_power_ps;
    int max_torque;
} RaceSettingsStatMaxima;

static __inline__ void set_short_val(short *dst, int val)
{
    *dst = val;
}

/* Select a category, retaining the previous panel color for interpolation and updating the category description. */
static void race_settings_select_category(int *menu, int index)
{
    int *page = race_settings_get_category_page(index);

    menu[12] = menu[13];
    menu[13] = page[2];
    ((char *)menu)[5] = index;
    race_settings_set_category_description(page[1]);
}

/* Select a parts row, restart its highlight timer and refresh the item description from the current category. */
static void race_settings_select_row(RaceSettingsMenuState *menu, int index)
{
    char *page;

    ((char *)menu)[6] = index;
    ((short *)menu)[8] = 0;
    page = race_settings_get_category_page(g_race_settings_category_index);
    race_settings_set_item_description(*(int *)(page + (index << 4) + 20));
}

static const char g_race_settings_empty_text[] = "";

/* Initialize the parts menu at the first category and row, then prepare the choice list, preview loader and engine graph. */
void race_settings_menu_init(short *menu, unsigned short kind, unsigned short value)
{
    menu[0] = kind;
    g_race_settings_category_index = 0;
    g_race_settings_row_index = 0;
    g_race_settings_menu_active = 1;
    g_race_settings_selection_description = g_race_settings_category_description = (int)g_race_settings_empty_text;
    menu[1] = value;
    *(char *)(menu + 2) = 0;
    menu[7] = -1;
    menu[6] = 0;
    menu[8] = 0;
    *(int *)(menu + 26) = 0;
    ((unsigned int (*)())race_settings_select_category)(menu, 0);
    race_settings_select_row(menu, 0);
    menu[4] = race_settings_get_category_count();
    *(__typeof__(g_race_settings_panel) *)(menu + 10) = g_race_settings_panel;
    menu[22] = -1;
    initMenuList(g_race_settings_menu_layout, race_settings_choice_list_callback, menu);
    g_race_settings_bar_layout[12] = -1;
    race_init_settings_preview_loader((unsigned int)(menu + 28), (unsigned int)(menu + 38));
    resetEngineGraphAnimation(&g_race_settings_text_widget);
}

/* Enable settings input and restart the panel transition with no category slide. */
static void race_settings_begin_open(RaceSettingsOpenState *menu)
{
    menu->slide = 0;
    menu->panel_timer = 0;
    menu->active = 0;
}

/* Disable settings input and start the panel's reverse transition. */
static void race_settings_begin_close(RaceSettingsCloseState *menu)
{
    unsigned short *p = &menu->panel_start;

    p[12] = ~p[2];
    *(short *)&menu->active = -1;
}

static unsigned int race_step_settings_preview_loader(char *);
static void race_get_settings_preview_maxima(unsigned int, RaceSettingsStatMaxima *);
static void race_queue_settings_previews(void *, int, unsigned, void *);
static void race_clear_settings_previews(char *);

/* Updates category switching, part selection, async dyno-curve preview loading,
 * and power/torque graph animations inside the pre-race parts menu. */
static int race_settings_update_menu(RaceSettingsMenuState *menu, TailPadInput *input, int active)
{
    extern void startEngineGraphAnimation(void *);
    extern void startEngineGraphFadeOut(void *);
    extern void advanceEngineGraphAnimation(void *);

    struct Row {
        char *label;
        int recordData;
        void *choices;
        short id;
        signed char icon;
        unsigned char flags;
    };
    struct Page {
        int pad[4];
        struct Row rows[8];
    };
    struct RaceSettingsPreviewKey {
        short id;
        short idx;
    };
    struct MenuState {
        short x, y;
        signed char mode;
        signed char cat_sel;
        signed char item_sel;
        signed char pad_7;
        short cat_count;
        short slide;
        short blink1;
        short active;
        short blink2;
        short pad_12;
        char panel[36];
        char loader[10780];
        struct RaceSettingsPreviewKey keys[16];
    };

    int ret = -1;
    unsigned int offset = 0xc5394 + 3;
    void *work = (void *)(((unsigned long)&g_race_context + offset) & ~3);
    unsigned int btn;
    int sel;

    g_race_settings_menu_active = active;
    if (race_step_settings_preview_loader(((struct MenuState *)menu)->loader)) {
        int stats[5];
        short *g;
        race_get_settings_preview_maxima((unsigned int)((struct MenuState *)menu)->loader, (RaceSettingsStatMaxima *)stats);
        g = (short *)&g_race_settings_text_widget;
        set_short_val(&g[16], stats[0]);
        set_short_val(&g[17], stats[1]);
        set_short_val(&g[18], stats[2]);
        startEngineGraphAnimation(g);
    }
    advanceEngineGraphAnimation(&g_race_settings_text_widget);
    menu_advance_gauge_transition(((struct MenuState *)menu)->panel);
    if (((struct MenuState *)menu)->slide < 0)
        ((struct MenuState *)menu)->slide += 1;
    if (((struct MenuState *)menu)->slide > 0)
        ((struct MenuState *)menu)->slide -= 1;
    if (++((struct MenuState *)menu)->blink2 > RACE_FADE_FRAMES * 5)
        ((struct MenuState *)menu)->blink2 = 0;
    if (++((struct MenuState *)menu)->blink1 > GT2_TITLE_BLINK_PERIOD)
        ((struct MenuState *)menu)->blink1 = 0;
    menu_advance_gauge_transition(g_race_settings_bar_layout);
    if (((struct MenuState *)menu)->active < 0) {
        handleMenuListInput(g_race_settings_menu_layout, 0);
        return -1;
    }
    switch (((struct MenuState *)menu)->mode) {
    case 0:
        handleMenuListInput(g_race_settings_menu_layout, 0);
        if (input != 0) {
            btn = input->buttons;
            if (btn & 0x10) {
                ret = -8;
                g_race_settings_menu_active = 0;
            } else if (btn & 0x500) {
                ret = -4;
                g_race_settings_menu_active = 0;
            } else if (btn & 0xa08) {
                ret = -5;
                set_short_val(&g_race_settings_category_index, ((struct MenuState *)menu)->cat_sel);
                ((struct MenuState *)menu)->mode = 1;
                race_settings_select_row(menu, 0);
            } else {
                int old;
                sel = ((struct MenuState *)menu)->cat_sel;
                btn |= input[1].buttons;
                old = sel;
                if (btn & 1) {
                    if (--sel < 0)
                        sel = 0;
                    if (sel != old)
                        ((struct MenuState *)menu)->slide = -(RACE_FADE_FRAMES / 2);
                }
                if (btn & 2) {
                    if (++sel >= ((struct MenuState *)menu)->cat_count)
                        sel = ((struct MenuState *)menu)->cat_count - 1;
                    if (sel != ((struct MenuState *)menu)->cat_sel)
                        ((struct MenuState *)menu)->slide = RACE_FADE_FRAMES / 2;
                }
                if (sel != ((struct MenuState *)menu)->cat_sel) {
                    race_settings_select_category((int *)menu, sel);
                    ret = -2;
                }
            }
        }
        break;
    case 1:
        handleMenuListInput(g_race_settings_menu_layout, 0);
        if (input != 0) {
            btn = input->buttons;
            if (btn & 0x10) {
                ret = -8;
                g_race_settings_menu_active = 0;
            } else if (btn & 0x504) {
                ret = -6;
                ((struct MenuState *)menu)->mode = 0;
            } else if (btn & 0xa00) {
                struct Page *page;
                int id;
                int count;

                set_short_val(&g_race_settings_row_index, ((struct MenuState *)menu)->item_sel);
                page = race_settings_get_category_page(g_race_settings_category_index);
                id = page->rows[g_race_settings_row_index].id;
                count = race_settings_count_choices((unsigned int)page, g_race_settings_row_index);
                g_race_settings_power_preview_enabled = page->rows[g_race_settings_row_index].flags >> 7;
                if (((page->rows[g_race_settings_row_index].flags >> 6) ^ 1) & 1) {
                    unsigned int mode = *(unsigned int *)(get_race_setup_block() + 1416) >> 1;
                    mode &= 3;
                    switch (mode) {
                    case 1:
                        if (id == 15 || id == 16) {
                            ret = -7;
                            goto done;
                        }
                        break;
                    case 2:
                        if (id == 13) {
                            ret = -7;
                            goto done;
                        }
                        break;
                    }
                    g_race_settings_bar_layout[12] = 0;
                    {
                        struct List { short count, a, b, sel; };
                        ((struct List *)g_race_settings_menu_layout)->count = count;
                        set_short_val(&((struct List *)g_race_settings_menu_layout)->sel, ((short *)((char *)work + 6064))[id]);
                    }
                    startMenuListOpen(g_race_settings_menu_layout);
                    if (g_race_settings_power_preview_enabled != 0) {
                        int i;
                        for (i = 0; i < count; i++) {
                            ((struct MenuState *)menu)->keys[i].id = id;
                            ((struct MenuState *)menu)->keys[i].idx = i;
                        }
                        race_queue_settings_previews(((struct MenuState *)menu)->loader, count, (unsigned int)work, ((struct MenuState *)menu)->keys);
                    }
                    ret = -5;
                    ((struct MenuState *)menu)->blink2 = 0;
                    ((struct MenuState *)menu)->mode = 2;
                } else {
                    ret = -7;
                }
            } else {
                int n;
                sel = ((struct MenuState *)menu)->item_sel;
                btn |= input[1].buttons;
                if (btn & 1) {
                    if (--sel < 0)
                        sel = 0;
                }
                n = race_settings_count_rows((unsigned int)race_settings_get_category_page(g_race_settings_category_index));
                if (btn & 2) {
                    if (++sel >= n)
                        sel = n - 1;
                }
                if (sel != ((struct MenuState *)menu)->item_sel) {
                    race_settings_select_row(menu, sel);
                    ret = -2;
                }
            }
        }
        break;
    case 2:
        {
            int choice = handleMenuListInput(g_race_settings_menu_layout, input);
            switch (choice) {
            case -4:
                ret = -7;
                break;
            case -3:
                ((struct MenuState *)menu)->blink2 = 0;
                ret = -2;
                break;
            case -2:
                break;
            case -1:
                ((struct MenuState *)menu)->blink2 = 0;
                g_race_settings_bar_layout[12] = ~g_race_settings_bar_layout[2];
                startMenuListClose(g_race_settings_menu_layout);
                startEngineGraphFadeOut(&g_race_settings_text_widget);
                race_clear_settings_previews(((struct MenuState *)menu)->loader);
                ((struct MenuState *)menu)->mode = 1;
                race_settings_select_row(menu, ((struct MenuState *)menu)->item_sel);
                ret = -6;
                break;
            default:
                {
                    struct Page *page = race_settings_get_category_page(g_race_settings_category_index);
                    int id = page->rows[g_race_settings_row_index].id;
                    race_apply_settings_part_choice(id, choice, (unsigned int)work);
                    ((struct MenuState *)menu)->blink2 = 0;
                    g_race_settings_bar_layout[12] = ~g_race_settings_bar_layout[2];
                    startMenuListClose(g_race_settings_menu_layout);
                    startEngineGraphFadeOut(&g_race_settings_text_widget);
                    race_clear_settings_previews(((struct MenuState *)menu)->loader);
                    ((struct MenuState *)menu)->mode = 1;
                    race_settings_select_row(menu, ((struct MenuState *)menu)->item_sel);
                    ret = -5;
                    break;
                }
            }
        }
        break;
    }
done:
    return ret;
}

static char *race_settings_get_preview_primary_curve(char *, int);
static unsigned int race_settings_get_preview_secondary_curve(unsigned int, unsigned int);
static void race_settings_copy_preview_specs(unsigned int, struct InputStream *, unsigned int);

/* Renders the pre-race parts list, category tabs, dyno curve and axes, spec
 * readouts, and directional scroll arrows with transition fade blending. */
static void race_settings_draw_menu(unsigned int menu, unsigned int draw, unsigned int unused_context, unsigned int unused_flags)
{
    extern unsigned int g_race_settings_color_black, g_race_settings_color_dark_gray, g_race_settings_color_gray, g_race_settings_color_dark_teal_a, g_race_settings_color_dark_teal_b;
    extern char g_race_settings_spec_formats[];
    enum { SECOND_FORMAT = GT2_RESULT_SECOND_FORMAT_OFFSET };
    extern char g_race_settings_left_arrow_text[];
    extern char g_race_settings_power_limit_format[];
    extern int g_race_settings_selection_description;
    struct Row {
        char *label;
        int recordData;
        void *choices;
        short id;
        signed char icon;
        unsigned char flags;
    };
    struct Page {
        char *title;
        unsigned char *desc;
        unsigned int color;
        signed char icon;
        char pad[3];
        struct Row rows[8];
    };
    struct Menu {
        short x, y;
        signed char mode;
        signed char cat_sel;
        signed char item_sel;
        signed char pad_7;
        short cat_count;
        short slide;
        short blink1;
        short active;
        short blink2;
        short pad_12;
        short panel[14];
        int colors[2];
        char loader[10780];
    };
    KeyText text;
    struct RaceSettingsPreviewSpecs {
        int pad[3];
        unsigned short a, b, c, d;
        int pad2;
    } spec;
    char buf1[64];
    char buf2[128];
    char arrow, vertical;
    int index;
    struct Page *page;
    int count, outgoing, incoming, x, fade, y;
    int dy, full, first, i, a, b, level, selected, timer;
    int shadow;
    unsigned long *ot;
    struct MapRect *rect;
    char *loader;
    unsigned int offset;
    KeyText *tp;
    int brightness;

    count = 4;
    outgoing = -1;
    index = ((struct Menu *)menu)->cat_sel;
    incoming = -1;
    page = race_settings_get_category_page(index);
    dy = ((struct Menu *)menu)->slide * (60 / (RACE_FADE_FRAMES / 2)) - 28;
    y = ((struct Menu *)menu)->y + dy;
    x = ((struct Menu *)menu)->x;

    initKeyText(&text, 6);
    tp = &text;
    tp->flags = (tp->flags & ~0x600000) | 0x200000;
    tp->orderingTable = (void *)draw;
    menu_draw_transition_gauge(g_race_settings_bar_layout, (void *)draw, 0, 210);
    gpu_alloc_draw_mode((void *)draw, 544);
    {
        short *list = (short *)g_race_settings_menu_layout;
        draw_ui_list(list, (unsigned long *)draw);
        shadow = 1;
        if (g_race_settings_bar_layout[12] >= 0) {
            fade = menu_get_gauge_transition_level(g_race_settings_bar_layout);
            applyFontStyle(&tp->font, &g_race_font_body);
            tp->color = menu_interpolate_color((unsigned char *)&g_race_settings_color_black, (unsigned char *)&g_race_settings_color_dark_gray, fade, 128);
            {
                char *label = page->rows[g_race_settings_row_index].label;
                drawSpacedTextCentered(tp, label, 176, 236, shadow);
            }
        }
        loader = ((struct Menu *)menu)->loader;
        if (loader[10] != 0) {
            drawEngineGraphCurve(&g_race_settings_text_widget, draw, race_settings_get_preview_primary_curve(loader, 0), 0, 48);
            drawEngineGraphCurve(&g_race_settings_text_widget, draw, race_settings_get_preview_secondary_curve((unsigned int)loader, 0), 1, 48);
        }
        if (((struct Menu *)menu)->mode == 2) {
            int idx = list[3] + 1;
            if ((loader + idx)[10] != 0) {
                drawEngineGraphCurve(&g_race_settings_text_widget, draw, race_settings_get_preview_primary_curve(loader, idx), 0, 128);
                drawEngineGraphCurve(&g_race_settings_text_widget, draw, race_settings_get_preview_secondary_curve((unsigned int)loader, idx), 1, 128);
                race_settings_copy_preview_specs((unsigned int)loader, (struct InputStream *)&spec, idx);
                applyFontStyle(&tp->font, &g_race_font_small);
                tp->color = menu_interpolate_color((unsigned char *)&g_race_settings_color_black, (unsigned char *)&g_race_settings_color_dark_teal_a, (list[18] << 7) / list[10], 128);
                crt_sprintf_gtos_alias(buf1, g_race_settings_spec_formats, spec.a, spec.b);
                drawTextWithFixedWidthDigits(tp, buf1, 120, 390, shadow, -1, 0);
                crt_sprintf_gtos_alias(buf1, g_race_settings_spec_formats + SECOND_FORMAT, (unsigned short)(spec.c / 10), (unsigned short)(spec.c % 10), spec.d);
                drawTextWithFixedWidthDigits(tp, buf1, 120, 410, shadow, -1, 0);
            }
        }
    }
    drawEngineGraphAxes(&g_race_settings_text_widget, draw);
    first = index - 1;
    b = (((struct Menu *)menu)->slide << 7) / (RACE_FADE_FRAMES / 2);
    if (b < 0)
        b = -b;
    a = 128 - b;
    {
        short *panel = ((struct Menu *)menu)->panel;
        int c1, c2;
        fade = menu_get_gauge_transition_level(panel);
        *(int *)(((struct Menu *)menu)->panel + 4) = menu_interpolate_color((unsigned char *)((struct Menu *)menu)->colors, (unsigned char *)(((struct Menu *)menu)->colors + 1), a, 128);
        c1 = (panel[12] >= 0);
        c2 = (panel[12] < -1);
        if (c1 | c2) {
            full = menu_get_gauge_transition_level(panel);
            a = (full * a) >> 7;
            b = (full * b) >> 7;
            if (((struct Menu *)menu)->slide < 0) {
                incoming = index + 3;
                outgoing = first;
                count++;
            }
            if (((struct Menu *)menu)->slide > 0) {
                first = index - 2;
                outgoing = index + 2;
                incoming = first;
                count++;
                y -= 60;
            }
            count += first;
            i = first;
            while (1) {
                if (i >= count)
                    break;
                if ((i >= 0) & (i < ((struct Menu *)menu)->cat_count)) {
                    struct Page *p;
                    struct Icon *icon;
                    int ox;
                    unsigned int *sprite;
                    level = full;
                    p = race_settings_get_category_page(i);
                    icon = &g_race_menu_icons[p->icon];
                    if (i == outgoing)
                        level = a;
                    if (i == incoming)
                        level = b;
                    if (i != ((struct Menu *)menu)->cat_sel)
                        level >>= 2;
                    sprite = (unsigned int *)ot_alloc_sprite(draw + 4, level | (level << 8) | (level << 16));
                    ox = (icon->extent.dim.w >> 1) - 42;
                    sprite[0] = (x - ox) + ((y - (icon->extent.dim.h >> 1)) << 16);
                    sprite[1] = icon->uv;
                    sprite[2] = icon->extent.size;
                    gpu_alloc_draw_mode((void *)(draw + 4), icon->page | 32);
                }
                y += 60;
                i++;
            }
            {
                int mode = ((struct Menu *)menu)->mode;
                if (mode < 2) {
                    if (mode >= 0 && g_race_settings_menu_active) {
                        KeyText *tp2 = &text;
                        tp2->flags = (tp2->flags & ~0x600000) | 0x200000;
                        applyFontStyle(&tp2->font, &g_race_font_medium);
                        tp2->color = 0x2503c28;
                        menu_draw_fading_horizontal_arrow(&arrow, draw, 329 - drawSpacedTextRightAligned(tp2, g_race_settings_left_arrow_text, 332, 104, 0), 95, -5, 10, ((struct Menu *)menu)->blink1);
                    }
                }
            }
            y = ((struct Menu *)menu)->y;
            brightness = fade * 96 / 128;
            applyFontStyle(&text.font, &g_race_font_body);
            {
                KeyText *tp3 = &text;
                char *title;
                int tx, ty;
                tp3->color = brightness | (brightness << 8) | (brightness << 16) | 0x2000000;
                tp3->flags = (tp3->flags & ~0x600000) | 0x200000;
                title = page->title;
                tx = x + 68;
                ty = y + 30;
                drawSpacedText(tp3, title, tx, ty, 1);
            }
            if (!g_race_block_base && g_race_settings_menu_active) {
                unsigned int desc_ot = draw + 4;
                unsigned char *desc = page->desc;
                int dx = x + 68;
                int desc_y = y + 38;
                race_draw_double_byte_text(desc_ot, desc, dx, desc_y, brightness, g_race_settings_color_gray, 0);
            }
            ot = (unsigned long *)draw + 1;
            rect = (struct MapRect *)menu_alloc_clip(ot, 0);
            rect->x = x + 26;
            rect->y = ((struct Menu *)menu)->y + 4;
            rect->w = 32;
            rect->h = 56;
            gpu_alloc_draw_mode(ot, 512);
            menu_draw_transition_gauge(((struct Menu *)menu)->panel, ot, x, ((struct Menu *)menu)->y);
            gpu_alloc_draw_mode(ot, 512);
            selected = -1;
            timer = ((struct Menu *)menu)->blink2;
            switch (((struct Menu *)menu)->mode) {
            case 0:
                if (index > 0)
                    menu_draw_fading_vertical_arrow(&vertical, draw, ((struct Menu *)menu)->x + 42, ((struct Menu *)menu)->y + 2, 6, -10, ((struct Menu *)menu)->blink1);
                if (index < ((struct Menu *)menu)->cat_count - 1)
                    menu_draw_fading_vertical_arrow(&vertical, draw, ((struct Menu *)menu)->x + 42, ((struct Menu *)menu)->y + 62, 6, 10, ((struct Menu *)menu)->blink1);
                break;
            case 1:
                selected = ((struct Menu *)menu)->item_sel;
                if (g_race_settings_menu_active) {
                    if (!g_race_block_base)
                        race_draw_double_byte_text(draw, (unsigned char *)g_race_settings_selection_description, 176, 420, 128, 0x278643c, 1);
                    else {
                        applyFontStyle(&text.font, &g_race_font_body);
                        {
                            KeyText *tp4 = &text;
                            tp4->color = 0x278500a;
                            drawSpacedTextCentered(tp4, g_race_settings_selection_description, 176, 444, 1);
                        }
                    }
                }
                break;
            case 2:
                {
                    unsigned char *base = &g_race_block_base;
                    unsigned char *setup = base + RACE_SETUP_OFFSET;
                    int limit = *(short *)(setup + 1414);
                    short *list2;
                    if (limit > 0) {
                        unsigned int col;
                        crt_sprintf_gtos_alias(buf2, g_race_settings_power_limit_format, GT2_PS_TO_DISPLAY_POWER(limit));
                        applyFontStyle(&text.font, &g_race_font_medium);
                        col = menu_interpolate_color((unsigned char *)&g_race_settings_color_black, (unsigned char *)&g_race_settings_color_dark_teal_b, fade, 128);
                        {
                            KeyText *tp5 = &text;
                            tp5->color = col;
                            drawTextWithFixedWidthDigitsRightAligned(tp5, buf2, 320, 202, 1, -3, 0);
                        }
                    }
                    list2 = (short *)g_race_settings_menu_layout;
                    {
                        int ratio = (list2[18] << 7) / list2[10];
                        selected = ((struct Menu *)menu)->item_sel;
                        fade -= ratio * 100 / 128;
                    }
                }
                timer = RACE_FADE_FRAMES * 2 / 3;
                break;
            }
            offset = 0xc5394 + 3;
            race_settings_draw_rows(page, (void *)draw, selected, ((struct Menu *)menu)->x + 72, ((struct Menu *)menu)->y + 100, fade, timer, (int)(((unsigned long)&g_race_context + offset) & ~3));
        }
    }
}

/* Store the category description and refresh both descriptions in the glyph cache when the active menu uses double-byte text. */
static void race_setup_set_category_description(unsigned int description)
{
    unsigned char inactive;
    unsigned int font;
    unsigned int item_description;

    inactive = *(void * *)&g_race_setup_menu_active == 0;
    *(unsigned int *)&g_race_setup_category_description = description;
    if (!(inactive || *(unsigned char *)&g_race_block_base != 0)) {
        font = *(unsigned int *)&g_race_double_byte_font;
        resetTextureGlyphCache(font);
        texture_loader_rasterize_glyph_codes(font, description);
        item_description = *(unsigned int *)&g_race_setup_item_description;
        texture_loader_rasterize_glyph_codes(font, item_description);
    }
}

/* Store the item description and rebuild the active double-byte glyph cache in category-then-item order. */
static void race_setup_set_item_description(unsigned int description)
{
    unsigned char inactive;
    unsigned int font;
    unsigned int category_description;

    inactive = *(void * *)&g_race_setup_menu_active == 0;
    *(unsigned int *)&g_race_setup_item_description = description;
    if (!(inactive || *(unsigned char *)&g_race_block_base != 0)) {
        font = *(unsigned int *)&g_race_double_byte_font;
        resetTextureGlyphCache(font);
        category_description = *(unsigned int *)&g_race_setup_category_description;
        texture_loader_rasterize_glyph_codes(font, category_description);
        texture_loader_rasterize_glyph_codes(font, description);
    }
}

static const char g_race_setup_integer_format[] = "%d";

/* Draw the bounded value marker, gradient track and optional endpoint labels and one-based position. A negative timer disables highlighting. */
static unsigned int race_setup_draw_slider_bar(unsigned long *draw, short *range, int fade, int x, int y, int timer, int width, char *left, char *right, int number)
{
    unsigned storage[8], *text;
    union {
        char buf[16];
        struct { short x, y, w, h; unsigned dark, light; } box;
    } scratch;
    int span = range[2] - range[1];
    short *line;
    int align;

    initKeyText(storage, 6);
    text = storage;
    text[4] = (unsigned)draw;
    text[3] = (text[3] & 0xff9fffff) | 0x200000;
    applyFontStyle(text, &g_race_font_small);
    text[5] = menu_interpolate_color(&g_race_setup_color_black, &g_race_setup_color_brown, fade, 256);
    align = 1;
    if (left)
        drawSpacedTextCentered(text, left, x + 8, y + 4, align);
    if (right)
        drawSpacedTextCentered(text, right, x + width - 8, y + 4, align);
    if (number) {
        crt_sprintf_gtos_alias(scratch.buf, g_race_setup_integer_format, range[0] - range[1] + 1);
        applyFontStyle(text, &g_race_font_medium);
        text[5] = menu_interpolate_color(&g_race_setup_color_black, &g_race_setup_color_deep_blue, fade, 128);
        drawTextWithFixedWidthDigits(text, scratch.buf, x + width + 2, y + 19, 0, -3, 0);
    }
    if (span > 0) {
        int pos = x + width * (range[0] - range[1]) / span;
        short *rect = (short *)menu_alloc_clip(draw, menu_interpolate_color(&g_race_setup_color_black, &g_race_setup_color_pale_blue, fade, 128));
        rect[0] = pos - 2;
        rect[1] = y + 5;
        rect[2] = 4;
        rect[3] = 12;
    }
    {
        unsigned color;

        color = g_race_setup_color_charcoal;
        if (timer >= 0)
            color = g_race_setup_color_blue;
        scratch.box.x = x + 1;
        scratch.box.y = y + 9;
        scratch.box.w = width - 2;
        scratch.box.h = 5;
        scratch.box.dark = menu_interpolate_color(&g_race_setup_color_black, &color, fade, 256);
        scratch.box.light = menu_interpolate_color(&g_race_setup_color_black, &color, fade, 128);
        if (timer >= 0) {
            enum { highlightFrames = GT2_REPLAY_TIMER_TICKS };
            int shade = highlightFrames - timer;
            if (shade < 0)
                shade = 0;
            color = scratch.box.dark;
            scratch.box.dark = menu_interpolate_color(&color, &g_race_setup_color_light_gray, shade, highlightFrames);
            color = scratch.box.light;
            scratch.box.light = menu_interpolate_color(&color, &g_race_setup_color_light_gray, shade, highlightFrames);
        }
        drawOpaqueGradientRect(draw, &scratch.box);
    }
    line = (short *)gpu_alloc_flat_polyline5(draw, menu_interpolate_color(&g_race_setup_color_black, &g_race_setup_color_gray_80, fade, 128));
    line[2] = line[8] = line[10] = x;
    line[4] = line[6] = x + width - 1;
    line[3] = line[5] = line[11] = y + 8;
    line[7] = line[9] = y + 14;
    return gpu_alloc_draw_mode(draw, 544);
}

/* Format a signed setup value using the low format nibble: 03 select decimal places, while 4 represents increments of 0.05. */
static void race_setup_format_value(char *buf, int value, unsigned int format)
{
    if (value < 0) {
        value = -value;
        *buf++ = '-';
    }
    switch (format & 15) {
    case 0:
        crt_sprintf_gtos_alias(buf, g_race_setup_integer_format, value);
        break;
    case 1:
        crt_sprintf_gtos_alias(buf, "%d.%d", value / 10, value % 10);
        break;
    case 4:
        value *= 5;
    case 2:
        crt_sprintf_gtos_alias(buf, "%d.%02d", value / 100, value % 100);
        break;
    case 3:
        crt_sprintf_gtos_alias(buf, "%d.%03d", value / 1000, value % 1000);
        break;
    }
}

/* Mark the setup slider inactive by setting its state to -1. */
static void race_setup_disable_slider(struct RaceLateHookContext *slider)
{
    slider->field_12 = 0xffff;
}

/* Initialize a setup slider with its display parameters and a copy of the value range, clearing its state and animation timer. */
static void race_setup_init_slider(void *data, int a, int b, int type, void *range)
{
    struct RaceSetupValueRange { short value, min, max, extra; };
    struct RaceSetupSliderControl { int a, b; char type; struct RaceSetupValueRange range; short state, timer; } *s = data;
    s->state = s->timer = 0;
    s->a = a;
    s->b = b;
    s->type = type;
    s->range = *(struct RaceSetupValueRange *)range;
}

typedef struct {
    char pad[10];
    short value, min, max;
    short range_index;
    short state, timer;
} RaceSetupSlider;

/* Advance an enabled slider's timer and clamp input adjustments to its bounds. Play the adjustment sound only when the value changes. */
static void race_setup_update_slider(RaceSetupSlider *control, TailPadInput *input)
{
    int value, step, old;
    unsigned int buttons;

    if (control->state < 0)
        return;
    if (++control->timer > RACE_FADE_FRAMES * 5)
        control->timer = 0;
    if (input) {
        buttons = input->raw0;
        old = value = control->value;
        step = 0;
        if (buttons & 0x10)
            step--;
        if (buttons & 0x1000)
            step++;
        if (buttons & 0xc)
            step *= 10;
        buttons = input[0].buttons | input[1].buttons;
        if (buttons & 4)
            step--;
        if (buttons & 8)
            step++;
        if (step < 0) {
            value = step + old;
            if (value < control->min)
                value = control->min;
        } else if (step > 0) {
            value = step + old;
            if (value > control->max)
                value = control->max;
        }
        if (control->value != value) {
            control->value = value;
            play_menu_sfx(8);
        }
    }
}

/* Draw the slider's endpoint labels or formatted value and unit, highlighting the track only when active. */
static unsigned int race_setup_draw_slider(RaceSetupSlider *const item, unsigned long *draw, int x, int y, int active, int fade)
{
    struct RaceSetupSliderDisplay { char *name, *unit; signed char format; short range[4], state, timer; };
    struct MenuSliderTextContext { int font[3]; unsigned :21; unsigned flags:2; unsigned :9; void *draw; unsigned color; int pad; char mode; } storage, *text, *valueText;
    enum { RIGHT_LABEL = GT2_RESULT_RIGHT_LABEL_OFFSET };
    char buf[64];
    int number = 1;
    int timer;

    initKeyText(&storage, 6);
    text = &storage;
    text->draw = draw;
    applyFontStyle(text, &g_race_font_medium);
    text->flags = 1;
    switch (((struct RaceSetupSliderDisplay *)item)->format & 15) {
    case 5:
        text->color = menu_interpolate_color(&g_race_setup_color_black, &g_race_setup_color_brown, fade, 128);
        drawSpacedTextCentered(text, g_race_setup_gear_slider_left_label, x + 8, y, 1);
        drawSpacedTextCentered(text, g_race_setup_gear_slider_left_label + RIGHT_LABEL, x + 120, y, 1);
        break;
    case 7:
        text->color = menu_interpolate_color(&g_race_setup_color_black, &g_race_setup_color_brown, fade, 128);
        drawSpacedTextCentered(text, g_race_setup_slider_endpoint_labels, x + 8, y, 1);
        drawSpacedTextCentered(text, g_race_setup_slider_endpoint_labels + 24, x + 120, y, 1);
        break;
    case 6:
        applyFontStyle(text, &g_race_font_small);
        text->color = menu_interpolate_color(&g_race_setup_color_black, &g_race_setup_color_brown, fade, 128);
        drawSpacedTextCentered(text, g_race_setup_slider_endpoint_labels, x + 4, y, 1);
        drawSpacedTextCentered(text, g_race_setup_slider_endpoint_labels + 24, x + 124, y, 1);
        applyFontStyle(text, &g_race_font_medium);
        text->color = menu_interpolate_color(&g_race_setup_color_black, &g_race_setup_color_slate_blue, fade, 128);
        drawSpacedTextCentered(text, ((struct RaceSetupSliderDisplay *)item)->name, x + 64, y, 1);
        break;
    default:
        number = 0;
        valueText = &storage;
        valueText->color = menu_interpolate_color(&g_race_setup_color_black, &g_race_setup_color_slate_blue, fade, 128);
        drawTextWithFixedWidthDigits(valueText, ((struct RaceSetupSliderDisplay *)item)->name, x, y, 1, -3, 0);
        race_setup_format_value(buf, ((struct RaceSetupSliderDisplay *)item)->range[0], ((struct RaceSetupSliderDisplay *)item)->format);
        valueText->color = menu_interpolate_color(&g_race_setup_color_black, &g_race_setup_color_gray_94, fade, 128);
        drawTextWithFixedWidthDigitsRightAligned(valueText, buf, x + 80, y, 1, -3, 0);
        valueText->color = menu_interpolate_color(&g_race_setup_color_black, &g_race_setup_color_brown, fade, 128);
        drawTextWithFixedWidthDigits(valueText, ((struct RaceSetupSliderDisplay *)item)->unit, x + 84, y, 0, -2, 0);
    }
    timer = -1;
    if (active)
        timer = ((struct RaceSetupSliderDisplay *)item)->timer;
    return race_setup_draw_slider_bar(draw, ((struct RaceSetupSliderDisplay *)item)->range, fade, x + 8, y, timer, 112, 0, 0, number);
}

struct RaceSettingItem {
    char pad[12];
    signed char index;
    unsigned char format;
};
const char g_race_setup_unitless_text[] = "";

/* Read the selected axle value for items 07 and 17, a ratio for 916, or a single setting for 2223. Item 5 uses a bias of 128. */
static void race_setup_format_item_value(struct RaceSettingItem *entry, unsigned char *data, char *buf, int use_front_value, int unused)
{
    struct RaceSetupRatioTable { char pad[60]; unsigned short values[9]; };
    int value = 0;

    switch (entry->index) {
    case 0:
        value = data[97];
        if (use_front_value)
            value = data[96];
        break;
    case 1:
        value = data[93];
        if (use_front_value)
            value = data[92];
        break;
    case 3:
        value = data[104];
        if (use_front_value)
            value = data[100];
        break;
    case 2:
        value = data[106];
        if (use_front_value)
            value = data[102];
        break;
    case 4:
        value = data[91];
        if (use_front_value)
            value = data[90];
        break;
    case 5:
        value = data[95] - 128;
        if (use_front_value)
            value = data[94] - 128;
        break;
    case 6:
        value = data[109];
        if (use_front_value)
            value = data[108];
        break;
    case 7:
        value = data[81];
        if (use_front_value)
            value = data[80];
        break;
    case 9: case 10: case 11: case 12:
    case 13: case 14: case 15: case 16:
        value = ((struct RaceSetupRatioTable *)data)->values[entry->index - 8];
        break;
    case 17:
        value = data[83];
        if (use_front_value)
            value = data[82];
        break;
    case 22:
        value = data[116];
        break;
    case 23:
        value = data[117];
        break;
    }
    race_setup_format_value(buf, value, entry->format);
}

int get_car_setting_values_and_bounds(void *, unsigned int, void *);
int is_suspension_last_byte_zero(void *);
/* Draw the setup label and its formatted values or bounded sliders. Items 1820 use paired tracks; items 2123 use single tracks. */
static void race_setup_draw_item_row(struct RaceSettingItem *const item, unsigned long *draw, int x, int y, int fade, int active)
{
    unsigned int storage[8], *text, *valueText;
    char buf[64];
    short range[4], ranges[4][4];
    int color;
    struct RaceEntries *race = &g_race_context;
    unsigned char *data = (unsigned char *)(((unsigned long)race + 0xc5397) & ~3);
    int show = 0, left = 0, right = 1, id = 10, other = 14;
    const int rangeX = x + 106;
    char *label;
    enum { RIGHT_LABEL = GT2_RESULT_RIGHT_LABEL_OFFSET };
    initKeyText(storage, 6);
    text = storage;
    text[4] = (unsigned int)draw;
    text[3] = (text[3] & ~0x600000) | 0x200000;
    applyFontStyle(text, &g_race_font_medium);
    color = g_race_setup_color_navy;
    if (active)
        color = g_race_setup_color_slate_blue;
    text[5] = menu_interpolate_color(&g_race_setup_color_black, &color, fade, 128);
    label = *(char **)item;
    drawTextWithFixedWidthDigits(text, label, x, y, 1, -3, 0);
    switch (((struct RaceSettingItem *)item)->index) {
    case 8:
        get_car_setting_values_and_bounds(data, 9, range);
        race_setup_draw_slider_bar(draw, range, fade, rangeX, y - 16, -1, 112, g_race_setup_gear_slider_left_label, g_race_setup_gear_slider_left_label + RIGHT_LABEL, 1);
        break;
    case 23:
        other = 15;
    case 22:
        if (get_car_setting_values_and_bounds(data, other, range) > 0)
            race_setup_draw_slider_bar(draw, range, fade, rangeX, y - 16, -1, 112, g_race_setup_slider_endpoint_labels, g_race_setup_slider_endpoint_labels + 24, 1);
        break;
    case 21:
        if (get_car_setting_values_and_bounds(data, 13, range) > 0)
            race_setup_draw_slider_bar(draw, range, fade, rangeX, y - 16, -1, 112, g_race_setup_slider_endpoint_labels, g_race_setup_slider_endpoint_labels + 24, 1);
        break;
    case 18:
        left = 0;
        right = 1;
        id = 10;
        show = 1;
    case 19:
        if (!show) {
            left = 2;
            right = 3;
            id = 11;
            show = 1;
        }
    case 20: {
        int i, count, first, second, pos;
        if (!show) {
            left = 4;
            right = 5;
            id = 12;
        }
        pos = 0;
        first = x + 106;
        second = x + 178;
        count = get_car_setting_values_and_bounds(data, id, ranges);
        for (i = 0; i < count; i++) {
            show = 0;
            if (ranges[i][3] == left) {
                show = 1;
                pos = first;
            }
            if (ranges[i][3] == right) {
                show = 1;
                pos = second;
            }
            if (show)
                race_setup_draw_slider_bar(draw, ranges[i], fade, pos, y - 16, -1, 52, g_race_setup_slider_endpoint_labels, g_race_setup_slider_endpoint_labels + 24, 1);
        }
        break;
    }
    case 0:
        show = is_suspension_last_byte_zero(data) == 1;
        if (!show)
            break;
    default:
        race_setup_format_item_value(item, data, buf, 1, 0);
        valueText = storage;
        valueText[5] = menu_interpolate_color(&g_race_setup_color_black, &g_race_setup_color_gray_94, fade, 128);
        drawTextWithFixedWidthDigitsRightAligned(valueText, buf, x + 120, y, 1, -3, 0);
        valueText[5] = menu_interpolate_color(&g_race_setup_color_black, &g_race_setup_color_brown, fade, 128);
        label = ((char **)item)[2];
        drawTextWithFixedWidthDigits(valueText, label, x + 122, y, 0, -2, 0);
        if (((struct RaceSettingItem *)item)->format & 128) {
            race_setup_format_item_value(item, data, buf, 0, 0);
            valueText[5] = menu_interpolate_color(&g_race_setup_color_black, &g_race_setup_color_gray_94, fade, 128);
            drawTextWithFixedWidthDigitsRightAligned(valueText, buf, x + 184, y, 1, -3, 0);
            valueText[5] = menu_interpolate_color(&g_race_setup_color_black, &g_race_setup_color_brown, fade, 128);
            label = ((char **)item)[2];
            drawTextWithFixedWidthDigits(valueText, label, x + 186, y, 0, -2, 0);
        }
    }
}

static int race_setup_count_category_items(char *entry)
{
    int i;
    i = 0;
    for (;;) {
        if (i < 16) {
            if (!*(void **)(16 + entry))
                return i;
            entry += 8;
            i++;
        }
        else
            return 16;
    }
}

/* Draw each setup item using its category enable flag, marking enabled rows with a colored bar. */
static void race_setup_draw_category_items(void *menu, void *draw, int selected, int x, int y, int fade, int timer, int settings_work, signed char *flags)
{
    extern unsigned int g_race_setup_banner_color_brown;
    struct Entry { void *item; short id; };
    struct RaceSetupCategory { int header[4]; struct Entry entries[16]; };
    int n = race_setup_count_category_items((char *)menu);
    int i;

    for (i = 0; ; i++) {
        int enabled;
        void *item;
        struct RaceIcon *icon;
        unsigned int *sprite;

        if (i >= n)
            break;
        enabled = *flags++;
        item = ((struct RaceSetupCategory *)menu)->entries[i].item;
        if (enabled > 0) {
            short *rect = (short *)menu_alloc_clip(draw, menu_interpolate_color(&g_race_setup_color_black, &g_race_setup_banner_color_brown, fade, 128));
            rect[0] = x - 8;
            rect[1] = y - 12;
            rect[2] = 4;
            rect[3] = 12;
        }
        race_setup_draw_item_row(item, draw, x, y, fade, enabled > 0);
        icon = &g_race_setup_banner_icon;
        if (i == selected) {
            unsigned int color;
            int t = (RACE_FADE_FRAMES * 2 / 3) - timer;
            if (t < 0)
                t = 0;
            color = menu_interpolate_color(&g_race_setup_color_black, (char *)menu + 8, fade, 384);
            color = menu_interpolate_color(&color, &g_race_setup_color_light_gray, t, RACE_FADE_FRAMES * 2 / 3);
            sprite = (unsigned int *)ot_alloc_sprite(draw, color);
            sprite[0] = x - 8 + ((y - 24) << 16);
            sprite[1] = icon->uv;
            sprite[2] = icon->size;
        } else {
            sprite = (unsigned int *)ot_alloc_sprite(
                draw,
                (enabled > 0 ? fade / 5 : fade / 6) |
                ((enabled > 0 ? fade / 5 : fade / 6) << 8) |
                ((enabled > 0 ? fade / 5 : fade / 6) << 16));
            sprite[0] = x - 8 + ((y - 24) << 16);
            sprite[1] = icon->uv;
            sprite[2] = icon->size;
        }
        gpu_alloc_draw_mode(draw, icon->page | 544);
        x += 4;
        y += 30;
    }
}

extern SetupLabel g_setup_lsd_initial_torque_label;
extern SetupLabel g_setup_lsd_acceleration_label;
extern SetupLabel g_setup_lsd_deceleration_label;
extern SetupLabel g_setup_ayc_label;
extern SetupLabel g_setup_asc_label;
extern SetupLabel g_setup_tcs_label;
extern SetupPage g_race_suspension_setup_split_dampers;
extern SetupPage g_race_suspension_setup_single_damper;
extern SetupPage g_race_brake_setup_page;
extern SetupPage g_race_downforce_setup_page;
extern SetupPage g_race_misc_setup_page;
extern SetupPage *g_race_gear_setup_by_count[];
extern SetupPage *g_race_auto_gear_setup_by_count[];
unsigned int has_fully_adjustable_suspension(unsigned int parts);
unsigned int has_brake_balance_controller(unsigned int parts);
unsigned int has_fully_adjustable_transmission(unsigned int parts);
unsigned int get_installed_gear_count(void *);
int has_adjustable_differential_settings(void *);
unsigned int has_type_five_differential(unsigned int parts);
unsigned int has_setting_14_controller(unsigned int parts);
unsigned int has_setting_15_controller(unsigned int parts);

/* Build the tuning page list from installed suspension, transmission, brake and differential options, and return its page count. */
static unsigned int race_build_active_setup_pages(void)
{
    struct Menu { int header[4]; struct { void *label; short id; } items[6]; };
    unsigned int offset = 0xc5394 + 3;
    void *work = (void *)(((unsigned long)&g_race_context + offset) & ~3);
    int index, count, n;

    index = get_installed_gear_count(work);
    ((void **)g_race_active_setup_pages)[0] = &g_race_suspension_setup_single_damper;
    if (has_fully_adjustable_suspension(work))
        ((void **)g_race_active_setup_pages)[0] = &g_race_suspension_setup_split_dampers;
    count = 1;
    if (has_brake_balance_controller(work))
        ((void **)g_race_active_setup_pages)[count++] = &g_race_brake_setup_page;
    ((void **)g_race_active_setup_pages)[count] = g_race_gear_setup_by_count[index];
    if (has_fully_adjustable_transmission(work))
        ((void **)g_race_active_setup_pages)[count] = g_race_auto_gear_setup_by_count[index];
    count++;
    ((void **)g_race_active_setup_pages)[count++] = &g_race_downforce_setup_page;

    n = 0;
    if (has_type_five_differential(work)) {
        ((struct Menu *)&g_race_misc_setup_page)->items[n].label = &g_setup_ayc_label;
        ((struct Menu *)&g_race_misc_setup_page)->items[n++].id = 13;
    } else if (has_adjustable_differential_settings(work)) {
        ((struct Menu *)&g_race_misc_setup_page)->items[0].label = &g_setup_lsd_initial_torque_label;
        ((struct Menu *)&g_race_misc_setup_page)->items[0].id = 10;
        ((struct Menu *)&g_race_misc_setup_page)->items[1].label = &g_setup_lsd_acceleration_label;
        ((struct Menu *)&g_race_misc_setup_page)->items[1].id = 11;
        ((struct Menu *)&g_race_misc_setup_page)->items[2].label = &g_setup_lsd_deceleration_label;
        ((struct Menu *)&g_race_misc_setup_page)->items[2].id = 12;
        n = 3;
    }
    if (has_setting_14_controller(work)) {
        ((struct Menu *)&g_race_misc_setup_page)->items[n].label = &g_setup_asc_label;
        ((struct Menu *)&g_race_misc_setup_page)->items[n++].id = 14;
    }
    if (has_setting_15_controller(work)) {
        ((struct Menu *)&g_race_misc_setup_page)->items[n].label = &g_setup_tcs_label;
        ((struct Menu *)&g_race_misc_setup_page)->items[n++].id = 15;
    }
    ((struct Menu *)&g_race_misc_setup_page)->items[n].label = 0;
    ((struct Menu *)&g_race_misc_setup_page)->items[n].id = -1;
    if (n > 0)
        ((void **)g_race_active_setup_pages)[count++] = &g_race_misc_setup_page;
    return count;
}

/* Event 0 does nothing; 3 updates sliders with input only for the selected row; 4 draws with transition fading; 6 resets unselected timers; 8 reports the row selectable. */
static int race_handle_setup_slider_event(int event, RaceSetupSliderEventContext *context, int index)
{
    struct Panel {
        char pad[164];
        struct { RaceSetupSlider control; short pad; } sliders[16];
    };
    struct List {
        short pad[3], selected;
        short gap[6], duration;
        short reserved[7], frame, state;
        int extra;
        struct Panel *panel;
    };
    struct Context {
        struct List *list;
        void *draw;
        TailPadInput *input;
        short x, y, alpha;
    };
    int result = 0;
    int x = ((struct Context *)context)->x;
    struct List *list = ((struct Context *)context)->list;
    void *draw = ((struct Context *)context)->draw;
    int y = ((struct Context *)context)->y;
    RaceSetupSlider *slider = &list->panel->sliders[index].control;
    TailPadInput *input = 0;

    switch (event) {
    case 0:
        break;
    case 8:
        result = 1;
        break;
    case 3:
        if (index == list->selected)
            input = ((struct Context *)context)->input;
        race_setup_update_slider(slider, input);
        break;
    case 6:
        if (list->selected != index)
            slider->timer = 0;
        break;
    case 4: {
        int opening = list->state >= 0;
        int closing = list->state < -1;
        if (opening | closing) {
            int fade = (list->frame << 7) / list->duration;
            int offset = fade;
            if (offset > 0) {
                offset -= 128;
                if (opening)
                    x -= offset;
                fade = (fade * ((struct Context *)context)->alpha) >> 7;
                race_setup_draw_slider(slider, draw, x, y, index == list->selected, fade);
            }
        }
        break;
    }
    }
    return result;
}

extern unsigned int g_race_setup_menu_layout[];
extern struct RaceResultsPanel g_race_setup_panel;
static void race_select_setup_category(char *state, int index);

/* Build the car's available setup pages, select the first category and initialize the slider list with every slider disabled. */
static void race_init_setup_menu(unsigned int menu, unsigned int origin_x, unsigned int origin_y)
{
    struct Panel { int data[6]; short index, pad; };
    unsigned int page_count;
    int i;
    int offset;

    g_race_setup_slider_count = 0;
    *(unsigned short *)&g_race_setup_category_index = 0;
    g_race_setup_row_index = 0;
    *(unsigned int *)&g_race_setup_menu_active = 1;
    *(unsigned int *)&g_race_setup_category_description = (unsigned int)&g_race_setup_unitless_text;
    *(unsigned int *)&g_race_setup_item_description = (unsigned int)&g_race_setup_unitless_text;
    page_count = race_build_active_setup_pages();
    *(unsigned short *)(void *)menu = origin_x;
    *(unsigned short *)(void *)(menu + 2) = origin_y;
    *(unsigned char *)(void *)(menu + 4) = 0;
    *(short *)(void *)(menu + 10) = -1;
    *(unsigned short *)(void *)(menu + 14) = 0;
    *(unsigned short *)(void *)(menu + 16) = 0;
    *(unsigned int *)(void *)(menu + 580) = 0;
    race_select_setup_category((char *)menu, 0);
    *(unsigned short *)(void *)(menu + 8) = page_count;
    for (i = 0, offset = 164; i < 16; i++, offset += 24) {
        race_setup_disable_slider(menu + offset);
    }
    initMenuList(&g_race_setup_menu_layout, race_handle_setup_slider_event, menu);
    g_race_setup_bar_layout[12] = -1;
    *(struct Panel *)(void *)(menu + 548) = *(struct Panel *)&g_race_setup_panel;
    *(short *)(void *)(menu + 572) = -1;
}

typedef struct {
    unsigned char before_active[10];
    unsigned short active;
    unsigned short slide;
    unsigned char pad_0xe[558];
    unsigned short panel_timer;
} RaceSetupOpenState;

/* Enable the setup menu and restart its panel transition without a category slide. */
static void race_open_setup_menu(RaceSetupOpenState *menu)
{
    menu->slide = 0;
    menu->panel_timer = 0;
    menu->active = 0;
}

typedef struct {
    unsigned char before_active[10];
    unsigned short active;
    unsigned char pad_0c[536];
    unsigned short panel_start;
    unsigned char pad_226[2];
    unsigned short panel_duration;
    unsigned char pad_0x22a[18];
    unsigned short panel_timer;
} RaceSetupCloseState;

/* Disable setup input and start the panel's reverse transition. */
static void race_close_setup_menu(RaceSetupCloseState *menu)
{
    unsigned short *state = &menu->panel_start;

    state[12] = ~state[2];
    *(short *)&menu->active = -1;
}

/* Refresh the selected category's setting values, bounds and description, reusing the result for repeated setting ID 8. */
static void race_select_setup_category(char *state, int index)
{
    struct Menu { int header[4]; struct { void *label; short id; } items[6]; } *menu;
    unsigned int offset = 0xc5394 + 3;
    void *work = (void *)(((unsigned long)&g_race_context + offset) & ~3);
    int cached = 0, value = 0, i;

    menu = ((struct Menu **)g_race_active_setup_pages)[index];
    *(int *)(state + 576) = *(int *)(state + 580);
    *(int *)(state + 580) = menu->header[2];
    state[5] = index;
    for (i = 0; i < race_setup_count_category_items((char *)menu); i++) {
        int key = menu->items[i].id;
        unsigned int id = key;
        if (key == 8) {
            if (!cached) {
                value = state[146 + i] = get_car_setting_values_and_bounds(work, id, state + 18);
                cached = 1;
            } else {
                state[146 + i] = value;
            }
        } else {
            state[146 + i] = get_car_setting_values_and_bounds(work, id, state + 18);
        }
    }
    race_setup_set_category_description(menu->header[1]);
}

typedef struct {
    unsigned char header[6];
    unsigned char selected_row;
    unsigned char reserved[9];
    unsigned short row_blink;
} RaceSetupItemSelectionState;

/* Select a setup row, restart its highlight and display its item description. */
static void race_select_setup_item(RaceSetupItemSelectionState *menu, unsigned int item_index)
{
    unsigned int slot;
    unsigned int item_offset;

    menu->selected_row = item_index;
    slot = (unsigned int)(int)*(short *)&g_race_setup_category_index;
    menu->row_blink = 0;
    item_offset = item_index << 3;
    slot = *(unsigned int *)(4 + (char *)*(void * *)((char *)*(void * *)(void *)((slot << 2) + (unsigned int)g_race_active_setup_pages) + item_offset + 16));
    race_setup_set_item_description(slot);
}

extern char *g_race_gear_names[];
extern char g_race_final_drive_label[], g_race_setup_front_label[];

/* Handles slider adjustments, category tabs, default resets, and live writeback
 * of suspension, gear-ratio, aero, and LSD tuning values. */
static int race_update_setup_menu(struct MenuState {
        short x, y;
        signed char mode;
        signed char cat_sel;
        signed char item_sel;
        signed char pad_7;
        short cat_count;
        short active;
        short slide;
        short blink1;
        short blink2;
        struct RaceSetupValueRange { short value, min, max, extra; } ranges[16];
        signed char avail[16];
        char pad_a2[2];
        char sliders[16 * 24];
        char panel[28];
    } *m, TailPadInput *input, int active)
{
    extern void reset_car_setting_to_defaults(void *, int);
    extern void apply_car_setting_values(void *, int, void *, int);
    struct RaceSetupItemDescriptor { char *name; char *desc; char *unit; signed char index; unsigned char format; };
    struct Entry { struct RaceSetupItemDescriptor *item; short id; };
    struct RaceSetupCategory { int header[4]; struct Entry entries[16]; };
    int ret = -1, sel, id, n;
    unsigned int offset = 0xc5394 + 3;
    void *work = (void *)(((unsigned long)&g_race_context + offset) & ~3);
    unsigned int btn;

    g_race_setup_menu_active = active;
    menu_advance_gauge_transition(m->panel);
    if (m->slide < 0)
        m->slide += 1;
    if (m->slide > 0)
        m->slide -= 1;
    if (++m->blink2 > RACE_FADE_FRAMES * 5)
        m->blink2 = 0;
    if (++m->blink1 > RACE_FADE_FRAMES * 15 / 4)
        m->blink1 = 0;
    menu_advance_gauge_transition(g_race_setup_bar_layout);
    if (m->active < 0) {
        handleMenuListInput(&g_race_setup_menu_layout, 0);
        return -1;
    }
    switch (m->mode) {
    case 0:
        handleMenuListInput(&g_race_setup_menu_layout, 0);
        if (input != 0) {
            btn = input->buttons;
            if (btn & 0x1000) {
                ret = -8;
                g_race_setup_menu_active = 0;
            } else if (btn & 0x500) {
                ret = -4;
                g_race_setup_menu_active = 0;
            } else if (btn & 0xa08) {
                int id = m->cat_sel;
                ret = -5;
                *(short *)&g_race_setup_category_index = id;
                m->mode = 1;
                race_select_setup_item((RaceSetupItemSelectionState *)m, 0);
            } else {
                int prev_sel;
                btn |= input[1].buttons;
                sel = m->cat_sel;
                prev_sel = sel;
                if (btn & 1) {
                    if (--sel < 0)
                        sel = 0;
                    if (sel != prev_sel)
                        m->slide = -RACE_FADE_FRAMES / 2;
                }
                if (btn & 2) {
                    if (++sel >= m->cat_count)
                        sel = m->cat_count - 1;
                    if (sel != m->cat_sel)
                        m->slide = RACE_FADE_FRAMES / 2;
                }
                if (sel != m->cat_sel) {
                    race_select_setup_category((char *)m, sel);
                    ret = -2;
                }
            }
        }
        break;
    case 1:
        handleMenuListInput(&g_race_setup_menu_layout, 0);
        if (input != 0) {
            btn = input->buttons;
            if (btn & 0x1000) {
                ret = -8;
                g_race_setup_menu_active = 0;
            } else if (btn & 0x504) {
                ret = -6;
                m->mode = 0;
            } else if (btn & 0x10000) {
                id = ((struct RaceSetupCategory **)g_race_active_setup_pages)[*(short *)&g_race_setup_category_index]->entries[m->item_sel].id;
                reset_car_setting_to_defaults(work, id);
            } else if (btn & 0xa00) {
                char *label = (char *)&g_race_setup_unitless_text;
                struct RaceSetupCategory *cat = ((struct RaceSetupCategory **)g_race_active_setup_pages)[*(short *)&g_race_setup_category_index];
                struct RaceSetupItemDescriptor *item = cat->entries[m->item_sel].item;
                int selected = 0;
                int count;
                id = cat->entries[m->item_sel].id;
                count = get_car_setting_values_and_bounds(work, id, m->ranges);
                ret = -7;
                if (count > 0) {
                    int i;
                    i = 0;
                    for (;;) {
                        if (i >= count)
                            goto ranges_done;
                        switch (id) {
                        case 8:
                            label = g_race_gear_names[i];
                            if (i == count - 1)
                                label = g_race_final_drive_label;
                            selected = m->item_sel;
                            break;
                        case 9:
                            label = (char *)&g_race_setup_unitless_text;
                            break;
                        case 10:
                        case 11:
                        case 12:
                            switch (m->ranges[i].extra) {
                            case 0:
                            case 2:
                            case 4:
                                label = g_race_setup_front_label;
                                break;
                            case 1:
                            case 3:
                            case 5:
                                label = g_race_setup_front_label + 10;
                                break;
                            }
                            break;
                        default:
                            label = g_race_setup_front_label;
                            if (i > 0)
                                label = g_race_setup_front_label + 10;
                            break;
                        }
                        race_setup_init_slider(m->sliders + i * 24, (int)label, (int)item->unit, item->format & 15, &m->ranges[i]);
                        i++;
                    }
ranges_done:
                    {
                        short *list = (short *)(void *)&g_race_setup_menu_layout;
                        ret = -5;
                        g_race_setup_slider_count = count;
                        m->mode = 2;
                        list[0] = count;
                        list[3] = selected;
                        startMenuListOpen(list);
                    }
                    g_race_setup_bar_layout[12] = 0;
                }
            } else {
                btn |= input[1].buttons;
                sel = m->item_sel;
                if (btn & 1) {
                    if (--sel < 0)
                        sel = 0;
                }
                n = race_setup_count_category_items((char *)((struct RaceSetupCategory **)g_race_active_setup_pages)[*(short *)&g_race_setup_category_index]);
                if (btn & 2) {
                    if (++sel >= n)
                        sel = n - 1;
                }
                if (sel != m->item_sel) {
                    race_select_setup_item((RaceSetupItemSelectionState *)m, sel);
                    ret = -2;
                }
            }
        }
        break;
    case 2:
        switch (handleMenuListInput(&g_race_setup_menu_layout, input)) {
        case -3:
            ret = -2;
            break;
        case -2:
            break;
        case -1:
            m->blink2 = 0;
            g_race_setup_bar_layout[12] = ~g_race_setup_bar_layout[2];
            startMenuListClose(&g_race_setup_menu_layout);
            m->mode = 1;
            ret = -6;
            break;
        default: {
            int i;
            int id = ((struct RaceSetupCategory **)g_race_active_setup_pages)[*(short *)&g_race_setup_category_index]->entries[m->item_sel].id;
            for (i = 0; i < (short)g_race_setup_slider_count; i++) {
                m->ranges[i] = *(struct RaceSetupValueRange *)(m->sliders + 10 + i * 24);
            }
            apply_car_setting_values(work, id, m->ranges, (short)g_race_setup_slider_count);
            m->blink2 = 0;
            g_race_setup_bar_layout[12] = ~g_race_setup_bar_layout[2];
            startMenuListClose(&g_race_setup_menu_layout);
            m->mode = 1;
            ret = -6;
            break;
        }
        }
        break;
    }
    return ret;
}

/* Draws the vehicle tuning screen with scrollable category headers, per-item
 * value sliders, range labels, and animated horizontal/vertical arrows. */
static void race_draw_setup_menu(unsigned int menu, unsigned int draw)
{
    struct Item {
        char *title;
        unsigned char *desc;
        int listState;
        char icon, reserved[3];
        struct { char **label; int value; } choices[1];
    };
    struct RaceSetupTextContext {
        unsigned int font[3];
        unsigned int flags;
        void *draw;
        unsigned int color;
        unsigned int pad[2];
    };
    extern int g_race_setup_color_gray_96, g_race_setup_color_gray_128;
    extern char g_race_setup_right_arrow_text[];
    struct Menu {
        short x, y;
        char mode, index, choice, pad;
        short count, unk, scroll, arrows, timer;
        char reserved[128];
        signed char flags[402];
        short panel[14];
        int colors[2];
    };
    struct RaceSetupTextContext text;
    char arrow, vertical;
    int index;
    int dy, y;
    struct Item **items;
    struct Item *item;
    int outgoing, incoming, x;
    int first, count, a, b, fade, full, i, level;
    int selected, timer;
    unsigned long *ot;
    struct MapRect *rect;
    short *list;
    unsigned int offset;
    struct RaceSetupTextContext *tp;

    index = ((struct Menu *)menu)->index;
    dy = ((struct Menu *)menu)->scroll * (60 / (RACE_FADE_FRAMES / 2)) - 28;
    y = ((struct Menu *)menu)->y + dy;
    items = (struct Item **)g_race_active_setup_pages;
    item = items[index];
    x = ((struct Menu *)menu)->x;
    initKeyText(&text, 6);
    tp = &text;
    tp->draw = (void *)draw;
    applyFontStyle(&tp->font, &g_race_font_medium);
    tp->flags = (tp->flags & ~0x600000) | 0x200000;
    outgoing = -1;
    incoming = -1;
    first = index - 1;
    count = 4;
    b = (((struct Menu *)menu)->scroll << 7) / (RACE_FADE_FRAMES / 2);
    if (b < 0)
        b = -b;
    a = 128 - b;
    {
        short *panel = ((struct Menu *)menu)->panel;
        int c1, c2;
        fade = menu_get_gauge_transition_level(panel);
        *(int *)(((struct Menu *)menu)->panel + 4) = menu_interpolate_color(((struct Menu *)menu)->colors, ((struct Menu *)menu)->colors + 1, a, 128);
        c1 = (panel[12] >= 0);
        c2 = (panel[12] < -1);
        if (c1 | c2) {
            full = menu_get_gauge_transition_level(panel);
            a = (full * a) >> 7;
            b = (full * b) >> 7;
            if (((struct Menu *)menu)->scroll < 0) {
                count++;
                outgoing = first;
                incoming = index + 3;
            }
            if (((struct Menu *)menu)->scroll > 0) {
                y -= 60;
                count++;
                first = index - 2;
                outgoing = index + 2;
                incoming = first;
            }
            count += first;
            i = first;
            while (1) {
                if (i >= count)
                    break;
                if ((i >= 0) & (i < ((struct Menu *)menu)->count)) {
                    struct Icon *icon = &g_race_menu_icons[items[i]->icon];
                    int c = full;
                    int ox;
                    unsigned int *sprite;
                    if (i == outgoing)
                        c = a;
                    if (i == incoming)
                        c = b;
                    if (i != ((struct Menu *)menu)->index)
                        c >>= 2;
                    sprite = (unsigned int *)ot_alloc_sprite(draw + 4, c | (c << 8) | (c << 16));
                    ox = (icon->extent.dim.w >> 1) - 42;
                    sprite[0] = (x - ox) + ((y - (icon->extent.dim.h >> 1)) << 16);
                    sprite[1] = icon->uv;
                    sprite[2] = icon->extent.size;
                    gpu_alloc_draw_mode(draw + 4, icon->page | 32);
                }
                y += 60;
                i++;
            }
            {
                int mode = ((struct Menu *)menu)->mode;
                if (mode < 2) {
                    if (mode >= 0 && g_race_setup_menu_active) {
                        struct RaceSetupTextContext *tp2 = &text;
                        tp2->flags = (tp2->flags & ~0x600000) | 0x200000;
                        applyFontStyle(&tp2->font, &g_race_font_medium);
                        tp2->color = 0x2503c28;
                        drawSpacedTextRightAligned(tp2, g_race_setup_right_arrow_text, 332, 104, 0);
                        menu_draw_fading_horizontal_arrow(&arrow, draw, 335, 95, 5, 10, ((struct Menu *)menu)->arrows);
                    }
                }
            }
            y = ((struct Menu *)menu)->y;
            level = fade * 96 / 128;
            applyFontStyle(&text.font, &g_race_font_body);
            {
                struct RaceSetupTextContext *tp3 = &text;
                char *title;
                int tx, ty;
                tp3->color = level | (level << 8) | (level << 16) | 0x2000000;
                tp3->flags = (tp3->flags & ~0x600000) | 0x200000;
                title = item->title;
                tx = x + 68;
                ty = y + 30;
                drawSpacedText(tp3, title, tx, ty, 1);
            }
            if (!g_race_block_base && g_race_setup_menu_active) {
                unsigned int desc_ot = draw + 4;
                unsigned char *desc = item->desc;
                int dx = x + 68;
                int desc_y = y + 38;
                race_draw_double_byte_text(desc_ot, desc, dx, desc_y, level, g_race_setup_color_gray_128, 0);
            }
            ot = (unsigned long *)draw + 1;
            rect = menu_alloc_clip(ot, 0);
            rect->x = x + 26;
            rect->y = y + 4;
            rect->w = 32;
            rect->h = 56;
            gpu_alloc_draw_mode(ot, 512);
            menu_draw_transition_gauge(((struct Menu *)menu)->panel, ot, x, y);
            gpu_alloc_draw_mode(ot, 512);
            list = (short *)&g_race_setup_menu_layout;
            draw_ui_list(list, (unsigned long *)draw);
            menu_draw_transition_gauge(g_race_setup_bar_layout, draw, 0, 190);
            gpu_alloc_draw_mode(draw, 544);
            if (g_race_setup_bar_layout[12] >= 0) {
                unsigned int col;
                applyFontStyle(&text.font, &g_race_font_body);
                col = menu_interpolate_color(&g_race_setup_color_black, &g_race_setup_color_gray_96, menu_get_gauge_transition_level(g_race_setup_bar_layout), 128);
                {
                    struct RaceSetupTextContext *tp4 = &text;
                    char *choice_label;
                    tp4->color = col;
                    choice_label = *item->choices[((struct Menu *)menu)->choice].label;
                    drawSpacedTextCentered(tp4, choice_label, 176, 216, 1);
                }
            }
            selected = -1;
            timer = ((struct Menu *)menu)->timer;
            switch (((struct Menu *)menu)->mode) {
            case 0:
                if (index > 0)
                    menu_draw_fading_vertical_arrow(&vertical, draw, ((struct Menu *)menu)->x + 42, y + 2, 6, -10, ((struct Menu *)menu)->arrows);
                if (index < ((struct Menu *)menu)->count - 1)
                    menu_draw_fading_vertical_arrow(&vertical, draw, ((struct Menu *)menu)->x + 42, y + 62, 6, 10, ((struct Menu *)menu)->arrows);
                break;
            case 1:
                selected = ((struct Menu *)menu)->choice;
                if (g_race_setup_menu_active) {
                    if (!g_race_block_base)
                        race_draw_double_byte_text(draw, (unsigned char *)g_race_setup_item_description, 176, 420, 128, 0x2808080, 1);
                    else {
                        applyFontStyle(&text.font, &g_race_font_body);
                        {
                            struct RaceSetupTextContext *tp5 = &text;
                            tp5->color = 0x2808080;
                            drawSpacedTextCentered(tp5, g_race_setup_item_description, 176, 444, 1);
                        }
                    }
                }
                break;
            case 2:
                {
                    int ratio = (list[18] << 7) / list[10];
                    selected = ((struct Menu *)menu)->choice;
                    fade -= ratio * 100 / 128;
                }
                timer = GT2_REPLAY_TIMER_TICKS;
                if (g_race_setup_menu_active) {
                    if (!g_race_block_base)
                        race_draw_double_byte_text(draw, (unsigned char *)g_race_setup_item_description, 176, 420, 128, 0x2808080, 1);
                    else {
                        applyFontStyle(&text.font, &g_race_font_body);
                        {
                            struct RaceSetupTextContext *tp6 = &text;
                            tp6->color = 0x2808080;
                            drawSpacedTextCentered(tp6, g_race_setup_item_description, 176, 444, 1);
                        }
                    }
                }
                break;
            }
            offset = 0xc5394 + 3;
            race_setup_draw_category_items(item, (void *)draw, selected, ((struct Menu *)menu)->x + 72, y + 100, fade, timer,
                ((unsigned long)&g_race_context + offset) & ~3, ((struct Menu *)menu)->flags);
        }
    }
}


/* Store the settings workspace base and return the first address following the menu workspace. */
unsigned int race_bind_settings_menu_workspace(unsigned int workspace)
{
    *(unsigned int *)&g_race_settings_menu_work_base = workspace;
    return workspace + 0x2cc4;
}

void build_selected_car_part_refs(void *, void *);
int buildCarSettingsTable(void *, void *);
extern void compute_car_performance_summary(void *settings, unsigned char *summary);
extern void copyTableValuesToRecord(struct TableRecord *record, const struct TableInput *in);

/* Rebuild the selected parts and settings record, then update the current race entry and the applicable car list's performance summary. */
static void race_commit_car_settings(void)
{
    struct Parts { short data[224]; };
    struct Input { int data[50]; struct Parts parts; } input;
    struct Summary { unsigned short a, b, c; unsigned char d; } summary;
    struct Record { int data[33]; };
    struct RaceCarSettingsWork { struct Record record; int rest[1497]; };
    struct Entry { int rowMode[2]; struct Record record; int gap[2]; unsigned short a, c, b; char tail[10]; };
    struct List { int count; struct Entry entries[100]; } *list;
    unsigned char *base = &g_race_block_base;
    unsigned char *setup = base + RACE_SETUP_OFFSET;
    struct Entry *current = (struct Entry *)(setup + 92);
    unsigned char *race = (unsigned char *)&g_race_context;
    struct RaceCarSettingsWork *work = (struct RaceCarSettingsWork *)(((unsigned long)race + 0xc5397) & ~3);
    struct Parts *parts = (struct Parts *)(base + 0x14fda);
    int index;
    struct Entry *entry;
    unsigned int flags, power;

    input.parts = *parts;
    build_selected_car_part_refs(work, &input);
    buildCarSettingsTable(&input, parts);
    copyTableValuesToRecord(work, &input);
    current->record = work->record;
     {
        unsigned char *data = &g_race_block_base;
        index = *(short *)(setup + 1412);
        list = (struct List *)(data + 31900);
        switch (*(short *)(setup + 1410)) {
        case 0:
            list = (struct List *)(data + 15476);
            break;
        case 1:
            break;
        default:
            goto done;
        }
    }
    compute_car_performance_summary(work, (unsigned char *)&summary);
    entry = &list->entries[index];
    entry->record = work->record;
    power = entry->b & 0xc000;
    power |= summary.b;
    entry->b = power;
    entry->c = summary.c;
    flags = entry->a & 0xe000;
    flags |= summary.a;
    entry->a = flags;
    entry->a = (entry->a & 0x1fff) | (summary.d << 13);
done:
    if (setup[10] == 1) {
        unsigned char *race = (unsigned char *)&g_race_context;
        unsigned char *base = &g_race_block_base;
        struct RaceCarSettingsWork *dest = (struct RaceCarSettingsWork *)(((unsigned long)base + 0x10bd8) & ~3);
        *dest = *(struct RaceCarSettingsWork *)(((unsigned long)race + 0xc5397) & ~3);
    }
}

extern RacePage g_race_setup_menu_page;
extern void replace_page__9QuickMenuP12BaseMenuPage(struct TailMenu *, struct BaseMenuPage *);
void race_init_settings_menu_page(void)
{
    (*(short **)(456 + (char *)g_race_tail_menu))[10] = GT2_FADE_FRAMES;
    race_settings_menu_init((short *)g_race_settings_menu_work_base, 0, 100);
    {
        unsigned char *context = (unsigned char *)&g_race_context;
        context[0x11d701] = 0;
    }
}

int race_update_settings_menu_page(int active)
{
    LateMenu *menu = late_menu();
    LatePageState *state = menu->state;
    TailPadInput *input = &menu->input;
    int result = 0;
    if (!active)
        input = 0;
    if (state->countdown > 0 && --state->countdown == 0)
        race_settings_begin_open((void *)g_race_settings_menu_work_base);
    switch (race_settings_update_menu((void *)g_race_settings_menu_work_base, input, active)) {
    case -2: play_menu_sfx(6); break;
    case -4:
        result = 2;
        race_commit_car_settings();
        race_settings_begin_close((void *)g_race_settings_menu_work_base);
        play_menu_sfx(4);
        break;
    case -8:
        replace_page__9QuickMenuP12BaseMenuPage(g_race_tail_menu, &g_race_setup_menu_page);
        result = 5;
        race_commit_car_settings();
        race_settings_begin_close((void *)g_race_settings_menu_work_base);
        play_menu_sfx(3);
        break;
    case -5: play_menu_sfx(1); break;
    case -6: play_menu_sfx(2); break;
    case -7: play_menu_sfx(0); break;
    case -1: break;
    }
    return result;
}

/* Draw the bound parts settings workspace on the menu's ordering-table layer. */
void race_draw_settings_menu_page(struct RaceLateHookContext *context, unsigned int unused, unsigned int draw_context, unsigned int draw_flags)
{
    unsigned int menu;
    unsigned int layer;

    menu = *(unsigned int *)&g_race_settings_menu_work_base;
    layer = context->field_08 + 16;
    race_settings_draw_menu(menu, layer, draw_context, draw_flags);
}

/* Initialize the setup page and defer opening its panel until the fade countdown expires. */
void race_init_setup_menu_page(void)
{
    late_menu()->state->countdown = RACE_FADE_FRAMES;
    race_init_setup_menu(g_race_settings_menu_work_base + 0x2a7c, 0, 100);
}

int race_update_setup_menu_page(int active)
{
    LateMenu *menu = late_menu();
    LatePageState *state = menu->state;
    TailPadInput *input = &menu->input;
    int result = 0;
    if (!active)
        input = 0;
    if (state->countdown > 0 && --state->countdown == 0)
        race_open_setup_menu((void *)(g_race_settings_menu_work_base + 0x2a7c));
    switch (race_update_setup_menu((void *)(g_race_settings_menu_work_base + 0x2a7c), input, active)) {
    case -2: play_menu_sfx(6); break;
    case -4:
        result = 2;
        race_commit_car_settings();
        race_close_setup_menu((void *)(g_race_settings_menu_work_base + 0x2a7c));
        play_menu_sfx(4);
        break;
    case -8:
        replace_page__9QuickMenuP12BaseMenuPage(g_race_tail_menu, &g_race_settings_menu_page);
        result = 6;
        race_commit_car_settings();
        race_close_setup_menu((void *)(g_race_settings_menu_work_base + 0x2a7c));
        play_menu_sfx(3);
        break;
    case -5: play_menu_sfx(1); break;
    case -6: play_menu_sfx(2); break;
    case -7: play_menu_sfx(0); break;
    case -1: break;
    }
    return result;
}

void race_draw_setup_menu_page(struct RaceLateHookContext *context, unsigned int unused, unsigned int unused_flags)
{
    unsigned int menu;
    unsigned int layer;

    menu = *(unsigned int *)&g_race_settings_menu_work_base + 0x2a7c;
    layer = context->field_08 + 16;
    race_draw_setup_menu(menu, layer);
}

static void race_init_settings_preview_loader(unsigned int loader, unsigned int previews)
{
    unsigned int cursor;
    int remaining;

    remaining = 9;
    cursor = loader + 9;
    *(unsigned char *)(void *)(8 + loader) = 0;
    *(unsigned char *)(void *)cursor = 0;
    *(unsigned int *)(void *)(loader + 4) = previews;
    do {
        *(unsigned char *)(void *)(cursor + 10) = 0;
        remaining -= 1;
        cursor -= 1;
    } while (remaining >= 0);
}

static void race_queue_settings_previews(void *arg, int count, unsigned value, void *data)
{
    struct RaceSettingsPreviewKey { char bytes[4]; };
    struct Entry { struct RaceSettingsPreviewKey key; char rowMode[1072]; };
    struct List { unsigned value; struct Entry *entries; unsigned char index, count, flags[1]; };
    struct RaceSettingsPreviewKey *keys = data;
    int i;

    ((struct List *)arg)->index = 0;
    ((struct List *)arg)->count = count + 1;
    ((struct List *)arg)->value = value;
    ((struct List *)arg)->flags[0] = 0;
    for (i = 0; i < count; ) {
        int next;
        ((struct List *)arg)->entries[i + 1].key = keys[i];
        next = i + 1;
        ((struct List *)arg)->flags[next] = 0;
        i = next;
    }
}

/* Reset preview loading state and invalidate all ten engine graph preview slots. */
static void race_clear_settings_previews(char *state)
{
    int i;

    state[9] = 0;
    i = 9;
    state += i;
    do {
        state[10] = 0;
        state--;
    } while (--i >= 0);
}

unsigned short compute_car_max_power(void *spec, unsigned short *dyno);
void ResamplePairedRpmCurves(int, void *, void *, void *, void *, void *);
void build_car_part_refs_with_override(void *, void *, int, int);

/* Process one queued dyno preview, using the installed parts for the first entry and an available part override for subsequent entries. */
static unsigned int race_step_settings_preview_loader(char *state)
{
    struct Entry {
        short id, variant;
        char data[654];
        unsigned short power;
        char curves[416];
    };
    int done = 0;
    int loaded = 0;
    int i = state[8];

    if (i < state[9]) {
        struct Entry *entry = &(*(struct Entry **)(4 + state))[i];
        if (i == 0) {
            build_selected_car_part_refs(*(unsigned int *)state, entry->data);
            loaded = 1;
        } else {
            int variant = entry->variant;
            int id = entry->id;
            if (get_car_part_group_value(*(unsigned int *)state, id, variant) >= 0) {
                build_car_part_refs_with_override(*(unsigned int *)state, entry->data, id, variant);
                loaded = 1;
            }
        }
        if (loaded) {
            buildCarSettingsTable(entry->data, entry->data + 196);
            compute_car_max_power(entry->data + 196, entry->data + 644);
            ResamplePairedRpmCurves(entry->power, entry->curves, entry->curves + 32,
                          entry->curves + 64, entry->curves + 96, entry->curves + 256);
            (state + i)[10] = 1;
        }
        if (++state[8] == state[9])
            done = 1;
    }
    return done;
}

static void race_get_settings_preview_maxima(unsigned int loader, RaceSettingsStatMaxima *maxima)
{
    int max_rpm = -1, max_power_ps = -1, max_torque = -1;
    int i = 0, count = *(char *)(9 + loader);
    int offset = 0;
    for (;;) {
        char *entry;
        unsigned short *stats;
        int value;
        if (i >= count)
            break;
        entry = *(char **)(loader + 4) + offset;
        stats = (unsigned short *)(entry + 648);
        if (*(char *)(loader + i + 10)) {
            value = *(short *)((char *)stats + (((unsigned int)stats[5] - 1) << 1) + 12);
            if (max_rpm < value) max_rpm = value;
            value = stats[0];
            if (max_power_ps < value) max_power_ps = value;
            value = stats[2];
            if (max_torque < value) max_torque = value;
        }
        offset += 1076;
        i++;
    }
    maxima->max_rpm = max_rpm;
    maxima->max_power_ps = max_power_ps;
    maxima->max_torque = max_torque;
}

/* Returns the first engine graph series for a loaded preview, or null if unavailable. */
static char *race_settings_get_preview_primary_curve(char *state, int index)
{
    char *result = 0;

    if ((state + index)[10])
        result = *(char **)(4 + state) + index * 1076 + 756;
    return result;
}

/* Returns the second engine graph series address for a loaded preview, or zero if unavailable. */
static unsigned int race_settings_get_preview_secondary_curve(unsigned int loader, unsigned int index)
{
    unsigned int result = 0;

    if (*(signed char *)(loader + index + 10))
        result = *(unsigned int *)(4 + loader) + index * 1076 + 916;
    return result;
}

static void race_settings_copy_preview_specs(unsigned int loader, struct InputStream *stats, unsigned int index)
{
    unsigned char unavailable;
    unsigned int preview_base;
    unsigned int entry_offset;
    unsigned short power_ps;
    unsigned short power_rpm;
    unsigned short torque;
    unsigned short torque_rpm;

    unavailable = *(signed char *)(void *)(loader + (index + 10)) == 0;
    if (!unavailable) {
        preview_base = loader + 4;
        entry_offset = index * 1076;
        power_ps = *(unsigned short *)(void *)(entry_offset + *(unsigned int *)(void *)preview_base + 648);
        stats->ended = power_ps;
        power_rpm = *(unsigned short *)(void *)(entry_offset + *(unsigned int *)(void *)preview_base + 650);
        stats->offset = power_rpm;
        torque = *(unsigned short *)(void *)(entry_offset + *(unsigned int *)(void *)preview_base + 652);
        stats->size = torque;
        torque_rpm = *(unsigned short *)(void *)(entry_offset + *(unsigned int *)(void *)preview_base + 654);
        stats->capacity = torque_rpm;
    }
}

/* Return the preview's power in PS, or UINT_MAX if the requested preview is not ready. */
static unsigned int race_settings_get_preview_power_ps(unsigned int loader, unsigned int index)
{
    unsigned char unavailable;
    unsigned int power_ps;

    unavailable = *(signed char *)(void *)(loader + index + 10) == 0;
    if (unavailable) {
        return 0xffffffff;
    }
    power_ps = *(unsigned short *)(void *)(648 + index * 1076 + *(unsigned int *)(void *)(loader + 4));
    return power_ps;
}
