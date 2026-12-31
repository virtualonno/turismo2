#include "race_ui/race_key_text.h"
#include "race/race_late_hooks.h"
#include "race/race_mid_hooks.h"
#include "race_ui/race_prize_state.h"
#include "race_ui/race_tail_menu.h"
#include "race_ui/race_page_text.h"
#include "runtime/resident_hooks.h"

static void race_draw_faded_result_number(unsigned long *draw, int x, int y, unsigned int number, int fade, unsigned int targetColor)
{
    char numberText[64];
    KeyText text;
    unsigned int fadeStartColor = 0x02000000;
    if (fade < 0)
        return;
    if (fade > RACE_FADE_FRAMES)
        fade = RACE_FADE_FRAMES;
    initKeyText(&text, 6);
    text.orderingTable = draw;
    applyFontStyle(&text.font, &g_race_font_large);
    text.flags = (text.flags & ~0x600000) | 0x200000;
    text.color = menu_interpolate_color((unsigned char *)&fadeStartColor, (unsigned char *)&targetColor, fade, RACE_FADE_FRAMES);
    formatUnsignedNumber(numberText, number);
    drawTextWithFixedWidthDigitsRightAligned(&text, numberText, x, y, 2, 0, 0);
}

static inline KeyText *menu_text(TailMenu *menu)
{
    return &menu->text;
}

void race_draw_prize_results_page(TailPage *page)
{
    unsigned int fadeStartColor = 0x02000000;
    unsigned long *draw = page->draw;
    TailMenu *menu = quick_menu();
    KeyText *text = menu_text(menu);
    int previewActive;
    slot_menu_draw(g_race_result_state->notice_menu, draw, text);
    slot_button_draw(g_race_result_state->prompt_dialog, draw, text);
    text = menu_text(menu);
    if (g_race_prize_bar_layout[12] >= 0) {
        unsigned int captionColor = 0x02505050;
        initKeyText(text, 6);
        text->orderingTable = draw;
        applyFontStyle(&text->font, &g_race_font_body);
        text->flags = (text->flags & ~0x600000) | 0x200000;
        text->color = menu_interpolate_color((unsigned char *)&fadeStartColor, (unsigned char *)&captionColor, menu_get_gauge_transition_level(g_race_prize_bar_layout), 128);
        drawSpacedTextCentered(text, g_race_prize_gauge_caption, 176, 296, 1);
    }
    menu_draw_transition_gauge(g_race_prize_bar_layout, draw, 0, 268);
    gpu_alloc_draw_mode(draw, 544);
    race_draw_value_panel(g_race_result_state->auxiliary_panel, (unsigned int *)(draw + 2), 40, 136, text);
    drawTextSlot(g_race_result_state->label, draw, 176, 184, text);
    race_draw_value_panel(g_race_result_state->heading_panel, (unsigned int *)(draw + 2), 40, 210, text);
    race_draw_faded_result_number(draw, 256, 258, g_race_result_state->number[1], g_race_result_state->fade[0], 0x02503c28);
    race_draw_value_panel(g_race_result_state->text_panel, (unsigned int *)(draw + 2), 40, 320, text);
    race_draw_faded_result_number(draw, 256, 368, g_race_result_state->number[0], g_race_result_state->fade[1], 0x02505050);
    previewActive = g_race_result_state->active;
    if (previewActive) {
        if (g_race_result_state->timer >= RACE_FADE_FRAMES * 2)
            race_draw_model_preview((struct RacePreviewModel *)g_race_result_state->panel, (struct RacePreviewCtx *)((char *)menu + 192), (char *)menu + 208, (struct RacePreviewView *)g_race_result_state->detail, 1);
    }
}
