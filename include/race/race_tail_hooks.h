#ifndef RACE_TAIL_HOOKS_H
#define RACE_TAIL_HOOKS_H

#include "gt2_config.h"
#include "race/race_late_hooks.h"
#include "race_ui/race_tail_menu.h"

struct RaceResultPage {
    void (*enter)();
    int (*tick)();
    void (*draw)();
    unsigned int banner_color;
    const char *title;
    int params[4];
};

extern unsigned int g_race_champion_intro_color;
extern unsigned int g_race_champion_title_color;
extern unsigned int g_race_champion_reward_color;
extern MenuDataPair g_race_font_body;
extern RacePage g_race_champion_next_page[1];
#if GT2_HAS_EMBEDDED_RACE_LABELS
extern char g_race_champion_intro_text[];
extern char g_race_champion_title_text[];
extern char g_race_champion_reward_text[];
extern char g_race_champion_disc_text[];
#else
extern char g_race_champion_text_block[];
#endif

extern void drawSpacedTextCentered(KeyText *font, const char *s, int x, int y, int spacing);
extern void play_menu_sfx(int index);
extern void push_page__9QuickMenuP12BaseMenuPage(TailMenu *menu, RacePage *page);
extern void race_result_page_enter(void);
extern int race_result_page_tick(void);

void race_result_page_draw_noop(void);
void race_champion_page_enter(void);

#endif
