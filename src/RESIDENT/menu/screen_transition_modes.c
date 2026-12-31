#include "menu/menu_draw.h"
#include "boot/resident_boot_common.h"
#include "runtime/resident_hooks.h"
#include "card/resident_sentinel.h"
#include "menu/timed_state.h"
#include "menu/screen_transition.h"
#include "race_ui/race_key_text.h"
#include "menu/menu_handlers.h"
#include "menu/transition_texture.h"
#include "race/race_block_base.h"
#include "menu/screen_transition_modes.h"
#include "../resident_internal.h"

enum {
    SCREEN_TRANSITION_MODE0 = 0,
    SCREEN_TRANSITION_MODE1 = 1,
    SCREEN_TRANSITION_MODE2 = 2,
    SCREEN_TRANSITION_STATE_INITIAL = 0
};

typedef struct TransitionLabels {
    int head;
    void (*draw)(int, unsigned long *);
    unsigned char transition_callback_state[8];
    short gaugeLabelIndex;
    unsigned char transition_label_state[22];
    char *line0;
    char *line1;
    short font;
    unsigned char transition_font_reserved[2];
    unsigned char gauge[28];
    unsigned char items[11][152];
    unsigned char detail[1];
} TransitionLabels;

void drawMenuSlider(short *, unsigned long *, KeyText *);

void drawScreenTransitionLabelsAndItems(unsigned long* ot)
{
    TransitionLabels *screen = (TransitionLabels *)g_screen_transition_state;
    KeyText text;
    KeyText *lineText;
    long gaugeLabelStartColor = 0x2000000;
    long gaugeLabelEndColor = 0x242362a;
    int gaugeIntensity, align;

    initKeyText(&text, screen->font);
    applyFontStyle(&text.font, &g_screen_transition_third_vec);
    lineText = &text;
    lineText->flags = (lineText->flags & ~0x600000) | 0x200000;
    lineText->mode = 1;
    lineText->orderingTable = ot;
    lineText->color = 0x25c5248;
    align = 1;
    if (!((struct RaceBlockBase *)g_race_block_base)->useSpacedText) {
        drawTransitionText(ot, (unsigned char *)screen->line0, 176, 198, align, 0x808080);
        drawTransitionText(ot, (unsigned char *)screen->line1, 176, 234, align, 0x808080);
    } else {
        drawSpacedTextCentered(lineText, screen->line0, 176, 214, align);
        drawSpacedTextCentered(lineText, screen->line1, 176, 250, align);
    }
    gaugeIntensity = menu_get_gauge_transition_level(screen->gauge);
    if (gaugeIntensity) {
        if (!((struct RaceBlockBase *)g_race_block_base)->useSpacedText) {
            drawTransitionText(ot, (unsigned char *)g_transitionGaugeLabelNames[screen->gaugeLabelIndex], 28, 102, 0, gaugeIntensity | gaugeIntensity << 8 | gaugeIntensity << 16);
        } else {
            KeyText *label = &text;
            label->color = menu_interpolate_color((unsigned char *)&gaugeLabelStartColor, (unsigned char *)&gaugeLabelEndColor, gaugeIntensity, 128);
            drawSpacedText(label, g_transitionGaugeLabelNames[screen->gaugeLabelIndex], 28, 126, 1);
        }
        menu_draw_transition_gauge(screen->gauge, ot, 24, 110);
        gpu_alloc_draw_mode(ot, 544);
    }
    slot_menu_draw(screen->items[0], ot, &text);
    slot_menu_draw(screen->items[1], ot, &text);
    slot_menu_draw(screen->items[2], ot, &text);
    slot_menu_draw(screen->items[3], ot, &text);
    drawMenuSlider((short *)&g_menu_grid_box, ot, &text);
    gpu_alloc_draw_mode(ot, 32);
    draw_ui_list(g_mc_menu_list, ot);
    slot_menu_draw(screen->items[4], ot, &text);
    slot_menu_draw(screen->items[5], ot, &text);
    slot_menu_draw(screen->items[6], ot, &text);
    slot_menu_draw(screen->items[7], ot, &text);
    slot_menu_draw(screen->items[8], ot, &text);
    slot_menu_draw(screen->items[9], ot, &text);
    slot_menu_draw(screen->items[10], ot, &text);
    drawTransitionScreenDetail(screen->detail, ot);
    screen->draw(2, ot);
}

void startScreenTransitionMode0(void)
{
    g_screen_transition_state->mode = SCREEN_TRANSITION_MODE0;
    prepare_race_replay_card_entry();
    card_menu_init_controls();
    card_menu_enter_state(0);
}

void startScreenTransitionMode0Alternate(void)
{
    g_screen_transition_state->mode = 0;
    prepare_single_car_replay_card_entry();
    card_menu_init_controls();
    card_menu_enter_state(0);
}

void startScreenTransitionMode1(void)
{
    g_screen_transition_state->mode = SCREEN_TRANSITION_MODE1;
    card_menu_init_controls();
    card_menu_enter_state(0);
}

void startScreenTransitionMode2(void)
{
    g_screen_transition_state->mode = SCREEN_TRANSITION_MODE2;
    card_menu_init_controls();
    card_menu_enter_state(0);
}

void startScreenTransitionMode3(void)
{
    enum { SCREEN_TRANSITION_MODE3 = 3 };
    g_screen_transition_state->mode = SCREEN_TRANSITION_MODE3;
    card_menu_init_controls();
    card_menu_enter_state(0);
    g_single_car_replay_loaded = 0;
}

int isScreenTransitionMode3FlagSet(void)
{
    return g_single_car_replay_loaded != 0;
}

void card_init_game_save_header(unsigned char *buffer);

void startScreenTransitionMode4WithBuffer(unsigned char *buffer)
{
    enum { SCREEN_TRANSITION_MODE4 = 4 };
    ScreenTransitionState *state = g_screen_transition_state;
    state->work_ptr = state->work;
    if (buffer != 0)
        state->work_ptr = buffer;
    card_init_game_save_header(state->work_ptr);
    card_pack_game_save(state->work_ptr, state->work_ptr, sizeof(state->work));
    state->mode = SCREEN_TRANSITION_MODE4;
    card_menu_init_controls();
    card_menu_enter_state(0);
}

void startScreenTransitionMode5WithBuffer(unsigned char *buffer)
{
    enum { SCREEN_TRANSITION_MODE5 = 5 };
    ScreenTransitionState *state = g_screen_transition_state;
    state->work_ptr = state->work;
    if (buffer != 0)
        state->work_ptr = buffer;
    card_init_game_save_header(state->work_ptr);
    state->mode = SCREEN_TRANSITION_MODE5;
    card_menu_init_controls();
    card_menu_enter_state(0);
}
