#ifndef RACE_PAGE_TEXT_H
#define RACE_PAGE_TEXT_H

#include "race_ui/race_tail_menu.h"
#include "race_ui/race_key_text.h"
#include "render/resident_render_api.h"

struct SlotMenu;
struct SlotButton;
struct TextSlotMeasureItem;
struct RaceValuePanel;

extern MenuDataPair g_race_font_body;
extern char g_race_prize_gauge_caption[];

extern void drawTextWithFixedWidthDigitsRightAligned(KeyText *font, char *s, int x, int y, int spacing, int digitXOffset, int mode);
extern void slot_menu_draw(struct SlotMenu *menu, unsigned long *ot, KeyText *keyText);
extern void slot_button_draw(struct SlotButton *button, unsigned long *ot, KeyText *keyText);
extern int menu_get_gauge_transition_level(short *gaugeData);
extern void drawSpacedTextCentered(KeyText *font, const char *s, int x, int y, int spacing);
extern void menu_draw_transition_gauge(short *gaugeData, unsigned long *draw, int x, int top);
extern unsigned long *gpu_alloc_draw_mode(unsigned long *ot, int mode);
extern void race_draw_value_panel(struct RaceValuePanel *panel, unsigned int *ot, int x, int y, KeyText *textContext);
extern void drawTextSlot(struct SlotItem *slot, unsigned long *ot, int x, int y, struct DrawFont *ctx);

extern void race_draw_prize_results_page(TailPage *page);

#endif
