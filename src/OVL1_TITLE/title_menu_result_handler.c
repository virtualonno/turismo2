#include "title_context.h"
#include "title_entry.h"
#include "title_setup.h"
#include "screen_transition_modes.h"
#include "title_internal.h"

void title_start_card_menu_transition(void)
{
    struct TitleSetup *setup = &g_title_menu_handler_data;
    setup->state = g_title_ctx_state;
    setup->data = g_title_font_end + 0x40000;
    setup->textures = g_title_overlay_head.work.textures;
    card_menu_bind_transition_state(setup);
    startScreenTransitionMode5WithBuffer(0);
}

unsigned int title_update_card_menu(unsigned int active, unsigned int unused_a, unsigned int unused_b, unsigned int unused_c)
{
    unsigned int ret = 0;
    unsigned int cardMenuDataAddress;
    unsigned int cardMenuResult;

    cardMenuDataAddress = *(unsigned int *)&g_title_menu_ptr + 420;
    if (active == 0) {
        cardMenuDataAddress = 0;
    }
    cardMenuResult = card_menu_update((void *)cardMenuDataAddress, unused_a, unused_b, unused_c);
    switch (cardMenuResult) {
    case 0:
        break;
    case 1:
        play_menu_sfx(4);
        ret = 2;
        break;
    }
    return ret;
}

void title_draw_entry_transition_labels_and_items(struct TitleEntry *entry)
{
    drawScreenTransitionLabelsAndItems((unsigned long *)(entry->data + 16));
}
