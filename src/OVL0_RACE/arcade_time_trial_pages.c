/*
 * Arcade Time Trial quick-menu, record summary, ghost-save/replay pages,
 * and session settings transition hooks.
 */
#include "race_mid_internal.h"
#include "arcade_tt_option_types.h"

char g_arcade_tt_settings_opened RACE_BSS = 0;
unsigned int g_arcade_tt_transition_handle RACE_BSS = 0;
short g_arcade_tt_option_timer RACE_BSS = 0;

const char g_arcade_tt_empty_panel_suffix[] = "";
const char g_arcade_tt_choice_empty_text[] = "";
extern int g_arcade_tt_show_results;

extern void call_cd_stream_play_track(int);
extern void call_cd_stream_stop(void);
extern void push_page__9QuickMenuP12BaseMenuPage(struct TailMenu *, struct BaseMenuPage *);
void initKeyText(void *, int);
extern void startTextSlotReveal(void *, int);
extern void startTextSlotFadeOut(void *arg);
extern void showTextSlotImmediately(void *);
typedef struct TailMenu TailMenu;

/* Set whether the initial transition shows results and clear any pending retry. */
void arcade_tt_prepare(int first_race)
{
    struct ArcadeTTSessionFlags { char pad[6]; signed char retry; };
    unsigned char *base = &g_race_block_base;
    struct ArcadeTTSessionFlags *flags = (struct ArcadeTTSessionFlags *)(0xbcc4 + base);

    *(unsigned char *)&g_arcade_tt_show_results = first_race;
    flags->retry = 0;
}

/* Return whether the time-trial session has requested a retry. */
unsigned int arcade_tt_should_retry(void)
{
    struct ArcadeTTSessionFlags { char pad[6]; signed char retry; };
    unsigned char *base = &g_race_block_base;
    struct ArcadeTTSessionFlags *flags = (struct ArcadeTTSessionFlags *)(0xbcc4 + base);

    return flags->retry != 0;
}

extern unsigned int g_arcade_tt_transition_handle;

/* Set the transition mode and countdown, then initialize both message buffers in the settings workspace. */
void arcade_tt_begin_transition(int transitionMode)
{
    short *page = *(short **)((char *)g_race_tail_menu + 0x1c8);
    unsigned int handle;

    page[11] = transitionMode;
    page[10] = GT2_REFRESH_HZ / 3;
    handle = race_bind_settings_menu_workspace((unsigned int)g_race_result_state + 2920);
    g_arcade_tt_transition_handle = handle;
    race_init_message_buffer(handle);
    race_init_secondary_message_buffer(handle);
}

extern RacePage g_arcade_tt_name_entry_page, g_arcade_tt_split_results_page, g_arcade_tt_choice_page;
/* After the delay, exit or start the menu track and select the next page. A new best lap requires name entry before results. */
unsigned int arcade_tt_step_transition(void)
{
    struct LapResult {
        char finish_place, best_lap_updated;
    };
    short *page = g_race_tail_menu->currentPage;
    unsigned int result = 0;

    if (page[10] > 0 && --page[10] == 0) {
        if (page[11] == 1) {
            result = 4;
        } else {
            if (*(char *)&g_arcade_tt_show_results) {
                unsigned char *base;
                struct LapResult *lap;
                int offset = 0xc508;
                int updated;

                call_cd_stream_play_track(8);
                *(int *)g_race_result_state = 1;
                base = &g_race_block_base;
                lap = (struct LapResult *)(base + offset);
                updated = lap->best_lap_updated;
                updated ^= 1;
                if (!updated)
                    push_page__9QuickMenuP12BaseMenuPage(g_race_tail_menu, &g_arcade_tt_name_entry_page);
                else
                    push_page__9QuickMenuP12BaseMenuPage(g_race_tail_menu, &g_arcade_tt_split_results_page);
            } else {
                call_cd_stream_play_track(8);
                push_page__9QuickMenuP12BaseMenuPage(g_race_tail_menu, &g_arcade_tt_choice_page);
            }
            result = 1;
        }
    }
    return result;
}

/* The transition page has no drawing of its own. */
void arcade_tt_draw_transition(void)
{
}

/* Stop the CD stream and allow one third of a second before leaving the page. */
void arcade_tt_begin_stream_stop(void)
{
    short *page = *(short **)((char *)g_race_tail_menu + 0x1c8);

    page[10] = RACE_FPS / 3;
    call_cd_stream_stop();
}

/* Signal exit only after the page countdown passes zero. */
unsigned int arcade_tt_step_exit_delay(void)
{
    short *page = g_race_tail_menu->currentPage;

    return --page[10] < 0 ? 4 : 0;
}

/* The exit countdown requires no page-specific drawing. */
void arcade_tt_draw_exit_delay(void)
{
}

int drawTransitionScreenDetail(unsigned int, unsigned int, unsigned int, unsigned int);

extern unsigned int initMenuChoiceList(unsigned int, void *);
extern RaceNameInput g_arcade_tt_name_field_config[];

/* Bind the name field to the race name buffer with an eleven-character limit and unit scale. */
void arcade_tt_init_name_entry(void)
{
    struct ArcadeTTNameEntryField {
        char pad[30];
        short length;
        short scale;
        char *text;
    };
    short *page = *(short **)((char *)g_race_tail_menu + 0x1c8);
    struct ArcadeTTNameEntryField *state;
    char *base;

    page[10] = RACE_FPS * 2 / 5;
    initMenuChoiceList((unsigned int)g_race_result_state + 1100, g_arcade_tt_name_field_config);
    state = (struct ArcadeTTNameEntryField *)((char *)g_race_result_state + 1100);
    base = (char *)&g_race_block_base;
    state->text = base + 0x7c8f;
    state->length = 11;
    state->scale = 256;
}

extern void openTextEntryKeyboard(void *);
extern void closeTextEntryKeyboard(void *);
extern int handleMenuChoiceListInput(void *, unsigned int *);
extern void play_menu_sfx(int index);
extern void *get_current_course_record(void);

/* Open the keyboard after the delay and commit the course-record details on confirmation before showing split results. */
unsigned int arcade_tt_update_name_entry(void)
{
    struct ArcadeTTNameEntryField {
        char pad[28];
        short cursor, length, scale;
        char *text;
    };
    struct Entry {
        char rowMode[20];
        int value;
        char name[12];
    };
    short *page = g_race_tail_menu->currentPage;
    unsigned int *input = &g_race_tail_menu->inputState;
    unsigned int result = 0;
    struct ArcadeTTNameEntryField *state;
    char *base;
    char *record;
    struct Entry *entry;

    if (page[10] > 0 && --page[10] == 0) {
        openTextEntryKeyboard(&g_race_result_state->nameField);
        state = (struct ArcadeTTNameEntryField *)(1100 + (char *)g_race_result_state);
        state->cursor = crt_strlen(state->text);
    }
    switch (handleMenuChoiceListInput(&g_race_result_state->nameField, input)) {
    case -2:
        break;
    case -1:
        play_menu_sfx(0);
        break;
    case 0:
        play_menu_sfx(3);
        entry = get_current_course_record();
        base = (char *)&g_race_block_base;
        strcpy(entry->name, (signed char *)base + 0x7c8f);
        entry = get_current_course_record();
        record = base + 0xbf7c;
        entry->value = *(int *)(record + 92);
        strcpy(record + 1340, (signed char *)record + 236);
        closeTextEntryKeyboard(&g_race_result_state->nameField);
        push_page__9QuickMenuP12BaseMenuPage(g_race_tail_menu, &g_arcade_tt_split_results_page);
        result = 1;
        break;
    }
    return result;
}

/* Render the name field on the page draw layer and return the detail renderer's result. */
unsigned int arcade_tt_draw_name_entry(unsigned int drawContext, unsigned int unusedDrawParam, unsigned int detailDrawParam)
{
    unsigned int entry1;
    unsigned int drawLayer;
    unsigned int nameFieldAddr;
    unsigned int drawResult;

    drawLayer = *(unsigned int *)(void *)(8 + drawContext);
    nameFieldAddr = *(unsigned int *)&g_race_result_state + 1100;
    drawResult = drawTransitionScreenDetail(nameFieldAddr, drawLayer, detailDrawParam, entry1);
    return drawResult;
}

/* Draw a visible split row using the list fade and row scale; report the row as selectable on query. */
static unsigned int arcade_tt_split_row_handler(unsigned int event, struct InputStream *eventArgs, unsigned int selection, unsigned int unused)
{
    struct ArcadeTTListTransitionState {
        char pad0[20];
        short duration;
        char pad16[14];
        short elapsed;
        short visibility;
    };
    struct DrawArgs {
        struct ArcadeTTListTransitionState *state;
        unsigned int draw;
        char pad8[6];
        short y;
        short scale;
    };
    struct MenuSliderTextContext {
        int font[3];
        unsigned int flags;
        void *draw;
        unsigned int color;
        int field_18;
        unsigned char mode;
    } text, *p;
    struct DrawArgs *args = (struct DrawArgs *)eventArgs;
    unsigned int draw = args->draw;
    struct ArcadeTTListTransitionState *state = args->state;
    int y = args->y + 8;
    unsigned int result = 0;

    initKeyText(&text, 6);
    p = &text;
    p->mode = 1;
    switch (event) {
    case 4: {
        int visibility = state->visibility;
        unsigned int visible = visibility >= 0;
        visible |= visibility < -1;

        if (visible) {
            int fade = (state->elapsed * 128) / state->duration;
            int color = (args->scale * fade) >> 7;
            unsigned int rowOffset = selection * 32;
            rowOffset += 316;
            race_draw_split_time_row((unsigned int)((char *)g_race_result_state + rowOffset),
                          draw, (RaceSplitTextContext *)p, 34, y, color);
        }
        break;
    }
    case 8:
        result = 1;
        break;
    }

    return result;
}

extern int g_arcade_tt_fade_base_color;
extern char *g_arcade_tt_option_labels[];
extern short g_arcade_tt_option_timer;
void drawSpacedTextCentered(void *, char *, int, int, int);
void *gpu_alloc_flat_polyline5(void *, unsigned int);

/* Write the fastest time for each of four splits across the ranked laps and the current lap. Unset splits retain the unsigned maximum. */
static void arcade_tt_find_best_split_times(unsigned *best)
{
    struct ArcadeTTLapResults {
        int pad;
        short count, pad6;
        unsigned char entries[10][20];
        unsigned char current[20];
    };
    unsigned char *base = &g_race_block_base;
    struct ArcadeTTLapResults *results = (struct ArcadeTTLapResults *)(0xc5a8 + base);
    int i, splitIndex;
    unsigned splitTime;
    unsigned *bestSplit;
    unsigned unsetTime = -1;

    for (i = 3; i >= 0; i--)
        best[i] = unsetTime;

    i = 0;
    while (1) {
        splitIndex = 0;
        if (i >= results->count) break;
        while (1) {
            if (splitIndex >= 4) break;
            splitTime = get_lap_record_split_time(results->entries[i], splitIndex);
            if (splitTime < best[splitIndex])
                best[splitIndex] = splitTime;
            splitIndex++;
        }
        i++;
    }
    bestSplit = best;
    while (1) {
        if (splitIndex >= 4) break;
        splitTime = get_lap_record_split_time(results->current, splitIndex);
        if (splitTime < *bestSplit)
            *bestSplit = splitTime;
        bestSplit++;
        splitIndex++;
    }
}

/* Highlight each split that matches or beats its best time. The caller independently controls the total highlight. */
static void arcade_tt_set_split_row_colors(int *colors, int highlightTotal, char resultEntry[20], unsigned *bestSplits)
{
    int splitIndex;
    colors[0] = 0x214465a;
    colors[5] = 0x25a5a5a;
    if (highlightTotal)
        colors[5] = 0x2013060;
    for (splitIndex = 0; splitIndex < 4; splitIndex++) {
        colors[splitIndex + 1] = 0x25a5a5a;
        if (bestSplits[splitIndex] >= get_lap_record_split_time(resultEntry, splitIndex))
            colors[splitIndex + 1] = 0x2013060;
    }
}

extern short g_arcade_tt_split_list[];
struct SizedRaceLabel {
    unsigned int layout, flags;
    char *label;
    unsigned int color;
    const char *suffix;
    unsigned int background;
    int index;
    short width, height;
};
extern struct SizedRaceLabel g_arcade_tt_record_car_panel_config[], g_arcade_tt_record_name_panel_config[];
extern RacePageLabel g_arcade_tt_player_panel_config[], g_arcade_tt_record_panel_config[];
extern char g_arcade_tt_record_detail_labels[];
extern struct ArcadeTTSplitGauge { int data[6]; short index, pad; } g_arcade_tt_split_panel_template;
extern struct ArcadeTTResultsFooter { int data[4]; short duration, index; } g_arcade_tt_footer_template;
void initMenuList(void *list, int (*callback)(int, void *, int), int arg);

/* Build the ranked split table and player and course-record comparisons, then schedule the results list reveal. */
void arcade_tt_init_split_results(void)
{
    struct ArcadeTTLapResults {
        short pad, total, count, selected;
        char rows[10][20], player[20];
    };
    unsigned bestSplits[4];
    int colors[6], ctx[8];
    unsigned char *base = &g_race_block_base;
    struct ArcadeTTLapResults *results = (struct ArcadeTTLapResults *)(base + 0xc5a8);
    int selected = results->selected;
    int i, firstRankIndex, width;
    void *row;
    ((void (*)())race_init_centered_label_panel)((char *)g_race_result_state + 4, base + 0xbf9c, (char *)g_race_tail_menu + 532);
    *(short *)((char *)g_race_result_state + 28) = 0;
    startTextSlotReveal((char *)g_race_result_state + 32, -1);
    arcade_tt_find_best_split_times(bestSplits);
    {
        char *panel = (char *)g_race_result_state;
        int count = results->count;
        *(short *)(panel + 312) = count;
    }
    firstRankIndex = results->total - results->count;
    for (i = 0;; i++) {
        int rank;
        if (i >= *(short *)((char *)g_race_result_state + 312))
            break;
        rank = firstRankIndex + i;
        row = results->rows[i];
        arcade_tt_set_split_row_colors(colors, rank == selected, row, bestSplits);
        race_init_split_time_row((void *)((char *)g_race_result_state + 316 + i * 32), rank + 1, (unsigned)row, (void *)colors);
    }
    arcade_tt_set_split_row_colors(colors, 1, results->player, bestSplits);
    race_init_split_time_row((void *)((char *)g_race_result_state + 636), selected + 1, (unsigned)results->player, (void *)colors);
    *(struct ArcadeTTSplitGauge *)((char *)g_race_result_state + 668) = g_arcade_tt_split_panel_template;
    *(short *)((char *)g_race_result_state + 692) = -1;
    race_init_value_panel((char *)g_race_result_state + 696, g_arcade_tt_player_panel_config);
    for (i = 4; i >= 0; i--)
        colors[i] = 0x025a5a5a;
    colors[5] = 0x02011660;
    {
        void *panel = (char *)g_race_result_state + 776;
        race_init_split_time_row(panel, -1, (unsigned)get_current_course_record(), (void *)colors);
    }
    *(struct ArcadeTTSplitGauge *)((char *)g_race_result_state + 808) = g_arcade_tt_split_panel_template;
    *(short *)((char *)g_race_result_state + 832) = -1;
    race_init_value_panel((char *)g_race_result_state + 836, g_arcade_tt_record_panel_config);
    applyFontStyle(ctx, &g_race_font_medium);
    i = measureSpacedText(ctx, g_arcade_tt_record_detail_labels, 1);
    width = measureSpacedText(ctx, g_arcade_tt_record_detail_labels + 11, 1);
    if (i < width)
        i = width;
    g_arcade_tt_record_car_panel_config->width = i + 4;
    g_arcade_tt_record_name_panel_config->width = i + 4;
    *(short *)((char *)g_race_result_state + 916) = i + 32;
    race_init_value_panel((char *)g_race_result_state + 920, g_arcade_tt_record_car_panel_config);
    race_init_value_panel((char *)g_race_result_state + 1000, g_arcade_tt_record_name_panel_config);
    {
        int count = *(short *)((char *)g_race_result_state + 312);
        g_arcade_tt_split_list[0] = count;
    }
    initMenuList(g_arcade_tt_split_list, (int (*)(int, void *, int))arcade_tt_split_row_handler, 0);
    *(struct ArcadeTTResultsFooter *)((char *)g_race_result_state + 1080) = g_arcade_tt_footer_template;
    ((struct ArcadeTTResultsFooter *)((char *)g_race_result_state + 1080))->index = -1;
    ((short *)g_race_tail_menu->currentPage)[10] = RACE_FPS * 2 / 5;
}

extern void startMenuListOpen(void *);
extern void startMenuListClose(void *);
extern int handleMenuListInput(void *, void *);
extern void menu_clamp_selection(void *, int, int);
extern void menu_advance_rect_transition(void *);

/* Advance the results reveal and handle dismissal. Mandatory results reject cancellation and continue to the choice page on acceptance. */
unsigned int arcade_tt_update_split_results(unsigned int flags)
{
    enum { panel_offset = GT2_EXIT_DELAY_FRAMES };
    short *page = g_race_tail_menu->currentPage;
    unsigned *input = (unsigned *)((char *)g_race_tail_menu + 424);
    int result = 0;
    char *p, *footer, *base;
    struct Panel {
        short pad[2], value, gap[9], timer, reserved;
        char label[48];
        short offset;
    } *panel2, *panel3, *panel4, *panel5, *panel6, *panel7,
      *panel8, *panel9, *panel10, *panel11, *panel12;
    int accept, cancel;

    if (page[10] > 0) {
        switch (--page[10]) {
        case 0:
            startMenuListOpen(g_arcade_tt_split_list);
            break;
        case 8:
            base = (char *)g_race_result_state;
            *(short *)(base + 692) = 0;
            *(short *)(base + 832) = 0;
            break;
        case 12:
            panel2 = (struct Panel *)((char *)g_race_result_state + 696);
            panel2->timer = 0;
            startTextSlotReveal(panel2->label, -1);
            panel2->offset = 0;
            panel3 = (struct Panel *)((char *)g_race_result_state + 836);
            panel3->timer = 0;
            startTextSlotReveal(panel3->label, -1);
            panel3->offset = 0;
            panel4 = (struct Panel *)((char *)g_race_result_state + 920);
            panel4->timer = 0;
            startTextSlotReveal(panel4->label, -1);
            panel4->offset = 0;
            panel5 = (struct Panel *)((char *)g_race_result_state + 1000);
            panel5->timer = 0;
            startTextSlotReveal(panel5->label, -1);
            panel5->offset = 0;
            *(short *)((char *)g_race_result_state + 1098) = 0;
            break;
        }
    }
    handleMenuListInput(g_arcade_tt_split_list, input);
    menu_clamp_selection(g_arcade_tt_split_list, 3, *(short *)((char *)g_race_result_state + 312) - 3);
    menu_advance_rect_transition((char *)g_race_result_state + 1080);
    menu_advance_gauge_transition((char *)g_race_result_state + 668);
    race_update_value_panel((char *)g_race_result_state + 696);
    menu_advance_gauge_transition((char *)g_race_result_state + 808);
    race_update_value_panel((char *)g_race_result_state + 836);
    race_update_value_panel((char *)g_race_result_state + 920);
    race_update_value_panel((char *)g_race_result_state + 1000);
    p = (char *)g_race_result_state;
    menu_advance_gauge_transition(p + 4);
    updateTextSlotTimer(p + 32);

    if (!page[10] && (flags & 1)) {
        accept = (input[1] & 0xa00) != 0;
        cancel = (input[1] & 0x500) != 0;
        if (accept | cancel) {
            if (cancel) {
                if (*(int *)g_race_result_state) {
                    play_menu_sfx(0);
                    return result;
                }
                play_menu_sfx(4);
            } else if (accept) {
                play_menu_sfx(3);
            }
            panel6 = (struct Panel *)((char *)g_race_result_state + 4);
            panel6->timer = ~panel6->value;
            startTextSlotFadeOut(panel6->label);
            startMenuListClose(g_arcade_tt_split_list);
            panel7 = (struct Panel *)((char *)g_race_result_state + 668);
            panel7->timer = ~panel7->value;
            panel8 = (struct Panel *)((char *)g_race_result_state + 696);
            panel8->timer = ~panel8->value;
            startTextSlotFadeOut(panel8->label);
            panel8->offset = panel_offset;
            panel9 = (struct Panel *)((char *)g_race_result_state + 808);
            panel9->timer = ~panel9->value;
            panel10 = (struct Panel *)((char *)g_race_result_state + 836);
            panel10->timer = ~panel10->value;
            startTextSlotFadeOut(panel10->label);
            panel10->offset = panel_offset;
            panel11 = (struct Panel *)((char *)g_race_result_state + 920);
            panel11->timer = ~panel11->value;
            startTextSlotFadeOut(panel11->label);
            panel11->offset = panel_offset;
            panel12 = (struct Panel *)((char *)g_race_result_state + 1000);
            panel12->timer = ~panel12->value;
            startTextSlotFadeOut(panel12->label);
            panel12->offset = panel_offset;
            footer = (char *)g_race_result_state + 1080;
            *(short *)(footer + 18) = ~*(short *)(footer + 16);
            if (*(int *)g_race_result_state) {
                push_page__9QuickMenuP12BaseMenuPage(g_race_tail_menu, &g_arcade_tt_choice_page);
                result = 1;
            } else {
                result = 2;
            }
        }
    }
    return result;
}

extern int g_arcade_tt_split_heading_color, g_arcade_tt_record_detail_color;
extern char g_arcade_tt_split_heading_format[], g_arcade_tt_final_column_heading[];
void drawSpacedTextRightAligned(void *, char *, int, int, int);
void menu_draw_centered_transition_rect(void *, void *);
int menu_get_gauge_transition_level(void *);

/* Renders the time-trial split-sector table, top-speed readout, and course
 * record comparison panels with interpolated fade-in brightness. */
void arcade_tt_draw_split_results(unsigned int drawContext)
{
    struct MenuSliderTextContext {
        int font[3];
        unsigned int flags;
        unsigned int draw;
        unsigned int color;
        int pad;
        unsigned char mode;
    } text, *p1, *p2;
    char speedText[64];
    char headingText[64];
    struct ArcadeTTListTransitionState {
        char pad0[20];
        short duration;
        char pad16[14];
        short elapsed;
        short visibility;
    };
    struct Panel {
        char pad[24];
        short timer;
    };
    struct Entry {
        unsigned int time;
        char pad4[12];
        unsigned short speed;
        char pad12[6];
        char name[12];
    };
    enum { SPEED_LABEL_OFFSET = GT2_RESULT_SPEED_LABEL_OFFSET };
    unsigned int draw = *(unsigned int *)(drawContext + 8);
    struct ArcadeTTListTransitionState *panel_state;
    struct Panel *panel;
    char *state;
    int i, x;

    initKeyText(&text, 6);
    p1 = &text;
    p1->mode = 1;
    race_draw_centered_label_panel((char *)g_race_result_state + 4, draw, 176, 94, p1);
    panel_state = (struct ArcadeTTListTransitionState *)g_arcade_tt_split_list;
    draw_ui_list(panel_state, (unsigned long *)(draw + 8));
    if (panel_state->visibility >= 0) {
        int fade = (panel_state->elapsed << 7) / panel_state->duration;
        p1->draw = draw;
        p1->flags = (p1->flags & ~0x600000) | 0x200000;
        p1->color = menu_interpolate_color(&g_arcade_tt_fade_base_color, &g_arcade_tt_split_heading_color, fade, 128);
        applyFontStyle(p1, &g_race_font_medium);
        drawSpacedTextRightAligned(p1, &g_selected_race_text_record, 42, 136, 1);
        x = 74;
        for (i = 0; i < 4; i++, x += 60) {
            crt_sprintf_gtos_alias(headingText, g_arcade_tt_split_heading_format, i + 1);
            drawSpacedTextCentered(&text, headingText, x, 136, 1);
        }
        drawSpacedTextCentered(&text, g_arcade_tt_final_column_heading, x, 136, 1);
    }
    menu_draw_transition_gauge((char *)g_race_result_state + 668, draw, 0, 304);
    gpu_alloc_draw_mode(draw, 544);
    state = (char *)g_race_result_state;
    panel = (struct Panel *)(state + 668);
    {
        int timer = panel->timer;
        unsigned int visible = timer >= 0;
        visible |= timer < -1;
        if (visible) {
            char *unit;
            unsigned char *result;
            char *row = state + 636;
            race_draw_split_time_row((unsigned int)row, draw, (RaceSplitTextContext *)&text, 34, 320, menu_get_gauge_transition_level(panel));
            result = &g_race_block_base;
            result += 0xc5a8;
            format_clamped_hundredths(speedText, *(unsigned short *)(result + 224));
            unit = (char *)&g_race_hundredths_unit_text;
            crt_strcat(speedText, unit);
            if (~*(unsigned int *)(result + 208)) {
                drawTextWithFixedWidthDigitsRightAligned(&text, speedText, 336, 300, 1, -3, 0);
                drawSpacedTextRightAligned(&text, unit + SPEED_LABEL_OFFSET, 264, 300, 1);
            }
        }
    }
    p2 = &text;
    race_draw_value_panel((void *)((char *)g_race_result_state + 696), (unsigned int *)draw, 20, 290, p2);
    menu_draw_centered_transition_rect((char *)g_race_result_state + 1080, draw);
    menu_draw_transition_gauge((char *)g_race_result_state + 808, draw, 0, 364);
    gpu_alloc_draw_mode(draw, 544);
    state = (char *)g_race_result_state;
    panel = (struct Panel *)(state + 808);
    {
        int timer = panel->timer;
        unsigned int visible = timer >= 0;
        visible |= timer < -1;
        if (visible) {
            char *unit;
            struct Entry *entry;
            char *row = state + 776;
            race_draw_split_time_row((unsigned int)row, draw, (RaceSplitTextContext *)p2, 34, 380, menu_get_gauge_transition_level(panel));
            entry = (struct Entry *)get_current_course_record();
            format_clamped_hundredths(speedText, entry->speed);
            unit = (char *)&g_race_hundredths_unit_text;
            crt_strcat(speedText, unit);
            entry = (struct Entry *)get_current_course_record();
            if (~entry->time) {
                unsigned char *car_name;
                unsigned int color;
                short *rect;
                drawTextWithFixedWidthDigitsRightAligned(p2, speedText, 336, 360, 1, -3, 0);
                drawSpacedTextRightAligned(p2, unit + SPEED_LABEL_OFFSET, 264, 360, 1);
                car_name = &g_race_block_base;
                car_name += 0xc4b8;
                color = menu_interpolate_color(&g_arcade_tt_fade_base_color, &g_arcade_tt_record_detail_color, menu_get_gauge_transition_level((char *)g_race_result_state + 808), 128);
                p2->color = color;
                drawSpacedText(p2, car_name, *(short *)((char *)g_race_result_state + 916) + 6, 404, 1);
                rect = (short *)menu_alloc_clip((void *)draw, color);
                rect[0] = *(short *)((char *)g_race_result_state + 916);
                rect[1] = 392;
                rect[2] = 4;
                rect[3] = 6;
                entry = (struct Entry *)get_current_course_record();
                drawSpacedText(p2, entry->name, *(short *)((char *)g_race_result_state + 916) + 6, 426, 1);
                rect = (short *)menu_alloc_clip((void *)draw, color);
                rect[0] = *(short *)((char *)g_race_result_state + 916);
                rect[1] = 414;
                rect[2] = 4;
                rect[3] = 6;
                gpu_alloc_draw_mode(draw, 544);
                race_draw_value_panel((void *)((char *)g_race_result_state + 920), (unsigned int *)draw, 20, 396, p2);
                race_draw_value_panel((void *)((char *)g_race_result_state + 1000), (unsigned int *)draw, 20, 418, p2);
            }
        }
    }
    race_draw_value_panel((void *)((char *)g_race_result_state + 836), (unsigned int *)draw, 20, 350, &text);
}

extern RaceTextBox g_arcade_tt_choice_label_style;
extern int g_arcade_tt_choice_panel_template[7];
extern struct RaceColorChoice g_arcade_tt_choices[];
/* Actions 04 initialize, reveal, close, advance and draw a choice. Action 5 clears highlighting, 6 highlights immediately, 7 highlights normally and 8 queries availability. */
static int arcade_tt_choice_handler(int action, struct ArcadeTimeTrialChoiceArgs *itemArgs, int index)
{
    int maxLabelWidth, i;
    struct Entry { int rowMode, text; signed char result; };
    struct Item {
        int listState;
        unsigned long *ot;
        int unused;
        short x, y, value;
    };

    unsigned long *ot;
    int x, y;
    struct Label {
        int pad[3];
        unsigned short flags, unused;
        int field, color, rest[2];
        char value, tail[7];
    };
    struct Panel {
        short width, pad;
        short height, unused;
        int data[4];
        short timer, rest;
    };
    struct State {
        char pad[1832];
        struct Label labels[16];
        struct Panel panels[16];
    } *state = (struct State *)g_race_result_state;
    struct MenuSliderTextContext { int data[7]; char mode, pad[3]; } text, *p;
    struct Label *label = &state->labels[index];
    struct Panel *panel = &state->panels[index];

    int result;
    result = maxLabelWidth = 0;
    ot = ((struct Item *)itemArgs)->ot;
    x = ((struct Item *)itemArgs)->x;
    y = ((struct Item *)itemArgs)->y;
    initKeyText(&text, 6);
    p = &text;
    p->mode = 1;
    applyFontStyle(p, &g_race_font_body);
    switch (action) {
    case 0: {
        struct Entry *entries;
        i = 0;
        entries = (struct Entry *)g_arcade_tt_choices;
        for (; i < 9; i++, entries++) {
            int labelWidth = measureSpacedText(&text, entries->text, 2);
            if (maxLabelWidth < labelWidth) maxLabelWidth = labelWidth;
        }
        initTextSlot(label, &g_arcade_tt_choice_label_style, ((struct Entry *)g_arcade_tt_choices)[index].text);
        *panel = *(struct Panel *)&g_arcade_tt_choice_panel_template;
        panel->width = maxLabelWidth + 16;
        panel->timer = -1;
        break;
    }
    case 1:
        startTextSlotReveal(label, -1);
        panel->timer = 0;
        break;
    case 2:
        startTextSlotFadeOut(label);
        panel->timer = ~panel->height;
        break;
    case 3:
        updateTextSlotTimer(label);
        menu_advance_gauge_transition(panel);
        break;
    case 4: {
        int value = ((struct Item *)itemArgs)->value;
        label->value = value;
        drawTextSlot(label, ot, x, y + 24, &text);
        menu_draw_transition_gauge(panel, ot + 1, x - 8, y - 2);
        gpu_alloc_draw_mode(ot + 1, 544);
        break;
    }
    case 5:
        label->color = 0x707070;
        label->flags &= ~8;
        break;
    case 6:
        label->color = 0x907040;
        label->flags |= 8;
        showTextSlotImmediately(label);
        break;
    case 7:
        label->color = 0x907040;
        label->flags |= 8;
        break;
    case 8: {
        struct Entry *entry = (struct Entry *)g_arcade_tt_choices;
        result = entry[index].result;
        break;
    }
    }
    return result;
}

#if GT2_LOCALE_EU
/* Ignore reveal and close events (1 and 2), draw the animated race-type option on 4, and report it enabled on 8. */
unsigned int arcade_tt_option_handler(int event, ArcadeTimeTrialOptionArgs *args, int index)
#else
static unsigned int arcade_tt_option_handler(int event, ArcadeTimeTrialOptionArgs *args, int index)
#endif
{
    struct MenuSliderTextContext { unsigned pad[3], flags, list, color, rest[2]; } text, *p;
    unsigned base, highlight, fill, gray;
    int top;
    int x = args->x;
    short *item = (short *)args->listState;
    int y = args->y;
    unsigned list = args->ot;
    int result = 0;
    int scale, phase;
    unsigned color;
    ArcadeTimeTrialOptionRect *rect;
    ArcadeTimeTrialOptionOutline *poly;

    initKeyText(&text, 6);
    p = &text;
    p->list = list;
    p->flags = (p->flags & ~0x600000) | 0x200000;
    applyFontStyle(p, &g_race_font_medium);
    top = y + 8;
    switch (event) {
    case 1: case 2: break;
    case 8:
        result = 1;
        break;
    case 4: {
        int visible = ((unsigned)~item[19] >> 31) | (item[19] < -1);
        if (visible) {
            scale = (item[18] << 7) / item[10];
            if (scale <= 0) break;
            base = 0x323c50;
            highlight = 0x2a2a2a2;
            gray = 0x646464;
            if (item[19] >= 0)
                x += (128 - scale) >> 1;
            fill = menu_interpolate_color(&g_arcade_tt_fade_base_color, &base, scale, 512);
            color = menu_interpolate_color(&g_arcade_tt_fade_base_color, &base, scale, 256);
            phase = g_arcade_tt_option_timer;
            if (phase > GT2_FADE_FRAMES) phase = GT2_FADE_FRAMES;
            if (index == item[3]) {
                fill = menu_interpolate_color(&g_arcade_tt_fade_base_color, &base, scale, 128);
                color = menu_interpolate_color(&highlight, &fill, phase, GT2_FADE_FRAMES);
            }
            p->color = menu_interpolate_color(&g_arcade_tt_fade_base_color, &gray, scale, 128);
            drawSpacedTextCentered(p, ((unsigned *)g_arcade_tt_option_labels)[index], x + 40, top + 20, 1);
            rect = (void *)menu_alloc_clip(list, color);
            rect->x = x + 2;
            rect->y = top + 2;
            rect->w = 77;
            rect->h = 21;
            poly = (void *)gpu_alloc_flat_polyline5(list, fill);
            poly->point1X = poly->point4X = poly->point5X = x;
            poly->point2X = poly->point3X = x + 80;
            poly->point1Y = poly->point2Y = poly->point5Y = top;
            poly->point3Y = poly->point4Y = top + 24;
            gpu_alloc_draw_mode(list, 544);
            rect = (void *)menu_alloc_clip(list, 0x2000000);
            rect->x = x;
            rect->y = top;
            rect->w = 80;
            rect->h = 24;
            gpu_alloc_draw_mode(list, 512);
        }
        break;
    }
    }
    return result;
}

extern char g_arcade_tt_settings_opened;
extern unsigned char g_arcade_tt_choice_4_enabled;
extern short g_arcade_tt_choice_list[], g_arcade_tt_option_list[];
extern void *g_race_preview_icon_data;
void initArcadeRingGeometry(void *, int);

/* Preserve the choice list when resuming, refresh option availability and prepare the model preview. */
void arcade_tt_init_choice_page(unsigned int resumePage, unsigned int unusedInitParam)
{
    struct Icon { short kind, count; void *value; char flag, mode; };
    struct TailMenu *menu = g_race_tail_menu;
    short *page = menu->currentPage;
    unsigned char *base, *data, *settings;
    int validSelection, type, index;
    short *entryCount;
    char *state;
    struct Icon *icon;
    *(int *)g_race_result_state = 0;
    page[10] = RACE_FPS * 4 / 15;
    page[11] = -1;
    page[12] = 0;
    if (!resumePage) {
        g_arcade_tt_settings_opened = 0;
        initMenuList(g_arcade_tt_choice_list, arcade_tt_choice_handler, 0);
    }
    initMenuList(g_arcade_tt_option_list, (int (*)(int, void *, int))arcade_tt_option_handler, 0);
    validSelection = 1;
    base = &g_race_block_base;
    data = base + 0xbf7c;
    type = *(short *)(data + 1410);
    index = *(short *)(data + 1412);
    entryCount = (short *)(base + 31900);
    switch (type) {
    case 0: entryCount = (short *)(base + 15476); break;
    case 1: break;
    default: validSelection = 0; goto done;
    }
    if ((index < 0) | (index >= *entryCount))
        validSelection = 0;
done:
    g_arcade_tt_choices[2].enabled = validSelection;
    g_arcade_tt_choices[0].enabled = !g_arcade_tt_settings_opened;
    g_arcade_tt_choices[6].enabled = !g_arcade_tt_settings_opened;
    g_arcade_tt_choices[4].enabled = g_arcade_tt_choice_4_enabled;
    settings = &g_race_block_base;
    {
        char *options = (char *)settings + 0xbcc4;
        if (options[6])
            g_arcade_tt_choices[4].enabled = 0;
    }
    {
        char *panel = (char *)g_race_result_state;
        icon = (struct Icon *)(panel + 1220);
        {
            int mode = 64;
            icon->mode = mode;
        }
        icon->flag = 1;
        *(short *)(panel + 1220) = 0x7fd7;
        *(short *)((char *)icon + 2) = 9;
        icon->value = g_race_preview_icon_data;
        initArcadeRingGeometry(panel + 1232, 0x80000);
    }
    race_init_preview_view((void *)((char *)g_race_result_state + 1544), 200, 200);
    ((void (*)())race_init_centered_label_panel)((char *)g_race_result_state + 1764, settings + 0xbf9c, (char *)menu + 532);
    state = (char *)g_race_result_state;
    *(short *)(state + 1788) = 0;
    startTextSlotReveal(state + 1792, -1);
}

extern unsigned char g_race_type_selection;
extern struct RacePage g_race_settings_menu_page;
extern RacePage g_race_shared_message_page, g_race_time_trial_message_page, g_race_transition_message_page, g_arcade_tt_exit_page;

/* List results distinguish idle (-2), movement (-3), cancel (-1) and rejected choices (-4). Actions open race types (-7), time-trial messages (-6), settings (-5), splits (-4), transition messages (-3) or shared messages (-2); other actions exit. */
int arcade_tt_update_choice_page(int active)
{
    struct TailMenu *menu = g_race_tail_menu;
    short *page = menu->currentPage;
    char *input = (char *)menu + 424;
    int result = 0;
    char *state;
    int choice;

    if (page[10] > 0 && --page[10] == 0) {
        startMenuListOpen(g_arcade_tt_choice_list);
        ((short *)g_arcade_tt_choice_list)[14] = -1;
        page[11] = 0;
    }
    state = (char *)g_race_result_state;
    menu_advance_gauge_transition(state + 1764);
    updateTextSlotTimer(state + 1792);
    race_animate_preview_view((unsigned int)g_race_result_state + 1544, *(int *)((char *)menu + 564));
    if (!active)
        input = 0;
    if (page[12] == 1) {
        if (++g_arcade_tt_option_timer > RACE_FPS * 3 / 4)
            g_arcade_tt_option_timer = 0;
        handleMenuListInput(g_arcade_tt_choice_list, 0);
        choice = handleMenuListInput(g_arcade_tt_option_list, input);
        switch (choice) {
        case -2: break;
        case -3:
            play_menu_sfx(5);
            break;
        case -1:
            play_menu_sfx(2);
            page[12] = 0;
            startMenuListClose(g_arcade_tt_option_list);
            break;
        default:
            g_race_type_selection = choice;
            play_menu_sfx(1);
            page[12] = 0;
            startMenuListClose(g_arcade_tt_option_list);
            break;
        }
    } else {
        handleMenuListInput(g_arcade_tt_option_list, 0);
        choice = handleMenuListInput(g_arcade_tt_choice_list, input);
        switch (choice) {
        case -2: break;
        case -3:
            play_menu_sfx(6);
            break;
        case -4:
        case -1:
            play_menu_sfx(0);
            break;
        default: {
            int close = 1;
            char action = g_arcade_tt_choices[choice].action;
            switch (action) {
            case -7: {
                unsigned char *base = &g_race_block_base;
                g_arcade_tt_option_timer = 0;
                play_menu_sfx(1);
                page[12] = 1;
                {
                    short *list = (short *)g_arcade_tt_option_list;
                    list[3] = base[181];
                    startMenuListOpen(list);
                }
                close = 0;
                break;
            }
            case -5:
                g_arcade_tt_settings_opened = 1;
                push_page__9QuickMenuP12BaseMenuPage(g_race_tail_menu, &g_race_settings_menu_page);
                result = 1;
                break;
            case -4:
                push_page__9QuickMenuP12BaseMenuPage(g_race_tail_menu, &g_arcade_tt_split_results_page);
                result = 1;
                break;
            case -2:
                push_page__9QuickMenuP12BaseMenuPage(menu, &g_race_shared_message_page);
                result = 1;
                race_init_message_buffer(g_arcade_tt_transition_handle);
                break;
            case -6:
                push_page__9QuickMenuP12BaseMenuPage(menu, &g_race_time_trial_message_page);
                result = 1;
                race_init_secondary_message_buffer(g_arcade_tt_transition_handle);
                break;
            case -3:
                push_page__9QuickMenuP12BaseMenuPage(menu, &g_race_transition_message_page);
                result = 1;
                break;
            default:
                ((char *)menu)[124] = action;
                push_page__9QuickMenuP12BaseMenuPage(menu, &g_arcade_tt_exit_page);
                result = 1;
                break;
            }
            if (close) {
                short *panel;
                char *race_state;
                play_menu_sfx(3);
                race_state = (char *)g_race_result_state;
                panel = (short *)(race_state + 1764);
                panel[12] = ~panel[2];
                startTextSlotFadeOut(race_state + 1792);
                startMenuListClose(g_arcade_tt_choice_list);
                page[11] = -1;
            }
            break;
        }
        }
    }
    return result;
}

void *ot_alloc_sprite(void *, unsigned int);
extern unsigned long *gpu_alloc_draw_mode(unsigned long *ot, int mode);
/* Draw the choice and option lists, showing the model preview only while the page permits it. */
void arcade_tt_draw_choice_page(unsigned long **ctx)
{
    struct Sprite { short x, y; unsigned char u, v; short clut, w, h; } *sprite;
    unsigned long *ot = ctx[2];
    char *state = (char *)g_race_tail_menu;
    short *page = *(short **)(state + 456);
    short *menu;
    char *draw;
    unsigned long *layer;
    short rect[4];
    int shade;

    draw_ui_list(g_arcade_tt_option_list, ot);
    race_draw_centered_label_panel((char *)g_race_result_state + 1764, ot, 176, 94, (int)(state + 532));
    menu = (short *)g_arcade_tt_choice_list;
    draw_ui_list(menu, ot);
    draw = state;
    if (page[11] >= 0) {
        char *other = state + 208;
        state += 192;
        race_draw_model_preview((char *)g_race_result_state + 1220, state, other, (char *)g_race_result_state + 1544, 0);
    }
    rect[0] = 138;
    rect[1] = 240;
    rect[2] = 200;
    rect[3] = 200;
    state = draw + 192;
    ot_layer_set_clip(state, rect);
    shade = (menu[18] << 7) / menu[10];
    layer = ot + 2;
    sprite = (struct Sprite *)ot_alloc_sprite(layer, shade | shade << 8 | shade << 16 | 0x2000000);
    sprite->x = 148;
    sprite->y = 108;
    sprite->clut = 16412;
    sprite->u = 0;
    sprite->v = 1;
    sprite->w = 188;
    sprite->h = 200;
    gpu_alloc_draw_mode(layer, 55);
}

int g_arcade_tt_fade_base_color = 0x2000000;

int g_arcade_tt_split_heading_color = 0x2603a16;

int g_arcade_tt_record_detail_color = 0x2464646;

short g_arcade_tt_split_list[26] = { 40, 4, 6, 0, 128, 16, 4, 2566, 176, 150, GT2_RACE_TIMING(8, 6), 141 };

struct ArcadeTTResultsFooter g_arcade_tt_footer_template = { { 0x2422e1e, 0x2c0c0c0, 0x14e00b0, 0x20140 }, GT2_RACE_TIMING(8, 6), 0 };

struct ArcadeTTSplitGauge g_arcade_tt_split_panel_template = { { 0x100160, GT2_RACE_TIMING(12, 10), 0x2000000, 0, 0xbcbcbc, 0 }, 0, 0 };

RacePageLabel g_arcade_tt_player_panel_config[1] = { {
    0x1018b6, 0x10115, RACE_TEXT(0x346, 0x34c, 0x334), 0x7d7d7d,
    g_arcade_tt_empty_panel_suffix, 0x636363, 0, GT2_RACE_TIMING(0xc0070, 0xa0070)
} };

RacePageLabel g_arcade_tt_record_panel_config[1] = { {
    0x927c66, 0x29150b, RACE_TEXT(0x359, 0x35f, 0x347), 0x737373,
    g_arcade_tt_empty_panel_suffix, 0x2165266, 0, GT2_RACE_TIMING(0xc0070, 0xa0070)
} };

struct SizedRaceLabel g_arcade_tt_record_car_panel_config[1] = { {
    0x4c220a, 0x29150b, RACE_TEXT(0x36d, 0x373, 0x35b), 0x737373,
    g_arcade_tt_empty_panel_suffix, 0x2165266, 0, 96, GT2_RACE_TIMING(12, 10)
} };

struct SizedRaceLabel g_arcade_tt_record_name_panel_config[1] = { {
    0x4c220a, 0x29150b, RACE_TEXT(0x378, 0x37e, 0x366), 0x737373,
    g_arcade_tt_empty_panel_suffix, 0x2165266, 0, 96, GT2_RACE_TIMING(12, 10)
} };

RaceNameInput g_arcade_tt_name_field_config[1] = { { &g_race_font_body, 0x2012610, 6, 30, 2, 176, 176, 0 } };

short g_arcade_tt_choice_list[26] = { 9, 4, 9, 0, 128, 28, 4, 2566, 32, 100, GT2_RACE_TIMING(12, 10), 0 };

short g_arcade_tt_option_list[26] = { 4, 0, 4, 0, 128, 24, 4, 2566, 190, 230, GT2_RACE_TIMING(8, 6), 1 };

RaceTextBox g_arcade_tt_choice_label_style = {
    { GT2_RACE_TIMING(0x100640, 0xd0640), GT2_RACE_TIMING(0x2d0020, 0x250020), GT2_RACE_TIMING(0x18020028, 0x18020021), 0x61 },
    &g_race_font_body, 0x707070, 0xd7d7ff
};

int g_arcade_tt_choice_panel_template[7] = {
    0x1c00b4, GT2_RACE_TIMING(0x10, 0xd), 0x240342e, 0x1f1515, 0x949494, 0, 0
};

struct RaceColorChoice g_arcade_tt_choices[9] = {
    { 0x2544617, RACE_TEXT(0x201, 0x204, 0x1f0), 1, 0 },
    { 0x200056f, RACE_TEXT(0x20e, 0x211, 0x1fd), 1, 1 },
    { 0x200315d, RACE_TEXT(0xba1, 0xbb5, 0xb79), 1, -5 },
    { 0x2373b3d, RACE_TEXT(0x451, 0x458, 0x440), 1, -4 },
    { 0x2343024, RACE_TEXT(0xb86, 0xb9a, 0xb62), 1, -6 },
    { 0x2312c29, RACE_TEXT(0xb6c, 0xb80, 0xb4f), 1, -3 },
    { 0x2343024, RACE_TEXT(0x23d, 0x240, 0x22c), 1, -2 },
    { 0x23d383b, RACE_TEXT(0xbb2, 0xbc6, 0xb8a), 1, -7 },
    { 0x25b5b5b, RACE_TEXT(0x1a2, 0x1a6, 0x1a5), 1, 2 }
};

int g_arcade_tt_show_results = 0;

char *g_arcade_tt_option_labels[4] = {
    RACE_TEXT(0x18fe, 0x192c, 0x1544),
    GT2_RACE_TYPE_LABELS
};

RacePage g_menu_arc_tt = {
    (void (*)())arcade_tt_begin_transition, (int (*)())arcade_tt_step_transition, (void (*)())arcade_tt_draw_transition,
    0, 0
};

RacePage g_arcade_tt_exit_page = {
    (void (*)())arcade_tt_begin_stream_stop, (int (*)())arcade_tt_step_exit_delay, (void (*)())arcade_tt_draw_exit_delay,
    0, 0
};

RacePage g_arcade_tt_name_entry_page = {
    (void (*)())arcade_tt_init_name_entry, (int (*)())arcade_tt_update_name_entry, (void (*)())arcade_tt_draw_name_entry,
    0x4066dd, RACE_TEXT(0x37f, 0x385, 0x36d)
};

RacePage g_arcade_tt_split_results_page = {
    (void (*)())arcade_tt_init_split_results, (int (*)())arcade_tt_update_split_results, (void (*)())arcade_tt_draw_split_results,
    0xdd8e0b, RACE_TEXT(0x395, 0x39b, 0x383)
};

RacePage g_arcade_tt_choice_page = {
    (void (*)())arcade_tt_init_choice_page, (int (*)())arcade_tt_update_choice_page, (void (*)())arcade_tt_draw_choice_page,
    0xdd8e0b, RACE_TEXT(0x3ad, 0x3b4, 0x39c)
};
