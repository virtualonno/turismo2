#include "title_context.h"
#include "race_game_state.h"
#include "gt2_config.h"
#include "gt2_timing.h"
#include "title_entry_callbacks.h"
#include "title_hooks.h"


void title_record_set_callback(TitleRecord *rec, TitleCallback callback, void *context)
{
    rec->index = 0;
    rec->unkA = -1;
    rec->unkF = 0;
    rec->inputDisabled = 0;
    rec->callback = callback;
    rec->context = context;
    rec->skipInputOnce = 0;
}

void title_record_start_fade_in(TitleRecord *rec)
{
    rec->unkA = 0;
    rec->unkC = 0;
    rec->unkE = -1;
}

#define TITLE_FADE_IN GT2_FADE_FRAMES
#define TITLE_FADE_OUT GT2_FADE_OUT_FRAMES
#define TITLE_ARROW_CYCLE GT2_TITLE_BLINK_PERIOD

typedef struct TitleCallbackArgs {
    TitleRecord *rec;
    void *pad;
    void *ot;
    short x;
    short y;
    short alpha;
} TitleCallbackArgs;

void title_record_start_fade_out(TitleRecord *rec)
{
    rec->unkA = -(TITLE_FADE_OUT + 1);
}

extern void menu_draw_fading_horizontal_arrow(void *unused, void *ot, int x, int y, int w, int h, int t);
extern unsigned long *gpu_alloc_draw_mode(unsigned long *ot, int mode);

int title_record_handle_input(TitleRecord *rec, char *pad, char *pad2, int flag)
{
    TitleCallbackArgs args;
    int ret = -2;
    unsigned int buttons;
    int i;

    args.rec = rec;
    args.pad = pad;
    if (rec->unkA < 0) {
        if (rec->unkA < -1)
            rec->unkA++;
        return -2;
    }
    if (++rec->unkA >= TITLE_FADE_IN + TITLE_ARROW_CYCLE)
        rec->unkA = TITLE_FADE_IN;
    if (rec->unkC > 0)
        rec->unkC--;
    if (rec->unkC < 0)
        rec->unkC++;
    if (rec->unkC == 0)
        rec->unkE = -1;
    if (rec->unkE >= 0)
        rec->callback(0, &args, rec->unkE);
    rec->callback(0, &args, rec->index);
    if (rec->skipInputOnce) {
        rec->skipInputOnce = 0;
        return -2;
    }
    rec->unkF = 0;
    if ((pad != 0) & (rec->inputDisabled == 0)) {
        buttons = ((unsigned int *)pad)[1];
        if (buttons & 0x500)
            return -1;
        if (!flag)
            buttons = ((unsigned int *)pad2)[1];
        if (buttons & 0xa00) {
            rec->callback(3, &args, rec->index);
            return rec->index;
        }
        buttons = ((unsigned int *)pad)[1] | ((unsigned int *)pad)[3];
        if (rec->count >= 2) {
            rec->unkF = 1;
            i = rec->index;
            if (buttons & 4) {
                rec->unkE = i;
                ret = -3;
                if (--i < 0)
                    i = rec->count - 1;
                rec->unkC = -TITLE_FADE_IN;
                rec->index = i;
                rec->callback(4, &args, rec->index);
            }
            if (buttons & 8) {
                rec->unkE = i;
                ret = -3;
                if (rec->count <= ++i)
                    i = 0;
                rec->unkC = TITLE_FADE_IN;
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
    if (rec->unkA < -1)
        alpha = ((-1 - rec->unkA) << 7) / TITLE_FADE_OUT;
    if (rec->unkA > 0) {
        alpha = 128;
        if (rec->unkA < TITLE_FADE_IN)
            alpha = (rec->unkA << 7) / TITLE_FADE_IN;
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
    args.ot = (void *)ot;
    args.y = y;
    t = ((TitleRecord *)rec)->unkA - TITLE_FADE_IN;
    if (((TitleRecord *)rec)->unkA < 0) {
        if (((TitleRecord *)rec)->unkA < -1) {
            alpha = ((-1 - ((TitleRecord *)rec)->unkA) << 7) / TITLE_FADE_OUT;
            args.x = x;
            args.alpha = alpha;
            ((TitleRecord *)rec)->callback(1, &args, ((TitleRecord *)rec)->index);
        }
        return;
    }
    if (t >= 0) {
        int flags = ((TitleRecord *)rec)->unkF;

        if (flags & 1) {
            char arrow[8];

            offset = (((TitleRecord *)rec)->w >> 1) + 8;
            menu_draw_fading_horizontal_arrow(arrow, (void *)ot, x + offset + 6, y, 6, 10, t);
            menu_draw_fading_horizontal_arrow(arrow, (void *)ot, x - offset - 6, y, -6, 10, t);
            gpu_alloc_draw_mode((unsigned long *)ot, 32);
        }
    }
    alpha = 128;
    if (((TitleRecord *)rec)->unkA < TITLE_FADE_IN)
        alpha = (((TitleRecord *)rec)->unkA << 7) / TITLE_FADE_IN;
    offset = ((TitleRecord *)rec)->w * ((TitleRecord *)rec)->unkC / TITLE_FADE_IN;
    slide = ((TitleRecord *)rec)->unkC;
    dir = -((TitleRecord *)rec)->w;
    if (slide < 0) {
        slide = -slide;
        dir = ((TitleRecord *)rec)->w;
    }
    slide = TITLE_FADE_IN - slide;
    alpha = alpha * slide / TITLE_FADE_IN;
    if (((TitleRecord *)rec)->unkE >= 0) {
        args.x = x + offset + dir;
        args.alpha = 128 - alpha;
        ((TitleRecord *)rec)->callback(1, &args, ((TitleRecord *)rec)->unkE);
    }
    args.x = x + offset / 2;
    args.alpha = alpha;
    ((TitleRecord *)rec)->callback(1, &args, ((TitleRecord *)rec)->index);
}

struct TitleEntry {
#if GT2_US_ARCADE
    char data[1976];
#elif GT2_EARLY_JP_ARCADE_LAYOUT
    char data[1909];
#else
    char data[1961];
#endif
};
struct GlobalText;
extern struct GlobalText g_global_text_table;
extern const char g_title_global_text_data[];
extern void load_overlay_with_callback(const char *, void *);
void title_load_selected_global_text(void)
{
    struct TitleEntry entries[8];
    load_overlay_with_callback(g_title_global_text_data, entries);
    *(struct TitleEntry *)&g_global_text_table = entries[g_game_state.pad_00];
}

const char g_title_global_text_data[] = {
#if GT2_EARLY_JP_ARCADE_LAYOUT
#include "content/title_global_text_jp_arcade.inc"
#elif GT2_US_ARCADE
#include "content/title_global_text_us_arcade.inc"
#else
#include "content/title_global_text.inc"
#endif
};

#include "title.h"

extern void set_mode_flag__8BaseMenu(void *menu);

void title_init_timer_task(int param)
{
    struct TitleTask *task = ((struct TitleEntryContext *)g_title_menu_ptr)->task;

    task->state = GT2_THIRD_SECOND_FRAMES;
    task->param = param;
    set_mode_flag__8BaseMenu((void *)7);
}
