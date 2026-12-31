#include "../title_context.h"
#include "race/race_game_state.h"
#include "gt2_config.h"
#include "gt2_text_layout.h"
#include "gt2_timing.h"
#include "title/title_entry_callbacks.h"
#include "title/title_hooks.h"
#include "title/title.h"
#include "../title_internal.h"


void title_record_set_callback(TitleRecord *rec, TitleCallback callback, void *context)
{
    rec->index = 0;
    rec->fadeTimer = -1;
    rec->activeFlag = 0;
    rec->inputDisabled = 0;
    rec->callback = callback;
    rec->context = context;
    rec->skipInputOnce = 0;
}

void title_record_start_fade_in(TitleRecord *rec)
{
    rec->fadeTimer = 0;
    rec->slideTimer = 0;
    rec->prevIndex = -1;
}

#define TITLE_FADE_IN GT2_FADE_FRAMES
#define TITLE_FADE_OUT GT2_FADE_OUT_FRAMES
#define TITLE_ARROW_CYCLE GT2_TITLE_BLINK_PERIOD

typedef struct TitleCallbackArgs {
    TitleRecord *rec;
    char *controller;
    unsigned long *ot;
    short x;
    short y;
    short alpha;
} TitleCallbackArgs;

void title_record_start_fade_out(TitleRecord *rec)
{
    rec->fadeTimer = -(TITLE_FADE_OUT + 1);
}

int title_record_handle_input(TitleRecord *rec, char *pad, char *secondary_input, int flag)
{
    TitleCallbackArgs args;
    int ret = -2;
    unsigned int buttons;
    int i;

    args.rec = rec;
    args.controller = pad;
    if (rec->fadeTimer < 0) {
        if (rec->fadeTimer < -1)
            rec->fadeTimer++;
        return -2;
    }
    if (++rec->fadeTimer >= TITLE_FADE_IN + TITLE_ARROW_CYCLE)
        rec->fadeTimer = TITLE_FADE_IN;
    if (rec->slideTimer > 0)
        rec->slideTimer--;
    if (rec->slideTimer < 0)
        rec->slideTimer++;
    if (rec->slideTimer == 0)
        rec->prevIndex = -1;
    if (rec->prevIndex >= 0)
        rec->callback(0, &args, rec->prevIndex);
    rec->callback(0, &args, rec->index);
    if (rec->skipInputOnce) {
        rec->skipInputOnce = 0;
        return -2;
    }
    rec->activeFlag = 0;
    if ((pad != 0) & (rec->inputDisabled == 0)) {
        buttons = ((unsigned int *)pad)[1];
        if (buttons & 0x500)
            return -1;
        if (!flag)
            buttons = ((unsigned int *)secondary_input)[1];
        if (buttons & 0xa00) {
            rec->callback(3, &args, rec->index);
            return rec->index;
        }
        buttons = ((unsigned int *)pad)[1] | ((unsigned int *)pad)[3];
        if (rec->count >= 2) {
            rec->activeFlag = 1;
            i = rec->index;
            if (buttons & 4) {
                rec->prevIndex = i;
                ret = -3;
                if (--i < 0)
                    i = rec->count - 1;
                rec->slideTimer = -TITLE_FADE_IN;
                rec->index = i;
                rec->callback(4, &args, rec->index);
            }
            if (buttons & 8) {
                rec->prevIndex = i;
                ret = -3;
                if (rec->count <= ++i)
                    i = 0;
                rec->slideTimer = TITLE_FADE_IN;
                rec->index = i;
                rec->callback(4, &args, rec->index);
            }
        }
    }
    return ret;
}

int title_record_get_fade_alpha(TitleRecord *rec)
{
    int alpha = 0;
    if (rec->fadeTimer < -1)
        alpha = ((-1 - rec->fadeTimer) << 7) / TITLE_FADE_OUT;
    if (rec->fadeTimer > 0) {
        alpha = 128;
        if (rec->fadeTimer < TITLE_FADE_IN)
            alpha = (rec->fadeTimer << 7) / TITLE_FADE_IN;
    }
    return alpha;
}

void title_record_draw(short *rec, int ot)
{
    TitleCallbackArgs args;
    int x = ((TitleRecord *)rec)->x;
    int y = ((TitleRecord *)rec)->y;
    int t;
    int alpha;
    int offset;
    int dir;
    int slide;

    args.rec = (TitleRecord *)rec;
    args.ot = (unsigned long *)ot;
    args.y = y;
    t = ((TitleRecord *)rec)->fadeTimer - TITLE_FADE_IN;
    if (((TitleRecord *)rec)->fadeTimer < 0) {
        if (((TitleRecord *)rec)->fadeTimer < -1) {
            alpha = ((-1 - ((TitleRecord *)rec)->fadeTimer) << 7) / TITLE_FADE_OUT;
            args.x = x;
            args.alpha = alpha;
            ((TitleRecord *)rec)->callback(1, &args, ((TitleRecord *)rec)->index);
        }
        return;
    }
    if (t >= 0) {
        int flags = ((TitleRecord *)rec)->activeFlag;

        if (flags & 1) {
            char arrow[8];

            offset = (((TitleRecord *)rec)->w >> 1) + 8;
            menu_draw_fading_horizontal_arrow(arrow, (unsigned long *)ot, x + offset + 6, y, 6, 10, t);
            menu_draw_fading_horizontal_arrow(arrow, (unsigned long *)ot, x - offset - 6, y, -6, 10, t);
            gpu_alloc_draw_mode((unsigned long *)ot, 32);
        }
    }
    alpha = 128;
    if (((TitleRecord *)rec)->fadeTimer < TITLE_FADE_IN)
        alpha = (((TitleRecord *)rec)->fadeTimer << 7) / TITLE_FADE_IN;
    offset = ((TitleRecord *)rec)->w * ((TitleRecord *)rec)->slideTimer / TITLE_FADE_IN;
    slide = ((TitleRecord *)rec)->slideTimer;
    dir = -((TitleRecord *)rec)->w;
    if (slide < 0) {
        slide = -slide;
        dir = ((TitleRecord *)rec)->w;
    }
    slide = TITLE_FADE_IN - slide;
    alpha = alpha * slide / TITLE_FADE_IN;
    if (((TitleRecord *)rec)->prevIndex >= 0) {
        args.x = x + offset + dir;
        args.alpha = 128 - alpha;
        ((TitleRecord *)rec)->callback(1, &args, ((TitleRecord *)rec)->prevIndex);
    }
    args.x = x + offset / 2;
    args.alpha = alpha;
    ((TitleRecord *)rec)->callback(1, &args, ((TitleRecord *)rec)->index);
}

struct TitleGlobalTextEntry {
    char data[GT2_GLOBAL_TEXT_RECORD_BYTES];
};
void title_load_selected_global_text(void)
{
    struct TitleGlobalTextEntry entries[8];
    load_overlay_with_callback(g_title_global_text_data, entries);
    *(struct TitleGlobalTextEntry *)&g_global_text_table = entries[g_game_state.language_id];
}

const char g_title_global_text_data[] = {
#if GT2_HAS_COMPACT_MENU_TEXT
#include "content/title_global_text_jp_arcade.inc"
#elif GT2_HAS_WIDE_MENU_TEXT
#include "content/title_global_text_us_arcade.inc"
#else
#include "content/title_global_text.inc"
#endif
};


void title_init_timer_task(int param)
{
    struct TitleTask *task = ((struct TitleEntryContext *)g_title_menu_ptr)->task;

    task->state = GT2_THIRD_SECOND_FRAMES;
    task->param = param;
    set_mode_flag__8BaseMenu(7);
}
