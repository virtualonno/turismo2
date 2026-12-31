/*
 * License-test grading, Kid/mercy-pass threshold handling, all-gold prize car
 * awards, and pre/post-test transition pages.
#include "cd/volume_directory.h"
 */
#include "race/race_block.h"
#include "../race_mid_internal.h"
#include "render/texture_loader.h"
#include "race/race_game_state.h"
#include "car/packed_table.h"
#include <memory.h>
#include "car/packed_table_directory.h"
#include "car/car.h"
#include <strings.h>
#include "race_ui/race_result_state.h"

enum {
    LICENSE_DRIVER_MODE_SINGLE = 3,
    LICENSE_CHOICE_EVENT_INIT = 0,
    LICENSE_CHOICE_EVENT_REVEAL = 1,
    LICENSE_CHOICE_EVENT_FADE_OUT = 2,
    LICENSE_CHOICE_EVENT_ADVANCE = 3,
    LICENSE_CHOICE_EVENT_DRAW = 4,
    LICENSE_CHOICE_EVENT_CLEAR_HIGHLIGHT = 5,
    LICENSE_CHOICE_EVENT_HIGHLIGHT_IMMEDIATE = 6,
    LICENSE_CHOICE_EVENT_HIGHLIGHT = 7,
    LICENSE_CHOICE_EVENT_QUERY = 8,
    LICENSE_DRIVE_TYPE_FWD = 0,
    LICENSE_DRIVE_TYPE_RWD = 3,
    LICENSE_DRIVE_TYPE_4WD = 2,
    LICENSE_DRIVE_TYPE_SPECIAL = 4
};

int g_license_prize_texture_buffer RACE_BSS = 0;

/* Match the first three characters of a test key against the six license prefixes. Return group zero if none matches. */
static int race_license_group_from_test_key(const char *name)
{
    char prefix[16];
    int i, result = 0;

    strcpy(prefix, name);
    prefix[3] = 0;
    for (i = 0; i < 6; i++) {
        if (crt_strcmp(g_license_test_prefixes[i], prefix) == 0)
            result = i;
    }
    return result;
}

/* Build a single-car license session from the packed test specification and apply its car settings and race options. */
struct RaceSessionConfig *race_configure_license_test_session(const char *testKey)
{
    struct RaceGameState *state = &g_game_state;
    struct PackedTableDirectory *group = g_license_test_table_directory;
    struct RaceSessionConfig *config = &state->config;
    struct CarSpec *spec = packed_directory_find_row_by_name(group, testKey);
    struct RaceSessionCar *car;
    struct StrideTable *table;
    unsigned int model;
    int interval, dispatch;
    int testNumber, color, wheel;
    char *modelRow;

    memset(config, 0, sizeof(*config));
    config->seed = state->seed;
    config->frame_interval = interval = 2;
    config->mode_dispatch = dispatch = 1;
    config->race_type = 3;
    config->has_countdown = spec->setup.no_countdown == 0;
    config->race_submode = 0;
    copy_string_to_second_16byte_field(config, packed_directory_get_name_entry(group, spec->name_row));
    set_session_course_by_name(config, packed_directory_get_name_entry(group, spec->maker_row));
    strcpy(config->car_name, (char *)packed_directory_get_name_entry(group, spec->label_row));
    config->car_maker = race_license_group_from_test_key(testKey);
    testNumber = (testKey[3] - '0') * 10 - '0';
    testNumber += testKey[4];
    config->car_number = testNumber;
    config->lap_count = spec->setup.lap_count;
    config->event_index = -1;
    config->garage_slot_a = -1;
    config->garage_slot_b = -1;
    config->car_count = dispatch;
    config->power_limit = 0;
    config->flags = (config->flags | dispatch) & ~6;
    config->is_gtw_event = 0;
    table = table_directory_mode == interval ? &override_table_directory->tables[1] : &group->tables[1];
    model = spec->model;
    color = model >> 26;
    model &= 0x3ffffff;
    modelRow = stride_table_get_row(table, model - 1);
    car = &config->car;
    memset(car, 0, sizeof(*car));
    car->body = *(int *)modelRow;
    car->color = g_five_character_decode_table[color];
    car->active = 1;
    car->grid_slot = 0;
    build_packed_car_record(resolve_packed_event_row(model), car->paint);
    car->driver_mode = LICENSE_DRIVER_MODE_SINGLE;
    car->init_option = 0;
    wheel = car->wheel;
    if (wheel > 0)
        car->body = ((int *)table_lookup_row(5, wheel))[2];
    g_race_options = spec->setup;
    {
        struct RaceGameState *game = &g_game_state;
        buildCarSettingsFromRecord(config->car.paint, &game->carSettings);
    }
    return config;
}

static const char g_license_test_format_s[] = "LIS%02d";
static const char g_license_test_format_ia[] = "LIA%02d";
static const char g_license_test_format_ib[] = "LIB%02d";
static const char g_license_test_format_ic[] = "LIC%02d";
static const char g_license_test_format_a[] = "LJA%02d";
static const char g_license_test_format_b[] = "LJB%02d";

static const char g_license_prefix_s[] = "LIS";
static const char g_license_prefix_ia[] = "LIA";
static const char g_license_prefix_ib[] = "LIB";
static const char g_license_prefix_ic[] = "LIC";
static const char g_license_prefix_a[] = "LJA";
static const char g_license_prefix_b[] = "LJB";
static const char g_license_empty_panel_suffix[] = "";

void race_load_license_test_info(struct RaceLicenseTestInfo *dest, unsigned int licenseGroup, int testNumber)
{
    struct RaceLicenseTestInfo *out = dest;
    char buffer[16];
    char *key = buffer;
    struct PackedTableDirectory *group;
    unsigned short *row;
    unsigned char *testSetup;

    crt_sprintf_gtos_alias(key, g_license_test_key_formats[licenseGroup], testNumber);
    group = g_license_test_table_directory;
    row = (unsigned short *)packed_directory_find_row_by_name(group, key);
    testSetup = (unsigned char *)row + 68;
    out->type = testSetup[0];
    out->values[0] = race_decode_record_time_ms(testSetup, 1);
    out->values[1] = race_decode_record_time_ms(testSetup, 2);
    out->values[2] = race_decode_record_time_ms(testSetup, 3);
    strcpy(out->label, (char *)packed_directory_get_name_entry(group, row[0]));
    strcpy(out->name, (char *)packed_directory_get_name_entry(group, row[1]));
}

/* Display the one-based test number using the group's format. A negative arrow value suppresses both navigation arrows. */
void race_draw_license_test_number(unsigned long *draw, int x, int y, int licenseGroup, int testIndex, int fade, int arrows)
{
    char buf[64];
    KeyText text, *p = &text;
    int arrow[2];
    int width;

    initKeyText(p, 6);
    p->mode = 1;
    text.flags = (text.flags & ~0x600000) | 0x200000;
    applyFontStyle(&p->font, &g_race_font_large);
    text.orderingTable = draw;
    text.color = menu_interpolate_color((unsigned char *)&g_license_fade_base_color, (unsigned char *)&g_license_test_number_color, fade, 128);
    crt_sprintf_gtos_alias(buf, g_license_test_number_formats[licenseGroup], testIndex + 1);
    width = drawTextWithFixedWidthDigits(p, buf, x, y, 2, 1, 4);
    if (arrows >= 0) {
        menu_draw_fading_horizontal_arrow(arrow, draw, x + width + 5, y - 22, 6, 10, arrows);
        menu_draw_fading_horizontal_arrow(arrow, draw, x - 4, y - 22, -6, 10, arrows);
    }
    gpu_alloc_draw_mode(draw, 544);
}

/* Resolve the selected test's instruction strings and preload glyphs when using the double-byte font path. */
void race_prepare_license_test_text(unsigned int group, int testIndex)
{
    unsigned long offset = 0xca397;
    unsigned char *textBank = (unsigned char *)(((unsigned long)&g_race_context + offset) & ~3);
    struct TextureLoader *font;
    int i;
    int count;
    ((struct RaceResultState *)g_race_result_state)->main = textBank + ((struct RaceLicenseInstructionBank *)textBank)->records[group][testIndex].main;
    count = ((struct RaceLicenseInstructionBank *)textBank)->records[group][testIndex].count;
    ((struct RaceResultState *)g_race_result_state)->count = count;
    font = (struct TextureLoader *)g_race_double_byte_font;
    if (!g_race_block_base[0]) {
        font->rasterize_glyph = (void (*)())cache_texture_glyph_4bpp;
        resetTextureGlyphCache(&font->state);
        texture_loader_rasterize_glyph_codes(&font->state, ((struct RaceResultState *)g_race_result_state)->main);
        i = 0;
        while (1) {
            unsigned char *line;
            if (i >= ((struct RaceResultState *)g_race_result_state)->count) break;
            line = textBank + ((struct RaceLicenseInstructionBank *)textBank)->records[group][testIndex].lines[i];
            ((struct RaceResultState *)g_race_result_state)->label[i] = line;
            texture_loader_rasterize_glyph_codes(&font->state, line);
            i++;
        }
        font->rasterize_glyph = (void (*)())glyph_rasterize_4bpp;
    } else {
#if GT2_HAS_LICENSE_INSTRUCTION_TEXT
        int j = 0;
        while (1) {
            unsigned char *line;
            if (j >= ((struct RaceResultState *)g_race_result_state)->count) break;
            line = textBank + ((struct RaceLicenseInstructionBank *)textBank)->records[group][testIndex].lines[j];
            ((struct RaceResultState *)g_race_result_state)->label[j] = line;
            j++;
        }
#endif
    }
}

struct LicenseGlyphQuadPayload {
    unsigned int color_code;
    unsigned short x0, y0;
    unsigned short uv0, clut;
    unsigned short x1, y1;
    unsigned short uv1, tpage;
    unsigned short x2, y2;
    unsigned int uv2_word;
    unsigned short x3, y3;
    unsigned int uv3_word;
};

/* Render the double-byte license title with tinted 15-by-24 glyph quads at 12-pixel intervals. */
void race_draw_license_title_glyphs(unsigned int drawLayer, unsigned int glyphX, unsigned int glyphY, unsigned int fadeScale)
{
    struct TextureState *font;
    const unsigned char *textCursor;
    unsigned int glyphCode;
    struct TextureGlyph *glyph;
    unsigned int tint;
    struct LicenseGlyphQuadPayload *quad;
    unsigned short texturePage;
    unsigned short left;
    unsigned short top;
    unsigned short right;
    unsigned short bottom;

    font = (struct TextureState *)g_race_double_byte_font;
    if (*(unsigned char *)g_race_block_base != 0) {
        return;
    }
    textCursor = ((struct RaceResultState *)g_race_result_state)->main;
    for (;;) {
        if (textCursor[0] == 0) {
            return;
        }
        glyphCode = ((unsigned int)textCursor[0] << 8) | (unsigned int)textCursor[1];
        glyph = findOrAllocateTextureGlyph(font, glyphCode);
        if (glyph != 0) {
            tint = menu_interpolate_color((unsigned char *)&g_license_fade_base_color, (unsigned char *)&g_license_instruction_color, fadeScale, 128);
            quad = (struct LicenseGlyphQuadPayload *)enqueueTextureGlyphQuad((struct SpriteTile *)glyph, (unsigned long *)drawLayer, tint);
            texturePage = quad->tpage;
            left = glyphX;
            quad->x0 = left;
            top = glyphY;
            quad->y0 = top;
            right = glyphX + 15;
            quad->x1 = right;
            quad->y1 = top;
            quad->x2 = left;
            bottom = glyphY + 24;
            quad->y2 = bottom;
            quad->x3 = right;
            quad->y3 = bottom;
            quad->tpage = (texturePage & 0xff9f) | 32;
        }
        glyphX += 12;
        textCursor += 2;
    }
}

#if GT2_HAS_LICENSE_INSTRUCTION_TEXT
void race_draw_license_title_text(unsigned long *draw, int x, int y, int shade)
{
    RaceRgbKeyText text, *p;

    if (!g_race_block_base[0])
        return;

    initKeyText((KeyText *)&text, 6);
    p = &text;
    p->mode = 1;
    p->orderingTable = draw;
    applyFontStyle(&p->font, (Vec3 *)&g_race_font_medium);
    p->ink.rgb[0] = shade;
    p->ink.rgb[1] = shade;
    p->ink.rgb[2] = shade;
    drawSpacedText(p, g_race_result_state->licenseTitle, x, y, 1);
}
#endif

/* Queue a tinted 15-by-15 instruction glyph and select the texture page's additive blend mode. */
static void race_draw_license_body_glyph(unsigned int drawLayer, unsigned int tint, unsigned int glyphX, unsigned int glyphY, unsigned int glyph)
{
    unsigned int glyphHandle;
    struct LicenseGlyphQuadPayload *quad;
    unsigned short texturePage;
    unsigned short top;
    unsigned short left;
    unsigned short right;
    unsigned short bottom;

    glyphHandle = glyph;
    quad = (struct LicenseGlyphQuadPayload *)enqueueTextureGlyphQuad((struct SpriteTile *)glyphHandle, (unsigned long *)drawLayer, tint);
    texturePage = quad->tpage;
    top = glyphY;
    quad->y0 = top;
    quad->y1 = top;
    left = glyphX;
    quad->x0 = left;
    right = glyphX + 15;
    quad->x1 = right;
    quad->x2 = left;
    bottom = glyphY + 15;
    quad->y2 = bottom;
    quad->x3 = right;
    quad->y3 = bottom;
    quad->tpage = (texturePage & 0xff9f) | 32;
}

void race_draw_license_instruction_glyphs(unsigned long *draw, int left, int y, int shade)
{
    unsigned int font = (unsigned int)g_race_double_byte_font;
    int i;
    int x = left;

    if (g_race_block_base[0])
        return;
    i = 0;
    for (;;) {
        struct RaceResultState *lines = (struct RaceResultState *)g_race_result_state;
        unsigned char *p;
        short *rect;
        if (i >= lines->count)
            return;
        left = x;
        p = lines->label[i];
        for (;;) {
            unsigned int glyph;
            if (!*p) break;
            glyph = (unsigned int)findOrAllocateTextureGlyph((struct TextureState *)font, (p[0] << 8) | p[1]);
            if (glyph) {
                race_draw_license_body_glyph((unsigned int)draw, menu_interpolate_color((unsigned char *)&g_license_fade_base_color, (unsigned char *)&g_license_instruction_color, (shade * 3072) >> 12, 128), left, y, glyph);
                race_draw_license_body_glyph((unsigned int)draw, menu_interpolate_color((unsigned char *)&g_license_fade_base_color, (unsigned char *)&g_license_instruction_color, shade >> 2, 128), left, y - 1, glyph);
                race_draw_license_body_glyph((unsigned int)draw, menu_interpolate_color((unsigned char *)&g_license_fade_base_color, (unsigned char *)&g_license_instruction_color, shade >> 2, 128), left, y + 1, glyph);
            }
            left += 12;
            p += 2;
        }
        rect = (short *)menu_alloc_clip(draw, menu_interpolate_color((unsigned char *)&g_license_fade_base_color, (unsigned char *)&g_license_instruction_rule_color, shade, 384));
        rect[0] = x;
        rect[1] = y + 16;
        rect[2] = 324;
        rect[3] = 1;
        gpu_alloc_draw_mode(draw, 32);
        y += 22;
        i++;
    }
}

#if GT2_HAS_LICENSE_INSTRUCTION_TEXT
void race_draw_license_instruction_text(unsigned long *draw, int x, int y, int shade)
{
    RaceRgbKeyText text, *p;
    int i;
    short left = x;

    if (!g_race_block_base[0])
        return;
    initKeyText((KeyText *)&text, 6);
    p = &text;
    p->mode = 1;
    p->flags = (p->flags & ~0x600000) | 0x200000;
    p->orderingTable = draw;
    applyFontStyle(&p->font, (Vec3 *)&g_race_font_medium);
    p->ink.rgb[0] = shade;
    p->ink.rgb[1] = shade;
    p->ink.rgb[2] = shade;
    p->ink.color = menu_interpolate_color((unsigned char *)&g_license_fade_base_color, (unsigned char *)&g_license_instruction_color, shade, 128);
    i = 0;
    for (;;) {
        struct RaceResultState *lines = (struct RaceResultState *)g_race_result_state;
        short *rect;
        if (i >= lines->count)
            return;
        drawSpacedText(&text, (char *)lines->label[i], x, y, 1);
        rect = (short *)menu_alloc_clip(draw, menu_interpolate_color((unsigned char *)&g_license_fade_base_color, (unsigned char *)&g_license_instruction_rule_color, shade, 384));
        rect[0] = left;
        rect[1] = y;
        rect[2] = 324;
        rect[3] = 1;
        gpu_alloc_draw_mode(draw, 32);
        i++;
        y += 22;
    }
    return;
}
#endif

/* Initialize, animate, draw and highlight a license menu choice, or return its configured result. */
int race_license_choice_handler(int action, void *context, int index)
{
    int result = 0;
    unsigned long *ot = ((RaceMenuListEvent *)context)->ot;
    int x = ((RaceMenuListEvent *)context)->x, y = ((RaceMenuListEvent *)context)->y;
    struct RaceLicenseChoiceState *state = (struct RaceLicenseChoiceState *)g_race_result_state;
    KeyText text;
    ArcadeTimeTrialChoiceLabel *label = &state->labels[index];
    RaceTransitionGauge *panel = &state->panels[index];

    initKeyText(&text, 6);
    text.mode = 1;
    switch (action) {
    case LICENSE_CHOICE_EVENT_INIT:
        initTextSlot(label, &g_license_choice_label_style, g_license_menu_choices[index].text);
        *panel = *(RaceTransitionGauge *)&g_license_choice_panel_template[0];
        panel->frame = -1;
        break;
    case LICENSE_CHOICE_EVENT_REVEAL:
        startTextSlotReveal(label, -1);
        panel->frame = 0;
        break;
    case LICENSE_CHOICE_EVENT_FADE_OUT:
        startTextSlotFadeOut(label);
        panel->frame = ~panel->duration;
        break;
    case LICENSE_CHOICE_EVENT_ADVANCE:
        updateTextSlotTimer(label);
        menu_advance_gauge_transition(panel);
        break;
    case LICENSE_CHOICE_EVENT_DRAW: {
        if (index) {
            int value = ((RaceMenuListEvent *)context)->bright;
            label->value = value;
            drawTextSlot(label, ot, x, y + 16, &text);
            menu_draw_transition_gauge(panel, ot + 1, x - 8, y - 4);
            gpu_alloc_draw_mode(ot + 1, 544);
        }
        break;
    }
    case LICENSE_CHOICE_EVENT_CLEAR_HIGHLIGHT:
        label->color = 0x707070;
        label->flags &= ~8;
        break;
    case LICENSE_CHOICE_EVENT_HIGHLIGHT_IMMEDIATE:
        label->color = 0x907040;
        label->flags |= 8;
        showTextSlotImmediately(label);
        break;
    case LICENSE_CHOICE_EVENT_HIGHLIGHT:
        label->color = 0x907040;
        label->flags |= 8;
        break;
    case LICENSE_CHOICE_EVENT_QUERY:
        result = g_license_menu_choices[index].result;
        break;
    }
    return result;
}

/* Right-align a formatted target time and place its colored medal marker immediately to the left. */
static void race_draw_license_target_time(unsigned int drawLayer, const char *targetTime, unsigned int markerColor, int x, int fadeScale, unsigned int *draw)
{
    char text[64];
    struct RaceLicenseTargetRect rect;
    int width;

    draw[5] = menu_interpolate_color((unsigned char *)&g_license_fade_base_color, (unsigned char *)&g_license_target_time_color, fadeScale, 128);
    format_lap_record_time(text, (unsigned int)targetTime);
    width = drawNumericTextRightAligned(draw, text, x, 292, 6, 5, 0, 0);
    rect.x = x - width - 10;
    rect.y = 278;
    rect.w = 8;
    rect.h = 14;
    rect.color = markerColor;
    menu_draw_gradient_box((unsigned long *)drawLayer, &rect, fadeScale);
}

/* Draw the selected test car's name, power and drivetrain label, followed by its speed and three medal targets. */
void race_draw_license_car_and_targets(unsigned int draw,struct RaceLicenseTargetInfo * testInfo, int x, int fade, int group, int index)
{
    KeyText text, *p, *q;
    char buf[64];
    unsigned char *base = g_race_block_base;
    struct RaceLicenseCarEntry (*entries)[10] = (struct RaceLicenseCarEntry (*)[10])((unsigned int)(base + 0x10bd8) & ~3);
    unsigned int color;
    char *label;
    struct RaceLicenseCarEntry *entry;
    int driveType;

    initKeyText(&text, 6);
    p = &text;
    p->mode = 1;
    p->flags = (p->flags & ~0x600000) | 0x200000;
    applyFontStyle(&p->font, (Vec3 *)&g_race_font_medium);
    p->orderingTable = draw;
    color = menu_interpolate_color((unsigned char *)&g_license_fade_base_color, (unsigned char *)&g_license_car_info_color, fade, 128);
    p->color = color;
    drawSpacedText(p, (char *)(entries[group] + index), x + 10, 192, 1);
    entry = (struct RaceLicenseCarEntry *)((char *)entries + (index * sizeof(struct RaceLicenseCarEntry) + group * sizeof(*entries)));
    crt_sprintf_gtos_alias(buf, g_license_car_info_strings + 23, GT2_PS_TO_DISPLAY_POWER(entry->power));
    drawTextWithFixedWidthDigits(&text, buf, x + 100, 214, 1, -3, 0);
    label = g_license_car_info_strings;
    switch (driveType = entry->type) {
    case LICENSE_DRIVE_TYPE_FWD: label = g_license_car_info_strings + 5; break;
    case LICENSE_DRIVE_TYPE_RWD: label = g_license_car_info_strings + 10; break;
    case LICENSE_DRIVE_TYPE_4WD: label = g_license_car_info_strings + 14; break;
    case LICENSE_DRIVE_TYPE_SPECIAL: label = g_license_car_info_strings + 18; break;
    }
    drawSpacedText(&text, label, x + 16, 214, 1);
    q = &text;
    q->color = color;
    crt_sprintf_gtos_alias(buf, g_license_car_info_strings + GT2_LICENSE_SPEED_FORMAT,
                           GT2_LICENSE_SPEED(((struct RaceLicenseTargetInfo *)testInfo)->speed));
    drawSpacedText(q, buf, x + 10, 270, 1);
    race_draw_license_target_time(draw, ((struct RaceLicenseTargetInfo *)testInfo)->label[0], 6872, x + 72, fade, (unsigned int *)q);
    race_draw_license_target_time(draw, ((struct RaceLicenseTargetInfo *)testInfo)->label[1], 23150, x + 144, fade, (unsigned int *)q);
    race_draw_license_target_time(draw, ((struct RaceLicenseTargetInfo *)testInfo)->label[2], 2357, x + 216, fade, (unsigned int *)q);
}

static int s_license_rank_border_color;

/* Draw ten test borders, highlight the selected test and center a rank icon in each passed slot. */
void race_draw_license_rank_strip(unsigned int draw, int x, int y, unsigned int fadeScale, int licenseGroup, int selectedTest)
{
    unsigned char *base = g_race_block_base;
    struct RaceLicenseRankSlot *slot = (struct RaceLicenseRankSlot *)(base + (0x1418 + licenseGroup * 1640));
    int row = y;
    int i = 0;

    for (;;) {
        int iconIndex, color, edge;
        struct PolyLineBox *line;

        if (i >= 10)
            break;

        iconIndex = slot->icon - 1;
        color = s_license_rank_border_color;
        if (selectedTest == i)
            color = g_license_selected_rank_border_color;

        line = (struct PolyLineBox *)gpu_alloc_flat_polyline5((unsigned long *)draw, menu_interpolate_color((unsigned char *)&g_license_fade_base_color, (unsigned char *)&color, fadeScale, 128));
        edge = x + 20;
        line->x1 = line->x2 = edge;
        line->x0 = line->x3 = line->x4 = x;
        line->y0 = line->y1 = line->y4 = row;
        edge = row + 28;
        line->y2 = line->y3 = edge;

        if (iconIndex >= 0) {
            struct RaceLicenseRankSprite *sprite = (struct RaceLicenseRankSprite *)ot_alloc_sprite((unsigned long *)draw, fadeScale | fadeScale << 8 | fadeScale << 16);
            struct RaceLicenseRankIconSize *size = (struct RaceLicenseRankIconSize *)(g_license_rank_icons + 4);
            int dx = ((short)size[iconIndex * 3].w >> 1) - 10;
            int sx = x - dx;
            const unsigned short *height_col = (const unsigned short *)(g_license_rank_icons + 6);
            int dy = ((short)height_col[iconIndex * 6] >> 1) - 14;
            int sy = row - dy;
            struct RaceIcon *icon = (struct RaceIcon *)g_license_rank_icons + iconIndex;

            sprite->xy = sx + ((unsigned int)sy << 16);
            sprite->uv = icon->uv;
            sprite->size = icon->size;
            gpu_alloc_draw_mode((unsigned long *)draw, icon->page | 32);
        }
        x += 22;
        slot++;
        i++;
    }
}

/* Return true when all ten tests have a nonzero rank, including mercy passes. */
static unsigned int race_license_group_all_passed(unsigned int licenseGroup)
{
    int i, allPassed = 1;

    for (i = 0; ; i++) {
        struct RaceProfile *profile = (struct RaceProfile *)g_race_block_base;
        struct RaceLicenseRecord *p = &profile->licenses[licenseGroup][i];
        if (i >= 10)
            break;
        if (!p->rank)
            allPassed = 0;
    }
    return allPassed;
}

/* Return true when every test in the group has reached rank four or higher. */
static int race_license_group_all_gold(int group)
{
    int allGold = 1;
    int i = 0;
    unsigned char *base = g_race_block_base;
    struct RaceLicenseRecord *entry = ((struct RaceProfile *)base)->licenses[group];

    for (;;) {
        if (i < 10) {
            if (entry->rank < 4)
            allGold = 0;
        entry++;
        i++;
        } else { return allGold; }
    }

    return allGold;
}

static void race_update_license_test_rank(void)
{
    struct RaceLicenseResultRecord {
        int header;
        int mode;
        unsigned int time;
    };
    unsigned char *base = g_race_block_base;
    struct RaceBlock *cfg = (struct RaceBlock *)(base + RACE_SETUP_OFFSET);
    struct RaceLicenseRecord *record = &((struct RaceProfile *)base)->licenses[cfg->license_class_index][cfg->license_test_index];
    struct RaceLicenseResultRecord *result = (struct RaceLicenseResultRecord *)(base + RACE_RESULT_OFFSET);
    unsigned char *testSetup = (unsigned char *)packed_directory_find_row_by_name(g_license_test_table_directory, cfg->event_name) + 68;
    unsigned int time = result->time;
    unsigned finalTime = time;
    int rank = time < race_decode_record_time_ms(testSetup, 4);

    if (time < race_decode_record_time_ms(testSetup, 3))
        rank = 2;
    if (time < race_decode_record_time_ms(testSetup, 2))
        rank = 3;
    if (finalTime < race_decode_record_time_ms(testSetup, 1))
        rank = 4;
    /* Rank 0=unpassed, 1=Kid/mercy pass (requires attempts >= testSetup[48]),
     * 2=Bronze, 3=Silver, 4=Gold; preserves max(old, new). */
    if ((record->rank == 0) & (rank == 1)) {
        int passed, attemptCount, requiredAttempts;
        if (record->attempts < 255)
            record->attempts++;
        attemptCount = record->attempts;
        requiredAttempts = testSetup[48];
        passed = attemptCount >= requiredAttempts;
        if (passed)
            record->rank = 1;
        else
            rank = 0;
    }
    if (record->rank < rank)
        record->rank = rank;
}

/* Return the ranking-table append result used to gate the prize preview on first achieving all gold. */
static unsigned int race_check_license_all_gold_prize(void)
{
    unsigned char *base = g_race_block_base;

    return append_ranking_table(base + 0x3c74, base + 0xbcec);
}

/* Set whether the result transition may update license ranks and awards. */
void license_test_set_result_processing_enabled(unsigned char processResult)
{
    *(unsigned char *)&g_license_process_test_result = processResult;
}

/* Load the license group's prize car and texture palette, then initialize the model preview and its view. */
static void race_load_license_prize_preview(unsigned int licenseGroup)
{
    struct RacePreviewIcon *icon;
    unsigned short *entry;
    struct RaceLicensePrizeRect rect;
    unsigned short palette[256];
    struct CarModelResource *modelBuffer;
    char *state, *textureBank;
    unsigned int offset;

    entry = (unsigned short *)volume_find_pair_by_key(encode_five_character_code(((const char **)g_license_prize_model_keys)[licenseGroup]));
    volume_inflate_entry(entry[2] + 1, (unsigned char *)g_license_prize_texture_buffer);
    textureBank = (char *)g_license_prize_texture_buffer;
    rect.x = 512;
    rect.y = 256;
    rect.w = 64;
    rect.h = 224;
    processTextureRect(&rect, textureBank + 0x43a0, 0);
    gpu_dma_sync();
    blend_masked_clut_256(palette, (unsigned short *)(g_license_prize_texture_buffer + 32), 0, 0);
    transfer_texture_page_clut_bank(palette, 24, 0);
    offset = 0xcf394 + 3;
    modelBuffer = (struct CarModelResource *)((offset + (unsigned long)&g_race_context) & ~3);
    volume_inflate_entry(entry[2], modelBuffer);
    relocate_car_model_and_set_texture_page(modelBuffer, 24);
    state = (char *)g_race_result_state;
    icon = (struct RacePreviewIcon *)(1680 + state);
    {
        int mode = 64;
        icon->mode = mode;
    }
    icon->flag = 1;
    icon->kind = 0x7fd7;
    icon->count = 9;
    icon->value = modelBuffer;
    initArcadeRingGeometry((struct ArcadeRing *)(state + 1692), 0xa0000);
    race_init_preview_view((RacePreviewViewState *)((char *)g_race_result_state + 2004), 352, 480);
    g_race_result_state->preview_ready = 0;
}

/* Clear the group award flags, start a one-third-second countdown and initialize the transition message buffer. */
static unsigned int license_test_begin_result_transition(unsigned short transitionMode)
{
    short *page = g_race_tail_menu->currentPage;
    unsigned char *state = (unsigned char *)g_race_result_state;
    unsigned int handle;

    state[44] = 0;
    state[0] = 0;
    handle = (unsigned int)g_race_result_state + 2224;
    page[11] = transitionMode;
    page[10] = RACE_FPS / 3;
    g_license_prize_texture_buffer = handle;
    race_init_message_buffer(handle);
    return race_init_message_buffer_with_next_page(0, handle);
}

/* When the countdown expires, process eligible test results and group awards, then open the record-name or result menu as appropriate. */
static unsigned int license_test_step_result_transition(void)
{
    int result = 0;
    int sound = 20;
    short *page = g_race_tail_menu->currentPage;
    unsigned char *base = g_race_block_base;
    unsigned char *settings = base + RACE_SETUP_OFFSET;
    int licenseGroup = settings[11];
    if (page[10] > 0 && --page[10] == 0) {
        if (page[11] == 1)
            result = 4;
        else {
            struct RaceResultModeHeader *mode = (struct RaceResultModeHeader *)(base + RACE_RESULT_OFFSET);
            if (mode->mode != 1)
                *(char *)&g_license_process_test_result = 0;
            if (*(char *)&g_license_process_test_result) {
                int previouslyPassed, previouslyAllGold, allPassed, allGold;
                previouslyPassed = race_license_group_all_passed(licenseGroup);
                previouslyAllGold = race_license_group_all_gold(licenseGroup);
                race_update_license_test_rank();
                allPassed = race_license_group_all_passed(licenseGroup);
                allGold = race_license_group_all_gold(licenseGroup);
                if (allPassed)
                    ((struct RaceLicenseAwardFlags *)g_race_result_state)->first = !previouslyPassed;
                if (allGold) {
                    struct RaceLicenseAwardFlags *flags;
                    ((struct RaceLicenseAwardFlags *)g_race_result_state)->second = !previouslyAllGold;
                    flags = (struct RaceLicenseAwardFlags *)g_race_result_state;
                    if (flags->second)
                        flags->second = race_check_license_all_gold_prize();
                }
                if ((unsigned char)((struct RaceLicenseAwardFlags *)g_race_result_state)->first | (unsigned char)((struct RaceLicenseAwardFlags *)g_race_result_state)->second)
                    race_load_license_prize_preview(licenseGroup);
                {
                    unsigned char *records = g_race_block_base;
                    if (find_rank_table_insert_index(records + (5144 + settings[11] * 1640) + settings[12] * 164, records + 0xc5b0) < 0)
                        push_page__9QuickMenuP12BaseMenuPage(g_race_tail_menu, (struct BaseMenuPage *)g_license_result_menu_page);
                    else {
                        push_page__9QuickMenuP12BaseMenuPage(g_race_tail_menu, &g_license_record_name_entry_page);
                        sound = 8;
                    }
                }
            } else
                push_page__9QuickMenuP12BaseMenuPage(g_race_tail_menu, (struct BaseMenuPage *)g_license_result_menu_page);
            result = 1;
            call_cd_stream_play_track(sound);
        }
    }
    return result;
}

/* The license result transition page has no drawing of its own. */
static void license_test_draw_result_transition(void)
{
}

static const char g_license_prize_key_s[] = "gt-sn";
static const char g_license_prize_key_ia[] = "gtian";
static const char g_license_prize_key_ib[] = "gtibn";
static const char g_license_prize_key_ic[] = "gticn";
static const char g_license_prize_key_a[] = "gt-an";
static const char g_license_prize_key_b[] = "gt-bn";
const char g_race_number_dot_format[] = "%d.";

char g_license_rank_icons[60] = {
    0x00, 0x00, 0x18, 0x6a, 0x10, 0x00, 0x18, 0x00, 0x16, 0x00, 0x00, 0x00, 0x10, 0x00, 0x19, 0x6a,
    0x10, 0x00, 0x18, 0x00, 0x16, 0x00, 0x00, 0x00, 0x20, 0x00, 0x1a, 0x6a, 0x10, 0x00, 0x18, 0x00,
    0x16, 0x00, 0x00, 0x00, 0x30, 0x00, 0x1b, 0x6a, 0x10, 0x00, 0x18, 0x00, 0x16, 0x00, 0x00, 0x00,
    0x40, 0x00, 0x1c, 0x6a, 0x10, 0x00, 0x18, 0x00, 0x16, 0x00, 0x00, 0x00,
};

struct RaceIcon g_race_finish_banner_u80_v0[1] = { { 0x6a1d0050, 0x540080, 0x16 } };

struct RaceIcon g_race_finish_banner_u0_v84[1] = { { 0x6a1e5400, 0x540080, 0x16 } };

struct RaceIcon g_race_finish_banner_u128_v84[1] = { { 0x6a1f5480, 0x540080, 0x16 } };

struct RaceIcon g_race_finish_square_banner[1] = { { 0x6a580000, 0x540054, 0x17 } };

int g_license_header_rule_base_color = 0;

int g_license_header_rule_color = 0xc0;

int g_license_fade_base_color = 0x2000000;

int g_license_instruction_color = 0x2505050;

int g_license_test_number_color = 0x2505028;

int g_license_car_info_color = 0x2505050;

int g_license_target_time_color = 0x25e4a36;

int g_license_instruction_rule_color = 0x240402c;

int g_license_split_row_label_color = 0x2502c1a;

int g_license_split_row_number_color = 0x2005050;

int g_license_split_row_box_color = 0x642a0c;

int g_license_selected_rank_border_color = 0xf4f4f4;

static int s_license_rank_border_color = 0x404040;

const char * g_license_test_key_formats[6] = {
    g_license_test_format_s, g_license_test_format_ia, g_license_test_format_ib,
    g_license_test_format_ic, g_license_test_format_a, g_license_test_format_b
};

const char *g_license_test_prefixes[6] = {
    g_license_prefix_s, g_license_prefix_ia, g_license_prefix_ib,
    g_license_prefix_ic, g_license_prefix_a, g_license_prefix_b
};

char *g_license_test_number_formats[6] = {
    g_license_test_number_format_s, g_license_test_number_format_ia, g_license_test_number_format_ib, g_license_test_number_format_ic, g_license_test_number_format_a, g_license_test_number_format_b
};

int g_license_main_panel_template[7] = {
    0x1c0160, GT2_RACE_TIMING(0x10, 0xd), 0x23c2a22, 0x22c160e, 0x949494, 0, 0
};

RacePageLabel g_license_upper_value_panel_label[1] = { {
    0x21018b6, 0x10115, RACE_TEXT(0x4d9, 0x4e2, 0x4c3), 0x737373,
    g_license_empty_panel_suffix, 0x2165266, 4, GT2_RACE_TIMING(0xc008e, 0xa008e)
} };

RacePageLabel g_license_lower_value_panel_label[1] = { {
    0x22a54a2, 0xb1529, RACE_TEXT(0x4ee, 0x4f7, 0x4d8), 0x737373,
    g_license_empty_panel_suffix, 0x2165266, 4, GT2_RACE_TIMING(0xc008e, 0xa008e)
} };

int g_license_instruction_panel_template[7] = {
    0x960160, GT2_RACE_TIMING(0x10, 0xd), 0x5a4a3e, 0x3e362a, 0, 0, 0
};

RaceNameInput g_race_name_input_layout[1] = { { &g_race_font_body, 0x2012610, 6, 30, 2, 176, 176, 0 } };

struct RaceNotice g_license_prize_slot_notice[1] = { {
    0x1a400b0, { RACE_TEXT(0x1aa, 0x1ae, 0x1ad), RACE_TEXT(0x1c2, 0x1c6, 0x1c5), RACE_TEXT(0x1ce, 0x1d2, 0x1d1) },
    { 0x20c82aa, 0x2c8c8c8, 0x280400c, 0x2a08c78 }, 0x10004, 0x10, &g_race_font_medium, 5
} };

RaceTextBox g_license_prize_group_text_box[1] = { {
    { GT2_RACE_TIMING(0x180101, 0x140101), GT2_RACE_TIMING(0x3c0030, 0x320030), GT2_RACE_TIMING(0x30020028, 0x30020021), 0xc8 },
    &g_race_font_large, 0x2a8ec0, 0xd7d7d7
} };

RaceTextBox g_license_prize_gauge_caption_box[1] = { {
    { GT2_RACE_TIMING(0x180104, 0x140104), GT2_RACE_TIMING(0x3c0030, 0x320030), GT2_RACE_TIMING(0x18020028, 0x18020021), 0xc8 },
    &g_race_font_body, 0xc09870, 0xd7d7d7
} };

RaceTextBox g_license_choice_label_style = {
    { GT2_RACE_TIMING(0x80640, 0x60640), GT2_RACE_TIMING(0x2d0020, 0x250020), GT2_RACE_TIMING(0x18000028, 0x18000021), 0x61 },
    &g_race_font_medium, 0x707070, 0xd7d7ff
};

int g_license_choice_panel_template[7] = {
    0x180060, GT2_RACE_TIMING(0x8, 0x6), 0x2303030, 0x2181818, 0, 0, 0
};

struct RaceChoice g_license_menu_choices[7] = {
    { 0, 1, -3 },
    { RACE_TEXT(0x201, 0x204, 0x1f0), 1, 0 },
    { RACE_TEXT(0x447, 0x44e, 0x436), 1, 1 },
    { RACE_TEXT(0x451, 0x458, 0x440), 1, -4 },
    { RACE_TEXT(0x23d, 0x240, 0x22c), 1, -2 },
    { RACE_TEXT(0x45d, 0x464, 0x44c), 1, -5 },
    { RACE_TEXT(0x1a2, 0x1a6, 0x1a5), 1, 2 }
};

short g_license_choice_list[26] = { 7, 4, 7, 0, 128, 24, 2, 2566, 20, 80, GT2_RACE_TIMING(12, 10), 0 };

int g_license_process_test_result = 0;

const char * g_license_prize_model_keys[6] = {
    g_license_prize_key_s, g_license_prize_key_ia, g_license_prize_key_ib,
    g_license_prize_key_ic, g_license_prize_key_a, g_license_prize_key_b
};

char * g_license_prize_group_texts[6] = {
    RACE_TEXT(0xd29, 0xd41, 0xcfe), RACE_TEXT(0xd42, 0xd5b, 0xd17),
    RACE_TEXT(0xd58, 0xd73, 0xd2b), RACE_TEXT(0xd6e, 0xd8b, 0xd3f),
    RACE_TEXT(0xd84, 0xda3, 0xd53), RACE_TEXT(0xd99, 0xdba, 0xd66)
};

RacePage g_menu_arc_rally = {
    (void (*)())license_test_begin_result_transition, (int (*)())license_test_step_result_transition, (void (*)())license_test_draw_result_transition,
    0, 0
};
