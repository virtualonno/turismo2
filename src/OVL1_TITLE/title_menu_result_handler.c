#include "title_context.h"
#include "title_entry.h"
#include "title_setup.h"
extern void *card_menu_bind_transition_state(struct TitleSetup *);
extern void startScreenTransitionMode5WithBuffer(void* buffer);

void title_start_card_menu_transition(void)
{
    struct TitleSetup *setup = &g_title_menu_handler_data;
    setup->state = g_title_ctx_state;
    setup->data = g_title_font_end + 0x40000;
    setup->textures = g_title_overlay_head.work.textures;
    card_menu_bind_transition_state(setup);
    startScreenTransitionMode5WithBuffer(0);
}

int card_menu_update(unsigned int, ...);
void play_menu_sfx(int index);

unsigned int title_update_card_menu(unsigned int arg1, unsigned int arg2, unsigned int arg3, unsigned int arg4)
{
    unsigned int ret = 0;
    unsigned int cardMenuDataAddress;
    unsigned int cardMenuResult;

    cardMenuDataAddress = *(unsigned int *)&g_title_menu_ptr + 420;
    if (arg1 == 0) {
        cardMenuDataAddress = 0;
    }
    cardMenuResult = card_menu_update(cardMenuDataAddress, arg2, arg3, arg4);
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
    drawScreenTransitionLabelsAndItems(entry->data + 16);
}
