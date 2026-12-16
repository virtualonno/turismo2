#include "gt2_config.h"
#include "gt2_text_layout.h"
#include "race_tail_hooks.h"
#include "race_late_hooks.h"
#include "race_tail_menu.h"

static short s_race_champion_fade_timer[2] = { 0, 0 };

void race_result_page_draw_noop(void)
{
}

void race_champion_page_enter(void)
{
    s_race_champion_fade_timer[0] = 0;
}

extern unsigned int g_race_champion_intro_color, g_race_champion_title_color, g_race_champion_reward_color;
extern Vec3 g_race_font_body;
extern void drawSpacedTextCentered(void *font, char *s, int x, int y, int spacing);

#if GT2_HAS_EMBEDDED_RACE_LABELS
extern char g_race_champion_intro_text[], g_race_champion_title_text[];
extern char g_race_champion_reward_text[], g_race_champion_disc_text[];
#define CHAMPION_LINE1 g_race_champion_intro_text
#define CHAMPION_LINE2 g_race_champion_title_text
#define CHAMPION_LINE3 g_race_champion_reward_text
#define CHAMPION_LINE4 g_race_champion_disc_text
#else
extern char g_race_champion_text_block[];
#define CHAMPION_LINE1 g_race_champion_text_block
#define CHAMPION_LINE2 (g_race_champion_text_block + 17)
#define CHAMPION_LINE3 (g_race_champion_text_block + 45)
#define CHAMPION_LINE4 (g_race_champion_text_block + GT2_CHAMPION_DISC_OFFSET)
#endif

extern RacePage g_race_champion_next_page[1];
extern void play_menu_sfx(int index);
extern void push_page__9QuickMenuP12BaseMenuPage(void *menu, void *page);

static int race_champion_page_tick(int active_flags)
{
    TailMenu *menu = quick_menu();
    TailPadInput *pad_input = &menu->input;
    int page_pushed = 0;

    if (s_race_champion_fade_timer[0] < 0) {
        if (s_race_champion_fade_timer[0] < -1)
            s_race_champion_fade_timer[0]++;
        return page_pushed;
    }
    s_race_champion_fade_timer[0]++;
    if (s_race_champion_fade_timer[0] > RACE_FADE_FRAMES * 3)
        s_race_champion_fade_timer[0] = RACE_FADE_FRAMES * 3;
    if (s_race_champion_fade_timer[0] >= RACE_FADE_FRAMES * 3 - 4 && (active_flags & 1) && (pad_input->buttons & 0xa00)) {
        play_menu_sfx(3);
        s_race_champion_fade_timer[0] = -RACE_FADE_FRAMES;
        push_page__9QuickMenuP12BaseMenuPage(menu, g_race_champion_next_page);
        page_pushed = 1;
    }
    return page_pushed;
}

static void race_champion_page_draw(TailPage *page)
{
    KeyText text_storage;
    KeyText *text;
    unsigned int fade_base_color = 0x02000000;
    void *draw_context = page->draw;
    int fade;

    if (s_race_champion_fade_timer[0] == -1)
        return;
    fade = s_race_champion_fade_timer[0];
    if (fade < 0)
        fade = -fade;
    else
        fade -= RACE_FADE_FRAMES * 2;
    initKeyText(&text_storage, 6);
    text = &text_storage;
    text->orderingTable = draw_context;
    applyFontStyle(&text->font, &g_race_font_large);
    text->flags = (text->flags & ~0x600000) | 0x200000;
    text->color = menu_interpolate_color((unsigned char *)&fade_base_color, (unsigned char *)&g_race_champion_intro_color, fade, RACE_FADE_FRAMES);
    drawSpacedTextCentered(text, CHAMPION_LINE1, 176, 180, 1);
    applyFontStyle(&text->font, &g_race_font_body);
    text->color = menu_interpolate_color((unsigned char *)&fade_base_color, (unsigned char *)&g_race_champion_title_color, fade, RACE_FADE_FRAMES);
    drawSpacedTextCentered(text, CHAMPION_LINE2, 176, 260, 1);
    text->color = menu_interpolate_color((unsigned char *)&fade_base_color, (unsigned char *)&g_race_champion_reward_color, fade, RACE_FADE_FRAMES);
    drawSpacedTextCentered(text, CHAMPION_LINE3, 152, 320, 1);
    drawSpacedTextCentered(text, CHAMPION_LINE4, 200, 350, 1);
}
unsigned int g_race_champion_intro_color = 1326190;
unsigned int g_race_champion_title_color = 1326190;
unsigned int g_race_champion_reward_color = 5263440;

/* Quick menu pages: callbacks, banner and optional page parameters. */
struct RaceResultPage {
    void (*enter)();
    int (*tick)();
    void (*draw)();
    unsigned int banner_color;
    const char *title;
    int params[4];
};

extern void race_result_page_enter(void);
extern int race_result_page_tick(void);
struct RaceResultPage g_race_result_page = { race_result_page_enter, race_result_page_tick, race_result_page_draw_noop };
struct RaceResultPage g_race_champion_page = { race_champion_page_enter, race_champion_page_tick, race_champion_page_draw };
