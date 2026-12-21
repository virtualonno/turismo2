#ifndef RACE_PAGE_TEXT_H
#define RACE_PAGE_TEXT_H

#include "race_tail_menu.h"

struct SlotMenu;
struct SlotButton;
struct TextSlotMeasureItem;

extern Vec3 g_race_font_body;
extern char g_race_prize_gauge_caption[];

extern void drawTextWithFixedWidthDigitsRightAligned(KeyText *font, const char *s, int x, int y, int spacing, int digitXOffset, int mode);
extern void slot_menu_draw(char *menu, unsigned long *ot, KeyText *keyText);
extern void slot_button_draw(char *button, unsigned long *ot, KeyText *keyText);
extern int menu_get_gauge_transition_level(short *gauge);
extern void drawSpacedTextCentered(KeyText *font, const char *s, int x, int y, int spacing);
extern void menu_draw_transition_gauge(short *gaugeData, unsigned long *draw, int x, int top);
extern unsigned long *gpu_alloc_draw_mode(unsigned long *ot, int mode);
extern void race_draw_value_panel(char *panel, unsigned int *ot, int x, int y, KeyText *textContext);
extern void drawTextSlot(char *slot, unsigned long *ot, int x, int y, KeyText *ctx);

extern int race_draw_prize_results_page(TailPage *page);

#endif
