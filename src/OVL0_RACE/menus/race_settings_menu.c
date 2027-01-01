#include "race_settings_split_internal.h"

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


/* Store the category description and refresh both description strings in the active double-byte glyph cache. */
void race_settings_set_category_description(int description)
{
    int obj;

    g_race_settings_category_description = description;
    if (g_race_settings_menu_active == 0 || g_race_block_base[0] != 0)
        return;
    obj = g_race_double_byte_font;
    resetTextureGlyphCache(obj);
    texture_loader_rasterize_glyph_codes(obj, description);
    texture_loader_rasterize_glyph_codes(obj, g_race_settings_selection_description);
}

/* Store the selected item description and refresh both description strings in the active double-byte glyph cache. */
void race_settings_set_item_description(int description)
{
    int obj;

    g_race_settings_selection_description = description;
    if (g_race_settings_menu_active == 0 || g_race_block_base[0] != 0)
        return;
    obj = g_race_double_byte_font;
    resetTextureGlyphCache(obj);
    texture_loader_rasterize_glyph_codes(obj, g_race_settings_category_description);
    texture_loader_rasterize_glyph_codes(obj, description);
}

/* Applies the selected variant to its part group and returns the selection result. */
void race_apply_settings_part_choice(int part_group, unsigned int variant, unsigned int parts)
{
    apply_car_part_selection((CarSource *)parts, part_group, variant);
}

/* Count consecutive labeled settings rows, stopping at the first empty slot or eight rows. */
int race_settings_count_rows(const SettingsPage *page)
{
    int i;

    for (i = 0; i < 8; i++) {
        if (page->items[i].label == 0)
            return i;
    }
    return 8;
}

/* Count the selected row's part choices up to the null label terminator. */
int race_settings_count_choices(const SettingsPage *page, int row)
{
    int n = 0;
    RaceSettingsPartChoice *p = (RaceSettingsPartChoice *)page->items[row].choices;

    for (;;) {
        if (p->label == 0)
            return n;
        p++;
        n++;
    }
}

/* Draw the category's labeled rows and installed part choices, fading the selected banner according to its highlight timer. */
void race_settings_draw_rows(RaceSettingsPage *menu, unsigned long *draw, int selected, int x, int y, int fade, int timer, int settings)
{
    enum { HIGHLIGHT_FRAMES = GT2_REPLAY_TIMER_TICKS };
    KeyText buf, *text;
    unsigned int color;
    int n = race_settings_count_rows((const SettingsPage *)menu);
    int i, shade;

    initKeyText(&buf, 6);
    {
        KeyText *p = &buf;
        p->flags = (p->flags & ~0x600000) | 0x200000;
        p->orderingTable = draw;
    }
    i = 0;
    while (1) {
        RaceSettingsPartChoice *choices;
        int choice, dy;
        unsigned int *sprite;
        typeof(g_race_settings_banner_icon) *tile;
        unsigned int ink;
        char *label;

        if (i >= n)
            break;
        choices = ((RaceSettingsPage *)menu)->rows[i].choices;
        choice = (&((RaceCarSettingsWork *)settings)->selected_parts[0])[((RaceSettingsPage *)menu)->rows[i].id];
        dy = 0;
        color = 0x278500a;
        if ((((RaceSettingsPage *)menu)->rows[i].flags >> 6) & 1) {
            color = 0x20c3060;
            dy = 8;
        }

        applyFontStyle(&buf.font, (Vec3 *)&g_race_font_medium);
        ink = menu_interpolate_color((unsigned char *)&g_race_settings_banner_color_black, (unsigned char *)&color, fade, 128);
        text = &buf;
        text->color = ink;
        label = ((RaceSettingsPage *)menu)->rows[i].label;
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
SettingsPage *race_settings_get_category_page(int category)
{
    unsigned int offset = 0xc5394 + 3;
    unsigned char *work = (unsigned char *)(((unsigned long)&g_race_context + offset) & ~3);
    if (has_turbo_upgrade_entries(work)) {
        if (has_suspension_upgrade_entries(work))
            return g_race_all_settings_pages[category];
        else
            return g_race_settings_pages_without_na_tuning[category];
    } else
        return g_race_settings_pages_without_turbo[category];
}

/* Return the category count for the current car's turbo upgrade availability. */
unsigned int race_settings_get_category_count(void)
{
    unsigned int offset = 0xc5394 + 3;
    unsigned char *work = (unsigned char *)(((unsigned long)&g_race_context + offset) & ~3);

    return has_turbo_upgrade_entries(work) ? 8 : 7;
}


/* Handles part-list queries and row rendering for the pre-race settings menu,
 * showing ownership badges, power-limit compliance, and selection highlights. */
int race_settings_choice_list_callback(int command, void *context, int index)
{
    KeyText text;
    unsigned int page_color;
    unsigned int fill_color;
    unsigned int text_color;
    int ret;
    unsigned int offset;
    unsigned char *work;
    RaceMenuListState *menu;
    RaceSettingsMenuState *extra;
    RaceSettingsPage *page;
    int x;
    RaceSettingsPartChoice *choice;
    int y;
    unsigned long *draw;

    ret = 0;
    offset = 0xc5394 + 3;
    work = (unsigned char *)(((unsigned long)&g_race_context + offset) & ~3);
    menu = ((RaceMenuListEvent *)context)->state;
    extra = menu->arg;
    page = (RaceSettingsPage *)race_settings_get_category_page(g_race_settings_category_index);
    page_color = page->color;
    x = ((RaceMenuListEvent *)context)->x - 48;
    choice = &page->rows[g_race_settings_row_index].choices[index];
    y = ((RaceMenuListEvent *)context)->y + 8;
    draw = ((RaceMenuListEvent *)context)->ot;
    initKeyText(&text, 6);
    {
        KeyText *tp = &text;
        tp->flags = (tp->flags & ~0x600000) | 0x200000;
        tp->orderingTable = draw;
        applyFontStyle(&tp->font, (Vec3 *)&g_race_font_medium);
    }

    switch ((int)command) {
    case RACE_SETTINGS_COMMAND_ACCEPT:
        break;
    case RACE_SETTINGS_COMMAND_CATEGORY_PREV:
    case RACE_SETTINGS_COMMAND_CATEGORY_NEXT:
        race_settings_set_item_description((int)choice->desc);
        break;
    case RACE_SETTINGS_COMMAND_OPEN_SETUP:
        ret = 0;
        if (menu->focus < 0)
            break;
        {
            int id = page->rows[g_race_settings_row_index].id;
            int limit;
            int max;

            ret = (get_car_part_group_value(work, id, index) >= 0);
            if (index > 0) {
                unsigned char *base = g_race_block_base;
                struct RaceBlock *setup = (struct RaceBlock *)(base + RACE_SETUP_OFFSET);
                int slot = setup->garage_slots[0];
                int idx = setup->garage_slots[1];
                unsigned char *tbl = base + 31900;
                if (!slot)
                    tbl = base + 15476;

                {
                    int valid = GetCarPartOwnershipStatus(tbl + (idx * 164 + 4), choice->flag) == 1;
                    if (!valid)
                        ret = 0;
                }
            }
            max = ((struct RaceBlock *)get_race_setup_block())->grid_selection;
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
                if (((struct RaceBlock *)get_race_setup_block())->flags & 1) {
                    if (index == 7)
                        ret = 0;
                } else {
                    if (index != 7)
                        ret = 0;
                }
            }
        }
        break;
    case RACE_SETTINGS_COMMAND_CANCEL:
        if (menu->focus >= 0 && index == menu->cursor && g_race_settings_menu_active != 0) {
            if (g_race_block_base[0] == 0) {
                unsigned char *desc = choice->desc;
                race_draw_double_byte_text((unsigned int)draw, desc, 176, 420,
                              (menu->fade << 7) / menu->fade_frames, g_race_settings_color_gray, 1);
            } else {
                applyFontStyle(&text.font, &g_race_font_body);
                {
                    unsigned int color = menu_interpolate_color((unsigned char *)&g_race_settings_color_black, (unsigned char *)&g_race_settings_color_dark_gray,
                                                       (menu->fade << 7) / menu->fade_frames, 128);
                    KeyText *tp = &text;
                    unsigned char *desc;
                    tp->color = color;
                    desc = choice->desc;
                    drawSpacedTextCentered(tp, (const char *)desc, 176, 444, 1);
                }
            }
        }
        applyFontStyle(&text.font, (Vec3 *)&g_race_font_medium);
        {
            int open = menu->focus >= 0;
            int closing = menu->focus < -1;
            if (open | closing) {
                int fade = (menu->fade << 7) / menu->fade_frames;
                if (fade > 0) {
                    int id = page->rows[g_race_settings_row_index].id;
                    int timer = ((short *)extra)[8];
                    int avail = (get_car_part_group_value(work, id, index) >= 0);
                    unsigned int border_color;
                    short *rect;
                    short *line;

                    text_color = g_race_settings_color_dark_gray;
                    if (menu->focus >= 0) {
                        int dx = fade - 128;
                        x -= dx;
                    }
                    if (((RaceMenuListEvent *)context)->row == 0) {
                        struct RaceIcon *icon = &g_race_setting_choice_icons[page->rows[g_race_settings_row_index].icon];
                        int base_y = menu->base_y;
                        unsigned int *sprite = (unsigned int *)ot_alloc_sprite(draw, fade | (fade << 8) | (fade << 16) | 0x02000000);

                        int pos = (base_y << 16) - 44;
                        sprite[0] = x + pos;
                        sprite[1] = icon->uv;
                        sprite[2] = icon->size;
                        gpu_alloc_draw_mode(draw, icon->page | 544);
                        line = (short *)gpu_alloc_flat_polyline5(draw, menu_interpolate_color((unsigned char *)&g_race_settings_color_black, (unsigned char *)&page_color, fade, 256));
                        line[2] = line[8] = line[10] = x - 45;
                        line[4] = line[6] = x - 6;
                        line[3] = line[5] = line[11] = base_y - 1;
                        line[7] = line[9] = base_y + 66;
                        gpu_alloc_draw_mode(draw, 544);
                    }
                    fade = (fade * ((RaceMenuListEvent *)context)->bright) >> 7;
                    if (!((RaceMenuListEvent *)context)->enabled)
                        text_color = g_race_settings_color_brown;
                    if (!avail)
                        text_color = g_race_settings_color_dark_red;
                    fill_color = menu_interpolate_color((unsigned char *)&g_race_settings_color_black, (unsigned char *)&page_color, fade, 768);
                    border_color = menu_interpolate_color((unsigned char *)&g_race_settings_color_black, (unsigned char *)&page_color, fade, 384);
                    if (index == menu->cursor) {
                        int t = RACE_FADE_FRAMES * 2 - timer;
                        if (t < 0)
                            t = 0;
                        fill_color = menu_interpolate_color((unsigned char *)&g_race_settings_color_black, (unsigned char *)&page_color, fade, 384);
                        fill_color = menu_interpolate_color((unsigned char *)&fill_color, (unsigned char *)&g_race_settings_color_light_gray, t, RACE_FADE_FRAMES * 2);
                    }
                    {
                        unsigned int color = menu_interpolate_color((unsigned char *)&g_race_settings_color_black, (unsigned char *)&text_color, fade, 128);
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

static __inline__ void set_short_val(short *dst, int val)
{
    *dst = val;
}

/* Select a category, retaining the previous panel color for interpolation and updating the category description. */
void race_settings_select_category(int *menu, int index)
{
    int *page = race_settings_get_category_page(index);

    menu[12] = menu[13];
    menu[13] = page[2];
    ((char *)menu)[5] = index;
    race_settings_set_category_description(page[1]);
}

/* Select a parts row, restart its highlight timer and refresh the item description from the current category. */
void race_settings_select_row(RaceSettingsMenuState *menu, int index)
{
    char *page;

    menu->item_sel = index;
    menu->scroll_hint_timer = 0;
    page = race_settings_get_category_page(g_race_settings_category_index);
    race_settings_set_item_description(((RaceSettingsPage *)page)->rows[index].recordData);
}

static const char g_race_settings_empty_text[] = "";

/* Initialize the parts menu at the first category and row, then prepare the choice list, preview loader and engine graph. */
void race_settings_menu_init(short *menu, unsigned short kind, unsigned short value)
{
    RaceSettingsMenuState *state = (RaceSettingsMenuState *)menu;
    state->x = kind;
    g_race_settings_category_index = 0;
    g_race_settings_row_index = 0;
    g_race_settings_menu_active = 1;
    g_race_settings_selection_description = g_race_settings_category_description = (int)g_race_settings_empty_text;
    state->y = value;
    state->mode = RACE_SETTINGS_MODE_BROWSE;
    state->active = -1;
    state->arrow_blink_timer = 0;
    state->scroll_hint_timer = 0;
    state->colors[1] = 0;
    race_settings_select_category((int *)state, 0);
    race_settings_select_row(state, 0);
    state->cat_count = race_settings_get_category_count();
    *(__typeof__(g_race_settings_panel) *)state->panel = g_race_settings_panel;
    state->panel[12] = -1;
    initMenuList(g_race_settings_menu_layout, race_settings_choice_list_callback, state);
    g_race_settings_bar_layout[12] = -1;
    race_init_settings_preview_loader((unsigned int)state->loader, (unsigned int)(state->loader + 20));
    resetEngineGraphAnimation(&g_race_settings_text_widget);
}

/* Enable settings input and restart the panel transition with no category slide. */
void race_settings_begin_open(RaceSettingsMenuState *menu)
{
    menu->slide = 0;
    menu->panel[12] = 0;
    menu->active = 0;
}

/* Disable settings input and start the panel's reverse transition. */
void race_settings_begin_close(RaceSettingsMenuState *menu)
{
    unsigned short *p = (unsigned short *)menu->panel;

    p[12] = ~p[2];
    menu->active = -1;
}


/* Updates category switching, part selection, async dyno-curve preview loading,
 * and power/torque graph animations inside the pre-race parts menu. */
int race_settings_update_menu(RaceSettingsMenuState *menu, TailPadInput *input, int active)
{
    int ret = -1;
    unsigned int offset = 0xc5394 + 3;
    unsigned char *work = (unsigned char *)(((unsigned long)&g_race_context + offset) & ~3);
    unsigned int btn;
    int sel;

    g_race_settings_menu_active = active;
    if (race_step_settings_preview_loader(menu->loader)) {
        int stats[5];
        short *g;
        race_get_settings_preview_maxima((unsigned int)menu->loader, (RaceSettingsStatMaxima *)stats);
        g = (short *)&g_race_settings_text_widget;
        set_short_val(&g[16], stats[0]);
        set_short_val(&g[17], stats[1]);
        set_short_val(&g[18], stats[2]);
        startEngineGraphAnimation(g);
    }
    advanceEngineGraphAnimation(&g_race_settings_text_widget);
    menu_advance_gauge_transition(menu->panel);
    if (menu->slide < 0)
        menu->slide += 1;
    if (menu->slide > 0)
        menu->slide -= 1;
    if (++menu->scroll_hint_timer > RACE_FADE_FRAMES * 5)
        menu->scroll_hint_timer = 0;
    if (++menu->arrow_blink_timer > GT2_TITLE_BLINK_PERIOD)
        menu->arrow_blink_timer = 0;
    menu_advance_gauge_transition(g_race_settings_bar_layout);
    if (menu->active < 0) {
        handleMenuListInput(g_race_settings_menu_layout, 0);
        return -1;
    }
    switch (menu->mode) {
    case RACE_SETTINGS_MODE_BROWSE:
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
                set_short_val(&g_race_settings_category_index, menu->cat_sel);
                menu->mode = RACE_SETTINGS_MODE_EDIT;
                race_settings_select_row(menu, 0);
            } else {
                int old;
                sel = menu->cat_sel;
                btn |= input[1].buttons;
                old = sel;
                if (btn & 1) {
                    if (--sel < 0)
                        sel = 0;
                    if (sel != old)
                        menu->slide = -(RACE_FADE_FRAMES / 2);
                }
                if (btn & 2) {
                    if (++sel >= menu->cat_count)
                        sel = menu->cat_count - 1;
                    if (sel != menu->cat_sel)
                        menu->slide = RACE_FADE_FRAMES / 2;
                }
                if (sel != menu->cat_sel) {
                    race_settings_select_category((int *)menu, sel);
                    ret = -2;
                }
            }
        }
        break;
    case RACE_SETTINGS_MODE_EDIT:
        handleMenuListInput(g_race_settings_menu_layout, 0);
        if (input != 0) {
            btn = input->buttons;
            if (btn & 0x10) {
                ret = -8;
                g_race_settings_menu_active = 0;
            } else if (btn & 0x504) {
                ret = -6;
                menu->mode = RACE_SETTINGS_MODE_BROWSE;
            } else if (btn & 0xa00) {
                RaceSettingsPage *page;
                int id;
                int count;

                set_short_val(&g_race_settings_row_index, menu->item_sel);
                page = (RaceSettingsPage *)race_settings_get_category_page(g_race_settings_category_index);
                id = page->rows[g_race_settings_row_index].id;
                count = race_settings_count_choices((const SettingsPage *)page, g_race_settings_row_index);
                g_race_settings_power_preview_enabled = page->rows[g_race_settings_row_index].flags >> 7;
                if (((page->rows[g_race_settings_row_index].flags >> 6) ^ 1) & 1) {
                    unsigned int mode = ((struct RaceBlock *)get_race_setup_block())->flags >> 1;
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
                        ((RaceSettingsListHeader *)g_race_settings_menu_layout)->count = count;
                        set_short_val(&((RaceSettingsListHeader *)g_race_settings_menu_layout)->sel, *(id + ((RaceCarSettingsWork *)work)->selected_parts));
                    }
                    startMenuListOpen(g_race_settings_menu_layout);
                    if (g_race_settings_power_preview_enabled != 0) {
                        int i;
                        for (i = 0; i < count; i++) {
                            menu->keys[i].id = id;
                            menu->keys[i].idx = i;
                        }
                        race_queue_settings_previews(menu->loader, count, (unsigned int)work, menu->keys);
                    }
                    ret = -5;
                    menu->scroll_hint_timer = 0;
                    menu->mode = RACE_SETTINGS_MODE_CONFIRM;
                } else {
                    ret = -7;
                }
            } else {
                int n;
                sel = menu->item_sel;
                btn |= input[1].buttons;
                if (btn & 1) {
                    if (--sel < 0)
                        sel = 0;
                }
                n = race_settings_count_rows(race_settings_get_category_page(g_race_settings_category_index));
                if (btn & 2) {
                    if (++sel >= n)
                        sel = n - 1;
                }
                if (sel != menu->item_sel) {
                    race_settings_select_row(menu, sel);
                    ret = -2;
                }
            }
        }
        break;
    case RACE_SETTINGS_MODE_CONFIRM:
        {
            int choice = handleMenuListInput(g_race_settings_menu_layout, input);
            switch (choice) {
            case RACE_SETTINGS_CHOICE_PAGE_BACK:
                ret = -7;
                break;
            case RACE_SETTINGS_CHOICE_CANCEL:
                menu->scroll_hint_timer = 0;
                ret = -2;
                break;
            case RACE_SETTINGS_CHOICE_IDLE:
                break;
            case RACE_SETTINGS_CHOICE_ACCEPT:
                menu->scroll_hint_timer = 0;
                g_race_settings_bar_layout[12] = ~g_race_settings_bar_layout[2];
                startMenuListClose((struct UiAnimState *)g_race_settings_menu_layout);
                startEngineGraphFadeOut(&g_race_settings_text_widget);
                race_clear_settings_previews(menu->loader);
                menu->mode = RACE_SETTINGS_MODE_EDIT;
                race_settings_select_row(menu, menu->item_sel);
                ret = -6;
                break;
            default:
                {
                    RaceSettingsPage *page = (RaceSettingsPage *)race_settings_get_category_page(g_race_settings_category_index);
                    int id = page->rows[g_race_settings_row_index].id;
                    race_apply_settings_part_choice(id, choice, (unsigned int)work);
                    menu->scroll_hint_timer = 0;
                    g_race_settings_bar_layout[12] = ~g_race_settings_bar_layout[2];
                    startMenuListClose((struct UiAnimState *)g_race_settings_menu_layout);
                    startEngineGraphFadeOut(&g_race_settings_text_widget);
                    race_clear_settings_previews(menu->loader);
                    menu->mode = RACE_SETTINGS_MODE_EDIT;
                    race_settings_select_row(menu, menu->item_sel);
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


/* Renders the pre-race parts list, category tabs, dyno curve and axes, spec
 * readouts, and directional scroll arrows with transition fade blending. */
void race_settings_draw_menu(RaceSettingsMenuState * menu, unsigned int draw, unsigned int unused_context, unsigned int unused_flags)
{
    enum { SECOND_FORMAT = GT2_RESULT_SECOND_FORMAT_OFFSET };
    KeyText text;
    RaceSettingsPreviewSpecs spec;
    char buf1[64];
    char buf2[128];
    char arrow, vertical;
    int index;
    RaceSettingsPage *page;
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
    index = ((RaceSettingsMenuState *)menu)->cat_sel;
    incoming = -1;
    page = (RaceSettingsPage *)race_settings_get_category_page(index);
    dy = ((RaceSettingsMenuState *)menu)->slide * (60 / (RACE_FADE_FRAMES / 2)) - 28;
    y = ((RaceSettingsMenuState *)menu)->y + dy;
    x = ((RaceSettingsMenuState *)menu)->x;

    initKeyText(&text, 6);
    tp = &text;
    tp->flags = (tp->flags & ~0x600000) | 0x200000;
    tp->orderingTable = draw;
    menu_draw_transition_gauge(g_race_settings_bar_layout, (unsigned long *)draw, 0, 210);
    gpu_alloc_draw_mode((unsigned long *)draw, 544);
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
        loader = ((RaceSettingsMenuState *)menu)->loader;
        if (loader[10] != 0) {
            drawEngineGraphCurve(&g_race_settings_text_widget, draw, race_settings_get_preview_primary_curve(loader, 0), 0, 48);
            drawEngineGraphCurve(&g_race_settings_text_widget, draw, (short *)race_settings_get_preview_secondary_curve((unsigned int)loader, 0), 1, 48);
        }
        if (((RaceSettingsMenuState *)menu)->mode == 2) {
            int idx = list[3] + 1;
            if ((loader + idx)[10] != 0) {
                drawEngineGraphCurve(&g_race_settings_text_widget, draw, race_settings_get_preview_primary_curve(loader, idx), 0, 128);
                drawEngineGraphCurve(&g_race_settings_text_widget, draw, (short *)race_settings_get_preview_secondary_curve((unsigned int)loader, idx), 1, 128);
                race_settings_copy_preview_specs((unsigned int)loader, (struct InputStream *)&spec, idx);
                applyFontStyle(&tp->font, (Vec3 *)&g_race_font_small);
                tp->color = menu_interpolate_color((unsigned char *)&g_race_settings_color_black, (unsigned char *)&g_race_settings_color_dark_teal_a, (list[18] << 7) / list[10], 128);
                crt_sprintf_gtos_alias(buf1, g_race_settings_spec_formats, spec.a, spec.b);
                drawTextWithFixedWidthDigits(tp, buf1, 120, 390, shadow, -1, 0);
                crt_sprintf_gtos_alias(buf1, g_race_settings_spec_formats + SECOND_FORMAT, (unsigned short)(spec.c / 10), (unsigned short)(spec.c % 10), spec.d);
                drawTextWithFixedWidthDigits(tp, buf1, 120, 410, shadow, -1, 0);
            }
        }
    }
    drawEngineGraphAxes((struct KeyState *)&g_race_settings_text_widget, draw);
    first = index - 1;
    b = (((RaceSettingsMenuState *)menu)->slide << 7) / (RACE_FADE_FRAMES / 2);
    if (b < 0)
        b = -b;
    a = 128 - b;
    {
        short *panel = ((RaceSettingsMenuState *)menu)->panel;
        int c1, c2;
        fade = menu_get_gauge_transition_level(panel);
        ((RaceTransitionGauge *)((RaceSettingsMenuState *)menu)->panel)->left_color = menu_interpolate_color((unsigned char *)((RaceSettingsMenuState *)menu)->colors, (unsigned char *)(((RaceSettingsMenuState *)menu)->colors + 1), a, 128);
        c1 = (panel[12] >= 0);
        c2 = (panel[12] < -1);
        if (c1 | c2) {
            full = menu_get_gauge_transition_level(panel);
            a = (full * a) >> 7;
            b = (full * b) >> 7;
            if (((RaceSettingsMenuState *)menu)->slide < 0) {
                incoming = index + 3;
                outgoing = first;
                count++;
            }
            if (((RaceSettingsMenuState *)menu)->slide > 0) {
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
                if ((i >= 0) & (i < ((RaceSettingsMenuState *)menu)->cat_count)) {
                    RaceSettingsPage *p;
                    struct Icon *icon;
                    int ox;
                    unsigned int *sprite;
                    level = full;
                    p = (RaceSettingsPage *)race_settings_get_category_page(i);
                    icon = &g_race_menu_icons[p->icon];
                    if (i == outgoing)
                        level = a;
                    if (i == incoming)
                        level = b;
                    if (i != ((RaceSettingsMenuState *)menu)->cat_sel)
                        level >>= 2;
                    sprite = (unsigned int *)ot_alloc_sprite((unsigned long *)(draw + 4), level | (level << 8) | (level << 16));
                    ox = (icon->extent.dim.w >> 1) - 42;
                    sprite[0] = (x - ox) + ((y - (icon->extent.dim.h >> 1)) << 16);
                    sprite[1] = icon->uv;
                    sprite[2] = icon->extent.size;
                    gpu_alloc_draw_mode((unsigned long *)(draw + 4), icon->page | 32);
                }
                y += 60;
                i++;
            }
            {
                int mode = ((RaceSettingsMenuState *)menu)->mode;
                if (mode < 2) {
                    if (mode >= 0 && g_race_settings_menu_active) {
                        KeyText *tp2 = &text;
                        tp2->flags = (tp2->flags & ~0x600000) | 0x200000;
                        applyFontStyle(&tp2->font, (Vec3 *)&g_race_font_medium);
                        tp2->color = 0x2503c28;
                        menu_draw_fading_horizontal_arrow(&arrow, (unsigned long *)draw, 329 - drawSpacedTextRightAligned(tp2, g_race_settings_left_arrow_text, 332, 104, 0), 95, -5, 10, ((RaceSettingsMenuState *)menu)->arrow_blink_timer);
                    }
                }
            }
            y = ((RaceSettingsMenuState *)menu)->y;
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
            if (!g_race_block_base[0] && g_race_settings_menu_active) {
                unsigned int desc_ot = draw + 4;
                unsigned char *desc = page->desc;
                int dx = x + 68;
                int desc_y = y + 38;
                race_draw_double_byte_text(desc_ot, desc, dx, desc_y, brightness, g_race_settings_color_gray, 0);
            }
            ot = (unsigned long *)draw + 1;
            rect = (struct MapRect *)menu_alloc_clip(ot, 0);
            rect->x = x + 26;
            rect->y = ((RaceSettingsMenuState *)menu)->y + 4;
            rect->w = 32;
            rect->h = 56;
            gpu_alloc_draw_mode(ot, 512);
            menu_draw_transition_gauge(((RaceSettingsMenuState *)menu)->panel, ot, x, ((RaceSettingsMenuState *)menu)->y);
            gpu_alloc_draw_mode(ot, 512);
            selected = -1;
            timer = ((RaceSettingsMenuState *)menu)->scroll_hint_timer;
            switch (((RaceSettingsMenuState *)menu)->mode) {
            case RACE_SETTINGS_MODE_BROWSE:
                if (index > 0)
                    menu_draw_fading_vertical_arrow(&vertical, (unsigned long *)draw, ((RaceSettingsMenuState *)menu)->x + 42, ((RaceSettingsMenuState *)menu)->y + 2, 6, -10, ((RaceSettingsMenuState *)menu)->arrow_blink_timer);
                if (index < ((RaceSettingsMenuState *)menu)->cat_count - 1)
                    menu_draw_fading_vertical_arrow(&vertical, (unsigned long *)draw, ((RaceSettingsMenuState *)menu)->x + 42, ((RaceSettingsMenuState *)menu)->y + 62, 6, 10, ((RaceSettingsMenuState *)menu)->arrow_blink_timer);
                break;
            case RACE_SETTINGS_MODE_EDIT:
                selected = ((RaceSettingsMenuState *)menu)->item_sel;
                if (g_race_settings_menu_active) {
                    if (!g_race_block_base[0])
                        race_draw_double_byte_text(draw, (unsigned char *)g_race_settings_selection_description, 176, 420, 128, 0x278643c, 1);
                    else {
                        applyFontStyle(&text.font, &g_race_font_body);
                        {
                            KeyText *tp4 = &text;
                            tp4->color = 0x278500a;
                            drawSpacedTextCentered(tp4, (const char *)g_race_settings_selection_description, 176, 444, 1);
                        }
                    }
                }
                break;
            case RACE_SETTINGS_MODE_CONFIRM:
                {
                    unsigned char *base = g_race_block_base;
                    struct RaceBlock *setup = (struct RaceBlock *)(base + RACE_SETUP_OFFSET);
                    int limit = setup->grid_selection;
                    short *settings_layout;
                    if (limit > 0) {
                        unsigned int col;
                        crt_sprintf_gtos_alias(buf2, g_race_settings_power_limit_format, GT2_PS_TO_DISPLAY_POWER(limit));
                        applyFontStyle(&text.font, (Vec3 *)&g_race_font_medium);
                        col = menu_interpolate_color((unsigned char *)&g_race_settings_color_black, (unsigned char *)&g_race_settings_color_dark_teal_b, fade, 128);
                        {
                            KeyText *tp5 = &text;
                            tp5->color = col;
                            drawTextWithFixedWidthDigitsRightAligned(tp5, buf2, 320, 202, 1, -3, 0);
                        }
                    }
                    settings_layout = (short *)g_race_settings_menu_layout;
                    {
                        int ratio = (settings_layout[18] << 7) / settings_layout[10];
                        selected = ((RaceSettingsMenuState *)menu)->item_sel;
                        fade -= ratio * 100 / 128;
                    }
                }
                timer = RACE_FADE_FRAMES * 2 / 3;
                break;
            }
            offset = 0xc5394 + 3;
            race_settings_draw_rows(page, (void *)draw, selected, ((RaceSettingsMenuState *)menu)->x + 72, ((RaceSettingsMenuState *)menu)->y + 100, fade, timer, (int)(((unsigned long)&g_race_context + offset) & ~3));
        }
    }
}
