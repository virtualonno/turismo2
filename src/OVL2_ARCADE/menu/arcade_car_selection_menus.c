/*
 * Arcade 1P and 2P car selection state machines, transmission/drift choice,
 * garage/preset switching, and 3D turntable car preview updates.
 */
#include "../arcade_hooks_internal.h"
#include "menu/menu_list_api.h"
#include "arcade/arcade_car_menu_api.h"

struct ArcadeDrawFrame {
    unsigned int header[2];
    char *layer;
};

struct ArcadeCarSelectPageState {
    int options[9];
    unsigned int preview_busy;
};

enum ArcadeCarInfoElementKind {
    ARCADE_CAR_INFO_PLAYER_CHOICE = 0,
    ARCADE_CAR_INFO_GRAPH = 1,
    ARCADE_CAR_INFO_RATINGS = 2,
    ARCADE_CAR_INFO_COLORS = 3,
    ARCADE_CAR_INFO_SPECS = 4
};

enum {
    ARCADE_CAR_MENU_MODE_SELECT_CAR = 0,
    ARCADE_CAR_MENU_MODE_SELECT_TRANSMISSION = 1,
    ARCADE_CAR_MENU_MODE_SELECT_DRIVE_OPTION = 2,
    ARCADE_PLAYER_MODE_SELECT_CAR = 0,
    ARCADE_PLAYER_MODE_SELECT_TRANSMISSION = 1,
    ARCADE_PLAYER_MODE_SELECT_DRIVE_OPTION = 2,
    ARCADE_PLAYER_MODE_SELECT_COLOR = 3,
    ARCADE_PLAYER_MODE_PREVIEW = 4,
    ARCADE_PLAYER_MODE_WAITING = 5,
    ARCADE_PLAYER_MODE_SELECT_OPTION = 6,
    ARCADE_PLAYER_MODE_READY = 7,
    ARCADE_PLAYER_MODE_CONFIRM = 8,
    ARCADE_PLAYER_MODE_COMPLETE = 9,
    ARCADE_MENU_ACTION_SELECTION_CHANGED = -3,
    ARCADE_MENU_ACTION_IDLE = -2,
    ARCADE_MENU_ACTION_CANCEL = -1,
    ARCADE_MENU_ACTION_FIRST_OPTION = 0,
    ARCADE_MENU_ACTION_SECOND_OPTION = 1,
    ARCADE_MENU_ACTION_THIRD_OPTION = 2,
    ARCADE_MENU_ACTION_FOURTH_OPTION = 3,
    ARCADE_MENU_ACTION_FIFTH_OPTION = 4,
    ARCADE_MENU_ACTION_SIXTH_OPTION = 5,
    ARCADE_MENU_ACTION_SEVENTH_OPTION = 6,
    ARCADE_MENU_ACTION_EIGHTH_OPTION = 7,
    ARCADE_MENU_ACTION_NINTH_OPTION = 8
};

static void arcade_init_car_preview_state(ArcadeCarPreviewState *preview)
{
    preview->ring = 1;
    preview->blend = 1;
    preview->angle = 94;
    preview->phase = 0x1500;
    preview->rect_w = 256;
    preview->rect_h = 240;
    preview->proj_left = -128;
    preview->proj_right = 128;
    preview->proj_top = 90;
    preview->proj_bottom = -50;
    preview->proj_near = 400;
    preview->color = 0xa2a2a2;
    preview->roll = 0;
    preview->target_x = 0;
    preview->target_y = 0;
    preview->target_z = 0;
    preview->pos_y = 0;
    preview->pos_x = 0;
    preview->position = 0x94ccc;
    preview->rect_x = 0;
    preview->rect_y = 0;
    preview->proj_far = 0x7fff;
    preview->flags = 0;
}

static void arcade_advance_car_preview(ArcadeCarPreviewState *state, int unused, int value)
{
    state->phase = (state->phase + 16) & 0x3fff;
    if (value > 64400)
        state->position += 0x8000;
}

static void arcade_draw_car_selection_item(ArcadeCarDrawItem *item, int selected)
{
    int mode = *(char *)&g_arcade_selected_car_class;
    int index = item->index;
    char *base = item->menu;
    ArcadePairState *font = (ArcadePairState *)(base + 572);
    int style = (int)((struct ArcadeMenuContext *)base)->font;
    unsigned long *ot = (unsigned long *)item->draw;
    int x = item->x;
    int y = item->y;
    int color = item->shade;
    struct PanelImage *sprite = (g_arcade_menu_icon_images + 18) + arcade_get_car_icon_index(mode, index);
    int active = index == selected;

    if (selected < 0)
        active = 1;
    arcade_draw_car_info_element(&g_arcade_car_info_display, ot, x, 420, style, active, ARCADE_CAR_INFO_PLAYER_CHOICE);
    arcade_draw_car_info_element(&g_arcade_car_info_display, ot, x + 88, 240, style, active, ARCADE_CAR_INFO_GRAPH);
    arcade_draw_car_info_element(&g_arcade_car_info_display, ot, x - 96, 404, style, active, ARCADE_CAR_INFO_RATINGS);
    arcade_draw_car_info_element(&g_arcade_car_info_display, ot, x - 132, 372, style, active, ARCADE_CAR_INFO_COLORS);
    arcade_draw_car_info_element(&g_arcade_car_info_display, ot, x + 160, 404, style, active, ARCADE_CAR_INFO_SPECS);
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
            prim->xy = w + (top << 16);
            prim->uv_clut = sprite->uv;
            prim->wh = *(unsigned int *)&sprite->width;
            gpu_alloc_draw_mode(ot, sprite->page);
        }
        arcade_draw_pair_image(font, ot, encode_five_character_code(arcade_get_car_code(mode, index)), x, y, color, special, -1);
    }
}

void arcade_init_car_selection_menu(unsigned int menuAddress, unsigned int resume)
{
    char *state = (char *)menuAddress;
    ArcadePairState *layer = (ArcadePairState *)(state + 572);
    ArcadePairState *savedLayer = layer;
    int *options = (int *)((struct ArcadeMenuContext *)state)->state;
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
        arcade_set_long_timer_preset(((struct ArcadeMenuContext *)state)->sel[0]);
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
        arcade_set_selection_from_name(((struct ArcadeMenuContext *)state)->sel[0], state, (const char *)arcade_get_car_code(kind, index), 0);
        arcade_init_car_preview_state((ArcadeCarPreviewState *)&g_arcade_car_preview_state);
        arcade_reset_image_pair(savedLayer);
        arcade_request_pair_image(savedLayer, arcade_get_car_image_index(kind, index), encode_five_character_code(arcade_get_car_code(kind, index)));
        arcade_init_car_info_display((unsigned int)&g_arcade_car_info_display);
        arcade_switch_car_info_slot(&g_arcade_car_info_display);
        savedOptions[8] = 1;
    }
}

/* Advances single-player arcade car selection: syncs async model/color loads,
 * updates car-info displays, and handles transmission-choice confirmation. */
unsigned int arcade_update_car_selection_menu(struct ArcadeMenuContext *ctx, unsigned int inputEnabled)
{
    int first, second;
    ArcadePairState *preview = &ctx->preview[0];
    int result = 0;
    int kind = g_arcade_race_menu_snapshot.column;
    struct ArcadeMenuState *state = ctx->state;
    KeyText *font = (KeyText *)ctx->font;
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
    case ARCADE_CAR_MENU_MODE_SELECT_CAR:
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
            arcade_init_car_preview_state((ArcadeCarPreviewState *)&g_arcade_car_preview_state);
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
            state->mode = ARCADE_CAR_MENU_MODE_SELECT_TRANSMISSION;
            value = encode_five_character_code(arcade_get_car_code(kind, index));
            g_arcade_race_menu_snapshot.id = value;
            g_arcade_race_menu_snapshot.garage_id = value;
            id = ctx->sel[0]->index;
            g_arcade_race_menu_snapshot.color = id;
            break;
        }
        break;
    case ARCADE_CAR_MENU_MODE_SELECT_TRANSMISSION:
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
            state->mode = ARCADE_CAR_MENU_MODE_SELECT_CAR;
            break;
        default:
            play_menu_sfx(1);
            arcade_init_choice_menu(&g_arcade_secondary_choice_menu, &g_arcade_secondary_choice_config);
            ((short *)&g_arcade_secondary_choice_menu)[0] = 176;
            ((short *)&g_arcade_secondary_choice_menu)[1] = 420;
            arcade_open_choice_menu(&g_arcade_secondary_choice_menu);
            arcade_close_choice_menu(&g_arcade_primary_choice_menu);
            state->mode = ARCADE_CAR_MENU_MODE_SELECT_DRIVE_OPTION;
            g_arcade_race_menu_snapshot.flags = g_arcade_primary_choice_option_values[action];
            break;
        }
        break;
    case ARCADE_CAR_MENU_MODE_SELECT_DRIVE_OPTION:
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
            state->mode = ARCADE_CAR_MENU_MODE_SELECT_TRANSMISSION;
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

void arcade_draw_car_selection_menu(unsigned int menuAddress, unsigned int layerAddress)
{
    ArcadeClipRect clip;
    unsigned int layer = (unsigned int)((struct ArcadeDrawFrame *)layerAddress)->layer;
    unsigned int state = (unsigned int)((struct ArcadeMenuContext *)menuAddress)->state;
    unsigned int value = (unsigned int)((struct ArcadeMenuContext *)menuAddress)->font;

    arcade_selection_draw(&g_arcade_car_selection_state, layer + 8);
    menu_draw_centered_transition_rect(&g_arcade_car_selection_rect_transition, layer + 8);
    arcade_draw_choice_menu(&g_arcade_primary_choice_menu, layer, value);
    arcade_draw_choice_menu(&g_arcade_secondary_choice_menu, layer, value);
    if (!((struct ArcadeCarSelectPageState *)state)->preview_busy)
        arcade_render_car_preview((unsigned int)((struct ArcadeMenuContext *)menuAddress)->sel[0], menuAddress + 188, menuAddress + 204, &g_arcade_car_preview_state);
    clip.x = 48;
    clip.y = 180;
    clip.w = 256;
    clip.h = 200;
    ot_layer_set_clip(menuAddress + 188, &clip);
    ot_layer_set_clip(menuAddress + 204, &clip);
}

static void arcade_draw_saved_car_list_row(unsigned long *draw, ArcadeGaragePage *list, int index, struct ArcadeCarSummary *spec, int x, int y, int level, int fade, KeyText *context, int active)
{
    ArcadeRowText *text = context;
    ArcadeGarageCar *entry;
    struct ArcadeColorBox box;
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
    power = GT2_PS_TO_DISPLAY_POWER(spec->x);
    crt_sprintf_gtos_alias(buf, g_arcade_car_power_format, power);
    width = measureTextWithFixedWidthDigits(text, buf, 1, 0) - 100;
    drawTextWithFixedWidthDigits(text, buf, x - width, baseline, 1, -3, 0);
    drawSpacedTextCentered(text, (char *)g_arcade_menu_const_strings[(signed char)spec->rank], x + 110, baseline, 1);
    sprite = (unsigned int *)ot_alloc_sprite(draw, brightness | brightness << 8 | brightness << 16);
    data = (unsigned short *)&g_arcade_car_list_row_strip.size;
    sprite[0] = (x - ((short)data[0] >> 1)) + ((y - ((short)data[1] >> 1)) << 16);
    sprite[1] = g_arcade_car_list_row_strip.uv;
    sprite[2] = g_arcade_car_list_row_strip.size;
    gpu_alloc_draw_mode(draw, g_arcade_car_list_row_strip.page);
}

static int arcade_handle_saved_car_list_row(int action,struct ArcadeSavedListRow * row, unsigned int index, unsigned int list, unsigned int entry, unsigned int id)
{
    struct ArcadeSavedListPanel *panel = ((struct ArcadeSavedListRow *)row)->panel;
    ArcadeRowText *text = (ArcadeRowText *)((struct ArcadeMenuContext *)panel->menu)->font;
    unsigned long *draw = (unsigned long *)(((struct ArcadeSavedListRow *)row)->state + 4);
    int result = 0;

    text->draw = draw;
    applyFontStyle(&text->font, &g_arcade_ui_font_table);
    switch (action) {
    case ARCADE_MENU_ACTION_FIRST_OPTION:
    case ARCADE_MENU_ACTION_SECOND_OPTION:
    case ARCADE_MENU_ACTION_THIRD_OPTION:
    case ARCADE_MENU_ACTION_FOURTH_OPTION:
    case ARCADE_MENU_ACTION_SIXTH_OPTION:
    case ARCADE_MENU_ACTION_SEVENTH_OPTION:
    case ARCADE_MENU_ACTION_EIGHTH_OPTION:
        break;
    case ARCADE_MENU_ACTION_FIFTH_OPTION: {
        int fade = (panel->timer << 7) / panel->duration;
        if (index == panel->selected)
            fade = -getMenuListFadeLevel(panel);
        if (fade != 0) {
            int phase = panel->phase;
            int visible = phase >= 0;
            visible |= phase < -1;
            if (visible)
                arcade_draw_saved_car_list_row(draw, list, id, (struct ArcadeCarSummary *)entry, ((struct ArcadeSavedListRow *)row)->x, ((struct ArcadeSavedListRow *)row)->y,
                              ((struct ArcadeSavedListRow *)row)->level, fade, text, ((struct ArcadeSavedListRow *)row)->active != 0);
        }
        break;
    }
    case ARCADE_MENU_ACTION_NINTH_OPTION:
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
    unsigned char *base = g_race_block_base;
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
    unsigned char *base = g_race_block_base;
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
    style = (unsigned int)((struct ArcadeMenuContext *)panel)->font;
    context = (unsigned int)item->draw;
    x = (unsigned int)(int)item->x;
    y = (unsigned int)(int)item->y;
    value = (unsigned int)(int)item->shade;
    active = (int)item->index == selected;
    if (selected < 0) {
        active = 1;
    }
    arcade_draw_car_info_element(&g_arcade_car_info_display, context, x, 420, style, active, ARCADE_CAR_INFO_PLAYER_CHOICE);
    arcade_draw_car_info_element(&g_arcade_car_info_display, context, x + 88, 240, style, active, ARCADE_CAR_INFO_GRAPH);
    arcade_draw_car_info_element(&g_arcade_car_info_display, context, x - 96, 404, style, active, ARCADE_CAR_INFO_RATINGS);
    arcade_draw_car_info_element(&g_arcade_car_info_display, context, x - 132, 372, style, active, ARCADE_CAR_INFO_COLORS);
    arcade_draw_car_info_element(&g_arcade_car_info_display, context, x + 160, 404, style, active, ARCADE_CAR_INFO_SPECS);
    if (selected >= 0) {
        arcade_draw_pair_image(part, context, g_arcade_selected_car_image_key, x, y, value, 0, 0xffffffff);
    }
}

void arcade_init_saved_car_selection_menu(char *state, int resume)
{
    char *layer = state + 572;
    ArcadeRaceMenu *options = &g_arcade_race_menu_snapshot;
    ArcadeGarageSave *save = (ArcadeGarageSave *)g_race_block_base;
    struct ArcadeSavedMenuState *panel = (struct ArcadeSavedMenuState *)((struct ArcadeMenuContext *)state)->state;
    int *fields = (int *)panel;
    int index = options->page;
    short *value = &save->slots[index].count;
    short *menu;
    struct ArcadeSelectionDialogHandler *handler;
    int i, initial;

    if (resume) {
        panel->timer = GT2_MENU_DELAY_FRAMES;
        panel->delay = GT2_MENU_RESUME_FRAMES;
        panel->wait = GT2_FADE_FRAMES;
        g_arcade_car_selection_rect_transition_progress = 0;
        panel->mode = ARCADE_CAR_MENU_MODE_SELECT_DRIVE_OPTION;
        arcade_reset_image_pair(layer);
        arcade_request_pair_image(layer, -1, options->id);
    } else {
        fields[5] = GT2_MENU_DELAY_FRAMES;
        fields[6] = -1;
        fields[7] = 0;
        fields[8] = 0;
        fields[9] = GT2_FADE_FRAMES;
        arcade_set_long_timer_preset(((struct ArcadeMenuContext *)state)->sel[0]);
        initial = *value;
        *(short *)&g_arcade_menu_choice = initial;
        if (index == 0)
            initMenuList(&g_arcade_menu_choice, arcade_handle_slot0_car_list_row, state);
        else
            initMenuList(&g_arcade_menu_choice, arcade_handle_slot1_car_list_row, state);
        menu = (short *)&g_arcade_car_selection_state;
        handler = (struct ArcadeSelectionDialogHandler *)&g_arcade_menu_dialog;
        handler->fn = (void (*)(unsigned int, unsigned int))arcade_draw_saved_car_selection_item;
        handler->state = state;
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
    short buf[6], *spec;
    int result = 0;
    unsigned int *input = (unsigned int *)ctx->input[0];
    ArcadePairState *preview = &ctx->preview[0];
    int group = g_arcade_race_menu_snapshot.page;
    unsigned char *save = g_race_block_base;
    int offset = group * sizeof(ArcadeGaragePage) + 15476;
    ArcadeGaragePage *set = (ArcadeGaragePage *)(save + offset);
    struct ArcadeSavedMenuState *state = (struct ArcadeSavedMenuState *)ctx->state;
    int action, entry, pos;
    ArcadeGarageCar *record;

    int busy, index, type;
    ArcadeSummaryTable *table;
    if (!inputEnabled)
        input = 0;
    busy = ctx->sel[0]->busy != 0;
    if (state->refresh & busy) {
        int id;
        KeyText *font;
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
    case ARCADE_CAR_MENU_MODE_SELECT_CAR:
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
            arcade_init_car_preview_state((ArcadeCarPreviewState *)&g_arcade_car_preview_state);
            ((ArcadeCarTransition *)&g_arcade_car_selection_rect_transition)->progress = 0;
            state->mode = ARCADE_CAR_MENU_MODE_SELECT_TRANSMISSION;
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
    case ARCADE_CAR_MENU_MODE_SELECT_TRANSMISSION:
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
            state->mode = ARCADE_CAR_MENU_MODE_SELECT_CAR;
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
            state->mode = ARCADE_CAR_MENU_MODE_SELECT_DRIVE_OPTION;
            break;
        }
        break;
    case ARCADE_CAR_MENU_MODE_SELECT_DRIVE_OPTION:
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
            state->mode = ARCADE_CAR_MENU_MODE_SELECT_TRANSMISSION;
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

    frame = (unsigned int)((struct ArcadeDrawFrame *)layerAddress)->layer;
    page = (unsigned int)((struct ArcadeMenuContext *)menuAddress)->state;
    font = (unsigned int)((struct ArcadeMenuContext *)menuAddress)->font;
    listLayer = frame + 8;
    draw_ui_list(&g_arcade_menu_choice, (unsigned long *)listLayer);
    arcade_selection_draw(&g_arcade_car_selection_state, listLayer);
    menu_draw_centered_transition_rect(&g_arcade_car_selection_rect_transition, listLayer);
    arcade_draw_choice_menu(&g_arcade_primary_choice_menu, frame, font);
    if (((struct ArcadeSavedMenuState *)page)->timer == 0) {
        arcade_render_car_preview((unsigned int)((struct ArcadeMenuContext *)menuAddress)->sel[0], menuAddress + 188, menuAddress + 204, &g_arcade_car_preview_state);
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
    preview->ring = 1;
    preview->angle = 94;
    preview->phase = 0x1500;
    preview->position = 0xb0000;
    preview->rect_w = 210;
    preview->rect_h = 144;
    preview->proj_left = -105;
    preview->proj_right = 105;
    preview->proj_top = 67;
    preview->proj_bottom = -17;
    preview->proj_near = 400;
    preview->blend = 0;
    preview->color = 0x404040;
    preview->roll = 0;
    preview->target_x = 0;
    preview->target_y = 0;
    preview->target_z = 0;
    preview->pos_y = 0;
    preview->pos_x = 0;
    preview->rect_x = 0;
    preview->rect_y = 0;
    preview->proj_far = 0x7fff;
    preview->flags = 0;
}

static void arcade_draw_player_car_selection_item(unsigned int address, int selected, int side, int kind, int *layout)
{
    ArcadeCarDrawItem *item = (ArcadeCarDrawItem *)address;
    struct PanelImage *image;
    short *pos = (short *)layout;
    int index = item->index;
    char *menu = item->menu;
    ArcadePairState *part = (ArcadePairState *)(menu + (572 + side * 44));
    int style = (int)((struct ArcadeMenuContext *)menu)->font;
    unsigned long *draw = (unsigned long *)item->draw;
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
    arcade_draw_car_info_element(g_arcade_pair_car_info_displays[side], draw, x + pos[0], pos[1], style, active, ARCADE_CAR_INFO_PLAYER_CHOICE);
    arcade_draw_car_info_element(g_arcade_pair_car_info_displays[side], draw, x + pos[2], pos[3], style, active, ARCADE_CAR_INFO_RATINGS);
    arcade_draw_car_info_element(g_arcade_pair_car_info_displays[side], draw, x + pos[6], pos[7], style, active, ARCADE_CAR_INFO_COLORS);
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
    unsigned char *base = g_race_block_base;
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
    unsigned char *base = g_race_block_base;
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
    unsigned char *base = g_race_block_base;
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
    unsigned char *base = g_race_block_base;
    unsigned char *entry = entries + offset;

    return arcade_handle_saved_car_list_row(action, row, index, (unsigned int)(base + 0x7c9c), (unsigned int)entry, id);
}

/* Initializes split-screen two-player car selection menus, independent left/right
 * preview loaders, image-pair caches, and resume delays from the menu snapshot. */
void arcade_init_two_player_car_selection(char *state, int resume)
{
    enum { playerMenuDelay = GT2_MENU_DELAY_FRAMES, resumeDelay = GT2_MENU_RESUME_FRAMES };
    enum { textOffset = GT2_ARCADE_CHOICE_TEXT_OFFSET };
    short *out;
    int slot, index, id, i;
    int *p, *timer;
    p = (int *)((struct ArcadeMenuContext *)state)->state;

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
            g_arcade_pair_player_states[0].mode = ARCADE_PLAYER_MODE_READY;
            value = arcade_get_car_image_index(index, id);
            arcade_request_pair_image(state + 572, value, encode_five_character_code(arcade_get_car_code(index, id)));
        } else {
            ArcadeGarageSave *save = (ArcadeGarageSave *)g_race_block_base;
            ArcadeGaragePage *data = &save->slots[slot];
            id = g_arcade_race_menu_snapshot.slots[0];
            g_arcade_pair_player_states[0].mode = ARCADE_PLAYER_MODE_SELECT_COLOR;
            arcade_request_pair_image(state + 572, -1, ((ArcadeGarageCar *)(id * sizeof(ArcadeGarageCar) + (char *)data + 4))->car_id);
        }
        arcade_reset_image_pair(state + 616);
        slot = g_arcade_race_menu_snapshot.pages[1];
        if (slot < 0) {
            int value;
            index = g_arcade_pair_player_states[1].kind;
            id = g_arcade_right_car_selection_index;
            g_arcade_pair_player_states[1].mode = ARCADE_PLAYER_MODE_READY;
            value = arcade_get_car_image_index(index, id);
            arcade_request_pair_image(state + 616, value, encode_five_character_code(arcade_get_car_code(index, id)));
        } else {
            ArcadeGarageSave *save = (ArcadeGarageSave *)g_race_block_base;
            ArcadeGaragePage *data = &save->slots[slot];
            id = g_arcade_race_menu_snapshot.slots[1];
            g_arcade_pair_player_states[1].mode = ARCADE_PLAYER_MODE_SELECT_COLOR;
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
    g_arcade_pair_player_states[ARCADE_PLAYER_MODE_SELECT_CAR].mode = ARCADE_PLAYER_MODE_SELECT_CAR;
    g_arcade_pair_player_states[1].mode = ARCADE_PLAYER_MODE_SELECT_CAR;
    g_arcade_pair_player_states[0].kind = 0;
    g_arcade_pair_player_states[1].kind = 0;
    g_arcade_pair_player_states[0].refresh = 0;
    g_arcade_pair_player_states[1].refresh = 0;
    g_arcade_pair_player_states[0].timer = playerMenuDelay;
    g_arcade_pair_player_states[1].timer = playerMenuDelay;
    arcade_set_short_timer_preset(((struct ArcadeMenuContext *)state)->sel[0]);
    g_arcade_two_player_car_selection_transition_progress = 0;
    arcade_init_player_choice_panel(g_arcade_pair_player_captions, &g_arcade_menu_panel_style_1);
    ((struct ArcadeCaptionWidget *)g_arcade_pair_player_captions)[0].text = g_arcade_player_choice_labels;
    arcade_init_player_choice_panel(g_arcade_pair_player_captions + 44, &g_arcade_menu_panel_style_1);
    ((struct ArcadeCaptionWidget *)g_arcade_pair_player_captions)[1].text = g_arcade_player_choice_labels + 12;
    ((struct ArcadeCaptionWidget *)g_arcade_pair_player_captions)[1].flags |= 256;
    arcade_init_layer_element(g_arcade_pair_label_elements, &g_arcade_menu_label_style_1);
    arcade_init_layer_element(g_arcade_pair_label_elements + 28, &g_arcade_menu_label_style_2);
    arcade_init_player_choice_panel(g_arcade_pair_class_captions, &g_arcade_menu_panel_style_2);
    ((struct ArcadeCaptionWidget *)g_arcade_pair_class_captions)[0].text = g_arcade_player_choice_labels - textOffset;
    arcade_init_player_choice_panel(g_arcade_pair_class_captions + 44, &g_arcade_menu_panel_style_2);
    ((struct ArcadeCaptionWidget *)g_arcade_pair_class_captions)[1].text = g_arcade_player_choice_labels - textOffset;
    if (*(short *)&g_arcade_selected_entry_mode == 4) {
        g_arcade_menu_layouts[0].items = g_arcade_menu_items_4;
        g_arcade_menu_layouts[1].items = g_arcade_menu_items_8;
        g_arcade_menu_layouts[0].count = 3;
        g_arcade_menu_layouts[1].count = 3;
        g_arcade_menu_items_4[1].flags &= 127;
        g_arcade_menu_items_8[1].flags &= 127;
        if (!((ArcadeGarageSave *)g_race_block_base)->slots[0].count) {
            g_arcade_menu_items_4[1].flags |= 128;
            g_arcade_menu_items_8[1].flags |= 128;
        }
        g_arcade_menu_items_4[2].flags &= 127;
        g_arcade_menu_items_8[2].flags &= 127;
        if (!((ArcadeGarageSave *)g_race_block_base)->slots[1].count) {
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
        if (!((ArcadeGarageSave *)g_race_block_base)->slots[0].count) {
            g_arcade_menu_items_3[0].flags |= 128;
            g_arcade_menu_items_7[0].flags |= 128;
        }
        g_arcade_menu_items_3[1].flags &= 127;
        g_arcade_menu_items_7[1].flags &= 127;
        if (!((ArcadeGarageSave *)g_race_block_base)->slots[1].count) {
            g_arcade_menu_items_3[1].flags |= 128;
            g_arcade_menu_items_7[1].flags |= 128;
        }
    }
    arcade_init_menu_list(g_arcade_menu_layouts);
    arcade_init_menu_list(g_arcade_menu_layouts + 1);
    ((struct ArcadeSelectionDialogHandler *)&g_arcade_menu_dialog_1)->fn = arcade_draw_left_car_selection_item;
    ((struct ArcadeSelectionDialogHandler *)&g_arcade_menu_dialog_1)->state = state;
    arcade_selection_init(g_arcade_pair_car_selections, &g_arcade_menu_dialog_1, 0);
    ((struct ArcadeSelectionDialogHandler *)&g_arcade_menu_dialog_2)->fn = arcade_draw_right_car_selection_item;
    ((struct ArcadeSelectionDialogHandler *)&g_arcade_menu_dialog_2)->state = state;
    arcade_selection_init(g_arcade_pair_car_selections + 44, &g_arcade_menu_dialog_2, 0);
    arcade_cancel_car_load(((struct ArcadeMenuContext *)state)->sel[0], state);
    arcade_cancel_car_load(((struct ArcadeMenuContext *)state)->sel[1], state);
    arcade_reset_two_player_car_preview((ArcadeCarPreviewState *)g_arcade_pair_car_previews);
    arcade_reset_two_player_car_preview((ArcadeCarPreviewState *)(g_arcade_pair_car_previews + 220));
    arcade_reset_image_pair(state + 572);
    arcade_reset_image_pair(state + 616);
    arcade_init_car_info_display((unsigned int)g_arcade_pair_car_info_displays[0]);
    arcade_init_car_info_display((unsigned int)g_arcade_pair_car_info_displays[1]);
    arcade_init_choice_menu(g_arcade_pair_primary_choice_menus[0], &g_arcade_primary_choice_config);
    arcade_init_choice_menu(g_arcade_pair_primary_choice_menus[1], &g_arcade_alt_primary_choice_config);
    arcade_init_choice_menu(g_arcade_pair_secondary_choice_menus[0], &g_arcade_secondary_choice_config);
    arcade_init_choice_menu(g_arcade_pair_secondary_choice_menus[1], &g_arcade_alt_secondary_choice_config);
    {
        int count = ((ArcadeGarageSave *)g_race_block_base)->slots[0].count;
        g_arcade_menu_choices[0].selection = count;
    }
    initMenuList(g_arcade_menu_choices, arcade_handle_left_slot0_car_list_item, state);
    {
        int count = ((ArcadeGarageSave *)g_race_block_base)->slots[1].count;
        g_arcade_menu_choices[1].selection = count;
    }
    initMenuList(g_arcade_menu_choices + 1, arcade_handle_left_slot1_car_list_item, state);
    {
        int count = ((ArcadeGarageSave *)g_race_block_base)->slots[0].count;
        g_arcade_menu_choices[2].selection = count;
    }
    initMenuList(g_arcade_menu_choices + 2, arcade_handle_right_slot0_car_list_item, state);
    {
        int count = ((ArcadeGarageSave *)g_race_block_base)->slots[1].count;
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
    enum { slotDelay = GT2_HUD_ROW_HEIGHT, menuDelay = GT2_FADE_FRAMES, previewDelay = GT2_THIRD_SECOND_FRAMES };
    short buf[8];
    int first, second;
    int result = 1;
    int *input = ctx->input[i];
    int *kindInput, *menuInput, *optionInput, *levelInput, *slot0Input, *slot1Input;
    ArcadePairState *preview = &ctx->preview[i];
    int kind, action, option, level, slot0, slot1;
    int keys, index, busy;

    busy = ctx->sel[i]->busy != 0;
    if (player->refresh & busy) {
        int id;
        KeyText *font;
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
            struct ArcadePairCarSelectionSlot *menu = (struct ArcadePairCarSelectionSlot *)(i * 44 + g_arcade_pair_car_selections);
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
    case ARCADE_PLAYER_MODE_SELECT_CAR:
        kindInput = input;
        break;
    case ARCADE_PLAYER_MODE_SELECT_DRIVE_OPTION:
    case ARCADE_PLAYER_MODE_WAITING:
        menuInput = input;
        break;
    case ARCADE_PLAYER_MODE_SELECT_COLOR:
    case ARCADE_PLAYER_MODE_SELECT_OPTION:
        optionInput = input;
        break;
    case ARCADE_PLAYER_MODE_READY:
        levelInput = input;
        break;
    case ARCADE_PLAYER_MODE_SELECT_TRANSMISSION:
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
    case ARCADE_PLAYER_MODE_SELECT_CAR:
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
            player->mode = ARCADE_PLAYER_MODE_SELECT_TRANSMISSION;
            g_arcade_race_menu_snapshot.pages[i] = kind - 4;
            break;
        default:
            play_menu_sfx(1);
            player->kind = kind;
            index = arcade_get_initial_car_index(kind);
            arcade_close_menu_list(g_arcade_menu_layouts + i);
            {
                int label = g_arcade_class_caption_labels[kind];
                struct ArcadeCaptionWidget *widget = (struct ArcadeCaptionWidget *)(i * 44 + g_arcade_pair_class_captions);
                widget->label = label;
            }
            ((struct ArcadeCaptionWidget *)(i * 44 + g_arcade_pair_class_captions))->text = g_arcade_menu_strings_1[kind];
            arcade_start_caption(i * 44 + g_arcade_pair_class_captions, -1);
            {
                int count = gArcadeCarCountsByMode[kind];
                ((struct ArcadePairCarSelectionSlot *)(i * 44 + g_arcade_pair_car_selections))->active = 1;
                ((struct ArcadePairCarSelectionSlot *)(i * 44 + g_arcade_pair_car_selections))->index = index;
                ((struct ArcadePairCarSelectionSlot *)(i * 44 + g_arcade_pair_car_selections))->count = count;
            }
            ((struct ArcadePairCarSelectionSlot *)(i * 44 + g_arcade_pair_car_selections))->items = g_arcade_car_menu_items_by_kind[kind];
            arcade_reset_image_pair(preview);
            arcade_request_pair_image(preview, arcade_get_car_image_index(player->kind, index), encode_five_character_code(arcade_get_car_code(player->kind, index)));
            arcade_set_selection_from_name(ctx->sel[i], ctx, (const char *)arcade_get_car_code(player->kind, index), 0);
            arcade_reset_two_player_car_preview((ArcadeCarPreviewState *)(g_arcade_pair_car_previews + i * 220));
            player->mode = ARCADE_PLAYER_MODE_WAITING;
            player->timer = menuDelay;
            g_arcade_race_menu_snapshot.pages[i] = -1;
            break;
        }
        break;
    case ARCADE_PLAYER_MODE_SELECT_TRANSMISSION:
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
            player->mode = ARCADE_PLAYER_MODE_SELECT_CAR;
            player->timer = menuDelay;
            break;
        default:
        {
            int entry = (g_arcade_pair_saved_car_index_maps + selection)[i * 100];
            ArcadeGarageCar *record;
            ArcadeGaragePage *data;
            ArcadeSummaryTable *table;
            struct ArcadeCaptionWidget *widget;
            unsigned char *save;
            play_menu_sfx(1);
            startMenuListClose(((char (*)[2][52])g_arcade_menu_choices)[i][slot]);
            table = (ArcadeSummaryTable *)&g_arcade_slot0_car_summary_table + slot;
            index = ((char *)table + entry * 10)[10];
            widget = (struct ArcadeCaptionWidget *)(i * 44 + g_arcade_pair_class_captions);
            widget->label = g_arcade_class_caption_labels[index];
            widget->text = g_arcade_menu_strings_1[index];
            arcade_start_caption(i * 44 + g_arcade_pair_class_captions, -1);
            ((struct ArcadePairCarSelectionSlot *)(i * 44 + g_arcade_pair_car_selections))->count = 1;
            ((struct ArcadePairCarSelectionSlot *)(i * 44 + g_arcade_pair_car_selections))->active = 1;
            save = g_race_block_base;
            ((struct ArcadePairCarSelectionSlot *)(i * 44 + g_arcade_pair_car_selections))->index = 0;
            ((struct ArcadePairCarSelectionSlot *)(i * 44 + g_arcade_pair_car_selections))->items = 0;
            data = &((ArcadeGarageSave *)save)->slots[slot];
            record = &data->cars[entry];
            arcade_request_pair_image(preview, -1, record->car_id);
            arcade_set_selection_from_group_entry(ctx->sel[i], ctx, slot, entry);
            arcade_reset_two_player_car_preview((ArcadeCarPreviewState *)(g_arcade_pair_car_previews + i * 220));
            player->mode = ARCADE_PLAYER_MODE_SELECT_DRIVE_OPTION;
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
    case ARCADE_PLAYER_MODE_SELECT_DRIVE_OPTION:
        if (player->timer > 0 && --player->timer == 0) {
            arcade_selection_begin_fade_in(i * 44 + g_arcade_pair_car_selections);
            arcade_switch_car_info_slot(g_arcade_pair_car_info_displays[i]);
            player->refresh = 1;
        }
        {
            struct ArcadePairCarSelectionSlot *menu = (struct ArcadePairCarSelectionSlot *)(i * 44 + g_arcade_pair_car_selections);
            index = menu->index;
        }
        switch (action) {
        case ARCADE_MENU_ACTION_SELECTION_CHANGED:
            play_menu_sfx(7);
            break;
        case ARCADE_MENU_ACTION_IDLE:
            break;
        case ARCADE_MENU_ACTION_CANCEL:
            play_menu_sfx(2);
            arcade_hide_caption(i * 44 + g_arcade_pair_class_captions);
            arcade_selection_begin_fade_out(i * 44 + g_arcade_pair_car_selections);
            arcade_hide_car_info(g_arcade_pair_car_info_displays[i]);
            arcade_cancel_car_load(ctx->sel[i], ctx);
            player->mode = ARCADE_PLAYER_MODE_SELECT_TRANSMISSION;
            player->timer = menuDelay;
            break;
        default:
            play_menu_sfx(1);
            arcade_init_choice_menu(g_arcade_pair_primary_choice_menus[i], g_arcade_primary_choice_configs[i]);
            arcade_open_choice_menu(g_arcade_pair_primary_choice_menus[i]);
            player->refresh = 0;
            arcade_hide_car_info(g_arcade_pair_car_info_displays[i]);
            player->mode = ARCADE_PLAYER_MODE_SELECT_COLOR;
            break;
        }
        break;
    case ARCADE_PLAYER_MODE_SELECT_COLOR:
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
            player->mode = ARCADE_PLAYER_MODE_SELECT_DRIVE_OPTION;
            player->timer = 0;
            break;
        default:
            if (ctx->sel[i]->ready) {
                play_menu_sfx(1);
                arcade_close_choice_menu(g_arcade_pair_primary_choice_menus[i]);
                g_arcade_race_menu_snapshot.carFlags[i] = g_arcade_primary_choice_option_values[option];
                player->mode = ARCADE_PLAYER_MODE_PREVIEW;
            } else {
                play_menu_sfx(0);
            }
            break;
        }
        break;
    case ARCADE_PLAYER_MODE_PREVIEW:
        if (keys & 0x500) {
            play_menu_sfx(2);
            arcade_open_choice_menu(g_arcade_pair_primary_choice_menus[i]);
            player->mode = ARCADE_PLAYER_MODE_SELECT_COLOR;
        }
        break;
    case ARCADE_PLAYER_MODE_WAITING:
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
            struct ArcadePairCarSelectionSlot *menu = (struct ArcadePairCarSelectionSlot *)(i * 44 + g_arcade_pair_car_selections);
            index = menu->index;
        }
        switch (action) {
        case ARCADE_MENU_ACTION_SELECTION_CHANGED:
            play_menu_sfx(7);
            player->current = index;
            arcade_request_pair_image(preview, arcade_get_car_image_index(player->kind, index), encode_five_character_code(arcade_get_car_code(player->kind, index)));
            arcade_set_selection_from_name(ctx->sel[i], ctx, (const char *)arcade_get_car_code(player->kind, index), index);
            arcade_reset_two_player_car_preview((ArcadeCarPreviewState *)(g_arcade_pair_car_previews + i * 220));
            arcade_switch_car_info_slot(g_arcade_pair_car_info_displays[i]);
            player->refresh = 1;
            break;
        case ARCADE_MENU_ACTION_IDLE:
            break;
        case ARCADE_MENU_ACTION_CANCEL:
            play_menu_sfx(2);
            arcade_hide_caption(i * 44 + g_arcade_pair_class_captions);
            arcade_selection_begin_fade_out(i * 44 + g_arcade_pair_car_selections);
            arcade_hide_car_info(g_arcade_pair_car_info_displays[i]);
            arcade_cancel_car_load(ctx->sel[i], ctx);
            player->mode = ARCADE_PLAYER_MODE_SELECT_CAR;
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
            player->mode = ARCADE_PLAYER_MODE_SELECT_OPTION;
            break;
        }
        break;
    case ARCADE_PLAYER_MODE_SELECT_OPTION:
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
            player->mode = ARCADE_PLAYER_MODE_WAITING;
            player->timer = 0;
            break;
        default:
            play_menu_sfx(1);
            arcade_close_choice_menu(g_arcade_pair_primary_choice_menus[i]);
            arcade_init_choice_menu(g_arcade_pair_secondary_choice_menus[i], g_arcade_secondary_choice_configs[i]);
            arcade_open_choice_menu(g_arcade_pair_secondary_choice_menus[i]);
            g_arcade_race_menu_snapshot.carFlags[i] = g_arcade_primary_choice_option_values[option];
            player->mode = ARCADE_PLAYER_MODE_READY;
            break;
        }
        break;
    case ARCADE_PLAYER_MODE_READY:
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
            player->mode = ARCADE_PLAYER_MODE_SELECT_OPTION;
            break;
        default:
            if (ctx->sel[i]->ready) {
                play_menu_sfx(1);
                arcade_close_choice_menu(g_arcade_pair_secondary_choice_menus[i]);
                g_arcade_race_menu_snapshot.channels[i] = g_arcade_primary_choice_option_values[level];
                player->mode = ARCADE_PLAYER_MODE_CONFIRM;
            } else {
                play_menu_sfx(0);
            }
            break;
        }
        break;
    case ARCADE_PLAYER_MODE_CONFIRM:
        if (keys & 0x500) {
            play_menu_sfx(2);
            arcade_open_choice_menu(g_arcade_pair_secondary_choice_menus[i]);
            player->mode = ARCADE_PLAYER_MODE_READY;
        }
        break;
    }
    return result;
}

static void arcade_close_player_car_selection(int i, ArcadePlayerChoice *state)
{
    switch (state->mode) {
    case ARCADE_PLAYER_MODE_SELECT_CAR:
        if (!state->timer)
            arcade_close_menu_list(g_arcade_menu_layouts + i);
        break;
    case ARCADE_PLAYER_MODE_SELECT_TRANSMISSION:
        if (!state->timer)
            startMenuListClose(((char (*)[2][52])g_arcade_menu_choices)[i][g_arcade_race_menu_snapshot.pages[i]]);
        break;
    case ARCADE_PLAYER_MODE_SELECT_DRIVE_OPTION:
    case ARCADE_PLAYER_MODE_WAITING:
        arcade_hide_caption(g_arcade_pair_class_captions + i * 44);
        if (!state->timer) {
            arcade_selection_begin_fade_out(g_arcade_pair_car_selections + i * 44);
            arcade_hide_car_info(g_arcade_pair_car_info_displays[i]);
        }
        break;
    case ARCADE_PLAYER_MODE_SELECT_COLOR:
    case ARCADE_PLAYER_MODE_SELECT_OPTION:
        arcade_hide_caption(g_arcade_pair_class_captions + i * 44);
        arcade_selection_begin_fade_out(g_arcade_pair_car_selections + i * 44);
        arcade_close_choice_menu(g_arcade_pair_primary_choice_menus[i]);
        break;
    case ARCADE_PLAYER_MODE_READY:
        arcade_hide_caption(g_arcade_pair_class_captions + i * 44);
        arcade_selection_begin_fade_out(g_arcade_pair_car_selections + i * 44);
        arcade_close_choice_menu(g_arcade_pair_secondary_choice_menus[i]);
        break;
    case ARCADE_PLAYER_MODE_PREVIEW:
    case ARCADE_PLAYER_MODE_CONFIRM:
        arcade_hide_caption(g_arcade_pair_class_captions + i * 44);
        arcade_selection_begin_fade_out(g_arcade_pair_car_selections + i * 44);
        break;
    }
}

unsigned int arcade_update_two_player_car_selection(unsigned int menuAddress, unsigned int inputEnabled)
{
    struct ArcadePairMenuTimers *p = (struct ArcadePairMenuTimers *)((struct ArcadeMenuContext *)menuAddress)->state;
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
        if (g_arcade_pair_player_states[0].mode == ARCADE_PLAYER_MODE_READY)
            arcade_open_choice_menu(g_arcade_pair_secondary_choice_menus[0]);
        else
            arcade_open_choice_menu(g_arcade_pair_primary_choice_menus[0]);
        if (g_arcade_pair_player_states[1].mode == ARCADE_PLAYER_MODE_READY)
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
        arcade_reset_image_pair((ArcadePairState *)(menuAddress + 572));
        arcade_reset_image_pair((ArcadePairState *)(menuAddress + 616));
        arcade_cancel_car_load((struct ArcadeCarLoadFlags *)((struct ArcadeMenuContext *)menuAddress)->sel[0], (struct ArcadeCallback *)menuAddress);
        arcade_cancel_car_load((struct ArcadeCarLoadFlags *)((struct ArcadeMenuContext *)menuAddress)->sel[1], (struct ArcadeCallback *)menuAddress);
        left->mode = ARCADE_PLAYER_MODE_COMPLETE;
        right->mode = ARCADE_PLAYER_MODE_COMPLETE;
    }
    a = (left->mode == ARCADE_PLAYER_MODE_CONFIRM) | (left->mode == ARCADE_PLAYER_MODE_PREVIEW);
    b = (right->mode == ARCADE_PLAYER_MODE_CONFIRM) | (right->mode == ARCADE_PLAYER_MODE_PREVIEW);
    if (a & b) {
        left->mode = ARCADE_PLAYER_MODE_COMPLETE;
        right->mode = ARCADE_PLAYER_MODE_COMPLETE;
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
        arcade_reset_image_pair((ArcadePairState *)(menuAddress + 572));
        arcade_reset_image_pair((ArcadePairState *)(menuAddress + 616));
        p->delay = -1;
        play_menu_sfx(3);
        arcade_push_stack_entry((struct ArcadeStack *)menuAddress, (int)g_arcade_course_selection_entry);
    }
    return result;
}

void arcade_draw_two_player_car_selection(char *state, char *ctx)
{
    ArcadeClipRect clip;
    char *frame = ((struct ArcadeDrawFrame *)ctx)->layer;
    KeyText *arg = (KeyText *)((struct ArcadeMenuContext *)state)->font;
    struct ArcadeCountdown *count = (struct ArcadeCountdown *)((struct ArcadeMenuContext *)state)->state;
    char *layer = frame + 8;
    KeyText *font;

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
        arcade_render_car_preview((int)((struct ArcadeMenuContext *)state)->sel[0], state + 188, arg, g_arcade_pair_car_previews);
        arcade_render_car_preview((int)((struct ArcadeMenuContext *)state)->sel[1], state + 204, arg, g_arcade_pair_car_previews + 220);
    }
    {
        struct ArcadeCaptionWidget *item = (struct ArcadeCaptionWidget *)g_arcade_pair_player_captions;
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
        struct ArcadeCaptionWidget *item = (struct ArcadeCaptionWidget *)g_arcade_pair_class_captions;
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
    ot_layer_set_clip(state + 204, &clip);
}

char g_arcade_saved_car_info_name[] = { -1, -1, -1, 0 };
