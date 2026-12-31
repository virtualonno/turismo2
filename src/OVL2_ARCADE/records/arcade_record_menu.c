#include "menu/menu_draw.h"
#include "gt2_config.h"
#include "gt2_timing.h"
#include "arcade/arcade_hooks.h"
#include "arcade/arcade_record_menu.h"
#include "arcade/arcade_record_view.h"
#include "menu/menu_display.h"
#include "race_ui/race_key_text.h"
#include "menu/screen_transition.h"
#include "race/race_block_base.h"
#include "arcade/record_view_entry.h"
#include "../arcade_internal.h"

enum {
    ARCADE_RECORD_MENU_EVENT_SELECT = 8,
    ARCADE_RECORD_MENU_EVENT_CLOSE = 10,
    ARCADE_RECORD_MENU_EVENT_CANCEL = -1
};

static TitleMenuStyle g_record_style = {
    0x0010009c, GT2_GAUGE_FRAMES, 0, { 0x02783618, 0x02000000, 0x02dedede, 0x02000000 },
    0, 0
};
static unsigned int g_record_error_menu_cfg[] = {
    0x017c00b0, (unsigned int)g_arcade_record_item0_prompt, (unsigned int)g_arcade_record_shared_first_choice, (unsigned int)g_arcade_record_shared_second_choice,
    0x020000c0, 0x02c8c8c8, 0x020000c0, 0x02a08c78,
    0x0001000c, 16, (unsigned int)&g_record_second, 6
};
static unsigned int g_record_port_select_menu_cfg[] = {
    0x017c00b0, (unsigned int)g_arcade_record_item1_prompt, (unsigned int)g_arcade_record_item1_first_choice, (unsigned int)g_arcade_record_item1_second_choice,
    0x020c82aa, 0x02c8c8c8, 0x0280400c, 0x02a08c78,
    0x0001000c, 16, (unsigned int)&g_record_second, 6
};
static unsigned int g_record_unavailable_card_menu_cfg[] = {
    0x017c00b0, (unsigned int)g_arcade_record_item2_prompt, (unsigned int)g_arcade_record_shared_first_choice, (unsigned int)g_arcade_record_shared_second_choice,
    0x020c82aa, 0x02c8c8c8, 0x020c4080, 0x02a08c78,
    0x0001000c, 16, (unsigned int)&g_record_second, 6
};
static unsigned int g_record_load_result_menu_cfg[] = {
    0x017c00b0, (unsigned int)g_arcade_record_item3_prompt, (unsigned int)g_arcade_record_shared_first_choice, (unsigned int)g_arcade_record_shared_second_choice,
    0x020c82aa, 0x02c8c8c8, 0x0280400c, 0x02a08c78,
    0x0001000c, 16, (unsigned int)&g_record_second, 6
};
static unsigned int g_record_confirm_load_menu_cfg[] = {
    0x017c00b0, (unsigned int)g_arcade_record_item4_prompt, (unsigned int)g_race_result_slot_notice_first_choice, (unsigned int)g_race_result_slot_notice_second_choice,
    0x020c82aa, 0x02c8c8c8, 0x0280400c, 0x02a08c78,
    0x0001000c, 16, (unsigned int)&g_record_second, 6
};
static TitleMenuLayout g_record_layout = {
    { 0x01180060, 0x00180004, 5, 0x0090500c }
};
static char *g_record_gauge_labels[] = { g_arcade_record_gauge_label_0, g_arcade_record_gauge_label_1 };

static unsigned int (*g_record_handlers[9])() = {
    (unsigned int (*)())arcade_record_wait_initial_delay, (unsigned int (*)())arcade_record_handle_error_prompt, (unsigned int (*)())arcade_record_select_card_port, (unsigned int (*)())arcade_record_check_card_status,
    (unsigned int (*)())arcade_record_handle_unavailable_card, (unsigned int (*)())arcade_record_handle_missing_save, (unsigned int (*)())arcade_record_confirm_load, (unsigned int (*)())arcade_record_read_card_block,
    (unsigned int (*)())arcade_record_handle_load_result,
};

/* A negative selection installs this handler until the next page is selected. */
static unsigned int record_menu_idle(void)
{
    return 0xffffffff;
}

static unsigned int record_menu_select_page(int pageIndex)
{
    struct RecordView *view = g_screen_transition_state;
    if (pageIndex < 0)
        view->handler = record_menu_idle;
    else
        view->handler = g_record_handlers[pageIndex];
    view->pageIndex = pageIndex;
    return view->handler(0, 0);
}

static void record_menu_init_items(void)
{
    struct RecordView *view = g_screen_transition_state;
    TitleMenuItem *initialActiveItem;
    view->style = g_record_style;
    view->style.index = -1;
    slot_menu_init(&view->items[0].menu, g_record_error_menu_cfg, 0);
    initialActiveItem = &view->items[1].menu;
    slot_menu_init(initialActiveItem, g_record_port_select_menu_cfg, 0);
    initialActiveItem->active = 1;
    slot_menu_init(&view->items[2].menu, g_record_unavailable_card_menu_cfg, 0);
    slot_menu_init(&view->items[3].menu, g_record_load_result_menu_cfg, 0);
    view->layout = g_record_layout;
    slot_menu_init(&view->items[4].menu, g_record_confirm_load_menu_cfg, 0);
    view->promptLine0 = g_arcadeRecordDefaultPromptText;
    view->promptLine1 = g_arcadeRecordDefaultPromptText;
    apply_paired_screen_transition();
}

struct RecordView *arcade_record_menu_configure(struct RecordViewConfig *config)
{
    struct RecordView *view = config->view;
    g_record_first = *config->first;
    g_record_second = *config->second;
    g_record_third = *config->third;
    view->data = config->data;
    view->context = config->context;
    g_screen_transition_state = view;
    view->font = config->font;
    return view + 1;
}

void arcade_record_menu_init(void)
{
    struct RecordView *view = g_screen_transition_state;
    view->saveBuffer = view->saveStorage;
    card_init_game_save_header(view->saveBuffer);
    record_menu_init_items();
    record_menu_select_page(0);
}

int arcade_record_menu_update(unsigned int *input)
{
    struct RecordView *view = g_screen_transition_state;
    int result = 0;
    int index;

    menu_advance_gauge_transition(&view->style);
    view->items[0].slot.choice = slot_menu_update(&view->items[0], input);
    view->items[1].slot.choice = slot_menu_update(&view->items[1], input);
    view->items[2].slot.choice = slot_menu_update(&view->items[2], input);
    view->items[3].slot.choice = slot_menu_update(&view->items[3], input);
    view->items[4].slot.choice = slot_menu_update(&view->items[4], input);

    index = view->handler(1, result);
dispatch:
    switch (index) {
    case ARCADE_RECORD_MENU_EVENT_SELECT:
        record_menu_select_page(8);
        result = 3;
        break;
    case ARCADE_RECORD_MENU_EVENT_CLOSE:
        {
            TitleMenuStyle *style = &view->style;
            if (style->index >= 0)
                style->index = ~(unsigned short)style->code;
        }
        view->promptLine0 = g_arcadeRecordDefaultPromptText;
        view->promptLine1 = g_arcadeRecordDefaultPromptText;
        apply_paired_screen_transition();
        record_menu_select_page(-1);
        result = 1;
        break;
    case ARCADE_RECORD_MENU_EVENT_CANCEL:
        break;
    default:
        index = record_menu_select_page(index);
        goto dispatch;
    }
    return result;
}

void arcade_record_menu_draw(unsigned long *ot)
{
    ArcadeTitleScreen *screen = (ArcadeTitleScreen *)g_screen_transition_state;
    KeyText text;
    KeyText *promptText;
    long gaugeLabelStartColor = 0x2000000;
    long gaugeLabelEndColor = 0x242362a;
    int gaugeTransitionLevel, promptAlignment;

    initKeyText(&text, screen->font);
    applyFontStyle(&text.font, (Vec3 *)&g_record_third);
    promptText = &text;
    promptText->flags = (promptText->flags & ~0x600000) | 0x200000;
    promptText->mode = 1;
    promptText->orderingTable = ot;
    promptText->color = 0x25c5248;
    promptAlignment = 1;
    if (!((struct RaceBlockBase *)g_race_block_base)->useSpacedText) {
        ArcadeDrawAlignedText(ot, (unsigned char *)screen->line0, 176, 198, promptAlignment, 0x606060);
        ArcadeDrawAlignedText(ot, (unsigned char *)screen->line1, 176, 234, promptAlignment, 0x606060);
    } else {
        drawSpacedTextCentered(promptText, screen->line0, 176, 214, promptAlignment);
        drawSpacedTextCentered(promptText, screen->line1, 176, 250, promptAlignment);
    }
    gaugeTransitionLevel = menu_get_gauge_transition_level(screen->gauge);
    if (gaugeTransitionLevel) {
        if (!((struct RaceBlockBase *)g_race_block_base)->useSpacedText) {
            ArcadeDrawAlignedText(ot, (unsigned char *)g_record_gauge_labels[screen->gaugeLabelIndex], 28, 102, 0, gaugeTransitionLevel | gaugeTransitionLevel << 8 | gaugeTransitionLevel << 16);
        } else {
            KeyText *gaugeLabelText = &text;
            gaugeLabelText->color = menu_interpolate_color((unsigned char *)&gaugeLabelStartColor, (unsigned char *)&gaugeLabelEndColor, gaugeTransitionLevel, 128);
            drawSpacedText(gaugeLabelText, g_record_gauge_labels[screen->gaugeLabelIndex], 28, 126, 1);
        }
        menu_draw_transition_gauge(screen->gauge, ot, 24, 110);
        gpu_alloc_draw_mode(ot, 544);
    }
    slot_menu_draw((struct SlotMenu *)screen->items[0], ot, &text);
    slot_menu_draw((struct SlotMenu *)screen->items[1], ot, &text);
    slot_menu_draw((struct SlotMenu *)screen->items[2], ot, &text);
    slot_menu_draw((struct SlotMenu *)screen->items[3], ot, &text);
    slot_menu_draw((struct SlotMenu *)screen->items[4], ot, &text);
    screen->draw(2, ot);
}
