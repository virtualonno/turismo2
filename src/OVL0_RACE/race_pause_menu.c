#include "gt2_config.h"
#include "race_flag_reset.h"
#include "race_key_text.h"

static char s_race_pause_selection;
static char s_race_pause_highlight_timer;
unsigned char g_race_quit_flag;

/* Select Resume and restart the pause-menu highlight. */
void race_pause_menu_reset(void)
{
    s_race_pause_selection = 0;
    s_race_pause_highlight_timer = 0;
}

struct RaceChoiceInput {
    unsigned int raw;
    unsigned int buttons;
};

struct RaceChoicePad {
    unsigned char pad[104];
    struct RaceChoiceInput input;
};

/* Advance the highlight and process Resume or Quit input. Return 0 only for Resume; Quit sets the race quit flag to 2 and returns 1. */
int race_pause_menu_update(void *view, struct RaceChoicePad *pad)
{
    struct RaceChoiceInput *input = &pad->input;
    unsigned int buttons;

    if (++s_race_pause_highlight_timer > 30)
        s_race_pause_highlight_timer = 0;
    buttons = input->buttons;
    if (buttons & 1) {
        if (--s_race_pause_selection < 0)
            s_race_pause_selection = 0;
        s_race_pause_highlight_timer = 0;
    }
    if (buttons & 2) {
        if (++s_race_pause_selection > 1)
            s_race_pause_selection = 1;
        s_race_pause_highlight_timer = 0;
    }
    if (buttons & 0x10a00) {
        switch (s_race_pause_selection) {
        case 0:
            s_race_pause_selection = 0;
            s_race_pause_highlight_timer = -1;
            return 0;
        case 1: {
            int quit_flag_value = 2;

            s_race_pause_highlight_timer = -1;
            s_race_pause_selection = 0;
            g_race_quit_flag = quit_flag_value;
            break;
        }
        }
    }
    return 1;
}

struct RaceChoicePage { char pad[140]; unsigned long *draw; };
struct RaceChoiceRect { unsigned int color; short x, y, w, h; };
extern char race_pause_resume_label[];
extern char race_pause_quit_label[];
#if GT2_HAS_EMBEDDED_RACE_LABELS
char race_replay_label[] = "REPLAY";
char race_kids_prize_label[] = "GET KIDS PRIZE!";
char race_win_label[] = "YOU WIN !!";
char race_lose_label[] = "YOU LOSE";
char g_race_early_jp_type_1_label[] = "Type1";
char g_race_early_jp_type_2_label[] = "Type2";
char g_race_early_jp_type_3_label[] = "Type3";
char g_race_champion_intro_text[] = "CONGRATULATIONS!";
char g_race_champion_title_text[] = "You Are The World Champion.";
char g_race_champion_reward_text[] = "Check your GOODIES";
char g_race_champion_disc_text[] = "in the ARCADE MODE DISC.";
#endif
static char *race_pause_option_labels[2] = { race_pause_resume_label, race_pause_quit_label };
extern void drawSpacedTextCentered(void *font, char *s, int x, int y, int spacing);
extern void DrawRoundedEndBox(unsigned long *, struct RaceChoiceRect *, int);
extern unsigned long *gpu_alloc_draw_mode(unsigned long *ot, int mode);

extern Vec3 race_pause_font_style;

/* Draw the two pause options with an animated selection highlight. A negative highlight timer suppresses the menu. */
void race_pause_menu_draw(struct RaceChoicePage *page)
{
    struct RaceChoiceRect rect;
    KeyText text;
    KeyText *style;
    unsigned long *draw = page->draw;
    int option_index, fade;
    unsigned int highlight_color;
    short selected_index;
    if ((signed char)s_race_pause_highlight_timer < 0)
        return;
    initKeyText(&text, -1);
    style = &text;
    text.orderingTable = draw;
    applyFontStyle(&text.font, &race_pause_font_style);
    style->color = 0x02475b5b;
    text.flags = (text.flags & ~0x600000) | 0x200000;
    fade = (signed char)s_race_pause_highlight_timer;
    if (fade > 14) fade = 14;
    highlight_color = (242 - fade * 22 / 14) | ((242 - fade * 82 / 14) << 8) | ((242 - fade * 132 / 14) << 16) | 0x02000000;
    rect.w = 100; rect.h = 20;
    for (option_index = 0; option_index < 2; ++option_index) {
        rect.x = 156 + option_index * 4;
        rect.y = 109 + option_index * 22;
        drawSpacedTextCentered(&text, race_pause_option_labels[option_index], rect.x, rect.y + 7, 0);
        rect.color = 0x02244290;
        selected_index = s_race_pause_selection;
        if (option_index == selected_index) rect.color = highlight_color;
        DrawRoundedEndBox(draw, &rect, 32);
        rect.color = 0x02181818;
        DrawRoundedEndBox(draw, &rect, 32);
        gpu_alloc_draw_mode(draw, 0);
    }
}
