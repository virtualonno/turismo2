#include "../title_context.h"
#include "gt2_config.h"
#include "gt2_timing.h"
#include "title/title_replay_unpack.h"
#include "../title_internal.h"
#include "../title_bss_externs.h"

void title_option_selection_enter(void)
{
    struct TitleEntryContext *ctx = (struct TitleEntryContext *)g_title_menu_ptr;
    ctx->task->state = GT2_THIRD_SECOND_FRAMES;
    ctx->replay_ready = 1;
}

int title_option_selection_update(void)
{
    struct TitleEntryContext *ctx = (struct TitleEntryContext *)g_title_menu_ptr;
    int next = 0;
    if (ctx->task->state > 0 && --ctx->task->state == 0) {
        title_unpack_replay_from_entry_blocks(g_title_font_end, g_title_font_end + 0x20000, g_title_selected_option_index);
        next = 4;
    }
    return next;
}
