#include "race_settings_split_internal.h"

/* Store the category description and refresh both descriptions in the glyph cache when the active menu uses double-byte text. */
static void race_setup_set_category_description(unsigned int description)
{
    unsigned char inactive;
    unsigned int font;
    unsigned int item_description;

    inactive = g_race_setup_menu_active == 0;
    *(unsigned int *)&g_race_setup_category_description = description;
    if (!(inactive || *(unsigned char *)g_race_block_base != 0)) {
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

    inactive = g_race_setup_menu_active == 0;
    *(unsigned int *)&g_race_setup_item_description = description;
    if (!(inactive || *(unsigned char *)g_race_block_base != 0)) {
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
        RaceSetupGradientBox box;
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
    case RACE_SETUP_FORMAT_TEXT:
        crt_sprintf_gtos_alias(buf, g_race_setup_integer_format, value);
        break;
    case RACE_SETUP_FORMAT_INTEGER:
        crt_sprintf_gtos_alias(buf, "%d.%d", value / 10, value % 10);
        break;
    case RACE_SETUP_FORMAT_TIME:
        value *= 5;
    case RACE_SETUP_FORMAT_DECIMAL:
        crt_sprintf_gtos_alias(buf, "%d.%02d", value / 100, value % 100);
        break;
    case RACE_SETUP_FORMAT_BOOLEAN:
        crt_sprintf_gtos_alias(buf, "%d.%03d", value / 1000, value % 1000);
        break;
    }
}

/* Mark the setup slider inactive by setting its state to -1. */
static void race_setup_disable_slider(RaceSetupSlider *slider)
{
    slider->state = 0xffff;
}

/* Initialize a setup slider with its display parameters and a copy of the value range, clearing its state and animation timer. */
static void race_setup_init_slider(RaceSetupSlider *s, int a, int b, int type, RaceSetupValueRange *range)
{
    s->state = s->timer = 0;
    s->name = (char *)a;
    s->unit = (char *)b;
    s->format = type;
    s->range.bounds = *range;
}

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
        old = value = control->range.bounds.value;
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
            if (value < control->range.bounds.min)
                value = control->range.bounds.min;
        } else if (step > 0) {
            value = step + old;
            if (value > control->range.bounds.max)
                value = control->range.bounds.max;
        }
        if (control->range.bounds.value != value) {
            control->range.bounds.value = value;
            play_menu_sfx(8);
        }
    }
}

/* Draw the slider's endpoint labels or formatted value and unit, highlighting the track only when active. */
static unsigned int race_setup_draw_slider(RaceSetupSlider *const item, unsigned long *draw, int x, int y, int active, int fade)
{
    RaceBitfieldKeyText storage, *text, *valueText;
    enum { RIGHT_LABEL = GT2_RESULT_RIGHT_LABEL_OFFSET };
    char buf[64];
    int number = 1;
    int timer;

    initKeyText((KeyText *)&storage, 6);
    text = &storage;
    text->orderingTable = draw;
    applyFontStyle(&text->font, (Vec3 *)&g_race_font_medium);
    text->mode = 1;
    switch (item->format & 15) {
    case RACE_SETUP_FORMAT_BAR:
        text->color = menu_interpolate_color((unsigned char *)&g_race_setup_color_black, (unsigned char *)&g_race_setup_color_brown, fade, 128);
        drawSpacedTextCentered(text, g_race_setup_gear_slider_left_label, x + 8, y, 1);
        drawSpacedTextCentered(text, g_race_setup_gear_slider_left_label + RIGHT_LABEL, x + 120, y, 1);
        break;
    case RACE_SETUP_FORMAT_GEAR:
        text->color = menu_interpolate_color((unsigned char *)&g_race_setup_color_black, (unsigned char *)&g_race_setup_color_brown, fade, 128);
        drawSpacedTextCentered(text, g_race_setup_slider_endpoint_labels, x + 8, y, 1);
        drawSpacedTextCentered(text, g_race_setup_slider_endpoint_labels + 24, x + 120, y, 1);
        break;
    case RACE_SETUP_FORMAT_PERCENT:
        applyFontStyle((Vec3 *)text, (Vec3 *)&g_race_font_small);
        text->color = menu_interpolate_color((unsigned char *)&g_race_setup_color_black, (unsigned char *)&g_race_setup_color_brown, fade, 128);
        drawSpacedTextCentered(text, g_race_setup_slider_endpoint_labels, x + 4, y, 1);
        drawSpacedTextCentered(text, g_race_setup_slider_endpoint_labels + 24, x + 124, y, 1);
        applyFontStyle((Vec3 *)text, (Vec3 *)&g_race_font_medium);
        text->color = menu_interpolate_color((unsigned char *)&g_race_setup_color_black, (unsigned char *)&g_race_setup_color_slate_blue, fade, 128);
        drawSpacedTextCentered(text, item->name, x + 64, y, 1);
        break;
    default:
        number = 0;
        valueText = &storage;
        valueText->color = menu_interpolate_color((unsigned char *)&g_race_setup_color_black, (unsigned char *)&g_race_setup_color_slate_blue, fade, 128);
        drawTextWithFixedWidthDigits(valueText, item->name, x, y, 1, -3, 0);
        race_setup_format_value(buf, item->range.vals[0], item->format);
        valueText->color = menu_interpolate_color((unsigned char *)&g_race_setup_color_black, (unsigned char *)&g_race_setup_color_gray_94, fade, 128);
        drawTextWithFixedWidthDigitsRightAligned(valueText, buf, x + 80, y, 1, -3, 0);
        valueText->color = menu_interpolate_color((unsigned char *)&g_race_setup_color_black, (unsigned char *)&g_race_setup_color_brown, fade, 128);
        drawTextWithFixedWidthDigits(valueText, item->unit, x + 84, y, 0, -2, 0);
    }
    timer = -1;
    if (active)
        timer = item->timer;
    return race_setup_draw_slider_bar(draw, item->range.vals, fade, x + 8, y, timer, 112, 0, 0, number);
}

const char g_race_setup_unitless_text[] = "";

/* Read the selected axle value for items 07 and 17, a ratio for 916, or a single setting for 2223. Item 5 uses a bias of 128. */
static void race_setup_format_item_value(RaceSetupItemDescriptor *entry, unsigned char *data, char *buf, int use_front_value, int unused)
{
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
        value = ((RaceSetupRatioTable *)data)->values[entry->index - 8];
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
/* Draw the setup label and its formatted values or bounded sliders. Items 1820 use paired tracks; items 2123 use single tracks. */
static void race_setup_draw_item_row(RaceSetupItemDescriptor *const item, unsigned long *draw, int x, int y, int fade, int active)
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
    initKeyText((KeyText *)storage, 6);
    text = storage;
    text[4] = (unsigned int)draw;
    text[3] = (text[3] & ~0x600000) | 0x200000;
    applyFontStyle((Vec3 *)text, (Vec3 *)&g_race_font_medium);
    color = g_race_setup_color_navy;
    if (active)
        color = g_race_setup_color_slate_blue;
    text[5] = menu_interpolate_color((unsigned char *)&g_race_setup_color_black, (unsigned char *)&color, fade, 128);
    label = item->name;
    drawTextWithFixedWidthDigits(text, label, x, y, 1, -3, 0);
    switch (item->index) {
    case 8:
        get_car_setting_values_and_bounds(data, 9, (RaceSetupValueRange *)range);
        race_setup_draw_slider_bar(draw, range, fade, rangeX, y - 16, -1, 112, g_race_setup_gear_slider_left_label, g_race_setup_gear_slider_left_label + RIGHT_LABEL, 1);
        break;
    case 23:
        other = 15;
    case 22:
        if (get_car_setting_values_and_bounds(data, other, (RaceSetupValueRange *)range) > 0)
            race_setup_draw_slider_bar(draw, range, fade, rangeX, y - 16, -1, 112, g_race_setup_slider_endpoint_labels, g_race_setup_slider_endpoint_labels + 24, 1);
        break;
    case 21:
        if (get_car_setting_values_and_bounds(data, 13, (RaceSetupValueRange *)range) > 0)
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
        count = get_car_setting_values_and_bounds(data, id, (RaceSetupValueRange *)ranges);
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
        valueText[5] = menu_interpolate_color((unsigned char *)&g_race_setup_color_black, (unsigned char *)&g_race_setup_color_gray_94, fade, 128);
        drawTextWithFixedWidthDigitsRightAligned(valueText, buf, x + 120, y, 1, -3, 0);
        valueText[5] = menu_interpolate_color((unsigned char *)&g_race_setup_color_black, (unsigned char *)&g_race_setup_color_brown, fade, 128);
        label = item->unit;
        drawTextWithFixedWidthDigits(valueText, label, x + 122, y, 0, -2, 0);
        if (item->format & 128) {
            race_setup_format_item_value(item, data, buf, 0, 0);
            valueText[5] = menu_interpolate_color((unsigned char *)&g_race_setup_color_black, (unsigned char *)&g_race_setup_color_gray_94, fade, 128);
            drawTextWithFixedWidthDigitsRightAligned(valueText, buf, x + 184, y, 1, -3, 0);
            valueText[5] = menu_interpolate_color((unsigned char *)&g_race_setup_color_black, (unsigned char *)&g_race_setup_color_brown, fade, 128);
            label = item->unit;
            drawTextWithFixedWidthDigits(valueText, label, x + 186, y, 0, -2, 0);
        }
    }
}

static int race_setup_count_category_items(char *entry)
{
    RaceSetupCategoryPage *page = (RaceSetupCategoryPage *)entry;
    int i;
    i = 0;
    for (;;) {
        if (i < 16) {
            if (!page->entries[i].item)
                return i;
            i++;
        }
        else
            return 16;
    }
}

/* Draw each setup item using its category enable flag, marking enabled rows with a colored bar. */
static void race_setup_draw_category_items(RaceSetupCategoryPage *menu, unsigned long *draw, int selected, int x, int y, int fade, int timer, int settings_work, signed char *flags)
{
    int n = race_setup_count_category_items((char *)menu);
    int i;

    for (i = 0; ; i++) {
        int enabled;
        RaceSetupItemDescriptor *item;
        struct RaceIcon *icon;
        unsigned int *sprite;

        if (i >= n)
            break;
        enabled = *flags++;
        item = ((RaceSetupCategoryPage *)menu)->entries[i].item;
        if (enabled > 0) {
            short *rect = (short *)menu_alloc_clip(draw, menu_interpolate_color((unsigned char *)&g_race_setup_color_black, (unsigned char *)&g_race_setup_banner_color_brown, fade, 128));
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
            color = menu_interpolate_color((unsigned char *)&g_race_setup_color_black, (unsigned char *)&menu->color, fade, 384);
            color = menu_interpolate_color((unsigned char *)&color, (unsigned char *)&g_race_setup_color_light_gray, t, RACE_FADE_FRAMES * 2 / 3);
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

/* Build the tuning page list from installed suspension, transmission, brake and differential options, and return its page count. */
static unsigned int race_build_active_setup_pages(void)
{
    unsigned int offset = 0xc5394 + 3;
    unsigned char *work = (unsigned char *)(((unsigned long)&g_race_context + offset) & ~3);
    int index, count, n;

    index = get_installed_gear_count(work);
    g_race_active_setup_pages[0] = (struct SetupPage *)&g_race_suspension_setup_single_damper;
    if (has_fully_adjustable_suspension((unsigned int)work))
        g_race_active_setup_pages[0] = (struct SetupPage *)&g_race_suspension_setup_split_dampers;
    count = 1;
    if (has_brake_balance_controller((unsigned int)work))
        g_race_active_setup_pages[count++] = (struct SetupPage *)&g_race_brake_setup_page;
    g_race_active_setup_pages[count] = (struct SetupPage *)g_race_gear_setup_by_count[index];
    if (has_fully_adjustable_transmission((unsigned int)work))
        g_race_active_setup_pages[count] = (struct SetupPage *)g_race_auto_gear_setup_by_count[index];
    count++;
    g_race_active_setup_pages[count++] = (struct SetupPage *)&g_race_downforce_setup_page;

    n = 0;
    if (has_type_five_differential((unsigned int)work)) {
        ((RaceSetupCategoryPage *)&g_race_misc_setup_page)->entries[n].item = (RaceSetupItemDescriptor *)&g_setup_ayc_label;
        ((RaceSetupCategoryPage *)&g_race_misc_setup_page)->entries[n++].id = 13;
    } else if (has_adjustable_differential_settings(work)) {
        ((RaceSetupCategoryPage *)&g_race_misc_setup_page)->entries[0].item = (RaceSetupItemDescriptor *)&g_setup_lsd_initial_torque_label;
        ((RaceSetupCategoryPage *)&g_race_misc_setup_page)->entries[0].id = 10;
        ((RaceSetupCategoryPage *)&g_race_misc_setup_page)->entries[1].item = (RaceSetupItemDescriptor *)&g_setup_lsd_acceleration_label;
        ((RaceSetupCategoryPage *)&g_race_misc_setup_page)->entries[1].id = 11;
        ((RaceSetupCategoryPage *)&g_race_misc_setup_page)->entries[2].item = (RaceSetupItemDescriptor *)&g_setup_lsd_deceleration_label;
        ((RaceSetupCategoryPage *)&g_race_misc_setup_page)->entries[2].id = 12;
        n = 3;
    }
    if (has_setting_14_controller((unsigned int)work)) {
        ((RaceSetupCategoryPage *)&g_race_misc_setup_page)->entries[n].item = (RaceSetupItemDescriptor *)&g_setup_asc_label;
        ((RaceSetupCategoryPage *)&g_race_misc_setup_page)->entries[n++].id = 14;
    }
    if (has_setting_15_controller((unsigned int)work)) {
        ((RaceSetupCategoryPage *)&g_race_misc_setup_page)->entries[n].item = (RaceSetupItemDescriptor *)&g_setup_tcs_label;
        ((RaceSetupCategoryPage *)&g_race_misc_setup_page)->entries[n++].id = 15;
    }
    ((RaceSetupCategoryPage *)&g_race_misc_setup_page)->entries[n].item = 0;
    ((RaceSetupCategoryPage *)&g_race_misc_setup_page)->entries[n].id = -1;
    if (n > 0)
        g_race_active_setup_pages[count++] = (struct SetupPage *)&g_race_misc_setup_page;
    return count;
}

/* Event 0 does nothing; 3 updates sliders with input only for the selected row; 4 draws with transition fading; 6 resets unselected timers; 8 reports the row selectable. */
static int race_handle_setup_slider_event(int event, void *context_, int index)
{
    int result = 0;
    int x = ((RaceMenuListEvent *)context_)->x;
    RaceMenuListState *list = ((RaceMenuListEvent *)context_)->state;
    unsigned long *draw = ((RaceMenuListEvent *)context_)->ot;
    int y = ((RaceMenuListEvent *)context_)->y;
    RaceSetupSlider *slider = &((RaceSetupMenuState *)list->arg)->sliders[index];
    TailPadInput *input = 0;

    switch (event) {
    case RACE_SETUP_EVENT_ACCEPT:
        break;
    case RACE_SETUP_EVENT_DECREMENT:
        result = 1;
        break;
    case RACE_SETUP_EVENT_CANCEL:
        if (index == list->cursor)
            input = ((RaceMenuListEvent *)context_)->input;
        race_setup_update_slider(slider, input);
        break;
    case RACE_SETUP_EVENT_INCREMENT:
        if (list->cursor != index)
            slider->timer = 0;
        break;
    case RACE_SETUP_EVENT_RESET: {
        int opening = list->focus >= 0;
        int closing = list->focus < -1;
        if (opening | closing) {
            int fade = (list->fade << 7) / list->fade_frames;
            int offset = fade;
            if (offset > 0) {
                offset -= 128;
                if (opening)
                    x -= offset;
                fade = (fade * ((RaceMenuListEvent *)context_)->bright) >> 7;
                race_setup_draw_slider(slider, draw, x, y, index == list->cursor, fade);
            }
        }
        break;
    }
    }
    return result;
}

static void race_select_setup_category(RaceSetupMenuState *state, int index);

/* Build the car's available setup pages, select the first category and initialize the slider list with every slider disabled. */
static void race_init_setup_menu(RaceSetupMenuState *state, unsigned int origin_x, unsigned int origin_y)
{
    unsigned int page_count;
    int i;

    g_race_setup_slider_count = 0;
    *(unsigned short *)&g_race_setup_category_index = 0;
    g_race_setup_row_index = 0;
    *(unsigned int *)&g_race_setup_menu_active = 1;
    *(unsigned int *)&g_race_setup_category_description = (unsigned int)&g_race_setup_unitless_text;
    *(unsigned int *)&g_race_setup_item_description = (unsigned int)&g_race_setup_unitless_text;
    page_count = race_build_active_setup_pages();
    state->x = origin_x;
    state->y = origin_y;
    state->mode = RACE_SETUP_MODE_BROWSE;
    state->active = -1;
    state->arrow_blink_timer = 0;
    state->scroll_hint_timer = 0;
    state->colors[1] = 0;
    race_select_setup_category(state, 0);
    state->cat_count = page_count;
    for (i = 0; i < 16; i++) {
        race_setup_disable_slider(&state->sliders[i]);
    }
    initMenuList(&g_race_setup_menu_layout, race_handle_setup_slider_event, state);
    g_race_setup_bar_layout[12] = -1;
    *(RaceTransitionGauge *)state->panel = *(RaceTransitionGauge *)&g_race_setup_panel;
    state->panel[12] = -1;
}

/* Enable the setup menu and restart its panel transition without a category slide. */
static void race_open_setup_menu(RaceSetupMenuState *menu)
{
    menu->slide = 0;
    menu->panel[12] = 0;
    menu->active = 0;
}

/* Disable setup input and start the panel's reverse transition. */
static void race_close_setup_menu(RaceSetupMenuState *menu)
{
    short *state = menu->panel;

    state[12] = ~state[2];
    menu->active = -1;
}

/* Refresh the selected category's setting values, bounds and description, reusing the result for repeated setting ID 8. */
static void race_select_setup_category(RaceSetupMenuState *state, int index)
{
    RaceSetupCategoryPage *menu;
    unsigned int offset = 0xc5394 + 3;
    unsigned char *work = (unsigned char *)(((unsigned long)&g_race_context + offset) & ~3);
    int cached = 0, value = 0, i;

    menu = ((RaceSetupCategoryPage **)g_race_active_setup_pages)[index];
    state->colors[0] = state->colors[1];
    state->colors[1] = menu->color;
    state->cat_sel = index;
    for (i = 0; i < race_setup_count_category_items((char *)menu); i++) {
        int key = menu->entries[i].id;
        unsigned int id = key;
        if (key == 8) {
            if (!cached) {
                value = state->avail[i] = get_car_setting_values_and_bounds(work, id, state->ranges);
                cached = 1;
            } else {
                state->avail[i] = value;
            }
        } else {
            state->avail[i] = get_car_setting_values_and_bounds(work, id, state->ranges);
        }
    }
    race_setup_set_category_description((unsigned int)menu->desc);
}

/* Select a setup row, restart its highlight and display its item description. */
static void race_select_setup_item(RaceSetupMenuState *menu, unsigned int item_index)
{
    unsigned int slot;

    menu->item_sel = item_index;
    slot = (unsigned int)(int)*(short *)&g_race_setup_category_index;
    menu->scroll_hint_timer = 0;
    race_setup_set_item_description((unsigned int)g_race_active_setup_pages[slot]->items[item_index].label->help);
}

/* Handles slider adjustments, category tabs, default resets, and live writeback
 * of suspension, gear-ratio, aero, and LSD tuning values. */
static int race_update_setup_menu(RaceSetupMenuState *m, TailPadInput *input, int active)
{
    int ret = -1, sel, id, n;
    unsigned int offset = 0xc5394 + 3;
    unsigned char *work = (unsigned char *)(((unsigned long)&g_race_context + offset) & ~3);
    unsigned int btn;

    g_race_setup_menu_active = active;
    menu_advance_gauge_transition(m->panel);
    if (m->slide < 0)
        m->slide += 1;
    if (m->slide > 0)
        m->slide -= 1;
    if (++m->scroll_hint_timer > RACE_FADE_FRAMES * 5)
        m->scroll_hint_timer = 0;
    if (++m->arrow_blink_timer > RACE_FADE_FRAMES * 15 / 4)
        m->arrow_blink_timer = 0;
    menu_advance_gauge_transition(g_race_setup_bar_layout);
    if (m->active < 0) {
        handleMenuListInput(&g_race_setup_menu_layout, 0);
        return -1;
    }
    switch (m->mode) {
    case RACE_SETUP_MODE_BROWSE:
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
                m->mode = RACE_SETUP_MODE_EDIT;
                race_select_setup_item(m, 0);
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
                    race_select_setup_category(m, sel);
                    ret = -2;
                }
            }
        }
        break;
    case RACE_SETUP_MODE_EDIT:
        handleMenuListInput(&g_race_setup_menu_layout, 0);
        if (input != 0) {
            btn = input->buttons;
            if (btn & 0x1000) {
                ret = -8;
                g_race_setup_menu_active = 0;
            } else if (btn & 0x504) {
                ret = -6;
                m->mode = RACE_SETUP_MODE_BROWSE;
            } else if (btn & 0x10000) {
                id = ((RaceSetupCategoryPage **)g_race_active_setup_pages)[*(short *)&g_race_setup_category_index]->entries[m->item_sel].id;
                reset_car_setting_to_defaults(work, id);
            } else if (btn & 0xa00) {
                char *label = (char *)&g_race_setup_unitless_text;
                RaceSetupCategoryPage *cat = ((RaceSetupCategoryPage **)g_race_active_setup_pages)[*(short *)&g_race_setup_category_index];
                RaceSetupItemDescriptor *item = cat->entries[m->item_sel].item;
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
                        case RACE_SETUP_ITEM_SUSPENSION:
                            label = g_race_gear_names[i];
                            if (i == count - 1)
                                label = g_race_final_drive_label;
                            selected = m->item_sel;
                            break;
                        case RACE_SETUP_ITEM_BRAKES:
                            label = (char *)&g_race_setup_unitless_text;
                            break;
                        case RACE_SETUP_ITEM_TRANSMISSION:
                        case RACE_SETUP_ITEM_DRIVETRAIN:
                        case RACE_SETUP_ITEM_TIRE:
                            switch (m->ranges[i].index) {
                            case RACE_SETUP_EXTRA_NONE:
                            case RACE_SETUP_EXTRA_SECONDARY:
                            case RACE_SETUP_EXTRA_QUATERNARY:
                                label = g_race_setup_front_label;
                                break;
                            case RACE_SETUP_EXTRA_PRIMARY:
                            case RACE_SETUP_EXTRA_TERTIARY:
                            case RACE_SETUP_EXTRA_FINAL:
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
                        race_setup_init_slider(&m->sliders[i], (int)label, (int)item->unit, item->format & 15, &m->ranges[i]);
                        i++;
                    }
ranges_done:
                    {
                        short *list = (short *)&g_race_setup_menu_layout;
                        ret = -5;
                        g_race_setup_slider_count = count;
                        m->mode = RACE_SETUP_MODE_CONFIRM;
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
                n = race_setup_count_category_items((char *)((RaceSetupCategoryPage **)g_race_active_setup_pages)[*(short *)&g_race_setup_category_index]);
                if (btn & 2) {
                    if (++sel >= n)
                        sel = n - 1;
                }
                if (sel != m->item_sel) {
                    race_select_setup_item(m, sel);
                    ret = -2;
                }
            }
        }
        break;
    case RACE_SETUP_MODE_CONFIRM:
        switch (handleMenuListInput(&g_race_setup_menu_layout, input)) {
        case RACE_SETUP_LIST_SELECTION_CHANGED:
            ret = -2;
            break;
        case RACE_SETUP_LIST_IDLE:
            break;
        case RACE_SETUP_LIST_CANCEL:
            m->scroll_hint_timer = 0;
            g_race_setup_bar_layout[12] = ~g_race_setup_bar_layout[2];
            startMenuListClose((struct UiAnimState *)&g_race_setup_menu_layout);
            m->mode = RACE_SETUP_MODE_EDIT;
            ret = -6;
            break;
        default: {
            int i;
            int id = ((RaceSetupCategoryPage **)g_race_active_setup_pages)[*(short *)&g_race_setup_category_index]->entries[m->item_sel].id;
            for (i = 0; i < (short)g_race_setup_slider_count; i++) {
                m->ranges[i] = m->sliders[i].range.bounds;
            }
            apply_car_setting_values(work, id, m->ranges, (short)g_race_setup_slider_count);
            m->scroll_hint_timer = 0;
            g_race_setup_bar_layout[12] = ~g_race_setup_bar_layout[2];
            startMenuListClose((struct UiAnimState *)&g_race_setup_menu_layout);
            m->mode = RACE_SETUP_MODE_EDIT;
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
static void race_draw_setup_menu(RaceSetupMenuState * menu, unsigned int draw)
{
    KeyText text;
    char arrow, vertical;
    int index;
    int dy, y;
    RaceSetupCategoryPage **items;
    RaceSetupCategoryPage *item;
    int outgoing, incoming, x;
    int first, count, a, b, fade, full, i, level;
    int selected, timer;
    unsigned long *ot;
    struct MapRect *rect;
    short *list;
    unsigned int offset;
    KeyText *tp;

    index = ((RaceSetupMenuState *)menu)->cat_sel;
    dy = ((RaceSetupMenuState *)menu)->slide * (60 / (RACE_FADE_FRAMES / 2)) - 28;
    y = ((RaceSetupMenuState *)menu)->y + dy;
    items = (RaceSetupCategoryPage **)g_race_active_setup_pages;
    item = items[index];
    x = ((RaceSetupMenuState *)menu)->x;
    initKeyText(&text, 6);
    tp = &text;
    tp->orderingTable = draw;
    applyFontStyle(&tp->font, (Vec3 *)&g_race_font_medium);
    tp->flags = (tp->flags & ~0x600000) | 0x200000;
    outgoing = -1;
    incoming = -1;
    first = index - 1;
    count = 4;
    b = (((RaceSetupMenuState *)menu)->slide << 7) / (RACE_FADE_FRAMES / 2);
    if (b < 0)
        b = -b;
    a = 128 - b;
    {
        short *panel = ((RaceSetupMenuState *)menu)->panel;
        int c1, c2;
        fade = menu_get_gauge_transition_level(panel);
        ((RaceTransitionGauge *)((RaceSetupMenuState *)menu)->panel)->left_color = menu_interpolate_color((unsigned char *)((RaceSetupMenuState *)menu)->colors, (unsigned char *)(((RaceSetupMenuState *)menu)->colors + 1), a, 128);
        c1 = (panel[12] >= 0);
        c2 = (panel[12] < -1);
        if (c1 | c2) {
            full = menu_get_gauge_transition_level(panel);
            a = (full * a) >> 7;
            b = (full * b) >> 7;
            if (((RaceSetupMenuState *)menu)->slide < 0) {
                count++;
                outgoing = first;
                incoming = index + 3;
            }
            if (((RaceSetupMenuState *)menu)->slide > 0) {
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
                if ((i >= 0) & (i < ((RaceSetupMenuState *)menu)->cat_count)) {
                    struct Icon *icon = &g_race_menu_icons[(int)items[i]->icon];
                    int c = full;
                    int ox;
                    unsigned int *sprite;
                    if (i == outgoing)
                        c = a;
                    if (i == incoming)
                        c = b;
                    if (i != ((RaceSetupMenuState *)menu)->cat_sel)
                        c >>= 2;
                    sprite = (unsigned int *)ot_alloc_sprite((unsigned long *)(draw + 4), c | (c << 8) | (c << 16));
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
                int mode = ((RaceSetupMenuState *)menu)->mode;
                if (mode < 2) {
                    if (mode >= 0 && g_race_setup_menu_active) {
                        KeyText *tp2 = &text;
                        tp2->flags = (tp2->flags & ~0x600000) | 0x200000;
                        applyFontStyle(&tp2->font, (Vec3 *)&g_race_font_medium);
                        tp2->color = 0x2503c28;
                        drawSpacedTextRightAligned(tp2, g_race_setup_right_arrow_text, 332, 104, 0);
                        menu_draw_fading_horizontal_arrow(&arrow, (unsigned long *)draw, 335, 95, 5, 10, ((RaceSetupMenuState *)menu)->arrow_blink_timer);
                    }
                }
            }
            y = ((RaceSetupMenuState *)menu)->y;
            level = fade * 96 / 128;
            applyFontStyle(&text.font, &g_race_font_body);
            {
                KeyText *tp3 = &text;
                char *title;
                int tx, ty;
                tp3->color = level | (level << 8) | (level << 16) | 0x2000000;
                tp3->flags = (tp3->flags & ~0x600000) | 0x200000;
                title = item->title;
                tx = x + 68;
                ty = y + 30;
                drawSpacedText(tp3, title, tx, ty, 1);
            }
            if (!g_race_block_base[0] && g_race_setup_menu_active) {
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
            menu_draw_transition_gauge(((RaceSetupMenuState *)menu)->panel, ot, x, y);
            gpu_alloc_draw_mode(ot, 512);
            list = (short *)&g_race_setup_menu_layout;
            draw_ui_list(list, (unsigned long *)draw);
            menu_draw_transition_gauge(g_race_setup_bar_layout, (unsigned long *)draw, 0, 190);
            gpu_alloc_draw_mode((unsigned long *)draw, 544);
            if (g_race_setup_bar_layout[12] >= 0) {
                unsigned int col;
                applyFontStyle(&text.font, &g_race_font_body);
                col = menu_interpolate_color((unsigned char *)&g_race_setup_color_black, (unsigned char *)&g_race_setup_color_gray_96, menu_get_gauge_transition_level(g_race_setup_bar_layout), 128);
                {
                    KeyText *tp4 = &text;
                    char *choice_label;
                    tp4->color = col;
                    choice_label = item->entries[((RaceSetupMenuState *)menu)->item_sel].item->name;
                    drawSpacedTextCentered(tp4, choice_label, 176, 216, 1);
                }
            }
            selected = -1;
            timer = ((RaceSetupMenuState *)menu)->scroll_hint_timer;
            switch (((RaceSetupMenuState *)menu)->mode) {
            case RACE_SETUP_MODE_BROWSE:
                if (index > 0)
                    menu_draw_fading_vertical_arrow(&vertical, (unsigned long *)draw, ((RaceSetupMenuState *)menu)->x + 42, y + 2, 6, -10, ((RaceSetupMenuState *)menu)->arrow_blink_timer);
                if (index < ((RaceSetupMenuState *)menu)->cat_count - 1)
                    menu_draw_fading_vertical_arrow(&vertical, (unsigned long *)draw, ((RaceSetupMenuState *)menu)->x + 42, y + 62, 6, 10, ((RaceSetupMenuState *)menu)->arrow_blink_timer);
                break;
            case RACE_SETUP_MODE_EDIT:
                selected = ((RaceSetupMenuState *)menu)->item_sel;
                if (g_race_setup_menu_active) {
                    if (!g_race_block_base[0])
                        race_draw_double_byte_text(draw, (unsigned char *)g_race_setup_item_description, 176, 420, 128, 0x2808080, 1);
                    else {
                        applyFontStyle(&text.font, &g_race_font_body);
                        {
                            KeyText *tp5 = &text;
                            tp5->color = 0x2808080;
                            drawSpacedTextCentered(tp5, (const char *)g_race_setup_item_description, 176, 444, 1);
                        }
                    }
                }
                break;
            case RACE_SETUP_MODE_CONFIRM:
                {
                    int ratio = (list[18] << 7) / list[10];
                    selected = ((RaceSetupMenuState *)menu)->item_sel;
                    fade -= ratio * 100 / 128;
                }
                timer = GT2_REPLAY_TIMER_TICKS;
                if (g_race_setup_menu_active) {
                    if (!g_race_block_base[0])
                        race_draw_double_byte_text(draw, (unsigned char *)g_race_setup_item_description, 176, 420, 128, 0x2808080, 1);
                    else {
                        applyFontStyle(&text.font, &g_race_font_body);
                        {
                            KeyText *tp6 = &text;
                            tp6->color = 0x2808080;
                            drawSpacedTextCentered(tp6, (const char *)g_race_setup_item_description, 176, 444, 1);
                        }
                    }
                }
                break;
            }
            offset = 0xc5394 + 3;
            race_setup_draw_category_items(item, (unsigned long *)draw, selected, ((RaceSetupMenuState *)menu)->x + 72, y + 100, fade, timer,
                ((unsigned long)&g_race_context + offset) & ~3, ((RaceSetupMenuState *)menu)->avail);
        }
    }
}


/* Store the settings workspace base and return the first address following the menu workspace. */
unsigned int race_bind_settings_menu_workspace(unsigned int workspace)
{
    *(unsigned int *)&g_race_settings_menu_work_base = workspace;
    return workspace + 0x2cc4;
}

/* Rebuild the selected parts and settings record, then update the current race entry and the applicable car list's performance summary. */
static void race_commit_car_settings(void)
{
    RaceCarSettingsInput input;
    RaceCarPerformanceSummary summary;
    RaceCarEntryList *list;
    unsigned char *base = g_race_block_base;
    unsigned char *setup = base + RACE_SETUP_OFFSET;
    RaceCarListEntry *current = (RaceCarListEntry *)(setup + 92);
    unsigned char *race = (unsigned char *)&g_race_context;
    RaceCarSettingsWork *work = (RaceCarSettingsWork *)(((unsigned long)race + 0xc5397) & ~3);
    RaceCarPartsTable *parts = (RaceCarPartsTable *)(base + 0x14fda);
    int index;
    RaceCarListEntry *entry;
    unsigned int flags, power;

    input.parts = *parts;
    build_selected_car_part_refs(work, &input);
    buildCarSettingsTable((CarPartRows *)&input, (CarSettingsSpec *)parts);
    copyCarValuesToDatabaseRecord(work, &input);
    current->record = work->record;
     {
        unsigned char *data = g_race_block_base;
        struct RaceBlock *block = (struct RaceBlock *)setup;
        index = block->garage_slots[1];
        list = (RaceCarEntryList *)(data + 31900);
        switch (block->garage_slots[0]) {
        case 0:
            list = (RaceCarEntryList *)(data + 15476);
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
        unsigned char *base = g_race_block_base;
        RaceCarSettingsWork *dest = (RaceCarSettingsWork *)(((unsigned long)base + 0x10bd8) & ~3);
        RaceCarSettingsWork *src = (RaceCarSettingsWork *)(((unsigned long)race + 0xc5397) & ~3);
        *dest = *src;
    }
}

void race_init_settings_menu_page(void)
{
    g_race_tail_menu->currentPage[10] = GT2_FADE_FRAMES;
    race_settings_menu_init((short *)g_race_settings_menu_work_base, 0, 100);
    {
        unsigned char *context = (unsigned char *)&g_race_context;
        context[0x11d701] = 0;
    }
}

int race_update_settings_menu_page(int active)
{
    TailMenu *menu = late_menu();
    LatePageState *state = tail_page_state(menu);
    TailPadInput *input = &menu->input;
    int result = 0;
    if (!active)
        input = 0;
    if (state->countdown > 0 && --state->countdown == 0)
        race_settings_begin_open((RaceSettingsMenuState *)g_race_settings_menu_work_base);
    switch (race_settings_update_menu((RaceSettingsMenuState *)g_race_settings_menu_work_base, input, active)) {
    case RACE_SETTINGS_RESULT_IDLE: play_menu_sfx(6); break;
    case RACE_SETTINGS_RESULT_BACK:
        result = 2;
        race_commit_car_settings();
        race_settings_begin_close((RaceSettingsMenuState *)g_race_settings_menu_work_base);
        play_menu_sfx(4);
        break;
    case RACE_SETTINGS_RESULT_ERROR:
        replace_page__9QuickMenuP12BaseMenuPage(g_race_tail_menu, &g_race_setup_menu_page);
        result = 5;
        race_commit_car_settings();
        race_settings_begin_close((RaceSettingsMenuState *)g_race_settings_menu_work_base);
        play_menu_sfx(3);
        break;
    case RACE_SETTINGS_RESULT_SETUP: play_menu_sfx(1); break;
    case RACE_SETTINGS_RESULT_SAVE: play_menu_sfx(2); break;
    case RACE_SETTINGS_RESULT_RETRY: play_menu_sfx(0); break;
    case RACE_SETTINGS_RESULT_CANCEL: break;
    }
    return result;
}

/* Draw the bound parts settings workspace on the menu's ordering-table layer. */
void race_draw_settings_menu_page(struct RaceLateHookContext *context, unsigned int unused, unsigned int draw_context, unsigned int draw_flags)
{
    unsigned int menu;
    unsigned int layer;

    menu = *(unsigned int *)&g_race_settings_menu_work_base;
    layer = context->draw + 16;
    race_settings_draw_menu(menu, layer, draw_context, draw_flags);
}

/* Initialize the setup page and defer opening its panel until the fade countdown expires. */
void race_init_setup_menu_page(void)
{
    tail_page_state(late_menu())->countdown = RACE_FADE_FRAMES;
    race_init_setup_menu((RaceSetupMenuState *)(g_race_settings_menu_work_base + 0x2a7c), 0, 100);
}

int race_update_setup_menu_page(int active)
{
    TailMenu *menu = late_menu();
    LatePageState *state = tail_page_state(menu);
    TailPadInput *input = &menu->input;
    int result = 0;
    if (!active)
        input = 0;
    if (state->countdown > 0 && --state->countdown == 0)
        race_open_setup_menu((RaceSetupMenuState *)(g_race_settings_menu_work_base + 0x2a7c));
    switch (race_update_setup_menu((RaceSetupMenuState *)(g_race_settings_menu_work_base + 0x2a7c), input, active)) {
    case RACE_SETUP_RESULT_IDLE: play_menu_sfx(6); break;
    case RACE_SETUP_RESULT_BACK:
        result = 2;
        race_commit_car_settings();
        race_close_setup_menu((RaceSetupMenuState *)(g_race_settings_menu_work_base + 0x2a7c));
        play_menu_sfx(4);
        break;
    case RACE_SETUP_RESULT_ERROR:
        replace_page__9QuickMenuP12BaseMenuPage(g_race_tail_menu, &g_race_settings_menu_page);
        result = 6;
        race_commit_car_settings();
        race_close_setup_menu((RaceSetupMenuState *)(g_race_settings_menu_work_base + 0x2a7c));
        play_menu_sfx(3);
        break;
    case RACE_SETUP_RESULT_SETTINGS: play_menu_sfx(1); break;
    case RACE_SETUP_RESULT_SAVE: play_menu_sfx(2); break;
    case RACE_SETUP_RESULT_RETRY: play_menu_sfx(0); break;
    case RACE_SETUP_RESULT_CANCEL: break;
    }
    return result;
}

void race_draw_setup_menu_page(struct RaceLateHookContext *context, unsigned int unused, unsigned int unused_flags)
{
    unsigned int menu;
    unsigned int layer;

    menu = *(unsigned int *)&g_race_settings_menu_work_base + 0x2a7c;
    layer = context->draw + 16;
    race_draw_setup_menu(menu, layer);
}

void race_init_settings_preview_loader(unsigned int loader, unsigned int previews)
{
    RaceSettingsPreviewLoader *state = (RaceSettingsPreviewLoader *)loader;
    unsigned char *cursor;
    int remaining;

    remaining = 9;
    cursor = (unsigned char *)state + remaining;
    state->index = 0;
    state->count = 0;
    state->entries = (RaceSettingsPreviewEntry *)previews;
    do {
        cursor[10] = 0;
        remaining -= 1;
        cursor -= 1;
    } while (remaining >= 0);
}

void race_queue_settings_previews(RaceSettingsPreviewLoader *arg, int count, unsigned value, RaceSettingsPreviewKeyBytes *keys)
{
    int i;

    ((RaceSettingsPreviewLoader *)arg)->index = 0;
    ((RaceSettingsPreviewLoader *)arg)->count = count + 1;
    ((RaceSettingsPreviewLoader *)arg)->value = value;
    ((RaceSettingsPreviewLoader *)arg)->flags[0] = 0;
    for (i = 0; i < count; ) {
        int next;
        ((RaceSettingsPreviewLoader *)arg)->entries[i + 1].header.key = keys[i];
        next = i + 1;
        ((RaceSettingsPreviewLoader *)arg)->flags[next] = 0;
        i = next;
    }
}

/* Reset preview loading state and invalidate all ten engine graph preview slots. */
void race_clear_settings_previews(char *state)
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

/* Process one queued dyno preview, using the installed parts for the first entry and an available part override for subsequent entries. */
unsigned int race_step_settings_preview_loader(char *state)
{
    int done = 0;
    int loaded = 0;
    int i = state[8];

    if (i < state[9]) {
        RaceSettingsPreviewEntry *entry = &((RaceSettingsPreviewLoader *)state)->entries[i];
        if (i == 0) {
            build_selected_car_part_refs((struct PartData *)*(unsigned int *)state, &entry->parts);
            loaded = 1;
        } else {
            int variant = entry->header.part.variant;
            int id = entry->header.part.id;
            if (get_car_part_group_value((CarSource *)*(unsigned int *)state, id, variant) >= 0) {
                build_car_part_refs_with_override((CarSource *)*(unsigned int *)state, &entry->parts, id, variant);
                loaded = 1;
            }
        }
        if (loaded) {
            buildCarSettingsTable(&entry->parts, &entry->spec);
            compute_car_max_power(&entry->spec, (unsigned short *)&entry->dyno);
            ResamplePairedRpmCurves(entry->dyno.count, entry->dyno.rpm, entry->dyno.power,
                          entry->dyno.torque, entry->primary_curve, entry->secondary_curve);
            (state + i)[10] = 1;
        }
        if (++state[8] == state[9])
            done = 1;
    }
    return done;
}

void race_get_settings_preview_maxima(unsigned int loader, RaceSettingsStatMaxima *maxima)
{
    RaceSettingsPreviewLoader *state = (RaceSettingsPreviewLoader *)loader;
    int max_rpm = -1, max_power_ps = -1, max_torque = -1;
    int i = 0, count = (signed char)state->count;
    for (;;) {
        DynoCurve *stats;
        int value;
        if (i >= count)
            break;
        stats = &state->entries[i].dyno;
        if (state->flags[i]) {
            value = stats->rpm[stats->count - 1];
            if (max_rpm < value) max_rpm = value;
            value = stats->max_power;
            if (max_power_ps < value) max_power_ps = value;
            value = stats->max_torque;
            if (max_torque < value) max_torque = value;
        }
        i++;
    }
    maxima->max_rpm = max_rpm;
    maxima->max_power_ps = max_power_ps;
    maxima->max_torque = max_torque;
}

/* Returns the first engine graph series for a loaded preview, or null if unavailable. */
char *race_settings_get_preview_primary_curve(char *state, int index)
{
    RaceSettingsPreviewLoader *loader = (RaceSettingsPreviewLoader *)state;
    char *result = 0;

    if (loader->flags[index])
        result = (char *)loader->entries[index].primary_curve;
    return result;
}

/* Returns the second engine graph series address for a loaded preview, or zero if unavailable. */
unsigned int race_settings_get_preview_secondary_curve(unsigned int loader, unsigned int index)
{
    RaceSettingsPreviewLoader *state = (RaceSettingsPreviewLoader *)loader;
    unsigned int result = 0;

    if (state->flags[index])
        result = (unsigned int)state->entries[index].secondary_curve;
    return result;
}

void race_settings_copy_preview_specs(unsigned int loader, struct InputStream *stats, unsigned int index)
{
    RaceSettingsPreviewLoader *state = (RaceSettingsPreviewLoader *)loader;
    unsigned char unavailable;

    unavailable = state->flags[index] == 0;
    if (!unavailable) {
        stats->ended = state->entries[index].dyno.max_power;
        stats->offset = state->entries[index].dyno.power_rpm;
        stats->size = state->entries[index].dyno.max_torque;
        stats->capacity = state->entries[index].dyno.torque_rpm;
    }
}

/* Return the preview's power in PS, or UINT_MAX if the requested preview is not ready. */
unsigned int race_settings_get_preview_power_ps(unsigned int loader, unsigned int index)
{
    RaceSettingsPreviewLoader *state = (RaceSettingsPreviewLoader *)loader;
    unsigned char unavailable;
    unsigned int power_ps;

    unavailable = state->flags[index] == 0;
    if (unavailable) {
        return 0xffffffff;
    }
    power_ps = state->entries[index].dyno.max_power;
    return power_ps;
}
