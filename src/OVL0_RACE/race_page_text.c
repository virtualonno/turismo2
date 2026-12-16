#include "race_key_text.h"
#include "race_late_hooks.h"
#include "race_mid_hooks.h"
#include "race_prize_state.h"
#include "race_tail_menu.h"

extern void formatUnsignedNumber(char *dst, unsigned int val);
extern void drawTextWithFixedWidthDigitsRightAligned(void *font, char *s, int x, int y, int spacing, int digitXOffset, int mode);

static void race_draw_faded_result_number(void *draw, int x, int y, unsigned int number, int fade, unsigned int targetColor)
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

extern Vec3 g_race_font_body;
extern char g_race_prize_gauge_caption[];
extern void slot_menu_draw(struct SlotMenu *menu, unsigned long *ot, KeyText *keyText);
extern void slot_button_draw(struct SlotButton *button, unsigned long *ot, KeyText *keyText);
extern int menu_get_gauge_transition_level(void *arg0);
extern void drawSpacedTextCentered(void *font, char *s, int x, int y, int spacing);
extern void menu_draw_transition_gauge(void *gaugeData, unsigned long *draw, int x, int top);
extern unsigned long *gpu_alloc_draw_mode(unsigned long *ot, int mode);
extern void race_draw_value_panel(void *p, unsigned int *ot, int x, int y, void *textContext);
extern void drawTextSlot(struct TextSlotMeasureItem *slot, unsigned long *ot, int x, int y, struct DrawFont *ctx);

static inline KeyText *menu_text(TailMenu *menu)
{
    return &menu->text;
}

int race_draw_prize_results_page(TailPage *page)
{
    unsigned int fadeStartColor = 0x02000000;
    unsigned long *draw = page->draw;
    TailMenu *menu = quick_menu();
    KeyText *text = menu_text(menu);
    int previewActive;
    slot_menu_draw(g_race_result_state->item1, draw, text);
    slot_button_draw(g_race_result_state->item2, draw, text);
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
    race_draw_value_panel(g_race_result_state->row1, draw + 2, 40, 136, text);
    drawTextSlot(g_race_result_state->label, draw, 176, 184, text);
    race_draw_value_panel(g_race_result_state->row2, draw + 2, 40, 210, text);
    race_draw_faded_result_number(draw, 256, 258, g_race_result_state->number[1], g_race_result_state->fade[0], 0x02503c28);
    race_draw_value_panel(g_race_result_state->row3, draw + 2, 40, 320, text);
    race_draw_faded_result_number(draw, 256, 368, g_race_result_state->number[0], g_race_result_state->fade[1], 0x02505050);
    previewActive = g_race_result_state->active;
    if (previewActive) {
        if (g_race_result_state->timer < RACE_FADE_FRAMES * 2)
            previewActive = 1;
        else
            previewActive = race_draw_model_preview(g_race_result_state->panel, (char *)menu + 192, (char *)menu + 208, g_race_result_state->detail, 1);
    }
    return previewActive;
}
