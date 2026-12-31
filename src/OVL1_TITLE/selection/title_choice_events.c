#include "menu/menu_draw.h"
#include "../title_storage.h"
#include "gt2_config.h"
#include "gt2_text_layout.h"
#include "title_ui/title_choice_events.h"
#include "title_ui/title_select_list.h"
#include "title_ui/title_choice_menu.h"
#if GT2_QUIRK_TITLE_CURSOR_BINDING
#include "title/title_overlay_late_us_arcade.h"
#define TITLE_DRAW_CURSOR title_draw_cursor
#else
#include "title_ui/title_cursor_draw.h"
#define TITLE_DRAW_CURSOR draw_cursor_at
#endif
#include "title_ui/title_selection_state.h"
#include "title/title_entries.h"
#include "title/title_us_arcade_variant.h"
#include "render/vector_copy.h"
#include "title_ui/title_selection.h"
#include "../title_internal.h"

enum {
    TITLE_CHOICE_FIRST = 0,
    TITLE_CHOICE_SECOND = 1,
    TITLE_CHOICE_THIRD = 2,
    TITLE_CHOICE_FOURTH = 3,
    TITLE_CHOICE_FIFTH = 4,
    TITLE_CHOICE_INPUT_NONE = -2,
    TITLE_CHOICE_INPUT_BACK = -3,
    TITLE_CHOICE_INPUT_CANCEL = -1
};

char g_title_slot_cursor_state[8] TITLE_BSS;
char g_title_choice_menu_p1[128] TITLE_BSS;
char g_title_choice_menu_p2[128] TITLE_BSS;

/* Dispatches title menu events. Event 4 processes the previous and current choices separately, with cases 0 through 4 for each. */
int title_handle_choice_menu_event(int event, void *data, int index)
{
    struct TitleChoicePanelCtx *ctx = data;
    struct TitleSliderTextContext text, *t;
    int intensity;
    int enabled = 1;
    unsigned int *input = ctx->input;
    unsigned long *draw = ctx->draw;
    int x = ctx->x;
    int y = ctx->y;
    int color = ctx->color;
    struct TitleChoicePanelState *state = ctx->state;

    initKeyText(&text, 30);
    t = &text;
    t->draw = draw;
    t->mode = enabled;
    applyFontStyle(t, &g_title_font_0);
    if (state->current != index)
        input = 0;
    switch (event) {
    case TITLE_CHOICE_FOURTH:
        state->active = enabled;
        state->changed = enabled;
        switch (index) {
        case TITLE_CHOICE_FIRST:
            g_title_select_list_a.fields[3] = 0;
            play_menu_sfx(1);
            break;
        case TITLE_CHOICE_SECOND:
            g_title_select_list_b.fields[3] = 0;
            play_menu_sfx(1);
            break;
        case TITLE_CHOICE_THIRD:
            title_activate_slot_cursor(g_title_slot_cursor_state);
            play_menu_sfx(1);
            break;
        case TITLE_CHOICE_FOURTH:
            {
                int opened = (title_choice_menu_open(g_title_choice_menu_p1) == 1);
                if (!opened) {
                    play_menu_sfx(0);
                    state->active = 0;
                    state->changed = 1;
                } else {
                    play_menu_sfx(1);
                }
            }
            break;
        case TITLE_CHOICE_FIFTH:
            {
                int opened = (title_choice_menu_open(g_title_choice_menu_p2) == 1);
                if (!opened) {
                    play_menu_sfx(0);
                    state->active = 0;
                    state->changed = 1;
                } else {
                    play_menu_sfx(1);
                }
            }
            break;
        }
        break;
    case TITLE_CHOICE_FIFTH:
        switch (state->previous) {
        case TITLE_CHOICE_FIRST:
            g_title_select_list_a_entry_0.index = ~g_title_select_list_a_entry_0.fields[2];
            g_title_select_list_a_entry_1.index = ~g_title_select_list_a_entry_1.fields[2];
            g_title_select_list_a_entry_2.index = ~g_title_select_list_a_entry_2.fields[2];
            break;
        case TITLE_CHOICE_SECOND:
            g_title_select_list_b_entry_0.index = ~g_title_select_list_b_entry_0.fields[2];
            g_title_select_list_b_entry_1.index = ~g_title_select_list_b_entry_1.fields[2];
            break;
        case TITLE_CHOICE_THIRD:
            break;
        case TITLE_CHOICE_FOURTH:
            title_choice_menu_invert_gauges(g_title_choice_menu_p1);
            break;
        case TITLE_CHOICE_FIFTH:
            title_choice_menu_invert_gauges(g_title_choice_menu_p2);
            break;
        }
        switch (state->current) {
        case TITLE_CHOICE_FIRST:
            g_title_select_list_a_entry_0.index = 0;
            g_title_select_list_a_entry_1.index = 0;
            g_title_select_list_a_entry_2.index = 0;
            break;
        case TITLE_CHOICE_SECOND:
            g_title_select_list_b_entry_0.index = 0;
            g_title_select_list_b_entry_1.index = 0;
            break;
        case TITLE_CHOICE_THIRD:
            break;
        case TITLE_CHOICE_FOURTH:
            title_choice_menu_reset(g_title_choice_menu_p1);
            break;
        case TITLE_CHOICE_FIFTH:
            title_choice_menu_reset(g_title_choice_menu_p2);
            break;
        }
        break;
    case TITLE_CHOICE_FIRST:
        if (!state->active)
            input = 0;
        switch (index) {
        case TITLE_CHOICE_FIRST:
            switch (handleMenuListInput(g_title_select_list_a.fields, input)) {
            case TITLE_CHOICE_INPUT_BACK:
                play_menu_sfx(6);
                break;
            case TITLE_CHOICE_INPUT_NONE:
                break;
            case TITLE_CHOICE_INPUT_CANCEL:
            default:
                play_menu_sfx(1);
                g_title_select_list_a.fields[3] = -1;
                state->active = 0;
                state->changed = 1;
                break;
            }
            break;
        case TITLE_CHOICE_SECOND:
            switch (handleMenuListInput(g_title_select_list_b.fields, input)) {
            case TITLE_CHOICE_INPUT_BACK:
                play_menu_sfx(6);
                break;
            case TITLE_CHOICE_INPUT_NONE:
                break;
            case TITLE_CHOICE_INPUT_CANCEL:
            default:
                play_menu_sfx(1);
                g_title_select_list_b.fields[3] = -1;
                state->active = 0;
                state->changed = 1;
                break;
            }
            break;
        case TITLE_CHOICE_THIRD:
            switch (title_handle_slot_buttons(g_title_slot_cursor_state, input)) {
            case TITLE_CHOICE_FIRST:
                play_menu_sfx(1);
                title_deactivate_slot_cursor(g_title_slot_cursor_state);
                state->active = 0;
                state->changed = 1;
                break;
            case TITLE_CHOICE_INPUT_CANCEL:
                break;
            }
            break;
        case TITLE_CHOICE_FOURTH:
            {
                char *panel = g_title_choice_menu_p1;
                switch (title_choice_menu_handle_input(panel, input)) {
                case TITLE_CHOICE_INPUT_NONE:
                    title_choice_menu_close((unsigned int)panel);
                    state->active = 0;
                    state->changed = 1;
                    break;
                case TITLE_CHOICE_INPUT_CANCEL:
                    break;
                case TITLE_CHOICE_FIRST:
                    play_menu_sfx(1);
                    title_choice_menu_close((unsigned int)panel);
                    state->active = 0;
                    state->changed = 1;
                    break;
                }
            }
            break;
        case TITLE_CHOICE_FIFTH:
            {
                char *panel = g_title_choice_menu_p2;
                switch (title_choice_menu_handle_input(panel, input)) {
                case TITLE_CHOICE_INPUT_NONE:
                    title_choice_menu_close((unsigned int)panel);
                    state->active = 0;
                    state->changed = 1;
                    break;
                case TITLE_CHOICE_INPUT_CANCEL:
                    break;
                case TITLE_CHOICE_FIRST:
                    play_menu_sfx(1);
                    title_choice_menu_close((unsigned int)panel);
                    state->active = 0;
                    state->changed = 1;
                    break;
                }
            }
            break;
        }
        menu_advance_gauge_transition(&g_title_select_list_a_entry_0);
        menu_advance_gauge_transition(&g_title_select_list_a_entry_1);
        menu_advance_gauge_transition(&g_title_select_list_a_entry_2);
        menu_advance_gauge_transition(&g_title_select_list_b_entry_0);
        menu_advance_gauge_transition(&g_title_select_list_b_entry_1);
        break;
    case TITLE_CHOICE_SECOND:
        intensity = state->active ? 512 : 128;
        t->color = menu_interpolate_color(&g_title_menu_fade_base_color, &g_title_choice_menu_text_color, color, intensity);
        drawSpacedTextCentered(t, g_title_choice_headings[index], x, y + 20, 0);
        switch (index) {
        case TITLE_CHOICE_FIRST:
            {
                struct TitleSliderTextContext *label;
                unsigned int c;
                enum { secondLabel = GT2_TITLE_SECOND_LABEL_OFFSET };
                g_title_select_list_a.fields[8] = x;
                g_title_select_list_a.fields[9] = y + 46;
                *(int *)g_title_select_list_a_data = color;
                draw_ui_list(&g_title_select_list_a, draw);
                applyFontStyle(&text, &g_title_font_1);
                c = menu_interpolate_color(&g_title_menu_fade_base_color, &g_title_choice_label_color, color, 128);
                label = &text;
                label->color = c;
                drawSpacedText(label, g_title_select_list_a_labels, x - 142, y + 58, 1);
                menu_draw_transition_gauge(&g_title_select_list_a_entry_0, draw, x - 148, y + 33);
                gpu_alloc_draw_mode(draw, 544);
                label->color = menu_interpolate_color(&g_title_menu_fade_base_color, &g_title_choice_label_color, color, 128);
                drawSpacedText(label, g_title_select_list_a_labels + secondLabel, x - 142, y + 210, 1);
                menu_draw_transition_gauge(&g_title_select_list_a_entry_1, draw, x - 148, y + 185);
                gpu_alloc_draw_mode(draw, 544);
                label->color = menu_interpolate_color(&g_title_menu_fade_base_color, &g_title_choice_label_color, color, 128);
                drawSpacedText(label, g_title_select_list_a_labels + secondLabel + 7, x - 142, y + 290, 1);
                menu_draw_transition_gauge(&g_title_select_list_a_entry_2, draw, x - 148, y + 265);
                gpu_alloc_draw_mode(draw, 544);
            }
            break;
        case TITLE_CHOICE_SECOND:
            {
                struct TitleSliderTextContext *label;
                unsigned int c;
                g_title_select_list_b.fields[8] = x;
                g_title_select_list_b.fields[9] = y + 46;
                *(int *)g_title_select_list_b_data = color;
                draw_ui_list(&g_title_select_list_b, draw);
                applyFontStyle(&text, &g_title_font_1);
                c = menu_interpolate_color(&g_title_menu_fade_base_color, &g_title_choice_label_color, color, 128);
                label = &text;
                label->color = c;
                drawSpacedText(label, g_title_select_list_b_labels, x - 142, y + 58, 1);
                menu_draw_transition_gauge(&g_title_select_list_b_entry_0, draw, x - 148, y + 33);
                gpu_alloc_draw_mode(draw, 544);
                label->color = menu_interpolate_color(&g_title_menu_fade_base_color, &g_title_choice_label_color, color, 128);
                drawSpacedText(label, g_title_select_list_b_labels + 15, x - 142, y + 138, 1);
                menu_draw_transition_gauge(&g_title_select_list_b_entry_1, draw, x - 148, y + 113);
                gpu_alloc_draw_mode(draw, 544);
            }
            break;
        case TITLE_CHOICE_THIRD:
            TITLE_DRAW_CURSOR((short *)g_title_slot_cursor_state, draw, x, y + 64, color);
            break;
        case TITLE_CHOICE_FOURTH:
            draw_title_choice_menu(g_title_choice_menu_p1, draw, x, y + 46, color);
            break;
        case TITLE_CHOICE_FIFTH:
            draw_title_choice_menu(g_title_choice_menu_p2, draw, x, y + 46, color);
            break;
        }
        break;
    }
    return 0;
}
unsigned int g_title_choice_label_color = 0x02505050;
