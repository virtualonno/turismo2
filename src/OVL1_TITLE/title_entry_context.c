#include "title_context.h"
#include "gt2_config.h"
#include "gt2_timing.h"
#include "title_replay_unpack.h"

struct TitleEntry {
    char pad[20];
    int transition_frames_remaining;
};
struct TitleEntryContext {
    char pad[452];
    struct TitleEntry *entry;
    char pad_1c8[84];
    unsigned char field_21c;
};
void title_option_selection_enter(void)
{
    struct TitleEntryContext *ctx = (struct TitleEntryContext *)g_title_menu_ptr;
    ctx->entry->transition_frames_remaining = GT2_THIRD_SECOND_FRAMES;
    ctx->field_21c = 1;
}

extern int g_title_selected_option_index;

int title_option_selection_update(void)
{
    struct TitleEntryContext *ctx = (struct TitleEntryContext *)g_title_menu_ptr;
    int next = 0;
    if (ctx->entry->transition_frames_remaining > 0 && --ctx->entry->transition_frames_remaining == 0) {
        title_unpack_replay_from_entry_blocks(g_title_font_end, g_title_font_end + 0x20000, g_title_selected_option_index);
        next = 4;
    }
    return next;
}
