/*
 * Arcade 1P and 2P car selection state machines, transmission/drift choice,
 * garage/preset switching, and 3D turntable car preview updates.
 */
#include "arcade_hooks_internal.h"
#include "menu_list_api.h"
#include "arcade_car_menu_api.h"

typedef struct {
    unsigned int field_0x0;
    unsigned char pad_0x4[156];
    unsigned int field_0xa0;
    unsigned int field_0xa4;
    unsigned int position;
    unsigned short field_0xac;
    unsigned short phase;
    unsigned short field_0xb0;
    unsigned int field_0xb4;
    unsigned int field_0xb8;
    unsigned int field_0xbc;
    unsigned short field_0xc0;
    unsigned short field_0xc2;
    unsigned short field_0xc4;
    unsigned short field_0xc6;
    short field_0xc8;
    unsigned short field_0xca;
    unsigned short field_0xcc;
    short field_0xce;
    unsigned short field_0xd0;
    unsigned short field_0xd2;
    unsigned char field_0xd4;
    unsigned char field_0xd5;
    unsigned int field_0xd8;
} ArcadeCarPreviewState;

static void arcade_init_car_preview_state(ArcadeCarPreviewState *preview)
{
    preview->field_0xd4 = 1;
    preview->field_0xd5 = 1;
    preview->field_0xac = 94;
    preview->phase = 0x1500;
    preview->field_0xc4 = 256;
    preview->field_0xc6 = 240;
    preview->field_0xc8 = -128;
    preview->field_0xca = 128;
    preview->field_0xcc = 90;
    preview->field_0xce = -50;
    preview->field_0xd0 = 400;
    preview->field_0xd8 = 0xa2a2a2;
    preview->field_0xb0 = 0;
    preview->field_0xb4 = 0;
    preview->field_0xb8 = 0;
    preview->field_0xbc = 0;
    preview->field_0xa4 = 0;
    preview->field_0xa0 = 0;
    preview->position = 0x94ccc;
    preview->field_0xc0 = 0;
    preview->field_0xc2 = 0;
    preview->field_0xd2 = 0x7fff;
    preview->field_0x0 = 0;
}

static void arcade_advance_car_preview(void *arg, int unused, int value)
{
    ArcadeCarPreviewState *state = arg;

    state->phase = (state->phase + 16) & 0x3fff;
    if (value > 64400)
        state->position += 0x8000;
}

typedef struct {
    unsigned int field_0x0;
    unsigned int field_0x4;
    unsigned int field_0x8;
} ArcadeCarIconSpritePayload;

static void arcade_draw_car_selection_item(ArcadeCarDrawItem *item, int selected)
{
    int mode = *(char *)&g_arcade_selected_car_class;
    int index = item->index;
    char *base = item->menu;
    void *font = base + 572;
    int style = *(int *)(base + 452);
    void *ot = item->draw;
    int x = item->x;
    int y = item->y;
    int color = item->shade;
    struct PanelImage *sprite = (g_arcade_menu_icon_images + 18) + arcade_get_car_icon_index(mode, index);
    int active = index == selected;

    if (selected < 0)
        active = 1;
    arcade_draw_car_info_element(&g_arcade_car_info_display, ot, x, 420, style, active, 0);
    arcade_draw_car_info_element(&g_arcade_car_info_display, ot, x + 88, 240, style, active, 1);
    arcade_draw_car_info_element(&g_arcade_car_info_display, ot, x - 96, 404, style, active, 2);
    arcade_draw_car_info_element(&g_arcade_car_info_display, ot, x - 132, 372, style, active, 3);
    arcade_draw_car_info_element(&g_arcade_car_info_display, ot, x + 160, 404, style, active, 4);
    if (selected >= 0) {
        int special = !crt_strcmp(gArcadeCarCode_bmmgn, arcade_get_car_code(mode, index));
        if (!crt_strcmp(gArcadeCarCode_brmcn, arcade_get_car_code(mode, index)))
            special = 1;
        if (!special) {
            ArcadeCarIconSpritePayload *prim = (ArcadeCarIconSpritePayload *)ot_alloc_sprite(ot, color | color << 8 | color << 16);
            int w = (short)sprite->width >> 1;
            int h;
            int top;
            w = x - w;
            h = (short)sprite->height >> 1;
            top = y - h;
            h += 2;
            top -= h;
            prim->field_0x0 = w + (top << 16);
            prim->field_0x4 = sprite->uv;
            prim->field_0x8 = *(unsigned int *)&sprite->width;
            gpu_alloc_draw_mode(ot, sprite->page);
        }
        arcade_draw_pair_image(font, ot, encode_five_character_code(arcade_get_car_code(mode, index)), x, y, color, special, -1);
    }
}

void arcade_init_car_selection_menu(unsigned int menuAddress, unsigned int resume)
{
    char *state = (char *)menuAddress;
    void *layer = state + 572;
    void *savedLayer = layer;
    int *options = *(int **)(state + 456);
    int *savedOptions = options;
    int kind = *(char *)&g_arcade_selected_car_class;
    int index;
    const int delay = GT2_MENU_DELAY_FRAMES, duration = GT2_MENU_RESUME_FRAMES;

    if (resume) {
        short *menu;
        options[9] = delay;
        options[10] = duration;
        g_arcade_car_selection_rect_transition_progress = 0;
        options[6] = 2;
        arcade_reset_image_pair(layer);
        menu = (short *)&g_arcade_car_selection_state;
        arcade_request_pair_image(layer, arcade_get_car_image_index(kind, menu[5]), encode_five_character_code(arcade_get_car_code(kind, menu[5])));
    } else {
        short *menu;
        int item;
        int *desc;
        savedOptions[5] = delay;
        savedOptions[9] = delay;
        savedOptions[10] = -1;
        savedOptions[6] = 0;
        index = arcade_get_initial_car_index(kind);
        savedOptions[7] = index;
        arcade_set_long_timer_preset(*(void **)(state + 552));
        menu = (short *)&g_arcade_car_selection_state;
        desc = (int *)&g_arcade_menu_dialog;
        desc[2] = (int)arcade_draw_car_selection_item;
        desc[3] = (int)state;
        arcade_selection_init(menu, desc, (int)g_arcade_car_menu_items_by_kind[kind]);
        item = gArcadeCarCountsByMode[kind];
        menu[8] = 1;
        menu[5] = index;
        g_arcade_car_selection_rect_transition_progress = 0;
        menu[6] = item;
        arcade_init_choice_menu(&g_arcade_primary_choice_menu, &g_arcade_primary_choice_config);
        arcade_init_choice_menu(&g_arcade_secondary_choice_menu, &g_arcade_secondary_choice_config);
        arcade_set_selection_from_name(*(void **)(state + 552), state, (const char *)arcade_get_car_code(kind, index), 0);
        arcade_init_car_preview_state((void *)&g_arcade_car_preview_state);
        arcade_reset_image_pair(savedLayer);
        arcade_request_pair_image(savedLayer, arcade_get_car_image_index(kind, index), encode_five_character_code(arcade_get_car_code(kind, index)));
        arcade_init_car_info_display((unsigned int)&g_arcade_car_info_display);
        arcade_switch_car_info_slot(&g_arcade_car_info_display);
        savedOptions[8] = 1;
    }
}

struct ArcadeMenuState {
    int pad[5];
    int delay, mode, current, refresh, timer, wait;
};

struct ArcadeCarSelection {
    int pad[2], id;
    char gap, index, ready, busy;
    char rest[964], data[4];
};

struct ArcadeMenuContext {
    char before_input[420];
    int input[2][4];
    void *font;
    struct ArcadeMenuState *state;
    char page_stack[76];
    void *ot;
    char before_loaders[12];
    struct ArcadeCarSelection *sel[2];
    char before_preview[12];
    ArcadePairState preview[2];
};

/* Advances single-player arcade car selection: syncs async model/color loads,
 * updates car-info displays, and handles transmission-choice confirmation. */
unsigned int arcade_update_car_selection_menu(struct ArcadeMenuContext *ctx, unsigned int inputEnabled)
{
    int first, second;
    void *preview = &ctx->preview[0];
    int result = 0;
    int kind = g_arcade_race_menu_snapshot.column;
    struct ArcadeMenuState *state = ctx->state;
    void *font = ctx->font;
    char *names = g_arcade_car_info_names_by_kind[kind];
    short *specs = g_arcade_car_specs_by_kind[kind];
    int index;
    int action, busy, value, id, keys;
    int *input;

    if (state->delay > 0 && --state->delay == 0)
        arcade_selection_begin_fade_in(&g_arcade_car_selection_state);
    if (state->wait > 0 && --state->wait == 0) {
        arcade_open_choice_menu(&g_arcade_secondary_choice_menu);
        arcade_selection_begin_fade_in(&g_arcade_car_selection_state);
    }
    if (state->timer > 0)
        state->timer--;
    menu_advance_rect_transition(&g_arcade_car_selection_rect_transition);
    busy = ctx->sel[0]->busy != 0;
    if (state->refresh & busy) {
        int carIndex, colorCount, image;
        colorCount = get_car_variant_values_and_codes(ctx->sel[0]->id, &first, &second);
        image = arcade_get_selection_id(ctx->sel[0]);
        carIndex = g_arcade_car_selection_state[5];
        arcade_set_car_info(&g_arcade_car_info_display, image, ctx->sel[0]->data, names + carIndex * 3, specs + carIndex * 5, colorCount, first, font);
        state->refresh = 0;
    }
    if (ctx->sel[0]->ready)
        arcade_advance_car_preview(&g_arcade_car_preview_state, (int)ctx->input[1], (int)ctx->ot);
    arcade_update_car_info_display(&g_arcade_car_info_display);
    switch (state->mode) {
    case 0:
        input = ctx->input[0];
        keys = input[1] | input[3];
        if (!inputEnabled)
            keys = 0;
        if (keys & 1)
            arcade_step_selection(ctx->sel[0], -1);
        if (keys & 2)
            arcade_step_selection(ctx->sel[0], 1);
        if (keys & 3)
            play_menu_sfx(5);
        arcade_set_car_info_selection(&g_arcade_car_info_display, ctx->sel[0]->index);
        arcade_update_choice_menu(&g_arcade_primary_choice_menu, 0);
        arcade_update_choice_menu(&g_arcade_secondary_choice_menu, 0);
        if (!inputEnabled)
            input = 0;
        action = arcade_selection_update(&g_arcade_car_selection_state, input);
        index = g_arcade_car_selection_state[5];
        switch (action) {
        case -3:
            play_menu_sfx(7);
            state->current = index;
            arcade_request_pair_image(preview, arcade_get_car_image_index(kind, index), encode_five_character_code(arcade_get_car_code(kind, index)));
            arcade_set_selection_from_name(ctx->sel[0], ctx, (const char *)arcade_get_car_code(kind, index), index);
            arcade_init_car_preview_state((void *)&g_arcade_car_preview_state);
            arcade_switch_car_info_slot(&g_arcade_car_info_display);
            state->refresh = 1;
            break;
        case -2:
            break;
        case -1:
            play_menu_sfx(4);
            arcade_selection_begin_fade_out(&g_arcade_car_selection_state);
            ((ArcadeCarTransition *)&g_arcade_car_selection_rect_transition)->progress = ~((ArcadeCarTransition *)&g_arcade_car_selection_rect_transition)->duration;
            arcade_hide_car_info(&g_arcade_car_info_display);
            result = 2;
            arcade_reset_image_pair(preview);
            arcade_cancel_car_load(ctx->sel[0], ctx);
            break;
        default:
            play_menu_sfx(1);
            arcade_init_choice_menu(&g_arcade_primary_choice_menu, &g_arcade_primary_choice_config);
            ((short *)&g_arcade_primary_choice_menu)[0] = 176;
            ((short *)&g_arcade_primary_choice_menu)[1] = 420;
            arcade_open_choice_menu(&g_arcade_primary_choice_menu);
            state->refresh = 0;
            arcade_hide_car_info(&g_arcade_car_info_display);
            state->mode = 1;
            value = encode_five_character_code(arcade_get_car_code(kind, index));
            g_arcade_race_menu_snapshot.id = value;
            g_arcade_race_menu_snapshot.garage_id = value;
            id = ctx->sel[0]->index;
            g_arcade_race_menu_snapshot.color = id;
            break;
        }
        break;
    case 1:
        input = ctx->input[0];
        if (!inputEnabled)
            input = 0;
        arcade_selection_update(&g_arcade_car_selection_state, 0);
        arcade_update_choice_menu(&g_arcade_secondary_choice_menu, 0);
        action = arcade_update_choice_menu(&g_arcade_primary_choice_menu, input);
        switch (action) {
        case -3:
            play_menu_sfx(5);
            break;
        case -2:
            break;
        case -1:
            play_menu_sfx(2);
            arcade_switch_car_info_slot(&g_arcade_car_info_display);
            state->refresh = 1;
            arcade_close_choice_menu(&g_arcade_primary_choice_menu);
            state->mode = 0;
            break;
        default:
            play_menu_sfx(1);
            arcade_init_choice_menu(&g_arcade_secondary_choice_menu, &g_arcade_secondary_choice_config);
            ((short *)&g_arcade_secondary_choice_menu)[0] = 176;
            ((short *)&g_arcade_secondary_choice_menu)[1] = 420;
            arcade_open_choice_menu(&g_arcade_secondary_choice_menu);
            arcade_close_choice_menu(&g_arcade_primary_choice_menu);
            state->mode = 2;
            g_arcade_race_menu_snapshot.flags = g_arcade_primary_choice_option_values[action];
            break;
        }
        break;
    case 2:
        input = ctx->input[0];
        if (!inputEnabled)
            input = 0;
        arcade_selection_update(&g_arcade_car_selection_state, 0);
        arcade_update_choice_menu(&g_arcade_primary_choice_menu, 0);
        action = arcade_update_choice_menu(&g_arcade_secondary_choice_menu, input);
        switch (action) {
        case -3:
            play_menu_sfx(5);
            break;
        case -2:
            break;
        case -1:
            play_menu_sfx(2);
            arcade_open_choice_menu(&g_arcade_primary_choice_menu);
            arcade_close_choice_menu(&g_arcade_secondary_choice_menu);
            state->mode = 1;
            break;
        default:
            if (ctx->sel[0]->ready) {
                play_menu_sfx(3);
                arcade_selection_begin_fade_out(&g_arcade_car_selection_state);
                ((ArcadeCarTransition *)&g_arcade_car_selection_rect_transition)->progress = ~((ArcadeCarTransition *)&g_arcade_car_selection_rect_transition)->duration;
                arcade_close_choice_menu(&g_arcade_secondary_choice_menu);
                result = 1;
                arcade_reset_image_pair(preview);
                state->timer = -1;
                arcade_push_stack_entry((struct ArcadeStack *)ctx, (int)g_arcade_course_selection_entry);
                g_arcade_race_menu_snapshot.channel = action;
            } else {
                play_menu_sfx(0);
            }
            break;
        }
        break;
    }
    return result;
}

unsigned int arcade_draw_car_selection_menu(unsigned int menuAddress, unsigned int layerAddress)
{
    ArcadeClipRect clip;
    unsigned int layer = *(unsigned int *)(8 + layerAddress);
    unsigned int state = *(unsigned int *)(menuAddress + 456);
    unsigned int value = *(unsigned int *)(menuAddress + 452);

    arcade_selection_draw(&g_arcade_car_selection_state, layer + 8);
    menu_draw_centered_transition_rect(&g_arcade_car_selection_rect_transition, layer + 8);
    arcade_draw_choice_menu(&g_arcade_primary_choice_menu, layer, value);
    arcade_draw_choice_menu(&g_arcade_secondary_choice_menu, layer, value);
    if (!*(unsigned int *)(state + 36))
        arcade_render_car_preview(*(unsigned int *)(menuAddress + 552), menuAddress + 188, menuAddress + 204, &g_arcade_car_preview_state);
    clip.x = 48;
    clip.y = 180;
    clip.w = 256;
    clip.h = 200;
    ot_layer_set_clip(menuAddress + 188, &clip);
    return ot_layer_set_clip(menuAddress + 204, &clip);
}

static void arcade_draw_saved_car_list_row(void *draw, void *list, int index, void *spec, int x, int y, int level, int fade, void *context, int active)
{
    ArcadeRowText *text = context;
    ArcadeGarageCar *entry;
    struct { short x, y, w, h; int color; } box;
    char buf[64];
    int brightness, width, power;
    int baseline = y + 8;
    unsigned int *sprite;
    unsigned short *data;

    applyFontStyle(&text->font, &g_arcade_ui_font_table);
    text->flags = (text->flags & ~0x600000) | 0x200000;
    text->draw = draw;
    brightness = level;
    if (fade < 0) {
        int base = brightness + 128;
        brightness = base + fade;
    } else
        brightness = brightness * fade >> 7;
    if (brightness > 255)
        brightness = 255;
    if (!active)
        brightness /= 2;
    text->color = brightness / 2 | brightness / 2 << 8 | brightness / 3 << 16 | 0x2000000;
    entry = &((ArcadeGaragePage *)list)->cars[index];
    drawSpacedText(text, get_car_variant_trailing_data(entry->car_id), x - 100, baseline, 1);
    box.x = x - 116;
    box.y = y - 8;
    box.w = 9;
    box.h = 16;
    box.color = get_car_variant_value_by_code(entry->car_id, entry->value);
    menu_draw_gradient_box(draw, &box, brightness);
    power = GT2_PS_TO_DISPLAY_POWER(((short *)spec)[2]);
    crt_sprintf_gtos_alias(buf, g_arcade_car_power_format, power);
    width = measureTextWithFixedWidthDigits(text, buf, 1, 0) - 100;
    drawTextWithFixedWidthDigits(text, buf, x - width, baseline, 1, -3, 0);
    drawSpacedTextCentered(text, (char *)g_arcade_menu_const_strings[((char *)spec)[2]], x + 110, baseline, 1);
    sprite = (unsigned int *)ot_alloc_sprite(draw, brightness | brightness << 8 | brightness << 16);
    data = (unsigned short *)&g_arcade_car_list_row_strip.size;
    sprite[0] = (x - ((short)data[0] >> 1)) + ((y - ((short)data[1] >> 1)) << 16);
    sprite[1] = g_arcade_car_list_row_strip.uv;
    sprite[2] = g_arcade_car_list_row_strip.size;
    gpu_alloc_draw_mode(draw, g_arcade_car_list_row_strip.page);
}

static int arcade_handle_saved_car_list_row(int action, void *row, unsigned int index, unsigned int list, unsigned int entry, unsigned int id)
{
    struct Panel {
        char pad[6];
        short selected;
        char pad2[12];
        short duration;
        char pad3[14];
        short timer, phase;
        char pad4[4];
        char *menu;
    };
    struct Row {
        struct Panel *panel;
        char *state;
        int recordData;
        short x, y, level;
        short pad2;
        char active;
    };
    struct Panel *panel = ((struct Row *)row)->panel;
    ArcadeRowText *text = *(ArcadeRowText **)(452 + panel->menu);
    void *draw = ((struct Row *)row)->state + 4;
    int result = 0;

    text->draw = draw;
    applyFontStyle(&text->font, &g_arcade_ui_font_table);
    switch (action) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 5:
    case 6:
    case 7:
        break;
    case 4: {
        int fade = (panel->timer << 7) / panel->duration;
        if (index == panel->selected)
            fade = -getMenuListFadeLevel(panel);
        if (fade != 0) {
            int phase = panel->phase;
            int visible = phase >= 0;
            visible |= phase < -1;
            if (visible)
                arcade_draw_saved_car_list_row(draw, (void *)list, id, (void *)entry, ((struct Row *)row)->x, ((struct Row *)row)->y,
                              ((struct Row *)row)->level, fade, text, ((struct Row *)row)->active != 0);
        }
        break;
    }
    case 8:
        result = 1;
        if (g_arcade_require_flagged_car)
            result = ((char *)entry)[1] != 0;
        break;
    }
    return result;
}

static int arcade_handle_slot0_car_list_row(int action, void *row, int index)
{
    short *table = g_arcade_saved_car_index_map;
    short *slot = table + index;
    unsigned char *entries = (unsigned char *)&g_arcade_slot0_car_summary_table;
    int id = *slot;
    int offset = id * 10 + 8;
    unsigned char *base = &g_race_block_base;
    unsigned char *entry = entries + offset;

    return arcade_handle_saved_car_list_row(action, row, index, (unsigned int)(base + 0x3c74), (unsigned int)entry, id);
}

static int arcade_handle_slot1_car_list_row(int action, void *row, int index)
{
    short *table = g_arcade_saved_car_index_map;
    short *slot = table + index;
    unsigned char *entries = (unsigned char *)&g_arcade_slot1_car_summary_table;
    int id = *slot;
    int offset = id * 10 + 8;
    unsigned char *base = &g_race_block_base;
    unsigned char *entry = entries + offset;

    return arcade_handle_saved_car_list_row(action, row, index, (unsigned int)(base + 0x7c9c), (unsigned int)entry, id);
}

static void arcade_draw_saved_car_selection_item(ArcadeCarDrawItem *item, int selected)
{
    unsigned int panel;
    unsigned int context;
    unsigned int x;
    unsigned int part;
    unsigned int y;
    unsigned int value;
    unsigned int active;
    unsigned int style;

    panel = (unsigned int)item->menu;
    part = panel + 572;
    style = *(unsigned int *)(void *)(panel + 452);
    context = (unsigned int)item->draw;
    x = (unsigned int)(int)item->x;
    y = (unsigned int)(int)item->y;
    value = (unsigned int)(int)item->shade;
    active = (int)item->index == selected;
    if (selected < 0) {
        active = 1;
    }
    arcade_draw_car_info_element(&g_arcade_car_info_display, context, x, 420, style, active, 0);
    arcade_draw_car_info_element(&g_arcade_car_info_display, context, x + 88, 240, style, active, 1);
    arcade_draw_car_info_element(&g_arcade_car_info_display, context, x - 96, 404, style, active, 2);
    arcade_draw_car_info_element(&g_arcade_car_info_display, context, x - 132, 372, style, active, 3);
    arcade_draw_car_info_element(&g_arcade_car_info_display, context, x + 160, 404, style, active, 4);
    if (selected >= 0) {
        arcade_draw_pair_image(part, context, g_arcade_selected_car_image_key, x, y, value, 0, 0xffffffff);
    }
}

typedef struct {
    unsigned char pad_0x0[20];
    unsigned int field_0x14;
    unsigned int field_0x18;
    unsigned int field_0x1c;
    unsigned int field_0x20;
    unsigned int field_0x24;
} ArcadeGroupCarMenuState;

void arcade_init_saved_car_selection_menu(char *state, int resume)
{
    char *layer = state + 572;
    ArcadeRaceMenu *options = &g_arcade_race_menu_snapshot;
    ArcadeGarageSave *save = (void *)&g_race_block_base;
    ArcadeGroupCarMenuState *panel = *(ArcadeGroupCarMenuState **)(state + 456);
    int *fields = (int *)panel;
    int index = options->page;
    short *value = &save->slots[index].count;
    short *menu;
    struct Handler { int pad[2], callback, state; } *handler;
    int i, initial;

    if (resume) {
        panel->field_0x14 = GT2_MENU_DELAY_FRAMES;
        panel->field_0x18 = GT2_MENU_RESUME_FRAMES;
        panel->field_0x24 = GT2_FADE_FRAMES;
        g_arcade_car_selection_rect_transition_progress = 0;
        panel->field_0x1c = 2;
        arcade_reset_image_pair(layer);
        arcade_request_pair_image(layer, -1, options->id);
    } else {
        fields[5] = GT2_MENU_DELAY_FRAMES;
        fields[6] = -1;
        fields[7] = 0;
        fields[8] = 0;
        fields[9] = GT2_FADE_FRAMES;
        arcade_set_long_timer_preset(*(void **)(state + 552));
        initial = *value;
        *(short *)&g_arcade_menu_choice = initial;
        if (index == 0)
            initMenuList(&g_arcade_menu_choice, arcade_handle_slot0_car_list_row, state);
        else
            initMenuList(&g_arcade_menu_choice, arcade_handle_slot1_car_list_row, state);
        menu = (short *)&g_arcade_car_selection_state;
        handler = (void *)&g_arcade_menu_dialog;
        handler->callback = (int)arcade_draw_saved_car_selection_item;
        handler->state = (int)state;
        arcade_selection_init(menu, handler, 0);
        menu[6] = 1;
        menu[8] = 1;
        menu[5] = 0;
        g_arcade_car_selection_rect_transition_progress = -1;
        arcade_init_choice_menu(&g_arcade_primary_choice_menu, &g_arcade_primary_choice_config);
        arcade_init_car_preview_state(&g_arcade_car_preview_state);
        arcade_reset_image_pair(layer);
        arcade_init_car_info_display((unsigned int)&g_arcade_car_info_display);
        for (i = 99; i >= 0; i--)
            g_arcade_saved_car_index_map[i] = i;
    }
}

/* Drives memory-card garage car selection in arcade mode, refreshing car specs
 * on cursor movement and queuing async preview textures for the chosen slot. */
unsigned int arcade_update_saved_car_selection_menu(struct ArcadeMenuContext *ctx, unsigned int inputEnabled)
{
    struct State { int pad[5], timer, delay, mode, refresh, wait; };
    short buf[6], *spec;
    int result = 0;
    void *input = ctx->input[0];
    void *preview = &ctx->preview[0];
    int group = g_arcade_race_menu_snapshot.page;
    unsigned char *save = &g_race_block_base;
    int offset = group * sizeof(ArcadeGaragePage) + sizeof(((ArcadeGarageSave *)0)->before_garages);
    ArcadeGaragePage *set = (void *)(save + offset);
    struct State *state = (struct State *)ctx->state;
    int action, entry, pos;
    ArcadeGarageCar *record;

    int busy, index, type;
    ArcadeSummaryTable *table;
    if (!inputEnabled)
        input = 0;
    busy = ctx->sel[0]->busy != 0;
    if (state->refresh & busy) {
        int id;
        void *font;
        spec = buf;
        arcade_extract_selection_specs(ctx->sel[0], spec);
        id = arcade_get_selection_id(ctx->sel[0]);
        font = ctx->font;
        arcade_set_car_info(&g_arcade_car_info_display, id, 0, g_arcade_saved_car_info_name, spec, -1, 0, font);
        state->refresh = 0;
    }
    if (state->delay > 0 && --state->delay == 0) {
        arcade_open_choice_menu(&g_arcade_primary_choice_menu);
        arcade_selection_begin_fade_in(&g_arcade_car_selection_state);
    }
    menu_advance_rect_transition(&g_arcade_car_selection_rect_transition);
    if (state->timer > 0)
        state->timer--;
    if (ctx->sel[0]->ready)
        arcade_advance_car_preview(&g_arcade_car_preview_state, (int)ctx->input[1], (int)ctx->ot);
    arcade_update_car_info_display(&g_arcade_car_info_display);
    switch (state->mode) {
    case 0:
        if (state->wait > 0 && --state->wait == 0)
            startMenuListOpen(&g_arcade_menu_choice);
        action = handleMenuListInput(&g_arcade_menu_choice, input);
        arcade_selection_update(&g_arcade_car_selection_state, 0);
        arcade_update_choice_menu(&g_arcade_primary_choice_menu, 0);
        switch (action) {
        case -4:
            play_menu_sfx(0);
            break;
        case -3:
            play_menu_sfx(6);
            break;
        case -2:
            break;
        case -1:
            play_menu_sfx(4);
            g_arcade_race_menu_snapshot.column = group + 4;
            startMenuListClose(&g_arcade_menu_choice);
            arcade_reset_image_pair(&ctx->preview[0]);
            result = 2;
            break;
        default:
            entry = g_arcade_saved_car_index_map[action];
            play_menu_sfx(1);
            pos = entry * 4;
            startMenuListClose(&g_arcade_menu_choice);
            record = &set->cars[entry];
            arcade_request_pair_image(preview, -1, record->car_id);
            arcade_set_selection_from_group_entry(ctx->sel[0], ctx, group, entry);
            arcade_init_car_preview_state((void *)&g_arcade_car_preview_state);
            ((ArcadeCarTransition *)&g_arcade_car_selection_rect_transition)->progress = 0;
            state->mode = 1;
            state->wait = GT2_MENU_DELAY_FRAMES;
            g_arcade_race_menu_snapshot.slot = entry;
            g_arcade_race_menu_snapshot.id = record->car_id;
            g_arcade_race_menu_snapshot.garage_id = record->garage_id;
            index = ctx->sel[0]->index;
            g_arcade_race_menu_snapshot.color = index;
            table = (ArcadeSummaryTable *)&g_arcade_slot0_car_summary_table + group;
            type = ((signed char *)table + (pos + entry) * 2)[10];
            g_arcade_race_menu_snapshot.column = type;
            break;
        }
        break;
    case 1:
        if (state->wait > 0 && --state->wait == 0) {
            arcade_selection_begin_fade_in(&g_arcade_car_selection_state);
            arcade_switch_car_info_slot(&g_arcade_car_info_display);
            state->refresh = 1;
        }
        handleMenuListInput(&g_arcade_menu_choice, 0);
        action = arcade_selection_update(&g_arcade_car_selection_state, input);
        arcade_update_choice_menu(&g_arcade_primary_choice_menu, 0);
        switch (action) {
        case -3:
        case -1:
            play_menu_sfx(2);
            arcade_selection_begin_fade_out(&g_arcade_car_selection_state);
            arcade_cancel_car_load(ctx->sel[0], ctx);
            state->refresh = 0;
            arcade_hide_car_info(&g_arcade_car_info_display);
            ((ArcadeCarTransition *)&g_arcade_car_selection_rect_transition)->progress = ~((ArcadeCarTransition *)&g_arcade_car_selection_rect_transition)->duration;
            state->mode = 0;
            state->wait = GT2_FADE_FRAMES;
            break;
        case -2:
            break;
        default:
            play_menu_sfx(1);
            state->refresh = 0;
            arcade_hide_car_info(&g_arcade_car_info_display);
            arcade_init_choice_menu(&g_arcade_primary_choice_menu, &g_arcade_primary_choice_config);
            ((short *)&g_arcade_primary_choice_menu)[0] = 176;
            ((short *)&g_arcade_primary_choice_menu)[1] = 420;
            arcade_open_choice_menu(&g_arcade_primary_choice_menu);
            state->mode = 2;
            break;
        }
        break;
    case 2:
        handleMenuListInput(&g_arcade_menu_choice, 0);
        arcade_selection_update(&g_arcade_car_selection_state, 0);
        action = arcade_update_choice_menu(&g_arcade_primary_choice_menu, input);
        switch (action) {
        case -3:
            play_menu_sfx(5);
            break;
        case -2:
            break;
        case -1:
            play_menu_sfx(2);
            arcade_close_choice_menu(&g_arcade_primary_choice_menu);
            arcade_switch_car_info_slot(&g_arcade_car_info_display);
            state->refresh = 1;
            state->mode = 1;
            state->wait = 0;
            break;
        default:
            if (ctx->sel[0]->ready) {
                play_menu_sfx(3);
                arcade_selection_begin_fade_out(&g_arcade_car_selection_state);
                ((ArcadeCarTransition *)&g_arcade_car_selection_rect_transition)->progress = ~((ArcadeCarTransition *)&g_arcade_car_selection_rect_transition)->duration;
                arcade_close_choice_menu(&g_arcade_primary_choice_menu);
                result = 1;
                arcade_push_stack_entry((struct ArcadeStack *)ctx, (int)g_arcade_course_selection_entry);
                arcade_reset_image_pair(&ctx->preview[0]);
                state->timer = -1;
                g_arcade_race_menu_snapshot.flags = g_arcade_primary_choice_option_values[action];
            } else {
                play_menu_sfx(0);
            }
            break;
        }
        break;
    }
    return result;
}

void arcade_draw_single_player_car_selection(unsigned int menuAddress, unsigned int layerAddress)
{
    ArcadeClipRect rect;
    unsigned int frame;
    unsigned int page;
    unsigned int font;
    unsigned int listLayer;

    frame = *(unsigned int *)(void *)(8 + layerAddress);
    page = *(unsigned int *)(void *)(menuAddress + 456);
    font = *(unsigned int *)(void *)(menuAddress + 452);
    listLayer = frame + 8;
    draw_ui_list(&g_arcade_menu_choice, (unsigned long *)listLayer);
    arcade_selection_draw(&g_arcade_car_selection_state, listLayer);
    menu_draw_centered_transition_rect(&g_arcade_car_selection_rect_transition, listLayer);
    arcade_draw_choice_menu(&g_arcade_primary_choice_menu, frame, font);
    if (*(void **)(void *)(page + 20) == 0) {
        arcade_render_car_preview(*(unsigned int *)(void *)(menuAddress + 552), menuAddress + 188, menuAddress + 204, &g_arcade_car_preview_state);
    }
    rect.x = 48;
    rect.y = 180;
    rect.w = 256;
    rect.h = 200;
    ot_layer_set_clip(menuAddress + 188, &rect);
    ot_layer_set_clip(menuAddress + 204, &rect);
}

static void arcade_reset_two_player_car_preview(ArcadeCarPreviewState *preview)
{
    preview->field_0xd4 = 1;
    preview->field_0xac = 94;
    preview->phase = 0x1500;
    preview->position = 0xb0000;
    preview->field_0xc4 = 210;
    preview->field_0xc6 = 144;
    preview->field_0xc8 = -105;
    preview->field_0xca = 105;
    preview->field_0xcc = 67;
    preview->field_0xce = -17;
    preview->field_0xd0 = 400;
    preview->field_0xd5 = 0;
    preview->field_0xd8 = 0x404040;
    preview->field_0xb0 = 0;
    preview->field_0xb4 = 0;
    preview->field_0xb8 = 0;
    preview->field_0xbc = 0;
    preview->field_0xa4 = 0;
    preview->field_0xa0 = 0;
    preview->field_0xc0 = 0;
    preview->field_0xc2 = 0;
    preview->field_0xd2 = 0x7fff;
    preview->field_0x0 = 0;
}

static void arcade_draw_player_car_selection_item(unsigned int address, int selected, int side, int kind, int *layout)
{
    ArcadeCarDrawItem *item = (void *)address;
    struct PanelImage *image;
    short *pos = (short *)layout;
    int index = item->index;
    char *menu = item->menu;
    void *part = menu + (572 + side * 44);
    int style = *(int *)(menu + 452);
    void *draw = item->draw;
    int x = item->x, y = item->y, shade = item->shade;
    int active = index == selected;
    short *point, *second;
    int special, px, py;
    if (selected < 0) active = 1;
    point = (short *)g_arcade_pair_primary_choice_menus[side];
    px = pos[8]; py = pos[9];
    point[0] = px;
    point[1] = py;
    arcade_draw_choice_menu(point, draw, style);
    second = (short *)g_arcade_pair_secondary_choice_menus[side];
    px = pos[8]; py = pos[9];
    second[0] = px;
    second[1] = py;
    arcade_draw_choice_menu(second, draw, style);
    arcade_draw_car_info_element(g_arcade_pair_car_info_displays[side], draw, x + pos[0], pos[1], style, active, 0);
    arcade_draw_car_info_element(g_arcade_pair_car_info_displays[side], draw, x + pos[2], pos[3], style, active, 2);
    arcade_draw_car_info_element(g_arcade_pair_car_info_displays[side], draw, x + pos[6], pos[7], style, active, 3);
    if (selected >= 0) {
        if (kind >= 6) goto standard;
        if (kind >= 4) {
            arcade_draw_pair_image(part, draw, g_arcade_race_menu_snapshot.ids[side], x, y, shade, 0, 64);
        } else {
        standard:
            special = !crt_strcmp(gArcadeCarCode_bmmgn, arcade_get_car_code(kind, index));
            if (!crt_strcmp(gArcadeCarCode_brmcn, arcade_get_car_code(kind, index))) special = 1;
            if (!special) {
                image = (g_arcade_menu_icon_images + 18) + arcade_get_car_icon_index(kind, index);
                arcade_draw_scaled_image(draw, image, x, y - (image->height >> 2) - 2, shade, 64);
            }
            arcade_draw_pair_image(part, draw, encode_five_character_code(arcade_get_car_code(kind, index)), x, y, shade, special, 64);
        }
    }
}

static void arcade_draw_left_car_selection_item(unsigned int item, unsigned int selected)
{
    unsigned int kind;

    kind = (unsigned int)(int)*(char *)&g_arcade_left_player_selection_index;
    arcade_draw_player_car_selection_item(item, selected, 0, kind, &g_arcade_player_one_car_selection_layout);
}

static void arcade_draw_right_car_selection_item(unsigned int item, unsigned int selected)
{
    unsigned int kind;

    kind = (unsigned int)(int)*(char *)&g_arcade_right_player_selection_index;
    arcade_draw_player_car_selection_item(item, selected, 1, kind, &g_arcade_player_two_car_selection_layout);
}

static int arcade_handle_left_slot0_car_list_item(int action, void *row, int index)
{
    short *table = g_arcade_pair_saved_car_index_maps;
    short *slot = table + index;
    unsigned char *entries = (unsigned char *)&g_arcade_slot0_car_summary_table;
    int id = *slot;
    int offset = id * 10 + 8;
    unsigned char *base = &g_race_block_base;
    unsigned char *entry = entries + offset;

    return arcade_handle_saved_car_list_row(action, row, index, (unsigned int)(base + 0x3c74), (unsigned int)entry, id);
}

static int arcade_handle_left_slot1_car_list_item(int action, void *row, int index)
{
    short *table = g_arcade_pair_saved_car_index_maps;
    short *slot = table + index;
    unsigned char *entries = (unsigned char *)&g_arcade_slot1_car_summary_table;
    int id = *slot;
    int offset = id * 10 + 8;
    unsigned char *base = &g_race_block_base;
    unsigned char *entry = entries + offset;

    return arcade_handle_saved_car_list_row(action, row, index, (unsigned int)(base + 0x7c9c), (unsigned int)entry, id);
}

static int arcade_handle_right_slot0_car_list_item(int action, void *row, int index)
{
    short *table = g_arcade_pair_saved_car_index_maps;
    short *slot = table + index;
    unsigned char *entries = (unsigned char *)&g_arcade_slot0_car_summary_table;
    int id = slot[100];
    int offset = id * 10 + 8;
    unsigned char *base = &g_race_block_base;
    unsigned char *entry = entries + offset;

    return arcade_handle_saved_car_list_row(action, row, index, (unsigned int)(base + 0x3c74), (unsigned int)entry, id);
}

static int arcade_handle_right_slot1_car_list_item(int action, void *row, int index)
{
    short *table = g_arcade_pair_saved_car_index_maps;
    short *slot = table + index;
    unsigned char *entries = (unsigned char *)&g_arcade_slot1_car_summary_table;
    int id = slot[100];
    int offset = id * 10 + 8;
    unsigned char *base = &g_race_block_base;
    unsigned char *entry = entries + offset;

    return arcade_handle_saved_car_list_row(action, row, index, (unsigned int)(base + 0x7c9c), (unsigned int)entry, id);
}

/* Initializes split-screen two-player car selection menus, independent left/right
 * preview loaders, image-pair caches, and resume delays from the menu snapshot. */
void arcade_init_two_player_car_selection(char *state, int resume)
{
    struct Callback { int pad[2]; void (*fn)(unsigned int, unsigned int); char *state; };
    struct Widget { char pad[12]; short flags; char gap[18]; char *text; char rest[8]; };
    enum { playerMenuDelay = GT2_MENU_DELAY_FRAMES, resumeDelay = GT2_MENU_RESUME_FRAMES };
    enum { textOffset = GT2_ARCADE_CHOICE_TEXT_OFFSET };
    short *out;
    int slot, index, id, i;
    int *p, *timer;
    p = *(int **)(state + 456);

    timer = p;
    if (resume) {
        p[6] = playerMenuDelay;
        p[7] = resumeDelay;
        arcade_reset_image_pair(state + 572);
        slot = g_arcade_race_menu_snapshot.pages[0];
        if (slot < 0) {
            int value;
            index = g_arcade_pair_player_states[0].kind;
            id = g_arcade_left_car_selection_index;
            g_arcade_pair_player_states[0].mode = 7;
            value = arcade_get_car_image_index(index, id);
            arcade_request_pair_image(state + 572, value, encode_five_character_code(arcade_get_car_code(index, id)));
        } else {
            ArcadeGarageSave *save = (ArcadeGarageSave *)&g_race_block_base;
            ArcadeGaragePage *data = &save->slots[slot];
            id = g_arcade_race_menu_snapshot.slots[0];
            g_arcade_pair_player_states[0].mode = 3;
            arcade_request_pair_image(state + 572, -1, ((ArcadeGarageCar *)(id * sizeof(ArcadeGarageCar) + (char *)data + 4))->car_id);
        }
        arcade_reset_image_pair(state + 616);
        slot = g_arcade_race_menu_snapshot.pages[1];
        if (slot < 0) {
            int value;
            index = g_arcade_pair_player_states[1].kind;
            id = g_arcade_right_car_selection_index;
            g_arcade_pair_player_states[1].mode = 7;
            value = arcade_get_car_image_index(index, id);
            arcade_request_pair_image(state + 616, value, encode_five_character_code(arcade_get_car_code(index, id)));
        } else {
            ArcadeGarageSave *save = (ArcadeGarageSave *)&g_race_block_base;
            ArcadeGaragePage *data = &save->slots[slot];
            id = g_arcade_race_menu_snapshot.slots[1];
            g_arcade_pair_player_states[1].mode = 3;
            arcade_request_pair_image(state + 616, -1, ((ArcadeGarageCar *)(id * sizeof(ArcadeGarageCar) + (char *)data + 4))->car_id);
        }
        arcade_start_caption(g_arcade_pair_player_captions, -1);
        arcade_start_caption(g_arcade_pair_player_captions + 44, -1);
        arcade_start_layer_element((unsigned int)g_arcade_pair_label_elements);
        arcade_start_layer_element((unsigned int)(g_arcade_pair_label_elements + 28));
        arcade_start_caption(g_arcade_pair_class_captions, -1);
        arcade_start_caption(g_arcade_pair_class_captions + 44, -1);
        g_arcade_two_player_car_selection_transition_progress = 0;
        return;
    }
    timer[5] = playerMenuDelay;
    timer[6] = playerMenuDelay;
    timer[7] = -1;
    g_arcade_pair_player_states[0].mode = 0;
    g_arcade_pair_player_states[1].mode = 0;
    g_arcade_pair_player_states[0].kind = 0;
    g_arcade_pair_player_states[1].kind = 0;
    g_arcade_pair_player_states[0].refresh = 0;
    g_arcade_pair_player_states[1].refresh = 0;
    g_arcade_pair_player_states[0].timer = playerMenuDelay;
    g_arcade_pair_player_states[1].timer = playerMenuDelay;
    arcade_set_short_timer_preset(*(void **)(state + 552));
    g_arcade_two_player_car_selection_transition_progress = 0;
    arcade_init_player_choice_panel(g_arcade_pair_player_captions, &g_arcade_menu_panel_style_1);
    ((struct Widget *)g_arcade_pair_player_captions)[0].text = g_arcade_player_choice_labels;
    arcade_init_player_choice_panel(g_arcade_pair_player_captions + 44, &g_arcade_menu_panel_style_1);
    ((struct Widget *)g_arcade_pair_player_captions)[1].text = g_arcade_player_choice_labels + 12;
    ((struct Widget *)g_arcade_pair_player_captions)[1].flags |= 256;
    arcade_init_layer_element(g_arcade_pair_label_elements, &g_arcade_menu_label_style_1);
    arcade_init_layer_element(g_arcade_pair_label_elements + 28, &g_arcade_menu_label_style_2);
    arcade_init_player_choice_panel(g_arcade_pair_class_captions, &g_arcade_menu_panel_style_2);
    ((struct Widget *)g_arcade_pair_class_captions)[0].text = g_arcade_player_choice_labels - textOffset;
    arcade_init_player_choice_panel(g_arcade_pair_class_captions + 44, &g_arcade_menu_panel_style_2);
    ((struct Widget *)g_arcade_pair_class_captions)[1].text = g_arcade_player_choice_labels - textOffset;
    if (*(short *)&g_arcade_selected_entry_mode == 4) {
        g_arcade_menu_layouts[0].items = g_arcade_menu_items_4;
        g_arcade_menu_layouts[1].items = g_arcade_menu_items_8;
        g_arcade_menu_layouts[0].count = 3;
        g_arcade_menu_layouts[1].count = 3;
        g_arcade_menu_items_4[1].flags &= 127;
        g_arcade_menu_items_8[1].flags &= 127;
        if (!((ArcadeGarageSave *)&g_race_block_base)->slots[0].count) {
            g_arcade_menu_items_4[1].flags |= 128;
            g_arcade_menu_items_8[1].flags |= 128;
        }
        g_arcade_menu_items_4[2].flags &= 127;
        g_arcade_menu_items_8[2].flags &= 127;
        if (!((ArcadeGarageSave *)&g_race_block_base)->slots[1].count) {
            g_arcade_menu_items_4[2].flags |= 128;
            g_arcade_menu_items_8[2].flags |= 128;
        }
    } else {
        if (arcade_has_flagged_primary_entry()) {
            g_arcade_menu_layouts[0].count = 6;
            g_arcade_menu_layouts[0].items = g_arcade_menu_items_1;
            g_arcade_menu_layouts[1].count = 6;
            g_arcade_menu_layouts[1].items = g_arcade_menu_items_5;
        } else {
            g_arcade_menu_layouts[0].count = 5;
            g_arcade_menu_layouts[0].items = g_arcade_menu_items_2;
            g_arcade_menu_layouts[1].count = 5;
            g_arcade_menu_layouts[1].items = g_arcade_menu_items_6;
        }
        g_arcade_menu_items_3[0].flags &= 127;
        g_arcade_menu_items_7[0].flags &= 127;
        if (!((ArcadeGarageSave *)&g_race_block_base)->slots[0].count) {
            g_arcade_menu_items_3[0].flags |= 128;
            g_arcade_menu_items_7[0].flags |= 128;
        }
        g_arcade_menu_items_3[1].flags &= 127;
        g_arcade_menu_items_7[1].flags &= 127;
        if (!((ArcadeGarageSave *)&g_race_block_base)->slots[1].count) {
            g_arcade_menu_items_3[1].flags |= 128;
            g_arcade_menu_items_7[1].flags |= 128;
        }
    }
    arcade_init_menu_list(g_arcade_menu_layouts);
    arcade_init_menu_list(g_arcade_menu_layouts + 1);
    ((struct Callback *)&g_arcade_menu_dialog_1)->fn = arcade_draw_left_car_selection_item;
    ((struct Callback *)&g_arcade_menu_dialog_1)->state = state;
    arcade_selection_init(g_arcade_pair_car_selections, &g_arcade_menu_dialog_1, 0);
    ((struct Callback *)&g_arcade_menu_dialog_2)->fn = arcade_draw_right_car_selection_item;
    ((struct Callback *)&g_arcade_menu_dialog_2)->state = state;
    arcade_selection_init(g_arcade_pair_car_selections + 44, &g_arcade_menu_dialog_2, 0);
    arcade_cancel_car_load(*(void **)(state + 552), state);
    arcade_cancel_car_load(*(void **)(state + 556), state);
    arcade_reset_two_player_car_preview((void *)g_arcade_pair_car_previews);
    arcade_reset_two_player_car_preview((void *)(g_arcade_pair_car_previews + 220));
    arcade_reset_image_pair(state + 572);
    arcade_reset_image_pair(state + 616);
    arcade_init_car_info_display((unsigned int)g_arcade_pair_car_info_displays[0]);
    arcade_init_car_info_display((unsigned int)g_arcade_pair_car_info_displays[1]);
    arcade_init_choice_menu(g_arcade_pair_primary_choice_menus[0], &g_arcade_primary_choice_config);
    arcade_init_choice_menu(g_arcade_pair_primary_choice_menus[1], &g_arcade_alt_primary_choice_config);
    arcade_init_choice_menu(g_arcade_pair_secondary_choice_menus[0], &g_arcade_secondary_choice_config);
    arcade_init_choice_menu(g_arcade_pair_secondary_choice_menus[1], &g_arcade_alt_secondary_choice_config);
    {
        int count = ((ArcadeGarageSave *)&g_race_block_base)->slots[0].count;
        g_arcade_menu_choices[0].selection = count;
    }
    initMenuList(g_arcade_menu_choices, arcade_handle_left_slot0_car_list_item, state);
    {
        int count = ((ArcadeGarageSave *)&g_race_block_base)->slots[1].count;
        g_arcade_menu_choices[1].selection = count;
    }
    initMenuList(g_arcade_menu_choices + 1, arcade_handle_left_slot1_car_list_item, state);
    {
        int count = ((ArcadeGarageSave *)&g_race_block_base)->slots[0].count;
        g_arcade_menu_choices[2].selection = count;
    }
    initMenuList(g_arcade_menu_choices + 2, arcade_handle_right_slot0_car_list_item, state);
    {
        int count = ((ArcadeGarageSave *)&g_race_block_base)->slots[1].count;
        g_arcade_menu_choices[3].selection = count;
    }
    initMenuList(g_arcade_menu_choices + 3, arcade_handle_right_slot1_car_list_item, state);
    i = 0;
    out = g_arcade_pair_saved_car_index_maps;
    for (; i < 100; i++, out++) {
        out[0] = i;
        out[100] = i;
    }
}

/* Runs one player slot state machine during two-player car selection across
 * class list, garage list, paint/transmission choice, and ready lock-in. */
static unsigned int arcade_update_player_car_selection(struct ArcadeMenuContext *ctx, unsigned int inputEnabled, int i, ArcadePlayerChoice *player)
{
    struct Widget { int pad[5], label, gap[2], text, rest[2]; };
    struct Menu { short pad[5], index, count, gap, active, rest[11]; char *items; };
    enum { slotDelay = GT2_HUD_ROW_HEIGHT, menuDelay = GT2_FADE_FRAMES, previewDelay = GT2_THIRD_SECOND_FRAMES };
    short buf[8];
    int first, second;
    int result = 1;
    int *input = ctx->input[i];
    int *kindInput, *menuInput, *optionInput, *levelInput, *slot0Input, *slot1Input;
    void *preview = &ctx->preview[i];
    int kind, action, option, level, slot0, slot1;
    int keys, index, busy;

    busy = ctx->sel[i]->busy != 0;
    if (player->refresh & busy) {
        int id;
        void *font;
        switch (player->kind) {
        case 4:
        case 5:
        {
            short *spec = buf;
            arcade_extract_selection_specs(ctx->sel[i], spec);
            id = arcade_get_selection_id(ctx->sel[i]);
            font = ctx->font;
            arcade_set_car_info(g_arcade_pair_car_info_displays[i], id, 0,
                          g_arcade_saved_car_info_name, spec, -1, 0, font);
            break;
        }
        default:
        {
            char *names = g_arcade_car_info_names_by_kind[(int)player->kind];
            short *specs = g_arcade_car_specs_by_kind[(int)player->kind];
            int value = get_car_variant_values_and_codes(ctx->sel[i]->id, &first, &second);
            struct Menu *menu = (struct Menu *)(i * 44 + g_arcade_pair_car_selections);
            index = menu->index;
            id = arcade_get_selection_id(ctx->sel[i]);
            font = ctx->font;
            arcade_set_car_info(g_arcade_pair_car_info_displays[i], id, ctx->sel[i]->data,
                          names + index * 3, specs + index * 5, value, first, font);
            break;
        }
        }
        player->refresh = 0;
    }
    if (ctx->sel[i]->ready)
        arcade_advance_car_preview(g_arcade_pair_car_previews + i * 220, (int)ctx->input[i], (int)ctx->ot);
    arcade_update_car_info_display(g_arcade_pair_car_info_displays[i]);

    kindInput = menuInput = optionInput = levelInput = slot0Input = slot1Input = 0;
    keys = input[1];
    if (!inputEnabled) {
        input = 0;
        keys = 0;
    }
    switch (player->mode) {
    case 0:
        kindInput = input;
        break;
    case 2:
    case 5:
        menuInput = input;
        break;
    case 3:
    case 6:
        optionInput = input;
        break;
    case 7:
        levelInput = input;
        break;
    case 1:
        switch (g_arcade_race_menu_snapshot.pages[i]) {
        case 0:
            slot0Input = input;
            break;
        case 1:
            slot1Input = input;
            break;
        }
        break;
    }
    kind = (int)arcade_update_menu_list(g_arcade_menu_layouts + i, kindInput);
    action = arcade_selection_update(i * 44 + g_arcade_pair_car_selections, menuInput);
    option = arcade_update_choice_menu(g_arcade_pair_primary_choice_menus[i], optionInput);
    level = arcade_update_choice_menu(g_arcade_pair_secondary_choice_menus[i], levelInput);
    slot0 = handleMenuListInput(((char (*)[2][52])g_arcade_menu_choices)[i][0], slot0Input);
    slot1 = handleMenuListInput(((char (*)[2][52])g_arcade_menu_choices)[i][1], slot1Input);
    switch (player->mode) {
    case 0:
        if (player->timer > 0 && --player->timer == 0)
            arcade_open_menu_list(g_arcade_menu_layouts + i);
        switch (kind) {
        case -4:
            play_menu_sfx(0);
            break;
        case -3:
            play_menu_sfx(6);
            break;
        case -2:
            break;
        case -1:
            arcade_close_menu_list(g_arcade_menu_layouts + i);
            result = 0;
            break;
        case 4:
        case 5:
            play_menu_sfx(1);
            player->kind = kind;
            arcade_close_menu_list(g_arcade_menu_layouts + i);
            player->timer = slotDelay;
            player->mode = 1;
            g_arcade_race_menu_snapshot.pages[i] = kind - 4;
            break;
        default:
            play_menu_sfx(1);
            player->kind = kind;
            index = arcade_get_initial_car_index(kind);
            arcade_close_menu_list(g_arcade_menu_layouts + i);
            {
                int label = g_arcade_class_caption_labels[kind];
                struct Widget *widget = (struct Widget *)(i * 44 + g_arcade_pair_class_captions);
                widget->label = label;
            }
            ((struct Widget *)(i * 44 + g_arcade_pair_class_captions))->text = (int)g_arcade_menu_strings_1[kind];
            arcade_start_caption(i * 44 + g_arcade_pair_class_captions, -1);
            {
                int count = gArcadeCarCountsByMode[kind];
                ((struct Menu *)(i * 44 + g_arcade_pair_car_selections))->active = 1;
                ((struct Menu *)(i * 44 + g_arcade_pair_car_selections))->index = index;
                ((struct Menu *)(i * 44 + g_arcade_pair_car_selections))->count = count;
            }
            ((struct Menu *)(i * 44 + g_arcade_pair_car_selections))->items = g_arcade_car_menu_items_by_kind[kind];
            arcade_reset_image_pair(preview);
            arcade_request_pair_image(preview, arcade_get_car_image_index(player->kind, index), encode_five_character_code(arcade_get_car_code(player->kind, index)));
            arcade_set_selection_from_name(ctx->sel[i], ctx, (const char *)arcade_get_car_code(player->kind, index), 0);
            arcade_reset_two_player_car_preview((void *)(g_arcade_pair_car_previews + i * 220));
            player->mode = 5;
            player->timer = menuDelay;
            g_arcade_race_menu_snapshot.pages[i] = -1;
            break;
        }
        break;
    case 1:
    {
        int slot = g_arcade_race_menu_snapshot.pages[i];
        int selection;
        if (player->timer > 0 && --player->timer == 0)
            startMenuListOpen(((char (*)[2][52])g_arcade_menu_choices)[i][slot]);
        selection = slot ? slot1 : slot0;
        switch (selection) {
        case -4:
            play_menu_sfx(0);
            break;
        case -3:
            play_menu_sfx(6);
            break;
        case -2:
            break;
        case -1:
            play_menu_sfx(2);
            startMenuListClose(((char (*)[2][52])g_arcade_menu_choices)[i][slot]);
            player->mode = 0;
            player->timer = menuDelay;
            break;
        default:
        {
            int entry = (g_arcade_pair_saved_car_index_maps + selection)[i * 100];
            ArcadeGarageCar *record;
            ArcadeGaragePage *data;
            ArcadeSummaryTable *table;
            struct Widget *widget;
            unsigned char *save;
            play_menu_sfx(1);
            startMenuListClose(((char (*)[2][52])g_arcade_menu_choices)[i][slot]);
            table = (ArcadeSummaryTable *)&g_arcade_slot0_car_summary_table + slot;
            index = ((char *)table + entry * 10)[10];
            widget = (struct Widget *)(i * 44 + g_arcade_pair_class_captions);
            widget->label = g_arcade_class_caption_labels[index];
            widget->text = (int)g_arcade_menu_strings_1[index];
            arcade_start_caption(i * 44 + g_arcade_pair_class_captions, -1);
            ((struct Menu *)(i * 44 + g_arcade_pair_car_selections))->count = 1;
            ((struct Menu *)(i * 44 + g_arcade_pair_car_selections))->active = 1;
            save = &g_race_block_base;
            ((struct Menu *)(i * 44 + g_arcade_pair_car_selections))->index = 0;
            ((struct Menu *)(i * 44 + g_arcade_pair_car_selections))->items = 0;
            data = &((ArcadeGarageSave *)save)->slots[slot];
            record = &data->cars[entry];
            arcade_request_pair_image(preview, -1, record->car_id);
            arcade_set_selection_from_group_entry(ctx->sel[i], ctx, slot, entry);
            arcade_reset_two_player_car_preview((void *)(g_arcade_pair_car_previews + i * 220));
            player->mode = 2;
            player->timer = previewDelay;
            g_arcade_race_menu_snapshot.slots[i] = entry;
            g_arcade_race_menu_snapshot.ids[i] = record->car_id;
            {
                int color = ctx->sel[i]->index;
                g_arcade_race_menu_snapshot.colors[i] = color;
            }
            break;
        }
        }
        break;
    }
    case 2:
        if (player->timer > 0 && --player->timer == 0) {
            arcade_selection_begin_fade_in(i * 44 + g_arcade_pair_car_selections);
            arcade_switch_car_info_slot(g_arcade_pair_car_info_displays[i]);
            player->refresh = 1;
        }
        {
            struct Menu *menu = (struct Menu *)(i * 44 + g_arcade_pair_car_selections);
            index = menu->index;
        }
        switch (action) {
        case -3:
            play_menu_sfx(7);
            break;
        case -2:
            break;
        case -1:
            play_menu_sfx(2);
            arcade_hide_caption(i * 44 + g_arcade_pair_class_captions);
            arcade_selection_begin_fade_out(i * 44 + g_arcade_pair_car_selections);
            arcade_hide_car_info(g_arcade_pair_car_info_displays[i]);
            arcade_cancel_car_load(ctx->sel[i], ctx);
            player->mode = 1;
            player->timer = menuDelay;
            break;
        default:
            play_menu_sfx(1);
            arcade_init_choice_menu(g_arcade_pair_primary_choice_menus[i], g_arcade_primary_choice_configs[i]);
            arcade_open_choice_menu(g_arcade_pair_primary_choice_menus[i]);
            player->refresh = 0;
            arcade_hide_car_info(g_arcade_pair_car_info_displays[i]);
            player->mode = 3;
            break;
        }
        break;
    case 3:
        switch (option) {
        case -3:
            play_menu_sfx(5);
            break;
        case -2:
            break;
        case -1:
            play_menu_sfx(2);
            arcade_switch_car_info_slot(g_arcade_pair_car_info_displays[i]);
            player->refresh = 1;
            arcade_close_choice_menu(g_arcade_pair_primary_choice_menus[i]);
            player->mode = 2;
            player->timer = 0;
            break;
        default:
            if (ctx->sel[i]->ready) {
                play_menu_sfx(1);
                arcade_close_choice_menu(g_arcade_pair_primary_choice_menus[i]);
                g_arcade_race_menu_snapshot.carFlags[i] = g_arcade_primary_choice_option_values[option];
                player->mode = 4;
            } else {
                play_menu_sfx(0);
            }
            break;
        }
        break;
    case 4:
        if (keys & 0x500) {
            play_menu_sfx(2);
            arcade_open_choice_menu(g_arcade_pair_primary_choice_menus[i]);
            player->mode = 3;
        }
        break;
    case 5:
        if (player->timer > 0) {
            --player->timer;
            if (player->timer == 0) {
                arcade_selection_begin_fade_in(i * 44 + g_arcade_pair_car_selections);
                arcade_switch_car_info_slot(g_arcade_pair_car_info_displays[i]);
                player->refresh = 1;
            }
        }
        if (!player->timer) {
            int *pad = ctx->input[i];
            keys = pad[1] | pad[3];
            if (!inputEnabled)
                keys = 0;
            if (keys & 1)
                arcade_step_selection(ctx->sel[i], -1);
            if (keys & 2)
                arcade_step_selection(ctx->sel[i], 1);
            if (keys & 3)
                play_menu_sfx(5);
            arcade_set_car_info_selection(g_arcade_pair_car_info_displays[i], ctx->sel[i]->index);
        }
        {
            struct Menu *menu = (struct Menu *)(i * 44 + g_arcade_pair_car_selections);
            index = menu->index;
        }
        switch (action) {
        case -3:
            play_menu_sfx(7);
            player->current = index;
            arcade_request_pair_image(preview, arcade_get_car_image_index(player->kind, index), encode_five_character_code(arcade_get_car_code(player->kind, index)));
            arcade_set_selection_from_name(ctx->sel[i], ctx, (const char *)arcade_get_car_code(player->kind, index), index);
            arcade_reset_two_player_car_preview((void *)(g_arcade_pair_car_previews + i * 220));
            arcade_switch_car_info_slot(g_arcade_pair_car_info_displays[i]);
            player->refresh = 1;
            break;
        case -2:
            break;
        case -1:
            play_menu_sfx(2);
            arcade_hide_caption(i * 44 + g_arcade_pair_class_captions);
            arcade_selection_begin_fade_out(i * 44 + g_arcade_pair_car_selections);
            arcade_hide_car_info(g_arcade_pair_car_info_displays[i]);
            arcade_cancel_car_load(ctx->sel[i], ctx);
            player->mode = 0;
            player->timer = menuDelay;
            break;
        default:
            play_menu_sfx(1);
            arcade_init_choice_menu(g_arcade_pair_primary_choice_menus[i], g_arcade_primary_choice_configs[i]);
            arcade_open_choice_menu(g_arcade_pair_primary_choice_menus[i]);
            player->refresh = 0;
            arcade_hide_car_info(g_arcade_pair_car_info_displays[i]);
            g_arcade_race_menu_snapshot.ids[i] = encode_five_character_code(arcade_get_car_code(player->kind, index));
            {
                int color = ctx->sel[i]->index;
                g_arcade_race_menu_snapshot.colors[i] = color;
            }
            player->mode = 6;
            break;
        }
        break;
    case 6:
        switch (option) {
        case -3:
            play_menu_sfx(5);
            break;
        case -2:
            break;
        case -1:
            play_menu_sfx(2);
            arcade_switch_car_info_slot(g_arcade_pair_car_info_displays[i]);
            player->refresh = 1;
            arcade_close_choice_menu(g_arcade_pair_primary_choice_menus[i]);
            player->mode = 5;
            player->timer = 0;
            break;
        default:
            play_menu_sfx(1);
            arcade_close_choice_menu(g_arcade_pair_primary_choice_menus[i]);
            arcade_init_choice_menu(g_arcade_pair_secondary_choice_menus[i], g_arcade_secondary_choice_configs[i]);
            arcade_open_choice_menu(g_arcade_pair_secondary_choice_menus[i]);
            g_arcade_race_menu_snapshot.carFlags[i] = g_arcade_primary_choice_option_values[option];
            player->mode = 7;
            break;
        }
        break;
    case 7:
        switch (level) {
        case -3:
            play_menu_sfx(6);
            break;
        case -2:
            break;
        case -1:
            play_menu_sfx(2);
            arcade_open_choice_menu(g_arcade_pair_primary_choice_menus[i]);
            arcade_close_choice_menu(g_arcade_pair_secondary_choice_menus[i]);
            player->mode = 6;
            break;
        default:
            if (ctx->sel[i]->ready) {
                play_menu_sfx(1);
                arcade_close_choice_menu(g_arcade_pair_secondary_choice_menus[i]);
                g_arcade_race_menu_snapshot.channels[i] = g_arcade_primary_choice_option_values[level];
                player->mode = 8;
            } else {
                play_menu_sfx(0);
            }
            break;
        }
        break;
    case 8:
        if (keys & 0x500) {
            play_menu_sfx(2);
            arcade_open_choice_menu(g_arcade_pair_secondary_choice_menus[i]);
            player->mode = 7;
        }
        break;
    }
    return result;
}

static void arcade_close_player_car_selection(int i, ArcadePlayerChoice *state)
{
    switch (state->mode) {
    case 0:
        if (!state->timer)
            arcade_close_menu_list(g_arcade_menu_layouts + i);
        break;
    case 1:
        if (!state->timer)
            startMenuListClose(((char (*)[2][52])g_arcade_menu_choices)[i][g_arcade_race_menu_snapshot.pages[i]]);
        break;
    case 2:
    case 5:
        arcade_hide_caption(g_arcade_pair_class_captions + i * 44);
        if (!state->timer) {
            arcade_selection_begin_fade_out(g_arcade_pair_car_selections + i * 44);
            arcade_hide_car_info(g_arcade_pair_car_info_displays[i]);
        }
        break;
    case 3:
    case 6:
        arcade_hide_caption(g_arcade_pair_class_captions + i * 44);
        arcade_selection_begin_fade_out(g_arcade_pair_car_selections + i * 44);
        arcade_close_choice_menu(g_arcade_pair_primary_choice_menus[i]);
        break;
    case 7:
        arcade_hide_caption(g_arcade_pair_class_captions + i * 44);
        arcade_selection_begin_fade_out(g_arcade_pair_car_selections + i * 44);
        arcade_close_choice_menu(g_arcade_pair_secondary_choice_menus[i]);
        break;
    case 4:
    case 8:
        arcade_hide_caption(g_arcade_pair_class_captions + i * 44);
        arcade_selection_begin_fade_out(g_arcade_pair_car_selections + i * 44);
        break;
    }
}

unsigned int arcade_update_two_player_car_selection(unsigned int menuAddress, unsigned int inputEnabled)
{
    struct Timers { int pad[5]; int start, delay, prompt; };
    struct Timers *p = *(struct Timers **)(menuAddress + 456);
    int a, b, result;
    ArcadePlayerChoice *left, *right;

    menu_advance_rect_transition(&g_arcade_two_player_car_selection_transition);
    result = 0;
    if (p->delay > 0)
        --p->delay;
    if (p->start > 0 && --p->start == 0) {
        arcade_start_caption(g_arcade_pair_player_captions, -1);
        arcade_start_caption(g_arcade_pair_player_captions + 44, -1);
        arcade_start_layer_element((unsigned int)g_arcade_pair_label_elements);
        arcade_start_layer_element((unsigned int)(g_arcade_pair_label_elements + 28));
    }
    if (p->prompt > 0 && --p->prompt == 0) {
        if (g_arcade_pair_player_states[0].mode == 7)
            arcade_open_choice_menu(g_arcade_pair_secondary_choice_menus[0]);
        else
            arcade_open_choice_menu(g_arcade_pair_primary_choice_menus[0]);
        if (g_arcade_pair_player_states[1].mode == 7)
            arcade_open_choice_menu(g_arcade_pair_secondary_choice_menus[1]);
        else
            arcade_open_choice_menu(g_arcade_pair_primary_choice_menus[1]);
        arcade_selection_begin_fade_in(g_arcade_pair_car_selections);
        arcade_selection_begin_fade_in(g_arcade_pair_car_selections + 44);
    }
    arcade_update_caption(g_arcade_pair_player_captions);
    arcade_update_caption(g_arcade_pair_player_captions + 44);
    arcade_update_layer_element((unsigned int)g_arcade_pair_label_elements);
    arcade_update_layer_element((unsigned int)(g_arcade_pair_label_elements + 28));
    arcade_update_caption(g_arcade_pair_class_captions);
    arcade_update_caption(g_arcade_pair_class_captions + 44);
    left = g_arcade_pair_player_states;
    right = left + 1;
    a = arcade_update_player_car_selection((struct ArcadeMenuContext *)menuAddress, inputEnabled, 0, left);
    b = arcade_update_player_car_selection((struct ArcadeMenuContext *)menuAddress, inputEnabled, 1, right);
    if (a & (b ^ 1))
        arcade_close_player_car_selection(0, left);
    if (b & (a ^ 1))
        arcade_close_player_car_selection(1, right);
    if ((a ^ 1) | (b ^ 1)) {
        play_menu_sfx(4);
        result = 2;
        arcade_hide_caption(g_arcade_pair_player_captions);
        arcade_hide_caption(g_arcade_pair_player_captions + 44);
        arcade_begin_layer_element_exit(g_arcade_pair_label_elements);
        arcade_begin_layer_element_exit(g_arcade_pair_label_elements + 28);
        ((ArcadeCarTransition *)&g_arcade_two_player_car_selection_transition)->progress = ~((ArcadeCarTransition *)&g_arcade_two_player_car_selection_transition)->duration;
        arcade_reset_image_pair((void *)(menuAddress + 572));
        arcade_reset_image_pair((void *)(menuAddress + 616));
        arcade_cancel_car_load(*(void **)(menuAddress + 552), (void *)menuAddress);
        arcade_cancel_car_load(*(void **)(menuAddress + 556), (void *)menuAddress);
        left->mode = 9;
        right->mode = 9;
    }
    a = (left->mode == 8) | (left->mode == 4);
    b = (right->mode == 8) | (right->mode == 4);
    if (a & b) {
        left->mode = 9;
        right->mode = 9;
        arcade_hide_caption(g_arcade_pair_player_captions);
        arcade_hide_caption(g_arcade_pair_player_captions + 44);
        arcade_begin_layer_element_exit(g_arcade_pair_label_elements);
        arcade_begin_layer_element_exit(g_arcade_pair_label_elements + 28);
        arcade_hide_caption(g_arcade_pair_class_captions);
        arcade_hide_caption(g_arcade_pair_class_captions + 44);
        ((ArcadeCarTransition *)&g_arcade_two_player_car_selection_transition)->progress = ~((ArcadeCarTransition *)&g_arcade_two_player_car_selection_transition)->duration;
        arcade_selection_begin_fade_out(g_arcade_pair_car_selections);
        result = 1;
        arcade_selection_begin_fade_out(g_arcade_pair_car_selections + 44);
        arcade_reset_image_pair((void *)(menuAddress + 572));
        arcade_reset_image_pair((void *)(menuAddress + 616));
        p->delay = -1;
        play_menu_sfx(3);
        arcade_push_stack_entry((struct ArcadeStack *)menuAddress, (int)g_arcade_course_selection_entry);
    }
    return result;
}

unsigned int arcade_draw_two_player_car_selection(char *state, char *ctx)
{
    struct Item { char listState[16]; short x, y; char rest[24]; };
    ArcadeClipRect clip;
    char *frame = *(char **)(ctx + 8);
    void *arg = *(void **)(state + 452);
    struct ArcadeCountdown *count = *(struct ArcadeCountdown **)(state + 456);
    char *layer = frame + 8;
    void *font;

    menu_draw_centered_transition_rect(&g_arcade_two_player_car_selection_transition, layer);
    arcade_draw_menu_list(g_arcade_menu_layouts, layer, arg);
    arcade_draw_menu_list(g_arcade_menu_layouts + 1, layer, arg);
    draw_ui_list(g_arcade_menu_choices, layer);
    draw_ui_list(g_arcade_menu_choices + 1, layer);
    draw_ui_list(g_arcade_menu_choices + 2, layer);
    draw_ui_list(g_arcade_menu_choices + 3, layer);
    arcade_selection_draw(g_arcade_pair_car_selections, layer);
    arcade_selection_draw(g_arcade_pair_car_selections + 44, layer);
    font = arg;
    if (!count->mode) {
        arg = 0;
        arcade_render_car_preview(*(int *)(state + 552), state + 188, arg, g_arcade_pair_car_previews);
        arcade_render_car_preview(*(int *)(state + 556), state + 204, arg, g_arcade_pair_car_previews + 220);
    }
    {
        struct Item *item = (struct Item *)g_arcade_pair_player_captions;
        item->x = 20;
        item->y = 108;
        arcade_draw_player_choice_panel(item, frame, font);
        ++item;
        item->x = 332;
        item->y = 456;
        arcade_draw_player_choice_panel(item, frame, font);
    }
    arcade_draw_layer_element(g_arcade_pair_label_elements, layer, 0, 88);
    arcade_draw_layer_element(g_arcade_pair_label_elements + 28, layer, 352, 436);
    gpu_alloc_draw_mode(layer, 544);
    {
        struct Item *item = (struct Item *)g_arcade_pair_class_captions;
        item->x = 156;
        item->y = 108;
        arcade_draw_player_choice_panel(item, frame, font);
        ++item;
        item->x = 196;
        item->y = 456;
        arcade_draw_player_choice_panel(item, frame, font);
    }
    clip.x = 138;
    clip.y = 94;
    clip.w = 210;
    clip.h = 144;
    ot_layer_set_clip(state + 188, &clip);
    clip.x = 4;
    clip.y = 302;
    clip.w = 210;
    clip.h = 144;
    return ot_layer_set_clip(state + 204, &clip);
}

char g_arcade_saved_car_info_name[] = { -1, -1, -1, 0 };
