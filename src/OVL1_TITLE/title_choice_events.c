#include "title_storage.h"
#include "gt2_config.h"
#include "title_choice_events.h"
#include "title_select_list.h"
#include "title_cursor_draw.h"
#include "title_choice_menu.h"
#include "title_overlay_late_us_arcade.h"
#include "title_selection_state.h"
#include "title_entries.h"
#include "title_us_arcade_variant.h"
#include "vector_copy.h"
extern struct TitleSelectEntry g_title_select_list_b_entry_0, g_title_select_list_b_entry_1;
char g_title_slot_cursor_state[8] TITLE_BSS;
char g_title_choice_menu_p1[128] TITLE_BSS;
char g_title_choice_menu_p2[128] TITLE_BSS;
extern unsigned int g_title_menu_fade_base_color, g_title_choice_menu_text_color;
extern Vec3 g_title_font_0, g_title_font_1;
extern char g_title_select_list_a_labels[], g_title_select_list_b_labels[];
extern char *g_title_choice_headings[];
extern void initKeyText(void *, int);
extern void applyFontStyle(void *, void *);
extern void set_sound_mode(int index);
extern void menu_advance_gauge_transition(void *);
extern void drawSpacedTextCentered(void *font, char *s, int x, int y, int spacing);
extern void draw_ui_list(void *, void *);
extern int drawSpacedText(void *font, char *s, int x, int y, int spacing);
extern void menu_draw_transition_gauge(void *, void *, int, int);
extern unsigned long *gpu_alloc_draw_mode(unsigned long *ot, int mode);
extern int handleMenuListInput(short *, void *);
extern unsigned int menu_interpolate_color(void *, void *, int, int);

/* Dispatches title menu events. Event 4 processes the previous and current choices separately, with cases 0 through 4 for each. */
int title_handle_choice_menu_event(int event, void *data, int index)
{
    struct State { char pad[9], current, reserved[4], previous, unused, active, changed; };
    struct Context { struct State *state; void *input; void *draw; short x, y, color; } *ctx = data;
    struct MenuSliderTextContext { int pad[3]; unsigned int low:21, mode:2, high:9; void *draw; int color, reserved[2]; } text, *t;
    int intensity;
    int enabled = 1;
    void *input = ctx->input;
    void *draw = ctx->draw;
    int x = ctx->x;
    int y = ctx->y;
    int color = ctx->color;
    struct State *state = ctx->state;

    initKeyText(&text, 30);
    t = &text;
    t->draw = draw;
    t->mode = enabled;
    applyFontStyle(t, &g_title_font_0);
    if (state->current != index)
        input = 0;
    switch (event) {
    case 3:
        state->active = enabled;
        state->changed = enabled;
        switch (index) {
        case 0:
            g_title_select_list_a.fields[3] = 0;
            set_sound_mode(1);
            break;
        case 1:
            g_title_select_list_b.fields[3] = 0;
            set_sound_mode(1);
            break;
        case 2:
            title_activate_slot_cursor(g_title_slot_cursor_state);
            set_sound_mode(1);
            break;
        case 3:
            {
                int opened = (title_choice_menu_open(g_title_choice_menu_p1) == 1);
                if (!opened) {
                    set_sound_mode(0);
                    state->active = 0;
                    state->changed = 1;
                } else {
                    set_sound_mode(1);
                }
            }
            break;
        case 4:
            {
                int opened = (title_choice_menu_open(g_title_choice_menu_p2) == 1);
                if (!opened) {
                    set_sound_mode(0);
                    state->active = 0;
                    state->changed = 1;
                } else {
                    set_sound_mode(1);
                }
            }
            break;
        }
        break;
    case 4:
        switch (state->previous) {
        case 0:
            g_title_select_list_a_entry_0.index = ~g_title_select_list_a_entry_0.fields[2];
            g_title_select_list_a_entry_1.index = ~g_title_select_list_a_entry_1.fields[2];
            g_title_select_list_a_entry_2.index = ~g_title_select_list_a_entry_2.fields[2];
            break;
        case 1:
            g_title_select_list_b_entry_0.index = ~g_title_select_list_b_entry_0.fields[2];
            g_title_select_list_b_entry_1.index = ~g_title_select_list_b_entry_1.fields[2];
            break;
        case 2:
            break;
        case 3:
            title_choice_menu_invert_gauges(g_title_choice_menu_p1);
            break;
        case 4:
            title_choice_menu_invert_gauges(g_title_choice_menu_p2);
            break;
        }
        switch (state->current) {
        case 0:
            g_title_select_list_a_entry_0.index = 0;
            g_title_select_list_a_entry_1.index = 0;
            g_title_select_list_a_entry_2.index = 0;
            break;
        case 1:
            g_title_select_list_b_entry_0.index = 0;
            g_title_select_list_b_entry_1.index = 0;
            break;
        case 2:
            break;
        case 3:
            title_choice_menu_reset(g_title_choice_menu_p1);
            break;
        case 4:
            title_choice_menu_reset(g_title_choice_menu_p2);
            break;
        }
        break;
    case 0:
        if (!state->active)
            input = 0;
        switch (index) {
        case 0:
            switch (handleMenuListInput(g_title_select_list_a.fields, input)) {
            case -3:
                set_sound_mode(6);
                break;
            case -2:
                break;
            case -1:
            default:
                set_sound_mode(1);
                g_title_select_list_a.fields[3] = -1;
                state->active = 0;
                state->changed = 1;
                break;
            }
            break;
        case 1:
            switch (handleMenuListInput(g_title_select_list_b.fields, input)) {
            case -3:
                set_sound_mode(6);
                break;
            case -2:
                break;
            case -1:
            default:
                set_sound_mode(1);
                g_title_select_list_b.fields[3] = -1;
                state->active = 0;
                state->changed = 1;
                break;
            }
            break;
        case 2:
            switch (title_handle_slot_buttons(g_title_slot_cursor_state, input)) {
            case 0:
                set_sound_mode(1);
                title_deactivate_slot_cursor(g_title_slot_cursor_state);
                state->active = 0;
                state->changed = 1;
                break;
            case -1:
                break;
            }
            break;
        case 3:
            {
                char *panel = g_title_choice_menu_p1;
                switch (title_choice_menu_handle_input(panel, input)) {
                case -2:
                    title_choice_menu_close((unsigned int)panel);
                    state->active = 0;
                    state->changed = 1;
                    break;
                case -1:
                    break;
                case 0:
                    set_sound_mode(1);
                    title_choice_menu_close((unsigned int)panel);
                    state->active = 0;
                    state->changed = 1;
                    break;
                }
            }
            break;
        case 4:
            {
                char *panel = g_title_choice_menu_p2;
                switch (title_choice_menu_handle_input(panel, input)) {
                case -2:
                    title_choice_menu_close((unsigned int)panel);
                    state->active = 0;
                    state->changed = 1;
                    break;
                case -1:
                    break;
                case 0:
                    set_sound_mode(1);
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
    case 1:
        intensity = state->active ? 512 : 128;
        t->color = menu_interpolate_color(&g_title_menu_fade_base_color, &g_title_choice_menu_text_color, color, intensity);
        drawSpacedTextCentered(t, g_title_choice_headings[index], x, y + 20, 0);
        switch (index) {
        case 0:
            {
                struct MenuSliderTextContext *label;
                unsigned int c;
#if GT2_US_ARCADE
                enum { secondLabel = 19 };
#elif GT2_EARLY_JP_ARCADE_LAYOUT
                enum { secondLabel = 17 };
#else
                enum { secondLabel = 18 };
#endif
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
        case 1:
            {
                struct MenuSliderTextContext *label;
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
        case 2:
#if GT2_US_ARCADE
            title_draw_cursor((short *)g_title_slot_cursor_state, draw, x, y + 64, color);
#else
            draw_cursor_at(g_title_slot_cursor_state, draw, x, y + 64, color);
#endif
            break;
        case 3:
            draw_title_choice_menu(g_title_choice_menu_p1, draw, x, y + 46, color);
            break;
        case 4:
            draw_title_choice_menu(g_title_choice_menu_p2, draw, x, y + 46, color);
            break;
        }
        break;
    }
    return 0;
}
unsigned int g_title_choice_label_color = 0x02505050;

/* Round the read-only contribution after the compiler's switch tables. */
