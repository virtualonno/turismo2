#include "../arcade_hooks_internal.h"
#include "gt2_crt.h"
#include "menu/key_box.h"
#include <string.h>
#include "menu/panel_sprite.h"
#include "arcade/arcade_record_flags.h"
#include "render/fade_tri.h"
#include "render/font_measure_ctx.h"
#include "menu/panel_band.h"

static void arcade_draw_panel_icon(struct PanelIcon *, unsigned long *);
static void arcade_update_panel_icon(struct PanelIcon *);
static void arcade_update_rating_row(struct ArcadePanelRow *);
static void arcade_update_car_spec_list(ArcadePanelList *);
struct FontMeasureCtx;
static int arcade_measure_caption_width(ArcadePanelListItem *, struct FontMeasureCtx *);
static void arcade_init_panel_icon(struct PanelIcon *, const struct ArcadePanelIconStyle *);
static void arcade_hide_panel_icon(unsigned short *);
static void arcade_start_panel_icon(struct PanelIcon *);
static void arcade_skip_panel_icon_intro(struct PanelIcon *);

static __inline__ int arcade_display_power(int power)
{
    return GT2_PS_TO_DISPLAY_POWER(power);
}

static __inline__ void set_panel_item_text_and_start_caption(ArcadePanelListItem *item, char *text)
{
    item->text = text;
    arcade_start_caption(item, -1);
}

struct PanelImage *g_arcade_car_icons_by_region[] = {
    g_arcade_car_icon_images, g_arcade_car_icon_images + 5, g_arcade_car_icon_images + 10, g_arcade_car_icon_images + 15,
    g_arcade_menu_icon_images + 55, g_arcade_menu_icon_images + 60, g_arcade_menu_icon_images + 65
};


static ArcadePanelStyle g_arcade_car_caption_style = {
    { 0x180, GT2_PANEL_TICKS(12), 24, GT2_PANEL_TICKS(60), GT2_PANEL_TICKS(40), 2, 64, 24 },
    &g_arcade_caption_font_table, 0xdedec0, 0xffffff
};
static short g_arcade_car_icon_style[] = { 12, GT2_PANEL_TICKS(60), GT2_PANEL_TICKS(12), -128, 24, 128 };
static struct ArcadeCarGraphStyle g_arcade_car_graph_style = {
    { 58, 120, -512, 11, 8000, 170, 300, 0 },
    { 0x0a5ad2, 0xdc640a, 0xbebebe }, &g_arcade_small_font_table
};
static ArcadePanelStyle ratingRowCaptionStyle = {
    { 0x101, GT2_PANEL_TICKS(8), 8, GT2_PANEL_TICKS(60), GT2_PANEL_TICKS(40), 1, 0x161, 11 },
    &g_arcade_small_font_table, 0xdedec0, 0xffffff
};
static ArcadePanelStyle carSpecLabelStyle = {
    { 0x101, GT2_PANEL_TICKS(16), 16, GT2_PANEL_TICKS(60), GT2_PANEL_TICKS(40), 0, 0x161, 11 },
    &g_arcade_small_font_table, 0xdcdcdc, 0xffffff
};
static ArcadePanelStyle carSpecValueStyle = {
    { 0x101, GT2_PANEL_TICKS(16), 16, GT2_PANEL_TICKS(60), GT2_PANEL_TICKS(40), 1, 0x61, 11 },
    &g_arcade_small_font_table, 0xb4a08c, 0xffffff
};
static ArcadePanelStyle g_arcade_prompt_title_style = {
    { 0x280, GT2_PANEL_TICKS(16), 32, GT2_PANEL_TICKS(60), GT2_PANEL_TICKS(20), 2, 72, 12 },
    0, 0x0c70e0, 0xffffff
};


struct PanelImage g_arcade_menu_icon_images[] = {
    { 0x3fd80000, 256, 85, 6 },
    { 0x3fd95500, 256, 85, 6 },
    { 0x3fdaaa00, 256, 85, 6 },
    { 0x3fdb0000, 256, 85, 7 },
    { 0x3fdc5500, 256, 85, 7 },
    { 0x3fddaa00, 256, 85, 7 },
    { 0x3fde0000, 256, 63, 8 },
    { 0x3fdf3f00, 256, 63, 8 },
    { 0x3fe07e00, 256, 63, 8 },
    { 0x3fe1bd00, 256, 63, 8 },
    { 0x3fe20000, 256, 63, 9 },
    { 0x3fe33f00, 256, 63, 9 },
    { 0x3fe47e00, 256, 63, 9 },
    { 0x3fe5bd00, 256, 63, 9 },
    { 0x3fe60000, 256, 63, 10 },
    { 0x3fe73f00, 256, 63, 10 },
    { 0x3fe87e00, 256, 63, 10 },
    { 0x3fe9bd00, 256, 48, 10 },
    { 0x3dac0000, 116, 42, 11 },
    { 0x3dad2a00, 164, 32, 11 },
    { 0x3dae0074, 92, 42, 11 },
    { 0x3daf2aa4, 80, 42, 11 },
    { 0x3db04a00, 164, 32, 11 },
    { 0x3db16a00, 124, 42, 11 },
    { 0x3db29400, 144, 32, 11 },
    { 0x3db36a7c, 128, 42, 11 },
    { 0x3db49490, 100, 42, 11 },
    { 0x3db5b400, 60, 42, 11 },
    { 0x3db6be3c, 144, 32, 11 },
    { 0x3db70000, 92, 42, 12 },
    { 0x3db8005c, 112, 42, 12 },
    { 0x3db9de00, 180, 24, 11 },
    { 0x3dba2a00, 92, 42, 12 },
    { 0x3dbb2a5c, 116, 42, 12 },
    { 0x3dec5400, 140, 32, 12 },
    { 0x3ded548c, 116, 42, 12 },
    { 0x3dee54a4, 64, 1, 11 },
    { 0x3def7e00, 148, 32, 12 },
    { 0x3df09e00, 116, 42, 12 },
    { 0x3df17e94, 96, 32, 12 },
    { 0x3df29e74, 136, 42, 12 },
    { 0x3df3c800, 164, 42, 12 },
    { 0x3df40000, 136, 42, 13 },
    { 0x3df50088, 120, 42, 13 },
    { 0x3df600d0, 44, 42, 11 },
    { 0x3df72a00, 120, 32, 13 },
    { 0x3df84a00, 160, 32, 13 },
    { 0x3df96a00, 132, 42, 13 },
    { 0x3dfac8a4, 88, 42, 12 },
    { 0x3dfb2a78, 108, 32, 13 },
    { 0x3e2c4aa0, 64, 42, 13 },
    { 0x3e2d7484, 84, 32, 13 },
    { 0x3e2e9400, 184, 42, 13 },
    { 0x3e2fbe00, 192, 32, 13 },
    { 0x3e300000, 124, 42, 14 },
    { 0x3e31becc, 36, 32, 11 },
    { 0x3e3200cc, 36, 32, 12 },
    { 0x3e3320d0, 36, 32, 12 },
    { 0x3e3474d8, 36, 32, 13 },
    { 0x3e3594b8, 36, 32, 13 },
    { 0x3e3694dc, 36, 32, 13 },
    { 0x3e37b4c0, 36, 32, 13 },
    { 0x3e38d4c0, 36, 32, 13 },
    { 0x3e39007c, 36, 32, 14 },
    { 0x3e3a00a0, 36, 32, 14 },
    { 0x3e3b00c4, 36, 32, 14 },
    { 0x3e6c207c, 36, 32, 14 },
    { 0x3e6d20a0, 36, 32, 14 },
    { 0x3e6e20c4, 36, 32, 14 },
    { 0x3e6f2a00, 36, 32, 14 },
};

/* Each selection owns a runtime PanelIcon. The two-player menus have a
 * separate bank so both players can animate the same class independently. */
#define ICON_STYLE { 12, GT2_PANEL_TICKS(64), GT2_PANEL_TICKS(12), 0x8080, 64, 128 }
#define ITEM(slot, style, image, value) \
    { 1, 0, -1, g_arcade_menu_panel_icons + (slot), style, g_arcade_menu_icon_images + (image), value }
#define MENU(count, rows, h, x, items, y) \
    { count, 4, rows, 0, 256, h, x, 0, items, 176, y }

static short mainIconStyle[] = ICON_STYLE;
static ArcadeMenuItem mainItems[] = {
    ITEM(0, mainIconStyle, 0, 0),
    ITEM(1, mainIconStyle, 1, 1),
    ITEM(2, mainIconStyle, 2, 2),
    { 1, 0, 44, g_arcade_menu_panel_icons + 3, mainIconStyle, g_arcade_menu_icon_images + 17, 3 }
};
ArcadeMenuLayout g_arcade_main_menu_list = MENU(4, 4, 85, 2, mainItems, 114);
int *g_arcade_main_menu_stack_entries[] = { g_arcade_race_menu_entry, g_arcade_pair_menu_entry, g_arcade_course_record_menu_entry, g_arcade_record_menu_entry };
unsigned char g_arcade_race_menu_option_values[] = { 4, 6, 6, 0 };

static short raceIconStyle[] = ICON_STYLE;
static ArcadeMenuItem raceItems[] = {
    ITEM(4, raceIconStyle, 3, 0),
    ITEM(5, raceIconStyle, 4, 1),
    ITEM(6, raceIconStyle, 5, 2)
};
ArcadeMenuLayout g_arcade_race_menu_list = MENU(3, 3, 85, 4, raceItems, 140);
static ArcadeMenuItem pairItems[] = {
    ITEM(7, raceIconStyle, 3, 0),
    ITEM(8, raceIconStyle, 4, 1)
};
ArcadeMenuLayout g_arcade_pair_menu_list = MENU(2, 2, 85, 32, pairItems, 156);

static short levelIconStyle[] = ICON_STYLE;
static ArcadeMenuItem levelItems[] = {
    ITEM(9, levelIconStyle, 11, 0),
    ITEM(10, levelIconStyle, 12, 1),
    ITEM(11, levelIconStyle, 13, 2),
    ITEM(12, levelIconStyle, 14, 3)
};
ArcadeMenuLayout g_arcade_level_menu_list = MENU(3, 3, 63, 20, levelItems, 150);

static short classIconStyle[] = ICON_STYLE;
ArcadeMenuItem g_arcade_menu_items_9[] = { ITEM(13, classIconStyle, 6, 0) };
ArcadeMenuItem g_arcade_menu_items_10[] = {
    ITEM(14, classIconStyle, 7, 1),
    ITEM(15, classIconStyle, 8, 2),
    ITEM(16, classIconStyle, 9, 3)
};
ArcadeMenuItem g_arcade_menu_items_11[] = {
    ITEM(17, classIconStyle, 15, 4),
    ITEM(18, classIconStyle, 16, 5)
};
ArcadeMenuLayout g_arcade_class_menu_list = MENU(6, 3, 63, 20, g_arcade_menu_items_9, 140);

int g_arcade_class_caption_labels[] = {
    0x10a0ff, 0x100cde, 0x10a6de, 0xd40c2a, 0xdeb6b6, 0xdeb6b6, 0x2084b6
};
const char *g_arcade_menu_const_strings[] = {
    g_arcade_class_short_label_0, g_arcade_class_short_label_1, g_arcade_class_short_label_2, g_arcade_class_short_label_3, g_arcade_class_short_label_3, g_arcade_class_short_label_3, arcade_dirt_class
};
char *g_arcade_menu_strings_1[] = {
    g_arcade_class_long_label_0, g_arcade_class_long_label_1, g_arcade_class_long_label_2, g_arcade_class_long_label_3, g_arcade_class_long_label_3, g_arcade_class_long_label_3, g_arcade_dirt_class_caption
};
static short dirtIconStyle[] = ICON_STYLE;
static ArcadeMenuItem dirtItem[] = { ITEM(19, dirtIconStyle, 10, 6) };
ArcadeMenuItem g_arcade_menu_items_12[] = {
    ITEM(20, classIconStyle, 15, 4),
    ITEM(21, classIconStyle, 16, 5)
};
ArcadeMenuLayout g_arcade_dirt_menu_list = MENU(3, 3, 63, 20, dirtItem, 140);
#undef MENU
#undef ITEM
#undef ICON_STYLE

#define OPTION_A(n) { g_arcade_option_a_prompt, g_arcade_option_a_choice_0, g_arcade_option_a_choice_1, 0, n, 2, &g_arcade_ui_font_table }
#define OPTION_B(n) { g_arcade_option_b_prompt, g_arcade_option_b_choice_0, g_arcade_option_b_choice_1, 0, n, 2, &g_arcade_ui_font_table }
#define CHOICE(n, y) { 0, 12, n, 0, 256, 24, 3, 0, 6, 10, 176, y, GT2_PANEL_TICKS(12), 9 }

ArcadeDialog g_arcade_menu_dialog = { 176, 150, 256, 64 };
short g_arcade_car_selection_rect_transition[] = { 0x4040, 0x40, -1, 0xff, 176, 380, 352, 2, GT2_PANEL_TICKS(16) };
short g_arcade_car_selection_rect_transition_progress = 0;
ArcadeOption g_arcade_primary_choice_config = OPTION_A(8);
ArcadeOption g_arcade_secondary_choice_config = OPTION_B(9);
unsigned char g_arcade_primary_choice_option_values[] = { 0, 1, 0, 0 };
ArcadeChoice g_arcade_menu_choice = CHOICE(11, 120);
char *g_arcade_menu_strings_2[] = { g_arcade_page_heading_6, g_arcade_menu_strings_2_second_text };
short g_arcade_two_player_car_selection_transition[] = { 0x4040, 0x40, -1, 0xff, 176, 269, 352, 4, GT2_PANEL_TICKS(16) };
short g_arcade_two_player_car_selection_transition_progress = 0;

ArcadeLabelStyle g_arcade_menu_label_style_1 = { 310, 16, 0x020000aa, 10, 0xc0c0c0, GT2_PANEL_TICKS(12), 0 };
ArcadeLabelStyle g_arcade_menu_label_style_2 = { 310, 16, 0x020a0000, 0xaa0000, 0xc0c0c0, GT2_PANEL_TICKS(12), 1 };
ArcadePanelStyle g_arcade_menu_panel_style_1 = {
    { 384, GT2_PANEL_TICKS(24), 48, GT2_PANEL_TICKS(120), GT2_PANEL_TICKS(40), 1, 64, 24 },
    &g_arcade_caption_font_table, 0xa4a470, 0xd7d7d7
};

static short pairIconStyle[] = { 12, GT2_PANEL_TICKS(64), GT2_PANEL_TICKS(12), 0x8080, 32, 64 };
#define PAIR_ITEM(slot, image, value) \
    { 1, 0, -1, g_arcade_pair_panel_icons + (slot), pairIconStyle, g_arcade_menu_icon_images + (image), value }
ArcadeMenuItem g_arcade_menu_items_1[] = { PAIR_ITEM(0, 6, 0) };
ArcadeMenuItem g_arcade_menu_items_2[] = {
    PAIR_ITEM(1, 7, 1), PAIR_ITEM(2, 8, 2), PAIR_ITEM(3, 9, 3)
};
ArcadeMenuItem g_arcade_menu_items_3[] = { PAIR_ITEM(4, 15, 4), PAIR_ITEM(5, 16, 5) };
ArcadeMenuItem g_arcade_menu_items_4[] = {
    PAIR_ITEM(6, 10, 6), PAIR_ITEM(7, 15, 4), PAIR_ITEM(8, 16, 5)
};
ArcadeMenuItem g_arcade_menu_items_5[] = { PAIR_ITEM(9, 6, 0) };
ArcadeMenuItem g_arcade_menu_items_6[] = {
    PAIR_ITEM(10, 7, 1), PAIR_ITEM(11, 8, 2), PAIR_ITEM(12, 9, 3)
};
ArcadeMenuItem g_arcade_menu_items_7[] = { PAIR_ITEM(13, 15, 4), PAIR_ITEM(14, 16, 5) };
ArcadeMenuItem g_arcade_menu_items_8[] = {
    PAIR_ITEM(15, 10, 6), PAIR_ITEM(16, 15, 4), PAIR_ITEM(17, 16, 5)
};
#undef PAIR_ITEM
ArcadeMenuLayout g_arcade_menu_layouts[] = {
    { 6, 4, 3, 0, 128, 31, 10, 0, g_arcade_menu_items_1, 96, 132 },
    { 6, 4, 3, 0, 128, 31, 10, 0, g_arcade_menu_items_5, 256, 296 }
};
ArcadePanelStyle g_arcade_menu_panel_style_2 = {
    { 384, GT2_PANEL_TICKS(12), 24, GT2_PANEL_TICKS(120), GT2_PANEL_TICKS(40), 1, 200, 24 },
    &g_arcade_caption_font_table, 0xa4a470, 0xffffff
};
ArcadeDialog g_arcade_menu_dialog_1 = { 96, 156, 128, 64 };
ArcadeDialog g_arcade_menu_dialog_2 = { 256, 370, 128, 64 };
short g_arcade_player_one_car_selection_layout[] = { 83, 242, -24, 226, 0, 186, 232, 260, 104, 226 };
short g_arcade_player_two_car_selection_layout[] = { -83, 298, 24, 294, 0, 354, -232, 454, 248, 308 };
ArcadeOption g_arcade_alt_primary_choice_config = OPTION_A(10);
ArcadeOption *g_arcade_primary_choice_configs[] = { &g_arcade_primary_choice_config, &g_arcade_alt_primary_choice_config };
ArcadeOption g_arcade_alt_secondary_choice_config = OPTION_B(11);
ArcadeOption *g_arcade_secondary_choice_configs[] = { &g_arcade_secondary_choice_config, &g_arcade_alt_secondary_choice_config };
ArcadeChoice g_arcade_menu_choices[] = { CHOICE(5, 120), CHOICE(5, 120), CHOICE(5, 290), CHOICE(5, 290) };
#undef CHOICE
#undef OPTION_A
#undef OPTION_B

ArcadeDialog g_arcade_menu_dialog_3 = { 176, 120, 224, 24 };
ArcadeRecordStyle g_arcade_record_style_1 = { 80, 20, GT2_PANEL_TICKS(12), 0, 0x02c20e01, 0x0a14, 0x949494 };
short g_arcade_record_style_1_extra = 0;
ArcadeRecordStyle g_arcade_record_style_2 = { 80, 20, GT2_PANEL_TICKS(12), 0, 0x02c20e01, 0x0a14, 0x949494 };
short g_arcade_record_style_2_extra = 0;
ArcadeRecordStyle g_arcade_record_style_3 = { 100, 20, GT2_PANEL_TICKS(12), 0, 0x02000ec2, 0x0a14, 0x949494 };
short g_arcade_record_style_3_extra = 0;
ArcadeLabelStyle g_arcade_label_style_1 = { 280, 64, 0x000a0000, 0x241d16, 0xc0c0c0, GT2_PANEL_TICKS(12), 1 };
ArcadeLabelStyle g_arcade_label_style_2 = { 352, 32, 0x0028507a, 0x101352, 0x020202, GT2_PANEL_TICKS(12), 0 };
#undef PANEL_TICKS

static void arcade_init_rating_row(struct ArcadePanelRow *row, char *text)
{
    ArcadePanelListItem *item = &row->item;
    row->state = -1;
    arcade_init_player_choice_panel(item, &ratingRowCaptionStyle);
    item->text = text;
    row->text = text;
}

static void arcade_show_rating_row(struct ArcadePanelRow *row)
{
    row->state = 0;
    arcade_start_caption(&row->item, -1);
}

static void arcade_hide_rating_row(struct ArcadePanelRow *row)
{
    row->state = -1;
    arcade_hide_caption(&row->item);
}

static void arcade_update_rating_row(struct ArcadePanelRow *row)
{
    enum { limit = GT2_MENU_RESUME_FRAMES };
    arcade_update_caption((struct PanelCaption *)&row->item);
    if (row->state < 0) {
        if (row->state < -1)
            row->state++;
    } else {
        if (++row->state > limit)
            row->state = limit;
    }
}

static void arcade_draw_rating_row(struct ArcadePanelRow *row, unsigned long *ot, int x, int y, unsigned *font, int filledSegments)
{
    enum { panelRowFadeFrames = GT2_REPLAY_TIMER_TICKS, staggerFrames = GT2_MENU_DELAY_FRAMES };
    int r, g, b, i, segmentX, delay, elapsed, fade;
    ArcadeRatingBarRect *rect;
    struct PanelCaption *caption = (struct PanelCaption *)&row->item;

    caption->x = x - 4;
    caption->y = y;
    arcade_draw_player_choice_panel(caption, ot, font);
    if (row->state < 0)
        return;
    if (filledSegments < 0) {
        fade = row->state;
        fade = panelRowFadeFrames - fade;
        if (fade < 0)
            fade = 0;
        r = 111;
        g = 75;
        b = 45;
        r += (255 - r) * fade / panelRowFadeFrames;
        g += (255 - g) * fade / panelRowFadeFrames;
        b += (255 - b) * fade / panelRowFadeFrames;
        applyFontStyle(font, &g_arcade_small_font_table);
        font[5] = r | g << 8 | b << 16 | 0x2000000;
        font[4] = (unsigned)ot;
        font[3] = (font[3] & 0xff9fffff) | 0x200000;
        drawSpacedText(font, &g_arcade_unavailable_rating_text, x, y, 1);
    }
    for (i = 0; i < 10; i++) {
        segmentX = x + i * 5;
        delay = i * staggerFrames / 10;
        elapsed = row->state - delay;
        if (elapsed >= 0) {
            fade = panelRowFadeFrames - elapsed;
            if (fade < 0)
                fade = 0;
            if (i < 8) {
                r = 222;
                g = 111;
                b = 16;
            } else {
                r = 242;
                g = 11;
                b = 11;
            }
            if (i >= filledSegments)
                fade = b = g = r = 0;
            r += (255 - r) * fade / panelRowFadeFrames;
            g += (255 - g) * fade / panelRowFadeFrames;
            b += (255 - b) * fade / panelRowFadeFrames;
            rect = (ArcadeRatingBarRect *)menu_alloc_clip(ot, r | g << 8 | b << 16 | 0x2000000);
            rect->x = segmentX;
            rect->y = y - 12;
            rect->width = 4;
            rect->height = 12;
            gpu_alloc_draw_mode(ot, 32);
        }
        rect = (ArcadeRatingBarRect *)menu_alloc_clip(ot, 0x2081020);
        rect->x = segmentX;
        rect->y = y - 12;
        rect->width = 4;
        rect->height = 12;
        gpu_alloc_draw_mode(ot, 0);
    }
}

static __inline__ ArcadePanelListItem *init_panel_item_with_style(ArcadePanelListItem *item, ArcadePanelStyle *style)
{
    arcade_init_player_choice_panel(item, style);
    return item;
}

static void arcade_init_car_spec_list(ArcadePanelList *p)
{
    enum { powerLabel = GT2_SPEC_POWER_LABEL, torqueLabel = GT2_SPEC_TORQUE_LABEL };
    carSpecLabelStyle.color = 0xc0c0c0;
    init_panel_item_with_style(&p->first[0], &carSpecLabelStyle)->text = g_arcade_car_spec_strings;
    init_panel_item_with_style(&p->first[1], &carSpecValueStyle)->text = g_arcade_car_spec_strings;
    carSpecLabelStyle.color = 0x3e8ede;
    init_panel_item_with_style(&p->second[0], &carSpecLabelStyle)->text = g_arcade_car_spec_strings + powerLabel;
    init_panel_item_with_style(&p->second[1], &carSpecValueStyle)->text = g_arcade_car_spec_strings + powerLabel;
    carSpecLabelStyle.color = 0xf08e3c;
    init_panel_item_with_style(&p->third[0], &carSpecLabelStyle)->text = g_arcade_car_spec_strings + torqueLabel;
    init_panel_item_with_style(&p->third[1], &carSpecValueStyle)->text = g_arcade_car_spec_strings + torqueLabel;
    p->last = -1;
}

static void arcade_format_car_spec_list(ArcadePanelList *p, short *spec, struct FontMeasureCtx *font)
{
    enum { powerLabel = GT2_SPEC_POWER_LABEL, powerRpmFormat = GT2_SPEC_POWER_RPM_FORMAT, powerFormat = GT2_SPEC_POWER_FORMAT, torqueRangeFormat = GT2_SPEC_TORQUE_RANGE_FORMAT, torqueLabel = GT2_SPEC_TORQUE_FORMAT };
    ArcadePanelListItem *item;
    int rawTorque;
    int weight, n, maxLabelWidth, maxValueWidth;
    set_panel_item_text_and_start_caption(&p->first[0], g_arcade_car_spec_strings);
    weight = GT2_KG_TO_DISPLAY_WEIGHT(spec[4]);
    crt_sprintf_gtos_alias(p->weight_text, g_arcade_car_spec_strings + 8, weight);
    set_panel_item_text_and_start_caption(&p->first[1], p->weight_text);
    set_panel_item_text_and_start_caption(&p->second[0], g_arcade_car_spec_strings + powerLabel);

    if (spec[1] == 0)
        crt_sprintf_gtos_alias(p->power_text, g_arcade_car_spec_strings + powerFormat, arcade_display_power(spec[0]));
    else
        crt_sprintf_gtos_alias(p->power_text, g_arcade_car_spec_strings + powerRpmFormat, arcade_display_power(spec[0]), spec[1]);
    set_panel_item_text_and_start_caption(&p->second[1], p->power_text);
    set_panel_item_text_and_start_caption(&p->third[0], (g_arcade_torque_unit_text + torqueLabel));
    rawTorque = spec[2];
    if (!rawTorque) {
        crt_sprintf_gtos_alias(p->torque_text, "-----");
    } else {
        n = GT2_KGFM_TO_DISPLAY_TORQUE(rawTorque);
        if (spec[3] < 0)
            crt_sprintf_gtos_alias(p->torque_text, (g_arcade_torque_unit_text + torqueLabel) + torqueRangeFormat, (n - n % 10) / 10, n % 10, -spec[3]);
        else if (spec[3] == 0)
            crt_sprintf_gtos_alias(p->torque_text, "%d.%d%s", n/10, n % 10, g_arcade_torque_unit_text);
        else
            crt_sprintf_gtos_alias(p->torque_text, (g_arcade_torque_unit_text + torqueLabel) + 18, (n - n % 10) / 10, n % 10, spec[3]);
    }
    item = &p->third[1];
    set_panel_item_text_and_start_caption(item, p->torque_text);
    maxLabelWidth = arcade_measure_caption_width(&p->first[0], font);
    n = arcade_measure_caption_width(&p->second[0], font);
    if (maxLabelWidth < n) maxLabelWidth = n;
    n = arcade_measure_caption_width(&p->third[0], font);
    if (maxLabelWidth < n) maxLabelWidth = n;
    maxValueWidth = arcade_measure_caption_width(&p->first[1], font);
    n = arcade_measure_caption_width(&p->second[1], font);
    if (maxValueWidth < n) maxValueWidth = n;
    n = arcade_measure_caption_width(item, font);
    if (maxValueWidth < n) maxValueWidth = n;
    p->labelWidth = maxLabelWidth;
    p->valueWidth = maxValueWidth;
    p->last = 0;
}

static void arcade_reset_car_spec_list(ArcadePanelList *list)
{
    list->first[0].index = -1;
    list->first[1].index = -1;
    list->second[0].index = -1;
    list->second[1].index = -1;
    list->third[0].index = -1;
    list->third[1].index = -1;
    list->last = -1;
}

static void arcade_hide_car_spec_list(ArcadePanelList *list)
{
    if (list->last >= 0) {
        arcade_hide_caption(&list->first[0]);
        arcade_hide_caption(&list->first[1]);
        arcade_hide_caption(&list->second[0]);
        arcade_hide_caption(&list->second[1]);
        arcade_hide_caption(&list->third[0]);
        arcade_hide_caption(&list->third[1]);
        list->last = -1;
    }
}

static void arcade_update_car_spec_list(ArcadePanelList *specList)
{
    arcade_update_caption((struct PanelCaption *)&specList->first[0]);
    arcade_update_caption((struct PanelCaption *)&specList->first[1]);
    arcade_update_caption((struct PanelCaption *)&specList->second[0]);
    arcade_update_caption((struct PanelCaption *)&specList->second[1]);
    arcade_update_caption((struct PanelCaption *)&specList->third[0]);
    arcade_update_caption((struct PanelCaption *)&specList->third[1]);
}

static void arcade_draw_car_spec_list(ArcadePanelList *list, unsigned long *draw, int x, int y, struct ArcadeDrawFont *fontContext)
{
    struct PanelCaption *item;
    short *line;

    x -= list->valueWidth;
    item = (struct PanelCaption *)&list->first[0];
    item->x = x - 3;
    item->y = y;
    arcade_draw_player_choice_panel(item, draw, fontContext);
    item = (struct PanelCaption *)&list->first[1];
    item->x = x + 2;
    item->y = y;
    arcade_draw_player_choice_panel(item, draw, fontContext);
    item = (struct PanelCaption *)&list->second[0];
    item->x = x - 3;
    item->y = y + 16;
    arcade_draw_player_choice_panel(item, draw, fontContext);
    item = (struct PanelCaption *)&list->second[1];
    item->x = x + 2;
    item->y = y + 16;
    arcade_draw_player_choice_panel(item, draw, fontContext);
    item = (struct PanelCaption *)&list->third[0];
    item->x = x - 3;
    item->y = y + 32;
    arcade_draw_player_choice_panel(item, draw, fontContext);
    item = (struct PanelCaption *)&list->third[1];
    item->x = x + 2;
    item->y = y + 32;
    arcade_draw_player_choice_panel(item, draw, fontContext);
    if (list->last >= 0) {
        line = (short *)gpu_alloc_flat_line_vertices(draw, 0x3e3e3e);
        line[0] = x - list->labelWidth - 5;
        line[2] = x + list->valueWidth + 4;
        line[1] = line[3] = y - 15;
        line = (short *)gpu_alloc_flat_line_vertices(draw, 0x3e3e3e);
        line[0] = x - list->labelWidth - 5;
        line[2] = x + list->valueWidth + 4;
        line[1] = line[3] = y + 36;
    }
}

const char g_arcade_initial_car_caption[8] = " ";

static __inline__ void panel_item_set_power_samples(struct ArcadeCarGraphItem *item, char *text)
{
    ((struct ArcadeGraph *)item)->leftData = (short *)text;
}

static __inline__ void panel_item_set_torque_samples(struct ArcadeCarGraphItem *item, char *text)
{
    ((struct ArcadeGraph *)item)->rightData = (short *)text;
}

static __inline__ void panel_icon_set_image(struct PanelIcon *icon, struct PanelImage *image)
{
    icon->image = image;
}

static __inline__ int panel_index_below_slot_count(int index)
{
    return index < 2;
}

void arcade_init_car_info_display(struct ArcadePanel * panelAddress)
{
    struct ArcadePanel *panel = (struct ArcadePanel *)panelAddress;
    int i;
    for (i = 0; panel_index_below_slot_count(i); i++) {
        struct ArcadePanelRow *row;
        ArcadePanelListItem *caption = (ArcadePanelListItem *)&panel->captions[i];
        panel->shown[i] = 0;
        arcade_init_player_choice_panel(caption, &g_arcade_car_caption_style);
        caption->text = (char *)g_arcade_initial_car_caption;
        arcade_init_panel_icon(&panel->icons[i], g_arcade_car_icon_style);
        panel_icon_set_image(&panel->icons[i], g_arcade_car_icon_images);
        arcade_init_graph_panel_item(&panel->items[i], &g_arcade_car_graph_style);
        panel_item_set_power_samples(&panel->items[i], (char *)panel->hp[i]);
        panel_item_set_torque_samples(&panel->items[i], (char *)panel->tq[i]);
        row = (struct ArcadePanelRow *)panel->rows[i];
        arcade_init_rating_row(row, g_arcade_car_rating_row_labels);
        arcade_init_rating_row(row + 1, g_arcade_car_rating_row_labels + 19);
        arcade_init_rating_row(row + 2, g_arcade_car_rating_row_labels + 30);
        arcade_record_reset_swatches((ArcadeRecord *)panel->labels[i]);
        arcade_init_car_spec_list((ArcadePanelList *)panel->lists[i]);
    }
    panel->selected = 0;
}

void arcade_hide_car_info(struct ArcadePanel * panel)
{
    int i = ((struct ArcadePanel *)panel)->selected;
    if (((struct ArcadePanel *)panel)->shown[i]) {
        struct ArcadePanelRow *row;
        arcade_hide_caption((ArcadePanelListItem *)&((struct ArcadePanel *)panel)->captions[i]);
        arcade_hide_panel_icon((unsigned short *)&((struct ArcadePanel *)panel)->icons[i]);
        arcade_begin_graph_panel_item_exit((unsigned int)&((struct ArcadePanel *)panel)->items[i]);
        row = (struct ArcadePanelRow *)((struct ArcadePanel *)panel)->rows[i];
        arcade_hide_rating_row(row);
        arcade_hide_rating_row(row + 1);
        arcade_hide_rating_row(row + 2);
        arcade_record_set_swatch_exit_timer((ArcadeRecord *)((struct ArcadePanel *)panel)->labels[i]);
        arcade_hide_car_spec_list((ArcadePanelList *)((struct ArcadePanel *)panel)->lists[i]);
    }
}

void arcade_set_car_info_selection(struct ArcadePanel *panel, int value)
{
    arcade_record_set_selected_swatch((struct ArcadeRecord *)panel->labels[panel->selected], value);
}

static inline void reset_panel_caption_and_icon(struct PanelCaption *caption, struct PanelIcon *icon)
{
    caption->index = -1;
    icon->frame = -1;
}

void arcade_switch_car_info_slot(struct ArcadePanel *panel)
{
    int i = panel->selected;
    if (panel->shown[i]) {
        arcade_hide_caption((ArcadePanelListItem *)&panel->captions[i]);
        arcade_hide_panel_icon((unsigned short *)&panel->icons[i]);
        arcade_begin_graph_panel_item_exit((unsigned int)&panel->items[i]);
        arcade_hide_rating_row((struct ArcadePanelRow *)panel->rows[i][0]);
        arcade_hide_rating_row((struct ArcadePanelRow *)panel->rows[i][1]);
        arcade_hide_rating_row((struct ArcadePanelRow *)panel->rows[i][2]);
        arcade_record_set_swatch_exit_timer(panel->labels[i]);
        arcade_hide_car_spec_list((ArcadePanelList *)panel->lists[i]);
        panel->shown[i] = 0;
    }
    if (++i >= 2)
        i = 0;
    panel->selected = i;
    reset_panel_caption_and_icon(&panel->captions[i], &panel->icons[i]);
    arcade_reset_car_spec_list((ArcadePanelList *)panel->lists[i]);
    panel->shown[i] = 0;
}

static int arcade_interpolate_rpm_sample(int sampleRpm, int lowerRpm, int upperRpm, int lowerValue, int upperValue)
{
    if (lowerRpm < 0)
        return -1;
    if (sampleRpm <= lowerRpm)
        return lowerValue;
    if (sampleRpm >= upperRpm)
        return upperValue;
    return lowerValue + (upperValue - lowerValue) * (sampleRpm - lowerRpm) / (upperRpm - lowerRpm);
}

static __inline__ void panel_item_set_max_rpm(struct ArcadeCarGraphItem *item, int rpm)
{
    ((struct ArcadeGraph *)item)->limit = rpm;
}

static __inline__ void panel_item_set_display_power(struct ArcadeCarGraphItem *item, int hp)
{
    ((struct ArcadeGraph *)item)->max_power = hp;
}

static __inline__ void panel_item_set_display_torque(struct ArcadeCarGraphItem *item, int tq)
{
    ((struct ArcadeGraph *)item)->max_torque = tq;
}

void arcade_set_car_info(struct ArcadePanel *const p, int image, struct ArcadeCarPerformanceCurve *curveData, struct ArcadeCarRatingCodes *ratingCodes, short *spec, int count, int entries, KeyText *font)
{
    int region = g_race_block_base[0];
    int hasCurve = curveData != 0;
    int side = p->selected;
    int rpm[64], hp[64], tq[64];
    int i, upperSample, sampleCount;
    if (hasCurve) {
        arcade_format_power_text(p->power_text[side], arcade_display_power(spec[0]));
    } else {
        arcade_format_power_text(p->power_text[side], arcade_display_power(spec[0]));
    }
    crt_strcat(p->power_text[side], g_arcade_power_unit_text);
    set_panel_item_text_and_start_caption((ArcadePanelListItem *)&p->captions[side], p->power_text[side]);
    panel_icon_set_image(&p->icons[side], &g_arcade_car_icons_by_region[region][image]);
    arcade_start_panel_icon(&p->icons[side]);
    p->codes[side] = *(struct ArcadeCarRatingCodes *)ratingCodes;
    arcade_show_rating_row((struct ArcadePanelRow *)p->rows[side][0]);
    arcade_show_rating_row((struct ArcadePanelRow *)p->rows[side][1]);
    arcade_show_rating_row((struct ArcadePanelRow *)p->rows[side][2]);
    arcade_record_set_entries((ArcadeRecord *)p->labels[side], count, (const short *)entries);
    arcade_format_car_spec_list((ArcadePanelList *)p->lists[side], spec, font);
    if (!hasCurve) {
        arcade_hide_graph_panel_item((unsigned int)&p->items[side]);
    } else {
        panel_item_set_max_rpm(&p->items[side], ((struct ArcadeCarPerformanceCurve *)curveData)->rpm[((struct ArcadeCarPerformanceCurve *)curveData)->count - 1]);
        panel_item_set_display_power(&p->items[side], arcade_display_power(spec[0]));
        panel_item_set_display_torque(&p->items[side], GT2_KGFM_TO_DISPLAY_TORQUE(spec[2]));
        arcade_start_graph_panel_item((struct ArcadeGraph *)&p->items[side]);
        sampleCount = ((struct ArcadeCarPerformanceCurve *)curveData)->count;
        rpm[0] = hp[0] = tq[0] = -1;
        for (i = 0; i < sampleCount; i++) {
            rpm[i+1] = ((struct ArcadeCarPerformanceCurve *)curveData)->rpm[i];
            hp[i+1] = GT2_PS_TO_DISPLAY_POWER(((struct ArcadeCarPerformanceCurve *)curveData)->hp[i] * spec[0] / ((struct ArcadeCarPerformanceCurve *)curveData)->power);
            tq[i+1] = GT2_KGFM_TO_DISPLAY_TORQUE(((struct ArcadeCarPerformanceCurve *)curveData)->tq[i] * spec[2] / ((struct ArcadeCarPerformanceCurve *)curveData)->torque);
        }
        sampleCount++;
        upperSample = 1;
        rpm[i+upperSample] = -1;
        hp[i+upperSample] = -1;
        tq[i+upperSample] = -1;
        i = 0;
        while (i < 79) {
            if (i * 250 > rpm[upperSample]) {
                if (++upperSample >= sampleCount) break;
            } else {
                p->hp[side][i] = arcade_interpolate_rpm_sample(i * 250, rpm[upperSample-1], rpm[upperSample], hp[upperSample-1], hp[upperSample]);
                p->tq[side][i] = arcade_interpolate_rpm_sample(i * 250, rpm[upperSample-1], rpm[upperSample], tq[upperSample-1], tq[upperSample]);
                i++;
            }
        }
        for (; i < 80; i++) {
            p->hp[side][i] = -1;
            p->tq[side][i] = -1;
        }
    }
    p->shown[side] = 1;
}

void arcade_update_car_info_display(struct ArcadePanel *panel)
{
    int i;
    for (i = 0; i < 2; i++) {
        arcade_update_caption(&panel->captions[i]);
        arcade_update_panel_icon(&panel->icons[i]);
        arcade_update_graph_panel_item(&panel->items[i]);
        arcade_update_rating_row((struct ArcadePanelRow *)panel->rows[i][0]);
        arcade_update_rating_row((struct ArcadePanelRow *)panel->rows[i][1]);
        arcade_update_rating_row((struct ArcadePanelRow *)panel->rows[i][2]);
        arcade_record_update_swatch_timer(panel->labels[i]);
        arcade_update_car_spec_list((ArcadePanelList *)panel->lists[i]);
    }
}

static __inline__ void position_icon(struct PanelIcon *p, int x, int y)
{
    p->x = x;
    p->y = y;
}

static __inline__ void position_graph_panel_item(struct ArcadeCarGraphItem *p, int x, int y)
{
    p->x = x;
    p->y = y;
}

static __inline__ int icon_width(struct PanelIcon *p)
{
    return p->image->width;
}

void arcade_draw_car_info_element(struct ArcadePanel *panel, unsigned long *draw, int x, int y, int fontContext, int active, int kind)
{
    enum {
        ARCADE_CAR_INFO_KIND_PLAYER = 0,
        ARCADE_CAR_INFO_KIND_GRAPH = 1,
        ARCADE_CAR_INFO_KIND_LEVEL = 2,
        ARCADE_CAR_INFO_KIND_CLASS = 3,
        ARCADE_CAR_INFO_KIND_DIRT = 4
    };
    int i = 0;
    int caption_x = x + 1;
    int caption_y = y + 12;
    for (;;) {
        int show;
        if (i >= 2)
            break;
        show = i == panel->selected;
        if (!active)
            show ^= 1;
        if (show) {
            switch (kind) {
            case ARCADE_CAR_INFO_KIND_PLAYER:
                panel->captions[i].x = caption_x;
                panel->captions[i].y = caption_y;
                arcade_draw_player_choice_panel(&panel->captions[i], draw, fontContext);
                position_icon(&panel->icons[i], x - (icon_width(&panel->icons[i]) >> 1) - 1, y);
                arcade_draw_panel_icon(&panel->icons[i], draw);
                break;
            case ARCADE_CAR_INFO_KIND_GRAPH:
                position_graph_panel_item(&panel->items[i], x, y);
                arcade_draw_graph_panel_item(&panel->items[i], draw, fontContext);
                break;
            case ARCADE_CAR_INFO_KIND_LEVEL:
                arcade_draw_rating_row((struct ArcadePanelRow *)panel->rows[i][0], draw, x, y, (unsigned *)fontContext, panel->codes[i].code[0]);
                arcade_draw_rating_row((struct ArcadePanelRow *)panel->rows[i][1], draw, x, y+16, (unsigned *)fontContext, panel->codes[i].code[1]);
                arcade_draw_rating_row((struct ArcadePanelRow *)panel->rows[i][2], draw, x, y+32, (unsigned *)fontContext, panel->codes[i].code[2]);
                break;
            case ARCADE_CAR_INFO_KIND_CLASS:
                arcade_record_draw_color_swatches(panel->labels[i], draw, x, y);
                break;
            case ARCADE_CAR_INFO_KIND_DIRT:
                arcade_draw_car_spec_list((ArcadePanelList *)panel->lists[i], (unsigned long *)draw, x, y, (struct ArcadeDrawFont *)fontContext);
                break;
            }
        }
        i++;
    }
}

static int arcade_compute_car_rank_score(int x, int value)
{
    int result = 35001;
    int square = x * x;
    int scaled = value * 300000;
    if (square > 0)
        result = scaled / square;
    return result;
}

static void arcade_build_car_summary(struct ArcadeCarSummary *out, unsigned short *data)
{
    int score;

    out->code = GetCarPartOwnershipStatus(data, 45);
    out->flags = data[74] >> 13;
    out->x = data[76] & 0x3fff;
    out->y = data[75];
    out->value = data[74] & 0x1fff;
    out->rank = 3;
    score = arcade_compute_car_rank_score(out->x, out->value);
    if (score <= 10980) out->rank = 2;
    if (score < 5900) out->rank = 1;
    if (score < 3600) out->rank = 0;
}

void arcade_build_car_summary_table(struct ArcadeCarSummaryTable *out, struct ArcadeSourceTable *src)
{
    int i;
    int count;

    count = ((struct ArcadeSourceTable *)src)->count;
    ((struct ArcadeCarSummaryTable *)out)->selected = 0;
    ((struct ArcadeCarSummaryTable *)out)->src = (struct ArcadeSourceTable *)src;
    ((struct ArcadeCarSummaryTable *)out)->count = count;
    for (i = 0; ; i++) {
        unsigned short *entry;
        if (i >= 100)
            return;
        entry = ((struct ArcadeSourceTable *)src)->entries[i].data;
        arcade_build_car_summary(&((struct ArcadeCarSummaryTable *)out)->items[i], entry);
    }
}

void arcade_init_player_choice_panel(struct ArcadeTextItem *captionItem, struct ArcadeTextStyle *captionStyle)
{
    struct ArcadeTextItem *dst = (struct ArcadeTextItem *)captionItem;
    struct ArcadeTextStyle *src = (struct ArcadeTextStyle *)captionStyle;
    int v;

    if (captionStyle == 0) {
        dst->speed = 128;
        dst->fadeCharsPerFrame = 2;
        dst->delay = GT2_HALF_SECOND_FRAMES;
        dst->shadowSpread = 16;
        dst->hold = GT2_HALF_SECOND_FRAMES;
        dst->fadeFrames = GT2_FADE_OUT_FRAMES;
        dst->spacing = 1;
        dst->height = 16;
        dst->flags = 0;
        dst->font_mode = &race_hud_label_font_style;
        dst->start = 0xffffff;
        dst->end = 0xffffff;
    } else {
        dst->speed = src->speed;
        dst->fadeCharsPerFrame = src->fadeCharsPerFrame;
        v = src->delay; dst->delay = v;
        v = src->shadowSpread; dst->shadowSpread = v;
        v = src->hold; dst->hold = v;
        v = src->fadeFrames; dst->fadeFrames = v;
        v = src->spacing; dst->spacing = v;
        v = src->height; dst->height = v;
        dst->flags = src->flags;
        dst->font_mode = src->font_mode;
        dst->start = src->start;
        dst->end = src->end;
    }
    dst->text = (char *)g_arcade_empty_caption;
    dst->level = 128;
    dst->timer = -1;
}

void arcade_start_caption(ArcadePanelListItem *item, int limit)
{
    struct ArcadeTextItem *cap = (struct ArcadeTextItem *)item;

    cap->timer = 0;
    cap->length = crt_strlen(cap->text);
    cap->duration = cap->delay + cap->length / cap->speed;
    if (limit >= 0)
        cap->duration = limit;
}

static void arcade_skip_caption_intro(ArcadeCaptionTimingView *caption)
{
    unsigned short duration;

    arcade_start_caption((ArcadePanelListItem *)caption, 0xffffffff);
    duration = caption->duration;
    caption->timer = duration;
}

void arcade_hide_caption(ArcadePanelListItem *item)
{
    struct ArcadeTextItem *cap = (struct ArcadeTextItem *)item;

    cap->timer = ~cap->delay;
    cap->length = crt_strlen(cap->text);
}

void arcade_update_caption(struct PanelCaption *caption)
{
    if (((struct ArcadeTextItem *)caption)->timer >= 0) {
        ((struct ArcadeTextItem *)caption)->timer++;
        if (((struct ArcadeTextItem *)caption)->timer >= ((struct ArcadeTextItem *)caption)->duration + ((struct ArcadeTextItem *)caption)->hold)
            ((struct ArcadeTextItem *)caption)->timer = ((struct ArcadeTextItem *)caption)->duration;
    } else if (((struct ArcadeTextItem *)caption)->timer < -1) {
        ((struct ArcadeTextItem *)caption)->timer++;
    }
}

/* Renders an animated arcade caption slot with per-character reveal timing,
 * RGB gradient interpolation, drop shadow, and optional clip backdrop. */
void arcade_draw_player_choice_panel(struct ArcadeCaptionDrawState *item, unsigned long *ot, struct ArcadeDrawFont *fontContext)
{
    struct GradientRect grad;
    int count, fade;
    unsigned int flags;
    const char *s;
    int i, x, y, half, digit, height, color, blend, mode, width;
    int r, g, b, t, inv_t, u, shadow, offset;
    char glyph;
    unsigned char ch;
    short *rect;
    s = ((struct ArcadeCaptionDrawState *)item)->text;
    count = ((struct ArcadeCaptionDrawState *)item)->timer * ((struct ArcadeCaptionDrawState *)item)->speed;
    flags = (unsigned short)((struct ArcadeCaptionDrawState *)item)->size;
    applyFontStyle((struct ArcadeDrawFont *)fontContext, ((struct ArcadeCaptionDrawState *)item)->font_mode);
    half = ((struct ArcadeCaptionDrawState *)item)->height;
    x = ((struct ArcadeCaptionDrawState *)item)->x;
    digit = ((struct ArcadeDrawFont *)fontContext)->digit_width;
    y = ((struct ArcadeCaptionDrawState *)item)->y;
    switch (flags & 0x180) {
    case 0x100:
        x -= arcade_measure_caption_width(item, fontContext);
        break;
    case 0x80:
        x -= arcade_measure_caption_width(item, fontContext) >> 1;
        break;
    }
    height = ((struct ArcadeDrawFont *)fontContext)->thick ? 2 : 1;
    if (((struct ArcadeCaptionDrawState *)item)->timer < 0) {
        if (((struct ArcadeCaptionDrawState *)item)->timer < -1) {
            int start = (short)((struct ArcadeCaptionDrawState *)item)->delay + 1;
            t = start + ((struct ArcadeCaptionDrawState *)item)->timer;
            width = arcade_measure_caption_width(item, fontContext);
            shadow = width * t / (short)((struct ArcadeCaptionDrawState *)item)->delay;
            half >>= 1;
            fade = half - half * t / (short)((struct ArcadeCaptionDrawState *)item)->delay;
            r = ((struct ArcadeCaptionDrawState *)item)->start[0] + (0 - ((struct ArcadeCaptionDrawState *)item)->start[0]) * t / (short)((struct ArcadeCaptionDrawState *)item)->delay;
            g = ((struct ArcadeCaptionDrawState *)item)->start[1] + (0 - ((struct ArcadeCaptionDrawState *)item)->start[1]) * t / (short)((struct ArcadeCaptionDrawState *)item)->delay;
            b = ((struct ArcadeCaptionDrawState *)item)->start[2] + (0 - ((struct ArcadeCaptionDrawState *)item)->start[2]) * t / (short)((struct ArcadeCaptionDrawState *)item)->delay;
            offset = ((struct ArcadeCaptionDrawState *)item)->shadowSpread * t / (short)((struct ArcadeCaptionDrawState *)item)->delay;
            color = r | (g << 8) | (b << 16);
            grad.x = x + shadow;
            grad.y = y - half - fade;
            grad.w = offset + width - shadow;
            grad.h = fade * 2;
            grad.left = 0;
            grad.right = color;
            arcade_draw_gradient(ot, &grad);
            grad.x = x - offset;
            grad.left = color;
            grad.right = 0;
            arcade_draw_gradient(ot, &grad);
            gpu_alloc_draw_mode(ot, 32);
        }
        return;
    }
    i = 0;
    do {
        if (i >= ((struct ArcadeCaptionDrawState *)item)->length)
            return;
        shadow = flags >> 6;
        shadow &= 1;
        if (((struct ArcadeCaptionDrawState *)item)->timer >= ((struct ArcadeCaptionDrawState *)item)->duration) {
            count = 1;
            t = (short)((struct ArcadeCaptionDrawState *)item)->delay;
            u = ((struct ArcadeCaptionDrawState *)item)->fadeFrames;
            shadow = 0;
            if (flags & 8) {
                u = ((struct ArcadeCaptionDrawState *)item)->timer - ((struct ArcadeCaptionDrawState *)item)->duration - i / ((struct ArcadeCaptionDrawState *)item)->fadeCharsPerFrame;
                t = u;
            }
        } else {
            u = count / ((struct ArcadeCaptionDrawState *)item)->speed;
            t = u;
        }
        if (count <= 0)
            return;
        if (t > (short)((struct ArcadeCaptionDrawState *)item)->delay) {
            shadow = 0;
            t = (short)((struct ArcadeCaptionDrawState *)item)->delay;
        }
        if (t < 0)
            t = (short)((struct ArcadeCaptionDrawState *)item)->delay;
        inv_t = (short)((struct ArcadeCaptionDrawState *)item)->delay - t;
        if (((struct ArcadeCaptionDrawState *)item)->timer >= ((struct ArcadeCaptionDrawState *)item)->duration) {
            if (u > ((struct ArcadeCaptionDrawState *)item)->fadeFrames)
                u = ((struct ArcadeCaptionDrawState *)item)->fadeFrames;
            if (u < 0)
                u = ((struct ArcadeCaptionDrawState *)item)->fadeFrames;
            u = ((struct ArcadeCaptionDrawState *)item)->fadeFrames - u;
            r = ((struct ArcadeCaptionDrawState *)item)->start[0] + (((struct ArcadeCaptionDrawState *)item)->end[0] - ((struct ArcadeCaptionDrawState *)item)->start[0]) * u / ((struct ArcadeCaptionDrawState *)item)->fadeFrames;
            g = ((struct ArcadeCaptionDrawState *)item)->start[1] + (((struct ArcadeCaptionDrawState *)item)->end[1] - ((struct ArcadeCaptionDrawState *)item)->start[1]) * u / ((struct ArcadeCaptionDrawState *)item)->fadeFrames;
            b = ((struct ArcadeCaptionDrawState *)item)->start[2] + (((struct ArcadeCaptionDrawState *)item)->end[2] - ((struct ArcadeCaptionDrawState *)item)->start[2]) * u / ((struct ArcadeCaptionDrawState *)item)->fadeFrames;
        } else {
            r = ((struct ArcadeCaptionDrawState *)item)->start[0] + (((struct ArcadeCaptionDrawState *)item)->end[0] - ((struct ArcadeCaptionDrawState *)item)->start[0]) * inv_t / (short)((struct ArcadeCaptionDrawState *)item)->delay;
            g = ((struct ArcadeCaptionDrawState *)item)->start[1] + (((struct ArcadeCaptionDrawState *)item)->end[1] - ((struct ArcadeCaptionDrawState *)item)->start[1]) * inv_t / (short)((struct ArcadeCaptionDrawState *)item)->delay;
            b = ((struct ArcadeCaptionDrawState *)item)->start[2] + (((struct ArcadeCaptionDrawState *)item)->end[2] - ((struct ArcadeCaptionDrawState *)item)->start[2]) * inv_t / (short)((struct ArcadeCaptionDrawState *)item)->delay;
        }

        r = r * ((struct ArcadeCaptionDrawState *)item)->level >> 8;
        g = g * ((struct ArcadeCaptionDrawState *)item)->level >> 8;
        b = b * ((struct ArcadeCaptionDrawState *)item)->level >> 8;
        color = r | (g << 8) | (b << 16);
        glyph = *s;
        ch = *s;
        if (glyph == ' ') {
            width = digit + ((struct ArcadeCaptionDrawState *)item)->spacing;
        } else {
            blend = (flags >> 4) & 2;
            blend <<= 24;
            mode = (flags & 3) << 21;
            ((struct ArcadeDrawFont *)fontContext)->ot = ot + 1;
            ((struct ArcadeDrawFont *)fontContext)->color = color | blend;
            ((struct ArcadeDrawFont *)fontContext)->mode = (((struct ArcadeDrawFont *)fontContext)->mode & ~0x600000) | mode;
            if (flags & 16) {
                drawFontGlyph((struct ArcadeDrawFont *)fontContext, (glyph & 255) | 256, x, y);
                width = digit;
            } else if (ch >= '0' && ch <= '9') {
                drawFontGlyph((struct ArcadeDrawFont *)fontContext, (glyph & 255) | 512, x + ((digit + ((struct ArcadeCaptionDrawState *)item)->spacing) >> 1), y);
                width = digit;
            } else {
                drawFontGlyph((struct ArcadeDrawFont *)fontContext, glyph & 255, x, y);
                width = getGlyphAdvance(fontContext, glyph, s[1]);
            }
            width += ((struct ArcadeCaptionDrawState *)item)->spacing;
            if (shadow) {
                int alpha = 0x2000000;
                int sg, sb;
                fade = r * inv_t / (short)((struct ArcadeCaptionDrawState *)item)->delay;
                sg = g * inv_t / (short)((struct ArcadeCaptionDrawState *)item)->delay;
                sb = b * inv_t / (short)((struct ArcadeCaptionDrawState *)item)->delay;
                shadow = ((struct ArcadeCaptionDrawState *)item)->shadowSpread * inv_t / (short)((struct ArcadeCaptionDrawState *)item)->delay;
                ((struct ArcadeDrawFont *)fontContext)->ot = ot;
                ((struct ArcadeDrawFont *)fontContext)->mode = (((struct ArcadeDrawFont *)fontContext)->mode & ~0x600000) | 0x200000;
                ((struct ArcadeDrawFont *)fontContext)->color = fade | (sg << 8) | (sb << 16) | alpha;
                drawFontGlyph((struct ArcadeDrawFont *)fontContext, ch, x - shadow, y);
                drawFontGlyph((struct ArcadeDrawFont *)fontContext, ch, x + shadow, y);
            }
        }
        if (flags & 4) {
            rect = menu_alloc_clip(ot, color << 1);
            rect[0] = x;
            rect[1] = y;
            rect[2] = width;
            rect[3] = height;
        }
        s++;
        x += width;
        count--;
        i++;
    } while (1);
}

static int arcade_measure_caption_width(ArcadePanelListItem *captionItem,struct FontMeasureCtx * fontContext)
{
    int width = 0;
    const char *s = ((struct ArcadeTextItem *)captionItem)->text;
    int digit_width;
    char c;

    applyFontStyle((struct FontMeasureCtx *)fontContext, ((struct ArcadeTextItem *)captionItem)->font_mode);
    digit_width = ((struct FontMeasureCtx *)fontContext)->digit_width;
    while ((c = *s++) != '\0') {
        unsigned char ch = c;
        if (ch >= '0' && ch <= '9') {
            width += digit_width;
        } else if (c == ' ') {
            width += digit_width;
        } else {
            width += getGlyphAdvance((struct FontMeasureCtx *)fontContext, c, *s);
        }
        width += ((struct ArcadeTextItem *)captionItem)->spacing;
    }
    return width;
}

void arcade_init_choice_menu(ArcadePrompt * p,struct ArcadeChoiceMenuConfig * cfg)
{
    enum { ARCADE_CHOICE_MENU_STYLE_SMALL = 0, ARCADE_CHOICE_MENU_STYLE_MEDIUM = 8, ARCADE_CHOICE_MENU_STYLE_LARGE = 12 };
    int font = ((struct ArcadeChoiceMenuConfig *)cfg)->font;
    int height, width, spacing;
    ArcadePanelListItem *item, *first, *second;
    ArcadePanelStyle *style;

    switch (((struct ArcadeChoiceMenuConfig *)cfg)->flags & 12) {
    case ARCADE_CHOICE_MENU_STYLE_MEDIUM: width = 96; height = 24; break;
    case ARCADE_CHOICE_MENU_STYLE_LARGE: width = 128; height = 24; break;
    case ARCADE_CHOICE_MENU_STYLE_SMALL:
    default: width = 80; height = 12; break;
    }
    ((ArcadePrompt *)p)->width = width;
    ((ArcadePrompt *)p)->height = height;
    style = &g_arcade_prompt_title_style;
    style->font = font;
    item = &((ArcadePrompt *)p)->title;
    arcade_init_player_choice_panel(item, style);
    item->text = ((struct ArcadeChoiceMenuConfig *)cfg)->title;
    first = &((ArcadePrompt *)p)->options[0];
    arcade_init_player_choice_panel(first, 0);
    *(int *)&first->data[28] = font;
    spacing = ((struct ArcadeChoiceMenuConfig *)cfg)->spacing;
    first->data[10] = spacing;
    *(short *)&first->data[12] = 64;
    first->text = ((struct ArcadeChoiceMenuConfig *)cfg)->options[0];
    second = &((ArcadePrompt *)p)->options[1];
    arcade_init_player_choice_panel(second, 0);
    *(int *)&second->data[28] = font;
    spacing = ((struct ArcadeChoiceMenuConfig *)cfg)->spacing;
    second->data[10] = spacing;
    *(short *)&second->data[12] = 64;
    second->text = ((struct ArcadeChoiceMenuConfig *)cfg)->options[1];
    ((ArcadePrompt *)p)->choice = ((struct ArcadeChoiceMenuConfig *)cfg)->choice;
    ((ArcadePrompt *)p)->flags = ((struct ArcadeChoiceMenuConfig *)cfg)->flags;
    ((ArcadePrompt *)p)->timer = -1;
    ((ArcadePrompt *)p)->delay = 0;
    ((ArcadePrompt *)p)->state = 0;
}

void arcade_open_choice_menu(ArcadePrompt *prompt)
{
    arcade_start_caption(&prompt->title, 60);
    arcade_start_caption(&prompt->options[0], -1);
    arcade_start_caption(&prompt->options[1], -1);
    prompt->timer = 0;
    prompt->delay = 0;
}

void arcade_reset_choice_menu(ArcadePrompt *prompt)
{
    prompt->timer = -1;
    prompt->delay = 0;
    prompt->title.index = -1;
    prompt->options[0].index = -1;
    prompt->options[1].index = -1;
}

void arcade_close_choice_menu(ArcadePrompt *prompt)
{
    prompt->timer = GT2_EXIT_DELAY_FRAMES;
    arcade_hide_caption(&prompt->title);
}

int arcade_update_choice_menu(struct ChoicePanel *p, unsigned int *input)
{
    enum { cycleFrames = GT2_DIALOG_BLINK_PERIOD, openFrames = GT2_FADE_FRAMES, switchFrames = GT2_TENTH_SECOND_FRAMES };
    int result = -2;

    if (p->frame < 0) {
        if (p->frame < -1)
            p->frame++;
        arcade_update_caption(&p->captions[0]);
        return result;
    }
    if (++p->frame >= cycleFrames) {
        p->frame = openFrames;
        p->flags &= ~128;
    }
    if (p->timer > 0)
        p->timer--;
    if (input) {
        int previous = p->choice;
        int choice = previous;
        unsigned int buttons = input[1];
        if (buttons & 4)
            choice = 0;
        if (buttons & 8)
            choice = 1;
        if (choice != previous) {
            if (p->frame >= openFrames)
                p->frame = openFrames;
            p->timer = switchFrames;
            p->flags |= 128;
            result = -3;
        }
        p->choice = choice;
        if (buttons & 0xa00)
            result = choice;
        if (buttons & 0x500)
            result = -1;
    }
    arcade_update_caption(&p->captions[0]);
    arcade_update_caption(&p->captions[1]);
    arcade_update_caption(&p->captions[2]);
    return result;
}

/* Draws the two-option arcade confirmation modal with open/close gradient
 * wipe transitions, title caption, and active choice highlight framing. */
void arcade_draw_choice_menu(struct ChoicePanel *p, unsigned long *draw, KeyText *font)
{
    const int closeFrames = GT2_FADE_OUT_FRAMES, openFrames = GT2_FADE_FRAMES, fadeFrames = GT2_REFRESH_HZ;
    struct GradientRect grad;
    int flags;
    int shade = 127, offset = 0;
    int bottom;
    int dy = -2, dy2 = -2;

    int t, frame, left, right, center, top, start, end;
    int r, b, color, fade, w;
    struct PanelCaption *initial, *cap, *cap1, *cap2;

    flags = p->flags;
    if (flags & 8)
        dy2 = dy = -4;
    frame = p->frame;
    if (frame < 0) {
        if (frame < -1) {
            int x, y;
            shade = frame;
            t = shade + closeFrames + 1;
            b = 255 - 255 * t / closeFrames;
            right = left = r = 0;
            if (flags & 1) {
                left = b;
                b = 0;
            }
            if (p->choice) {
                r = b;
                right = left;
                b = left = 0;
            }
            color = left | (b << 16);
            shade = right | (r << 16);
            offset = p->width - p->width * t / closeFrames;
            grad.x = p->x - offset;
            grad.w = offset * 2;
            grad.y = p->y;
            grad.h = p->height;
            grad.left = color;
            grad.right = shade;
            arcade_draw_gradient(draw, &grad);
            gpu_alloc_draw_mode(draw, 32);
            initial = &p->captions[0];
            right = arcade_measure_caption_width((ArcadePanelListItem *)initial, font);
            x = p->x;
            y = p->y;
            initial->x = x - (right >> 1);
            initial->y = y + dy;
            arcade_draw_player_choice_panel(initial, draw, font);
        }
        return;
    }
    if (frame < openFrames) {
        t = openFrames - frame;
        center = frame;
        shade = 127 * center / openFrames;
        offset = (p->width << 1) * t / openFrames;
    }
    if (flags & 2)
        offset = -offset;
    color = shade | (shade << 8) | (shade << 16);
    center = p->x + offset;
    w = p->width;
    left = center;
    left -= w;
    right = center;
    right += w;
    top = p->y;
    bottom = top + p->height;
    {
        short *line = (short *)gpu_alloc_flat_line_vertices(draw, color);
        line[0] = left;
        line[2] = right;
        line[1] = top;
        line[3] = top;
    }
    {
        short *line = (short *)gpu_alloc_flat_line_vertices(draw, color);
        line[0] = left;
        line[2] = right;
        line[1] = bottom;
        line[3] = bottom;
    }
    {
        short *line = (short *)gpu_alloc_flat_line_vertices(draw, color);
        line[0] = left;
        line[2] = left;
        line[1] = top;
        line[3] = bottom;
    }
    {
        short *line = (short *)gpu_alloc_flat_line_vertices(draw, color);
        line[0] = center;
        line[2] = center;
        line[1] = top;
        line[3] = bottom;
    }
    {
        short *line = (short *)gpu_alloc_flat_line_vertices(draw, color);
        line[0] = right;
        line[2] = right;
        line[1] = top;
        line[3] = bottom;
    }
    cap = &p->captions[0];
    w = arcade_measure_caption_width((ArcadePanelListItem *)cap, font);
    {
        int x = p->x - (w >> 1);
        cap->x = x;
    }
    cap->y = top + dy;
    arcade_draw_player_choice_panel(cap, draw, font);
    if (p->frame >= 0) {
        cap1 = &p->captions[1];
        w = arcade_measure_caption_width((ArcadePanelListItem *)cap1, font);
        cap1->x = left + ((p->width - w) >> 1);
        cap1->y = bottom + dy2;
        cap1->data[14] = shade;
        arcade_draw_player_choice_panel(cap1, draw, font);
        cap2 = &p->captions[2];
        w = arcade_measure_caption_width((ArcadePanelListItem *)cap2, font);
        cap2->x = center + ((p->width - w) >> 1);
        cap2->y = bottom + dy2;
        cap2->data[14] = shade;
        arcade_draw_player_choice_panel(cap2, draw, font);
    }
    offset = p->width * p->timer / (openFrames / 2);
    if (!p->choice) {
        right = center;
        start = right;
        end = right + offset;
    } else {
        left = center;
        start = left;
        end = left - offset;
    }
    fade = 0;
    if (p->frame >= openFrames) {
        fade = fadeFrames - (p->frame - openFrames) * 4;
        if (fade < 0)
            fade = 0;
    }
#if GT2_VIDEO_PAL
    b = (shade * 255) >> 7;
#else
    b = shade;
    b = (b * 255) >> 7;
#endif
    center = 128;
    if (flags & 128)
        center = 255;
    center = r = center * fade / fadeFrames;
    shade = b << 16;
    if (flags & 1) {
        r = b;
        b = center;
        shade = r;
    }
    draw++;
    if (p->timer > 0) {
        short *line;
        unsigned long *quad = allocGradientQuad(draw);
        quad[0] = quad[4] = r | (center << 8) | (b << 16) | 0x3a000000;
        quad[2] = quad[6] = shade;
        line = (short *)quad;
        line[2] = line[10] = start;
        line[6] = line[14] = end;
        line[3] = line[7] = top;
        line[11] = line[15] = bottom;
    }
    {
        short *line = (short *)gpu_alloc_flat_quad(draw, r | (center << 8) | (b << 16) | 0x02000000);
        line[2] = line[6] = left;
        line[4] = line[8] = right;
        line[3] = line[5] = top;
        line[7] = line[9] = bottom;
    }
    gpu_alloc_draw_mode(draw, 32);
}

static void arcade_init_list_entry(struct ArcadeListItem *entry)
{
    unsigned int entryKind;

    entryKind = (unsigned int)entry->flags & 1;
    switch (entryKind) {
    case 0: {
        struct ArcadeTextItem *caption = (struct ArcadeTextItem *)entry->displayObject;
        arcade_init_player_choice_panel(caption, (struct ArcadeTextStyle *)entry->style);
        caption->text = (const char *)entry->content;
        break;
    }
    case 1: {
        struct PanelIcon *icon = (struct PanelIcon *)entry->displayObject;
        arcade_init_panel_icon(icon, (const struct ArcadePanelIconStyle *)entry->style);
        icon->image = (struct PanelImage *)entry->content;
        break;
    }
    }
}

static void arcade_reveal_list_entry(struct ArcadeListItem *entry)
{
    unsigned int entryKind;
    unsigned int iconAddress;
    ArcadeListCaptionTiming *caption;

    entryKind = (unsigned int)entry->flags & 1;
    switch (entryKind) {
        case 0:
            caption = (ArcadeListCaptionTiming *)entry->displayObject;
        caption->holdFrames = GT2_REFRESH_HZ;
        caption->effectFrames = GT2_TWO_SECOND_FRAMES;
        arcade_start_caption(caption, 0xffffffff);
            break;
        case 1:
            iconAddress = entry->displayObject;
        arcade_start_panel_icon((struct PanelIcon *)iconAddress);
            break;
    }
}

static void arcade_update_list_entry(struct ArcadeListItem *entry)
{
    unsigned int entryKind;
    unsigned int iconAddress;
    unsigned int captionAddress;

    entryKind = (unsigned int)entry->flags & 1;
    switch (entryKind) {
        case 0:
            captionAddress = entry->displayObject;
        arcade_update_caption((struct PanelCaption *)captionAddress);
            break;
        case 1:
            iconAddress = entry->displayObject;
        arcade_update_panel_icon((struct PanelIcon *)iconAddress);
            break;
    }
}

static void arcade_hide_list_entry(struct ArcadeListItem * entryData)
{
    struct ArcadeListItem *entry = (struct ArcadeListItem *)entryData;

    switch (entry->flags & 1) {
    case 0:
        arcade_hide_caption((ArcadePanelListItem *)entry->displayObject);
        break;
    case 1:
        arcade_hide_panel_icon((unsigned short *)entry->displayObject);
        break;
    }
}

static void arcade_draw_list_entry(struct ArcadeListItem *entry, unsigned long *draw, struct ArcadeDrawFont *fontContext)
{
    switch (entry->flags & 1) {
    case 0:
        arcade_draw_player_choice_panel((struct ArcadeCaptionDrawState *)entry->displayObject, draw, fontContext);
        break;
    case 1:
        arcade_draw_panel_icon((struct PanelIcon *)entry->displayObject, draw);
        break;
    }
}

static void arcade_position_list_entry(struct ArcadeListItem *entry, int positionX, int positionY)
{
    struct PanelCaption *captionPosition;
    ArcadeIconPositionView *iconPosition;

    switch (entry->flags & 1) {
    case 0:
        captionPosition = (struct PanelCaption *)entry->displayObject;
        captionPosition->x = positionX;
        captionPosition->y = positionY;
        break;
    case 1:
        iconPosition = (ArcadeIconPositionView *)entry->displayObject;
        iconPosition->x = positionX;
        iconPosition->y = positionY;
        break;
    }
}

static void arcade_set_list_entry_level(struct ArcadeListItem *state, int level)
{
    switch (state->flags & 1) {
    case 0:
        ((unsigned char *)state->displayObject)[14] = level;
        break;
    case 1:
        ((unsigned char *)state->displayObject)[12] = level;
        break;
    }
}

static void arcade_highlight_list_entry(struct ArcadeListItem *entry)
{
    unsigned char entryKind;
    unsigned int iconAddress;
    unsigned int iconFlagsAddress;
    unsigned char iconFlags;
    unsigned int captionAddress;
    unsigned int captionFlagsAddress;
    unsigned short captionFlags;

    entryKind = entry->flags;
    switch (entryKind) {
        case 0:
            captionAddress = entry->displayObject;
        captionFlagsAddress = captionAddress + 12;
        captionFlags = *(unsigned short *)captionFlagsAddress | 8;
        *(unsigned short *)captionFlagsAddress = captionFlags;
        arcade_skip_caption_intro((ArcadeCaptionTimingView *)captionAddress);
            break;
        case 1:
            iconAddress = entry->displayObject;
        iconFlagsAddress = iconAddress + 4;
        iconFlags = *(unsigned char *)iconFlagsAddress | 1;
        *(unsigned char *)iconFlagsAddress = iconFlags;
        arcade_skip_panel_icon_intro(iconAddress);
            break;
    }
}

static void arcade_clear_list_entry_highlight(struct ArcadeListItem *item)
{
    switch (item->flags & 1) {
    case 0:
        ((struct ArcadeTextItem *)item->displayObject)->flags &= 0xf7;
        break;
    case 1:
        ((struct PanelIcon *)item->displayObject)->flags &= 0xfe;
        break;
    }
}

void arcade_init_menu_list(struct ArcadeList * listData)
{
    int i;

    ((struct ArcadeList *)listData)->cursor = 0;
    ((struct ArcadeList *)listData)->blink = 0;
    ((struct ArcadeList *)listData)->step = 0;
    ((struct ArcadeList *)listData)->revealed = 0;
    ((struct ArcadeList *)listData)->focus = -1;
    ((struct ArcadeList *)listData)->revealDelay = GT2_TENTH_SECOND_FRAMES;
    for (i = 0; i < ((struct ArcadeList *)listData)->count; i++)
        arcade_init_list_entry(&((struct ArcadeList *)listData)->items[i]);
}

void arcade_open_menu_list(struct ArcadeList *list)
{
    int count = list->cursor - list->page_step;
    int i;

    list->focus = 0;
    if (count < 0) {
        count = 0;
    }
    for (i = 0; i < count; i++) {
        arcade_reveal_list_entry(&list->items[i]);
    }
    list->revealDelay = GT2_TENTH_SECOND_FRAMES;
    list->revealed = count;
    list->blink = GT2_HALF_SECOND_FRAMES;
}

void arcade_close_menu_list(struct ArcadeList * listData)
{
    int i;

    ((struct ArcadeList *)listData)->focus = -GT2_CAR_INFO_CLOSE_DELAY;
    for (i = 0; i < ((struct ArcadeList *)listData)->count; i++) {
        if (i != ((struct ArcadeList *)listData)->cursor)
            arcade_hide_list_entry(&((struct ArcadeList *)listData)->items[i]);
    }
}

void *arcade_update_menu_list(struct ArcadeList *data, unsigned int *input)
{
    enum { closeTick = -GT2_CAR_INFO_CLOSE_TICK, blinkLimit = GT2_REFRESH_HZ, timerLimit = GT2_TITLE_BLINK_PERIOD, revealDelay = GT2_TENTH_SECOND_FRAMES, scrollStep = GT2_REPLAY_TIMER_TICKS };
    int result = -2;
    int i;
    unsigned int keys;

    for (i = 0; i < ((struct ArcadeList *)data)->count; i++)
        arcade_update_list_entry(&((struct ArcadeList *)data)->items[i]);
    if (((struct ArcadeList *)data)->focus < 0) {
        if (((struct ArcadeList *)data)->focus != -1 && ++((struct ArcadeList *)data)->focus == closeTick)
            arcade_hide_list_entry(&((struct ArcadeList *)data)->items[((struct ArcadeList *)data)->cursor]);
        return (void *)result;
    }
    if (((struct ArcadeList *)data)->step < 0)
        ((struct ArcadeList *)data)->step++;
    if (((struct ArcadeList *)data)->step > 0)
        ((struct ArcadeList *)data)->step--;
    if (++((struct ArcadeList *)data)->blink > blinkLimit)
        ((struct ArcadeList *)data)->blink = 0;
    if (++((struct ArcadeList *)data)->focus > timerLimit)
        ((struct ArcadeList *)data)->focus = 0;
    if (input) {
        keys = ((unsigned int *)input)[1];
        if (keys & 0x500) {
            result = -1;
        } else {
            i = ((struct ArcadeList *)data)->cursor;
            if (keys & 0xa00) {
                struct ArcadeListItem *item = ((struct ArcadeList *)data)->items + i;
                int enabled = !(item->flags & 0x80);
                result = -4;
                if (enabled)
                    result = item->action;
            } else {
                keys |= ((unsigned int *)input)[3];
                if (keys & 1) {
                    arcade_clear_list_entry_highlight(&((struct ArcadeList *)data)->items[i--]);
                    ((struct ArcadeList *)data)->step = -scrollStep;
                    if (i < 0)
                        i = ((struct ArcadeList *)data)->flags & 4 ? ((struct ArcadeList *)data)->count - 1 : 0;
                    result = -3;
                    arcade_highlight_list_entry(&((struct ArcadeList *)data)->items[i]);
                    ((struct ArcadeList *)data)->blink = 0;
                }
                if (keys & 2) {
                    arcade_clear_list_entry_highlight(&((struct ArcadeList *)data)->items[i++]);
                    ((struct ArcadeList *)data)->step = scrollStep;
                    if (i >= ((struct ArcadeList *)data)->count) {
                        i = ((struct ArcadeList *)data)->count - 1;
                        if (((struct ArcadeList *)data)->flags & 4)
                            i = 0;
                    }
                    result = -3;
                    arcade_highlight_list_entry(&((struct ArcadeList *)data)->items[i]);
                    ((struct ArcadeList *)data)->blink = 0;
                }
                ((struct ArcadeList *)data)->cursor = i;
            }
        }
    }
    if (((struct ArcadeList *)data)->revealed < ((struct ArcadeList *)data)->count && --((struct ArcadeList *)data)->revealDelay == 0) {
        arcade_reveal_list_entry(&((struct ArcadeList *)data)->items[((struct ArcadeList *)data)->revealed]);
        ((struct ArcadeList *)data)->revealed++;
        ((struct ArcadeList *)data)->revealDelay = revealDelay;
    }
    return (void *)result;
}

/* Draws a vertically scrolling arcade menu list with interpolated scroll step,
 * animated cursor box, dimming for disabled rows, and edge indicator arrows. */
unsigned int arcade_draw_menu_list(struct ArcadeList *list, unsigned long *ot, KeyText *fontContext)
{
    struct ArcadeListItem *item;
    enum { SCROLL_FRAMES = GT2_REPLAY_TIMER_TICKS, BLINK_FRAMES = GT2_REFRESH_HZ, ARROW_MAX = GT2_ARROW_FADE_END, ARROW_SPAN = GT2_ARROW_FADE_STEPS };
    KeyBox box;
    struct FadeTri *tri;
    int height, enabled;
    int cursor, rows, half, rest;
    int y, start, i, bright;
    int enteringRow, leavingRow, fade_in, fade_out, end, pitch;
    int x;

    cursor = list->cursor;
    rows = list->page_step;
    pitch = list->row_spacing + list->height;
    end = rows;
    enteringRow = -1;
    leavingRow = -1;
    y = list->y + list->step * (list->height + list->row_spacing) / SCROLL_FRAMES;
    half = rows >> 1;
    rest = rows - half;
    fade_out = (list->step << 7) / SCROLL_FRAMES;
    if (fade_out < 0) {
        fade_out = -fade_out;
    }
    fade_in = 128 - fade_out;
    start = cursor - half;
    if (start + rows >= list->count) {
        start = list->count - rows;
    }
    if (start < 0) {
        start = 0;
    }
    if (list->step < 0) {
        enteringRow = cursor - half;
        leavingRow = cursor + rest;
        if (enteringRow >= list->count - rows) {
            enteringRow = -1;
        }
        if (leavingRow < rows) {
            leavingRow = -1;
        }
        end = rows + 1;
        if (cursor == list->count - 1) {
            enteringRow = list->count - rows;
            if (rows >= list->count) {
                end = list->page_step;
                y = list->y;
                enteringRow = -1;
            }
        } else if ((cursor < half) | (cursor >= list->count - rest)) {
            end = rows;
            y = list->y;
        }
    }
    if (list->step > 0) {
        enteringRow = cursor + rest - 1;
        leavingRow = cursor - half - 1;
        if (enteringRow < rows) {
            enteringRow = -1;
        }
        if (leavingRow >= list->count - rows) {
            leavingRow = -1;
        }
        end++;
        y -= pitch;
        start--;
        if (cursor == 0) {
            start = -1;
            end = rows + 1;
            enteringRow = rows + start;
            if (rows >= list->count) {
                y = list->y;
                end = rows;
                enteringRow = start;
                start = 0;
            }
        } else if ((cursor <= half) | (cursor > list->count - rest)) {
            start++;
            end = rows;
            y = list->y;
        }
    }
    end += start;
    for (i = start; ; i++) {
        if (i < end) {
            if ((i >= 0) & (i < list->count)) {
                item = &list->items[i];
                height = item->height;
                if (height <= 0) height = list->height;
                if ((i == cursor) & (list->focus >= 0)) {
                    switch (item->flags & 1) {
                    case 1:
                        box.rect.x = list->x;
                        box.rect.y = y;
                        box.rect.w = list->width;
                        box.rect.h = height;
                        box.dark = 0x7071e;
                        box.light = 0x17175e;
                        enabled = (item->flags >> 7) ^ 1;
                        if (enabled) {
                            box.dark = 0x1e1e1e;
                            box.light = 0x5e5e5e;
                        }
                        drawAnimatedKeyBoxHighlight(ot, &box, (list->blink << 7) / BLINK_FRAMES);
                        break;
                    }
                }
                bright = 32;
                enabled = (item->flags >> 7) ^ 1;
                if (enabled) bright = 128;
                if (i == enteringRow) bright = bright * fade_in >> 7;
                if (i == leavingRow) bright = bright * fade_out >> 7;
                arcade_set_list_entry_level(item, bright);
                arcade_position_list_entry(item, list->x, y + (height >> 1));
                arcade_draw_list_entry(item, ot + 1, (struct ArcadeDrawFont *)fontContext);
                y += list->row_spacing + height;
            }
        } else break;
    }
    if (list->focus >= 0) {
        i = ARROW_MAX - list->focus;
        x = list->x;
        if (i > ARROW_SPAN) i = ARROW_SPAN;
        if (i < 0) i = 0;
        bright = i * 255 / ARROW_SPAN;
        if (start > 0) {
            tri = gpu_alloc_flat_triangle(ot, bright | (bright >> 1) << 8 | 0x2000000);
            y = list->y - list->row_spacing;
            tri->x0 = x;
            tri->x1 = x + 6;
            tri->x2 = x - 6;
            tri->y0 = y - 10;
            tri->y1 = y;
            tri->y2 = y;
        }
        if (end < list->count) {
            tri = gpu_alloc_flat_triangle(ot, bright | (bright >> 1) << 8 | 0x2000000);
            y = list->y + pitch * rows;
            tri->x0 = x;
            tri->x1 = x - 6;
            tri->x2 = x + 6;
            tri->y0 = y + 10;
            tri->y1 = y;
            tri->y2 = y;
        }
        return (unsigned int)gpu_alloc_draw_mode(ot, 32);
    }
    return ARROW_MAX;
}

static void arcade_init_panel_icon(struct PanelIcon *iconAddress, const struct ArcadePanelIconStyle *data)
{
    struct PanelIcon *icon = (struct PanelIcon *)iconAddress;
    const struct ArcadePanelIconStyle *cfg = (const struct ArcadePanelIconStyle *)data;

    if (!cfg) {
        icon->count = 2;
        icon->first = GT2_HALF_SECOND_FRAMES;
        icon->spread = 32;
        icon->shade = 128;
        icon->peak = 64;
        icon->flags = 0;
        icon->scale = 128;
    } else {
        int spread;

        icon->count = cfg->count;
        icon->first = cfg->first;
        icon->flags = cfg->flags;
        spread = cfg->spread;
        icon->spread = spread;
        icon->shade = cfg->shade;
        icon->peak = cfg->peak;
        icon->scale = cfg->scale;
    }
    icon->frame = -1;
}

static void arcade_start_panel_icon(struct PanelIcon *icon)
{
    icon->frame = 0;
}

static void arcade_skip_panel_icon_intro(struct PanelIcon *address)
{
    struct PanelIcon *icon = (struct PanelIcon *)address;

    icon->frame = icon->first;
}

static void arcade_hide_panel_icon(unsigned short *iconFields)
{
    iconFields[10] = ~iconFields[1];
}

static void arcade_update_panel_icon(struct PanelIcon *icon)
{
    short frame = icon->frame;
    if (frame >= 0) {
        if (++icon->frame >= icon->first + icon->count)
            icon->frame = icon->first;
    } else if (frame < -1) {
        icon->frame++;
    }
}

static __inline__ void panel_sprite(struct PanelSprite *sprite, struct PanelImage *image, int x, int y)
{
    sprite->xy = x - (image->width >> 1) + ((unsigned)(y - (image->height >> 1)) << 16);
    sprite->uv = image->uv;
    memcpy(&sprite->size, (const char *)image + 4, sizeof(sprite->size));
}

static void arcade_draw_panel_icon(struct PanelIcon *icon, unsigned long *draw)
{
    int spread = 1, shadows = 0, shadow = 0;
    int scale = icon->scale, duration = icon->first;
    int x, y, half, frame, shade;
    unsigned short mode;
    struct PanelImage *image;
    if (icon->frame == -1) return;
    half = icon->image->width >> 1;
    if (scale != 128) half = half * scale / 128;
    x = icon->x;
    y = icon->y;
    switch (icon->flags & 0x60) {
    case 0x20: x += half; break;
    case 0x40: x -= half; break;
    }
    frame = icon->frame;
    if (frame < 0) {
        if (frame < -1) {
            struct PanelBand band;
            int halfHeight, dx;
            shadow = icon->image->width;
            { int last = duration + 1; frame = last + icon->frame; }
            if (scale != 128) shadow = shadow * scale / 128;
            spread = shadow * frame / duration;
            dx = icon->spread * frame / duration;
            shade = icon->image->height >> 1;
            if (scale != 128) shade = shade * scale / 128;
            halfHeight = shade - shade * frame / duration;
            shade = icon->shade + -icon->shade * frame / duration;
            shade *= 2;
            if (shade > 192) shade = 192;
            band.x = x - half + spread;
            band.w = 2 * half + dx - spread;
            band.y = y - halfHeight;
            band.h = 2 * halfHeight;
            band.left = 0;
            band.right = shade;
            arcade_draw_band(draw,&band);
            band.x = x - half - dx;
            band.left = shade;
            band.right = 0;
            arcade_draw_band(draw,&band);
            gpu_alloc_draw_mode(draw,32);
        }
        return;
    }
    if (frame < duration) {
        shade = icon->shade * frame / duration;
        frame = duration - frame;
        spread = icon->spread * frame / duration;
        shadow = icon->shade * frame / duration;
        shadows = 1;
    } else {
        shade = icon->shade;
        if (icon->flags & 1) {
            frame -= duration;
            if (frame > duration) frame = duration;
            frame = duration - frame;
            shade += (icon->peak - shade) * frame / duration;
        }
    }
    if (!(icon->flags & 4)) shadows = 0;
    mode = (icon->flags & 0x18) << 2;
    image = icon->image;
    if (scale != 128) {
        if (shadows) {
            arcade_draw_image_xy_scaled(draw,image,x-spread,y,shadow,scale,32);
            arcade_draw_image_xy_scaled(draw,image,x+spread,y,shadow,scale,32);
        }
        if (icon->flags & 2) arcade_draw_image_xy_scaled(draw,image,x,y,shade,scale,mode);
        else arcade_draw_scaled_image(draw,image,x,y,shade,scale);
    } else {
        struct PanelSprite *sprite;
        if (shadows) {
            unsigned color = shadow | (shadow << 8) | (shadow << 16) | 0x02000000;
            sprite = ot_alloc_sprite(draw, color);
            panel_sprite(sprite, image, x-spread, y);
            sprite = ot_alloc_sprite(draw, color);
            panel_sprite(sprite, image, x+spread, y);
            gpu_alloc_draw_mode(draw,image->page | mode);
        }
        if (icon->flags & 2) {
            sprite = ot_alloc_sprite(draw, shade | (shade << 8) | (shade << 16) | 0x02000000);
            panel_sprite(sprite, image, x, y);
        } else {
            sprite = ot_alloc_sprite(draw, shade | (shade << 8) | (shade << 16));
            panel_sprite(sprite, image, x, y);
        }
        gpu_alloc_draw_mode(draw,mode | image->page);
    }
}
