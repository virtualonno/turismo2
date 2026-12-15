#include "gt2_config.h"
#include "gt2_timing.h"
#include "arcade_selection.h"
#include "fade_tri.h"
#include "panel_band.h"

struct SelectionPair { short row, column; };
struct SelectionDraw;
typedef void (*SelectionCallback)(struct SelectionDraw *, int);

struct ArcadeSelection {
    short center_x, center_y, width, height;
    struct SelectionPair current;
    short column_counts[2];
    short row_count;
    struct SelectionPair previous;
    short frame;
    short slide_frames_remaining;
    short slide_axis;
    char arrow_flags;
    SelectionCallback callback;
    int callback_data, enabled_columns;
};

struct ArcadeSelectionConfig {
    short center_x, center_y, width, height;
    SelectionCallback callback;
    int callback_data;
};

void arcade_selection_init(struct ArcadeSelection *selection, const struct ArcadeSelectionConfig *config, int value)
{
    selection->center_x = config->center_x;
    selection->center_y = config->center_y;
    selection->width = config->width;
    selection->height = config->height;
    selection->callback = config->callback;
    selection->callback_data = config->callback_data;
    selection->enabled_columns = value;
    selection->current.row = 0;
    selection->current.column = 0;
    selection->frame = -1;
    selection->arrow_flags = 0;
}

void arcade_selection_set_option_counts(struct ArcadeSelection *selection, int row_count, const int *column_counts)
{
    int row_index;
    for (row_index = 0; row_index < row_count; row_index++) {
        selection->column_counts[row_index] = column_counts[row_index];
    }
    selection->row_count = row_count;
}

#define SELECTION_FRAMES GT2_FADE_FRAMES
#define SELECTION_OUT_FRAMES GT2_FADE_OUT_FRAMES
#define SELECTION_ARROW_END GT2_SELECTION_ARROW_END
#define SELECTION_ARROW_FADE GT2_ARROW_FADE_STEPS
#define SELECTION_CYCLE_END GT2_SELECTION_CYCLE_END

void arcade_selection_begin_fade_in(struct ArcadeSelection *selection)
{
    selection->previous.row = -1;
    selection->previous.column = -1;
    selection->frame = 0;
    selection->slide_frames_remaining = 0;
}

void arcade_selection_skip_fade_in(struct ArcadeSelection *selection)
{
    if (selection->frame < SELECTION_FRAMES)
        selection->frame = SELECTION_FRAMES;
    selection->previous.row = -1;
    selection->previous.column = -1;
    selection->slide_frames_remaining = 0;
}

void arcade_selection_begin_fade_out(struct ArcadeSelection *selection)
{
    selection->frame = -SELECTION_OUT_FRAMES - 1;
}

typedef struct {
    unsigned char pad_0x0[4];
    unsigned int pressed_buttons;
    unsigned char pad_0x8[4];
    unsigned int repeat_buttons;
} ArcadeSelectionInput;

/* Steps carousel fade-in and slide-axis interpolation for arcade icon grids,
 * handling directional wrap-around, confirm, and cancel button edges. */
int arcade_selection_update(struct ArcadeSelection *selection, ArcadeSelectionInput *input)
{
    int result = -2;
    int slide_ticks, row, candidate_index, previous_index;
    unsigned int keys;
    if (selection->frame < 0) {
        if (selection->frame < -1) {
            selection->frame++;
        }
        return -2;
    }
    if (++selection->frame >= SELECTION_CYCLE_END) {
        selection->frame = SELECTION_FRAMES;
    }
    slide_ticks = 1;
    if (selection->slide_axis == 1) {
        slide_ticks = 2;
    }
    candidate_index = 0;
    do {
    tick:
        if (candidate_index < slide_ticks) {
            if (selection->slide_frames_remaining > 0) {
                selection->slide_frames_remaining--;
            }
            if (selection->slide_frames_remaining < 0) {
                selection->slide_frames_remaining++;
            }
            if (!selection->slide_frames_remaining) {
                struct SelectionPair *previous_entry = &selection->previous;
                previous_entry->row = -1;
                previous_entry->column = -1;
            }
            candidate_index++;
            goto tick;
        }
    } while (0);
    if (selection->enabled_columns && !((char *)selection->enabled_columns)[candidate_index = selection->current.column]) {
        candidate_index = selection->column_counts[selection->current.row];
        previous_index = 0;
    scan:
        if (candidate_index > previous_index) {
            if (!((char *)selection->enabled_columns)[previous_index]) {
                previous_index++;
                goto scan;
            }
            selection->current.column = previous_index;
        }
    }
    selection->arrow_flags = 0;
    if (input) {
        keys = input->pressed_buttons;
        row = selection->current.row;
        if (keys & 1280) {
            return -1;
        }
        if (keys & 2560) {
            return selection->current.column;
        }
        keys |= input->repeat_buttons;
        if (selection->column_counts[row] > 1) {
            candidate_index = previous_index = selection->current.column;
            selection->arrow_flags = 1;
            if (keys & 4) {
            left:
                if (--candidate_index < 0) {
                    candidate_index = selection->column_counts[row] - 1;
                }
                if (selection->enabled_columns && !((char *)selection->enabled_columns)[candidate_index]) {
                    goto left;
                }
                if (candidate_index != previous_index) {
                    result = -3;
                    selection->previous.row = row;
                    selection->previous.column = previous_index;
                    selection->slide_frames_remaining = -SELECTION_FRAMES;
                    selection->slide_axis = 0;
                }
            }
            if (keys & 8) {
            right:
                if (++candidate_index >= selection->column_counts[row]) {
                    candidate_index = 0;
                }
                if (selection->enabled_columns && !((char *)selection->enabled_columns)[candidate_index]) {
                    goto right;
                }
                if (candidate_index != previous_index) {
                    result = -3;
                    selection->previous.row = row;
                    selection->previous.column = previous_index;
                    selection->slide_frames_remaining = SELECTION_FRAMES;
                    selection->slide_axis = 0;
                }
            }
            selection->current.column = candidate_index;
        }
        if (selection->row_count > 1) {
            candidate_index = selection->current.row;
            row = candidate_index;
            previous_index = (short)candidate_index;
            if (keys & 1) {
                if (--candidate_index < 0) {
                    candidate_index = 0;
                }
                if (candidate_index != previous_index) {
                    result = -3;
                    selection->previous.row = previous_index;
                    selection->previous.column = previous_index = selection->current.column;
                    selection->slide_frames_remaining = -SELECTION_FRAMES;
                    selection->slide_axis = 1;
                }
            }
            if (keys & 2) {
                if (++candidate_index >= selection->row_count) {
                    candidate_index = selection->row_count - 1;
                }
                if (candidate_index != selection->current.row) {
                    result = -3;
                    selection->previous.row = row;
                    selection->previous.column = previous_index = selection->current.column;
                    selection->slide_frames_remaining = SELECTION_FRAMES;
                    selection->slide_axis = 1;
                }
            }
            selection->current.row = candidate_index;
        }
    }
    return result;
}

int arcade_selection_get_alpha(struct ArcadeSelection *selection)
{
    int alpha = 0;
    if (selection->frame < -1)
        alpha = (~selection->frame << 7) / SELECTION_OUT_FRAMES;
    if (selection->frame > 0) {
        alpha = 128;
        if (selection->frame < SELECTION_FRAMES)
            alpha = (selection->frame << 7) / SELECTION_FRAMES;
    }
    return alpha;
}

struct SelectionDraw {
    struct ArcadeSelection *selection;
    unsigned long *ot;
    short x, y, shade;
    struct SelectionPair entry;
    int callback_data;
};
extern void arcade_draw_band(void *orderingTable, void *bandRect);
extern unsigned long *gpu_alloc_draw_mode(unsigned long *ot, int mode);
extern void *gpu_alloc_flat_triangle(void *ot, long color);
void arcade_selection_draw(struct ArcadeSelection *s, unsigned long *ot)
{
    int x = s->center_x, y = s->center_y;
    int panel_width = s->width, panel_height = s->height;
    int animation_step, alpha, offset_x, offset_y, extra_offset_x, extra_offset_y;
    struct PanelBand band;
    struct SelectionDraw draw;
    struct FadeTri *arrow_triangle;
    draw.selection = s;
    draw.ot = ot;
    draw.y = y;
    draw.callback_data = s->callback_data;
    if (s->frame < 0) {
        if (s->frame < -1) {
            int fade_out_frames_remaining = ~s->frame;
            animation_step = s->frame + SELECTION_OUT_FRAMES + 1;
            offset_x = panel_width * animation_step / SELECTION_OUT_FRAMES;
            extra_offset_x = (panel_width >> 1) * animation_step / SELECTION_OUT_FRAMES;
            panel_height = panel_height * fade_out_frames_remaining / SELECTION_OUT_FRAMES;
            alpha = (fade_out_frames_remaining << 7) / SELECTION_OUT_FRAMES;
            band.x = x - (panel_width >> 1) + offset_x;
            band.w = panel_width + extra_offset_x - offset_x;
            band.y = y - (panel_height >> 1);
            band.h = panel_height;
            band.left = 0;
            band.right = alpha;
            arcade_draw_band(ot, &band);
            band.x = x - (panel_width >> 1) - extra_offset_x;
            band.left = alpha;
            band.right = 0;
            arcade_draw_band(ot, &band);
            gpu_alloc_draw_mode(ot, 32);
            draw.x = x;
            draw.shade = alpha;
            draw.entry.row = -1;
            draw.entry.column = -1;
            s->callback(&draw, -1);
        }
        return;
    }
    if (s->frame >= SELECTION_FRAMES) {
        int flags = s->arrow_flags;
        if (flags & 1) {
            animation_step = SELECTION_ARROW_END - s->frame;
            if (animation_step > SELECTION_ARROW_FADE) animation_step = SELECTION_ARROW_FADE;
            if (animation_step < 0) animation_step = 0;
            alpha = animation_step * 255 / SELECTION_ARROW_FADE;
            offset_x = (s->width >> 1) + 8;
            arrow_triangle = gpu_alloc_flat_triangle(ot, alpha | (alpha >> 1) << 8 | 0x2000000);
            arrow_triangle->x0 = x + offset_x + 6;
            arrow_triangle->x1 = x + offset_x;
            arrow_triangle->x2 = x + offset_x;
            arrow_triangle->y0 = y;
            arrow_triangle->y1 = y + 10;
            arrow_triangle->y2 = y - 10;
            arrow_triangle = gpu_alloc_flat_triangle(ot, alpha | (alpha >> 1) << 8 | 0x2000000);
            arrow_triangle->x0 = x - offset_x - 6;
            arrow_triangle->x1 = x - offset_x;
            arrow_triangle->x2 = x - offset_x;
            arrow_triangle->y0 = y;
            arrow_triangle->y1 = y + 10;
            arrow_triangle->y2 = y - 10;
            gpu_alloc_draw_mode(ot, 32);
        }
    }
    if ((s->frame >= SELECTION_FRAMES) & (s->row_count >= 2)) {
        animation_step = SELECTION_ARROW_END - s->frame;
        if (animation_step > SELECTION_ARROW_FADE) animation_step = SELECTION_ARROW_FADE;
        if (animation_step < 0) animation_step = 0;
        alpha = animation_step * 255 / SELECTION_ARROW_FADE;
        offset_x = (s->height >> 1) + 6;
        if (s->current.row > 0) {
            arrow_triangle = gpu_alloc_flat_triangle(ot, alpha | (alpha >> 1) << 8 | 0x2000000);
            arrow_triangle->x0 = x;
            arrow_triangle->x1 = x + 6;
            arrow_triangle->x2 = x - 6;
            arrow_triangle->y0 = y - offset_x - 8;
            arrow_triangle->y1 = y - offset_x;
            arrow_triangle->y2 = y - offset_x;
        }
        if (s->current.row < s->row_count - 1) {
            arrow_triangle = gpu_alloc_flat_triangle(ot, alpha | (alpha >> 1) << 8 | 0x2000000);
            arrow_triangle->x0 = x;
            arrow_triangle->x1 = x + 6;
            arrow_triangle->x2 = x - 6;
            arrow_triangle->y0 = y + offset_x + 8;
            arrow_triangle->y1 = y + offset_x;
            arrow_triangle->y2 = y + offset_x;
        }
        gpu_alloc_draw_mode(ot, 32);
    }
    alpha = 128;
    if (s->frame < SELECTION_FRAMES) alpha = s->frame * 128 / SELECTION_FRAMES;
    animation_step = s->slide_frames_remaining;
    offset_x = s->width * animation_step / SELECTION_FRAMES;
    offset_y = s->height * animation_step / SELECTION_FRAMES;
    extra_offset_x = -s->width;
    extra_offset_y = -s->height;
    if (animation_step < 0) { animation_step = -animation_step; extra_offset_x = s->width; extra_offset_y = s->height; }
    animation_step = SELECTION_FRAMES - animation_step;
    alpha = alpha * animation_step / SELECTION_FRAMES;
    if (s->slide_axis == 1) { offset_x = 0; extra_offset_x = 0; }
    else { offset_y = 0; extra_offset_y = 0; }
    if (s->previous.column >= 0) {
        draw.x = x + offset_x + extra_offset_x;
        draw.y = y + offset_y + extra_offset_y;
        draw.shade = 128 - alpha;
        draw.entry = s->previous;
        s->callback(&draw, s->current.column);
    }
    draw.x = x + offset_x;
    draw.y = y + offset_y;
    draw.shade = alpha;
    draw.entry = s->current;
    s->callback(&draw, s->current.column);
}
