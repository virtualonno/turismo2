#include "gt2_config.h"
#include "gt2_timing.h"
#include "menu/key_box.h"
#include "menu/menu_arrows_and_transitions.h"
#include "../resident_internal.h"

struct UiList {
    short count;
    unsigned short wrap_flags;
    short page_step;
    short cursor;
    short width;
    short height;
    short row_spacing;
    signed char arrow_w;
    signed char arrow_h;
    short x;
    short y;
    unsigned char ui_list_position_reserved[2];
    unsigned short flags;
    unsigned char ui_list_flags_state[6];
    signed char active;
    unsigned char ui_list_active_reserved[1];
    short step;
    short blink;
    unsigned char ui_list_focus_reserved[2];
    short focus;
    int (*callback)(int, void *, int);
};

struct UiListEvent {
    struct UiList *list;
    unsigned long *ot;
    unsigned char ui_event_position_reserved[4];
    short x;
    short y;
    short bright;
    short row;
    unsigned char enabled;
};

#define LIST_STEPS GT2_REPLAY_TIMER_TICKS
#define LIST_BLINK GT2_REFRESH_HZ

/* Renders a visible window of vertically scrolling UI rows with interpolated
 * scroll offset, animated cursor highlight box, and top/bottom scroll arrows. */
void draw_ui_list(struct UiList *list, unsigned long *ot)
{
    struct UiListEvent row_event;
    KeyBox selection_box;
    int arrow;
    int cursor, visible_rows, rows_above_cursor, rows_from_cursor;
    int y, first_row_index, item_index, row_brightness;
    int row_limit, entering_row_index, leaving_row_index, fade_in, fade_out, row_pitch;
    int arrow_focus, x;

    cursor = list->cursor;
    visible_rows = list->page_step;
    row_pitch = list->row_spacing + list->height;
    row_event.list = list;
    row_event.ot = ot;
    row_event.row = 0;
    row_limit = visible_rows;
    entering_row_index = -1;
    leaving_row_index = -1;
    y = list->y + list->step * (list->height + list->row_spacing) / LIST_STEPS;
    rows_above_cursor = visible_rows >> 1;
    rows_from_cursor = visible_rows - rows_above_cursor;
    fade_out = (list->step << 7) / LIST_STEPS;
    if (fade_out < 0) {
        fade_out = -fade_out;
    }
    fade_in = 128 - fade_out;
    first_row_index = cursor - rows_above_cursor;
    if (first_row_index + visible_rows >= list->count) {
        first_row_index = list->count - visible_rows;
    }
    if (first_row_index < 0) {
        first_row_index = 0;
    }
    if (list->step < 0) {
        leaving_row_index = cursor + rows_from_cursor;
        entering_row_index = cursor - rows_above_cursor;
        if (entering_row_index >= list->count - visible_rows) {
            entering_row_index = -1;
        }
        if (leaving_row_index < visible_rows) {
            leaving_row_index = -1;
        }
        row_limit = visible_rows + 1;
        if (cursor == list->count - 1) {
            entering_row_index = list->count - visible_rows;
            if (visible_rows >= list->count) {
                row_limit = list->page_step;
                y = list->y;
                entering_row_index = -1;
            }
        } else if ((cursor < rows_above_cursor) | (cursor >= list->count - rows_from_cursor)) {
            row_limit = visible_rows;
            y = list->y;
        }
    }
    if (list->step > 0) {
        entering_row_index = cursor + rows_from_cursor - 1;
        leaving_row_index = cursor - rows_above_cursor - 1;
        if (entering_row_index < visible_rows) {
            entering_row_index = -1;
        }
        if (leaving_row_index >= list->count - visible_rows) {
            leaving_row_index = -1;
        }
        row_limit++;
        y -= row_pitch;
        first_row_index--;
        if (cursor == 0) {
            first_row_index = -1;
            row_limit = visible_rows + 1;
            entering_row_index = visible_rows + first_row_index;
            if (visible_rows >= list->count) {
                y = list->y;
                row_limit = visible_rows;
                entering_row_index = first_row_index;
                first_row_index = 0;
            }
        } else if ((cursor <= rows_above_cursor) | (cursor > list->count - rows_from_cursor)) {
            first_row_index++;
            row_limit = visible_rows;
            y = list->y;
        }
    }
    row_limit += first_row_index;
    y += list->height >> 1;
    for (item_index = first_row_index; ; item_index++, y += row_pitch) {
        if (item_index < row_limit) {
            if ((item_index >= 0) & (item_index < list->count)) {
                if (((item_index == cursor) & (list->focus >= 0)) && (list->wrap_flags & 8)) {
                    selection_box.rect.x = list->x;
                    selection_box.rect.y = y;
                    selection_box.rect.y = y - (list->height >> 1);
                    selection_box.rect.w = list->width;
                    selection_box.rect.h = list->height;
                    selection_box.dark = 0xf0f0f;
                    selection_box.light = 0x363636;
                    drawAnimatedKeyBoxHighlight(ot, &selection_box, (list->blink << 7) / LIST_BLINK);
                }
                row_brightness = 128;
                if (item_index == entering_row_index) {
                    row_brightness = fade_in;
                }
                if (item_index == leaving_row_index) {
                    row_brightness = fade_out;
                }
                row_event.enabled = 1;
                if (!list->callback(8, &row_event, item_index)) {
                    row_brightness >>= 1;
                    row_event.enabled = 0;
                }
                row_event.bright = row_brightness;
                row_event.x = list->x;
                row_event.y = y;
                if (!(list->flags & 0x10)) {
                    list->callback(4, &row_event, item_index);
                }
                row_event.row++;
            }
        } else {
            break;
        }
    }
    if (list->focus >= 0 && list->active) {
        arrow_focus = list->focus;
        if (list->wrap_flags & 0x20) {
            arrow_focus = 0;
        }
        x = list->x;
        if (first_row_index > 0) {
            menu_draw_fading_vertical_arrow(&arrow, ot, x, list->y - list->row_spacing, list->arrow_w, -list->arrow_h, arrow_focus);
        }
        if (row_limit < list->count) {
            menu_draw_fading_vertical_arrow(&arrow, ot, x, list->y + row_pitch * visible_rows, list->arrow_w, list->arrow_h, arrow_focus);
        }
        gpu_alloc_draw_mode(ot, 32);
    }
}
