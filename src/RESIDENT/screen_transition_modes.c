#include "menu_draw.h"
#include "resident_boot_common.h"
#include "resident_hooks.h"
#include "resident_sentinel.h"
#include "timed_state.h"
#include "screen_transition.h"
#include "race_key_text.h"
#include "menu_handlers.h"
#include "transition_texture.h"
#include "race_block_base.h"
#include "screen_transition_modes.h"

extern char g_single_car_replay_loaded __attribute__((section(".bss")));

typedef struct {
    int head;
    void (*draw)(int, unsigned long *);
    int pad0[2];
    short gaugeLabelIndex;
    short pad1[11];
    char *line0;
    char *line1;
    short font;
    short pad2;
    unsigned char gauge[28];
    unsigned char items[11][152];
    unsigned char detail[1];
} TransitionLabels;

extern Vec3 g_screen_transition_third_vec __attribute__((section(".bss"), aligned(8)));
extern char *g_transitionGaugeLabelNames[2];
void drawMenuSlider(void *, unsigned long *, KeyText *);
void draw_ui_list(void *, unsigned long *);
extern void drawSpacedTextCentered(void *font, char *s, int x, int y, int spacing);
extern int menu_get_gauge_transition_level(void *arg0);
extern void menu_draw_transition_gauge(void *arg, unsigned long *draw, int x, int top);
extern unsigned long *gpu_alloc_draw_mode(unsigned long *ot, int mode);
extern void slot_menu_draw(struct SlotMenu *menu, unsigned long *ot, KeyText *keyText);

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
    ((unsigned char *)lineText->rest)[4] = 1;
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
    g_screen_transition_state->mode = 0;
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
    g_screen_transition_state->mode = 1;
    card_menu_init_controls();
    card_menu_enter_state(0);
}

void startScreenTransitionMode2(void)
{
    g_screen_transition_state->mode = 2;
    card_menu_init_controls();
    card_menu_enter_state(0);
}

void startScreenTransitionMode3(void)
{
    g_screen_transition_state->mode = 3;
    card_menu_init_controls();
    card_menu_enter_state(0);
    g_single_car_replay_loaded = 0;
}

int isScreenTransitionMode3FlagSet(void)
{
    return g_single_car_replay_loaded != 0;
}

void card_init_game_save_header(unsigned char *buffer);

void startScreenTransitionMode4WithBuffer(void* buffer)
{
    ScreenTransitionState *state = g_screen_transition_state;
    state->work_ptr = state->work;
    if (buffer != 0)
        state->work_ptr = buffer;
    card_init_game_save_header(state->work_ptr);
    card_pack_game_save(state->work_ptr, state->work_ptr, sizeof(state->work));
    state->mode = 4;
    card_menu_init_controls();
    card_menu_enter_state(0);
}

void startScreenTransitionMode5WithBuffer(void* buffer)
{
    ScreenTransitionState *state = g_screen_transition_state;
    state->work_ptr = state->work;
    if (buffer != 0)
        state->work_ptr = buffer;
    card_init_game_save_header(state->work_ptr);
    state->mode = 5;
    card_menu_init_controls();
    card_menu_enter_state(0);
}
