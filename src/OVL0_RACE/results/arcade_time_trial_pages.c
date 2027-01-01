/*
 * Arcade Time Trial quick-menu, record summary, ghost-save/replay pages,
 * and session settings transition hooks.
 */
#include "../race_mid_internal.h"
#include "render/draw_spaced_api.h"
#include "race_ui/arcade_tt_option_types.h"

enum {
    ARCADE_TT_CODE_NONE = -2,
    ARCADE_TT_CODE_CANCEL = -1,
    ARCADE_TT_CODE_ACCEPT = 0,
    ARCADE_TT_CODE_BACK_OR_TRANSITION = -3,
    ARCADE_TT_CODE_EXIT_OR_RESULTS = -4,
    ARCADE_TT_ACTION_OPTIONS = -7,
    ARCADE_TT_ACTION_SETTINGS = -5,
    ARCADE_TT_ACTION_TIME_TRIAL_MESSAGE = -6,
    ARCADE_TT_EVENT_INIT = 0,
    ARCADE_TT_EVENT_REVEAL = 1,
    ARCADE_TT_EVENT_FADE = 2,
    ARCADE_TT_EVENT_UPDATE = 3,
    ARCADE_TT_EVENT_DRAW = 4,
    ARCADE_TT_EVENT_DIM = 5,
    ARCADE_TT_EVENT_SHOW = 6,
    ARCADE_TT_EVENT_HIGHLIGHT = 7,
    ARCADE_TT_EVENT_QUERY = 8,
    ARCADE_TT_PAGE_MAIN = 0,
    ARCADE_TT_PAGE_OPTIONS = 1,
    ARCADE_TT_TRANSITION_EXIT = 1,
    ARCADE_TT_RESULT_NONE = 0,
    ARCADE_TT_RESULT_OPEN = 1,
    ARCADE_TT_RESULT_EXIT = 2,
    ARCADE_TT_RESULT_TRANSITION = 4
};

char g_arcade_tt_settings_opened RACE_BSS = 0;
unsigned int g_arcade_tt_transition_handle RACE_BSS = 0;
short g_arcade_tt_option_timer RACE_BSS = 0;

static const char g_arcade_tt_empty_panel_suffix[] = "";
const char g_arcade_tt_choice_empty_text[] = "";

/* Set whether the initial transition shows results and clear any pending retry. */
void arcade_tt_prepare(int first_race)
{
    unsigned char *base = g_race_block_base;
    struct ArcadeTTSessionFlags *flags = (struct ArcadeTTSessionFlags *)(0xbcc4 + base);

    *(unsigned char *)&g_arcade_tt_show_results = first_race;
    flags->retry = 0;
}

/* Return whether the time-trial session has requested a retry. */
unsigned int arcade_tt_should_retry(void)
{
    unsigned char *base = g_race_block_base;
    struct ArcadeTTSessionFlags *flags = (struct ArcadeTTSessionFlags *)(0xbcc4 + base);

    return flags->retry != 0;
}

/* Set the transition mode and countdown, then initialize both message buffers in the settings workspace. */
static void arcade_tt_begin_transition(int transitionMode)
{
    short *page = g_race_tail_menu->currentPage;
    unsigned int handle;

    page[11] = transitionMode;
    page[10] = GT2_REFRESH_HZ / 3;
    handle = race_bind_settings_menu_workspace((unsigned int)g_race_result_state + 2920);
    g_arcade_tt_transition_handle = handle;
    race_init_message_buffer(handle);
    race_init_secondary_message_buffer(handle);
}

/* After the delay, exit or start the menu track and select the next page. A new best lap requires name entry before results. */
static unsigned int arcade_tt_step_transition(void)
{
    short *page = g_race_tail_menu->currentPage;
    unsigned int result = ARCADE_TT_RESULT_NONE;

    if (page[10] > 0 && --page[10] == 0) {
        if (page[11] == ARCADE_TT_TRANSITION_EXIT) {
            result = ARCADE_TT_RESULT_TRANSITION;
        } else {
            if (*(char *)&g_arcade_tt_show_results) {
                unsigned char *base;
                struct ArcadeTTLapResultHeader *lap;
                int offset = 0xc508;
                int updated;

                call_cd_stream_play_track(8);
                ((struct ArcadeTimeTrialState *)g_race_result_state)->show_results_mode = 1;
                base = g_race_block_base;
                lap = (struct ArcadeTTLapResultHeader *)(base + offset);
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
            result = ARCADE_TT_RESULT_OPEN;
        }
    }
    return result;
}

/* The transition page has no drawing of its own. */
static void arcade_tt_draw_transition(void)
{
}

/* Stop the CD stream and allow one third of a second before leaving the page. */
static void arcade_tt_begin_stream_stop(void)
{
    short *page = g_race_tail_menu->currentPage;

    page[10] = RACE_FPS / 3;
    call_cd_stream_stop();
}

/* Signal exit only after the page countdown passes zero. */
static unsigned int arcade_tt_step_exit_delay(void)
{
    short *page = g_race_tail_menu->currentPage;

    return --page[10] < 0 ? 4 : 0;
}

/* The exit countdown requires no page-specific drawing. */
static void arcade_tt_draw_exit_delay(void)
{
}

/* Bind the name field to the race name buffer with an eleven-character limit and unit scale. */
static void arcade_tt_init_name_entry(void)
{
    short *page = g_race_tail_menu->currentPage;
    struct ArcadeTTNameEntryField *state;
    char *base;

    page[10] = RACE_FPS * 2 / 5;
    initMenuChoiceList((unsigned int)((struct ArcadeTimeTrialState *)g_race_result_state)->name_entry_work, g_arcade_tt_name_field_config);
    state = (struct ArcadeTTNameEntryField *)((struct ArcadeTimeTrialState *)g_race_result_state)->name_entry_work;
    base = (char *)g_race_block_base;
    state->text = base + 0x7c8f;
    state->length = 11;
    state->scale = 256;
}

/* Open the keyboard after the delay and commit the course-record details on confirmation before showing split results. */
static unsigned int arcade_tt_update_name_entry(void)
{
    short *page = g_race_tail_menu->currentPage;
    TailPadInput *input = &g_race_tail_menu->input;
    unsigned int result = ARCADE_TT_RESULT_NONE;
    struct ArcadeTTNameEntryField *state;
    char *base;
    struct RaceBlock *record;
    ArcadeTimeTrialCourseRecord *entry;

    if (page[10] > 0 && --page[10] == 0) {
        openTextEntryKeyboard(&g_race_result_state->nameField);
        state = (struct ArcadeTTNameEntryField *)((struct ArcadeTimeTrialState *)g_race_result_state)->name_entry_work;
        state->textLength = crt_strlen(state->text);
    }
    switch (handleMenuChoiceListInput(&g_race_result_state->nameField, input)) {
    case ARCADE_TT_CODE_NONE:
        break;
    case ARCADE_TT_CODE_CANCEL:
        play_menu_sfx(0);
        break;
    case ARCADE_TT_CODE_ACCEPT:
        play_menu_sfx(3);
        entry = get_current_course_record();
        base = (char *)g_race_block_base;
        strcpy(entry->name, base + 0x7c8f);
        entry = get_current_course_record();
        record = (struct RaceBlock *)(base + 0xbf7c);
        entry->value = record->cars[0].body;
        strcpy((char *)record->entry_options, (char *)record + 236);
        closeTextEntryKeyboard(&g_race_result_state->nameField);
        push_page__9QuickMenuP12BaseMenuPage(g_race_tail_menu, &g_arcade_tt_split_results_page);
        result = ARCADE_TT_RESULT_OPEN;
        break;
    }
    return result;
}

/* Render the name field on the page draw layer and return the detail renderer's result. */
static unsigned int arcade_tt_draw_name_entry(struct ArcadeTTDrawContext *drawContext, unsigned int unusedDrawParam, unsigned int detailDrawParam)
{
    unsigned int drawLayer;
    unsigned int nameFieldAddr;
    unsigned int drawResult;

    drawLayer = drawContext->draw;
    nameFieldAddr = (unsigned int)((struct ArcadeTimeTrialState *)g_race_result_state)->name_entry_work;
    drawResult = drawTransitionScreenDetail(nameFieldAddr, drawLayer);
    return drawResult;
}

/* Draw a visible split row using the list fade and row scale; report the row as selectable on query. */
static int arcade_tt_split_row_handler(int event, void *context, int selection)
{
    KeyText text, *p;
    unsigned int draw = (unsigned int)((RaceMenuListEvent *)context)->ot;
    RaceMenuListState *state = ((RaceMenuListEvent *)context)->state;
    int y = ((RaceMenuListEvent *)context)->y + 8;
    unsigned int result = ARCADE_TT_RESULT_NONE;

    initKeyText(&text, 6);
    p = &text;
    p->mode = 1;
    switch (event) {
    case ARCADE_TT_EVENT_DRAW: {
        int visibility = state->focus;
        unsigned int visible = visibility >= 0;
        visible |= visibility < -1;

        if (visible) {
            int fade = (state->fade * 128) / state->fade_frames;
            int color = (((RaceMenuListEvent *)context)->bright * fade) >> 7;
            race_draw_split_time_row((unsigned int)&((struct ArcadeTimeTrialState *)g_race_result_state)->rows[selection],
                          draw, (RaceSplitTextContext *)p, 34, y, color);
        }
        break;
    }
    case ARCADE_TT_EVENT_QUERY:
        result = ARCADE_TT_RESULT_OPEN;
        break;
    }

    return result;
}

/* Write the fastest time for each of four splits across the ranked laps and the current lap. Unset splits retain the unsigned maximum. */
static void arcade_tt_find_best_split_times(unsigned *best)
{
    unsigned char *base = g_race_block_base;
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
            splitTime = get_lap_record_split_time((struct SlotSet *)results->entries[i], splitIndex);
            if (splitTime < best[splitIndex])
                best[splitIndex] = splitTime;
            splitIndex++;
        }
        i++;
    }
    bestSplit = best;
    while (1) {
        if (splitIndex >= 4) break;
        splitTime = get_lap_record_split_time((struct SlotSet *)results->current.bytes, splitIndex);
        if (splitTime < *bestSplit)
            *bestSplit = splitTime;
        bestSplit++;
        splitIndex++;
    }
}

/* Highlight each split that matches or beats its best time. The caller independently controls the total highlight. */
static void arcade_tt_set_split_row_colors(int *colors, int highlightTotal, unsigned char resultEntry[20], unsigned *bestSplits)
{
    int splitIndex;
    colors[0] = 0x214465a;
    colors[5] = 0x25a5a5a;
    if (highlightTotal)
        colors[5] = 0x2013060;
    for (splitIndex = 0; splitIndex < 4; splitIndex++) {
        colors[splitIndex + 1] = 0x25a5a5a;
        if (bestSplits[splitIndex] >= get_lap_record_split_time((struct SlotSet *)resultEntry, splitIndex))
            colors[splitIndex + 1] = 0x2013060;
    }
}

/* Build the ranked split table and player and course-record comparisons, then schedule the results list reveal. */
static void arcade_tt_init_split_results(void)
{
    unsigned bestSplits[4];
    int colors[6], ctx[8];
    unsigned char *base = g_race_block_base;
    struct ArcadeTTLapResults *results = (struct ArcadeTTLapResults *)(base + 0xc5a8);
    int selected = results->selected;
    int i, firstRankIndex, width;
    unsigned char *row;
    race_init_centered_label_panel(&((struct ArcadeTimeTrialState *)g_race_result_state)->header_panel, base + 0xbf9c, &g_race_tail_menu->text);
    ((struct ArcadeTimeTrialState *)g_race_result_state)->header_panel.gauge.frame = 0;
    startTextSlotReveal(((struct ArcadeTimeTrialState *)g_race_result_state)->header_panel.label, -1);
    arcade_tt_find_best_split_times(bestSplits);
    {
        struct ArcadeTimeTrialState *panel = (struct ArcadeTimeTrialState *)g_race_result_state;
        int count = results->count;
        panel->split_count = count;
    }
    firstRankIndex = results->total - results->count;
    for (i = 0;; i++) {
        int rank;
        if (i >= ((struct ArcadeTimeTrialState *)g_race_result_state)->split_count)
            break;
        rank = firstRankIndex + i;
        row = results->entries[i];
        arcade_tt_set_split_row_colors(colors, rank == selected, row, bestSplits);
        race_init_split_time_row(&((struct ArcadeTimeTrialState *)g_race_result_state)->rows[i], rank + 1, (unsigned)row, (RaceSplitRowColors *)colors);
    }
    arcade_tt_set_split_row_colors(colors, 1, results->current.bytes, bestSplits);
    race_init_split_time_row(&((struct ArcadeTimeTrialState *)g_race_result_state)->player_row, selected + 1, (unsigned)results->current.bytes, (RaceSplitRowColors *)colors);
    ((struct ArcadeTimeTrialState *)g_race_result_state)->player_gauge = g_arcade_tt_split_panel_template;
    ((struct ArcadeTimeTrialState *)g_race_result_state)->player_gauge.frame = -1;
    race_init_value_panel(&((struct ArcadeTimeTrialState *)g_race_result_state)->player_panel, g_arcade_tt_player_panel_config);
    for (i = 4; i >= 0; i--)
        colors[i] = 0x025a5a5a;
    colors[5] = 0x02011660;
    {
        RaceSplitTimeRow *panel = &((struct ArcadeTimeTrialState *)g_race_result_state)->record_row;
        race_init_split_time_row(panel, -1, (unsigned)get_current_course_record(), (RaceSplitRowColors *)colors);
    }
    ((struct ArcadeTimeTrialState *)g_race_result_state)->record_gauge = g_arcade_tt_split_panel_template;
    ((struct ArcadeTimeTrialState *)g_race_result_state)->record_gauge.frame = -1;
    race_init_value_panel(&((struct ArcadeTimeTrialState *)g_race_result_state)->record_panel, g_arcade_tt_record_panel_config);
    applyFontStyle((Vec3 *)ctx, (Vec3 *)&g_race_font_medium);
    i = measureSpacedText((KeyText *)ctx, g_arcade_tt_record_detail_labels, 1);
    width = measureSpacedText((KeyText *)ctx, g_arcade_tt_record_detail_labels + 11, 1);
    if (i < width)
        i = width;
    g_arcade_tt_record_car_panel_config->width = i + 4;
    g_arcade_tt_record_name_panel_config->width = i + 4;
    ((struct ArcadeTimeTrialState *)g_race_result_state)->detail_label_x = i + 32;
    race_init_value_panel(&((struct ArcadeTimeTrialState *)g_race_result_state)->record_car_panel, g_arcade_tt_record_car_panel_config);
    race_init_value_panel(&((struct ArcadeTimeTrialState *)g_race_result_state)->record_name_panel, g_arcade_tt_record_name_panel_config);
    {
        int count = ((struct ArcadeTimeTrialState *)g_race_result_state)->split_count;
        g_arcade_tt_split_list[0] = count;
    }
    initMenuList(g_arcade_tt_split_list, arcade_tt_split_row_handler, 0);
    ((struct ArcadeTimeTrialState *)g_race_result_state)->footer = g_arcade_tt_footer_template;
    ((struct ArcadeTimeTrialState *)g_race_result_state)->footer.index = -1;
    ((short *)g_race_tail_menu->currentPage)[10] = RACE_FPS * 2 / 5;
}

/* Advance the results reveal and handle dismissal. Mandatory results reject cancellation and continue to the choice page on acceptance. */
static unsigned int arcade_tt_update_split_results(unsigned int flags)
{
    enum { panel_offset = GT2_EXIT_DELAY_FRAMES };
    short *page = g_race_tail_menu->currentPage;
    TailPadInput *input = &g_race_tail_menu->input;
    int result = ARCADE_TT_RESULT_NONE;
    struct ArcadeTimeTrialState *p, *base;
    struct ArcadeTTResultsFooter *footer;
    RaceCenteredLabelPanel *header;
    RaceTransitionGauge *playerGauge, *recordGauge;
    RaceValuePanel *playerPanel, *recordPanel, *recordCarPanel, *recordNamePanel, *fadePlayerPanel, *fadeRecordPanel, *fadeRecordCarPanel, *fadeRecordNamePanel;
    int accept, cancel;

    if (page[10] > 0) {
        switch (--page[10]) {
        case 0:
            startMenuListOpen(g_arcade_tt_split_list);
            break;
        case 8:
            base = (struct ArcadeTimeTrialState *)g_race_result_state;
            base->player_gauge.frame = 0;
            base->record_gauge.frame = 0;
            break;
        case 12:
            playerPanel = &((struct ArcadeTimeTrialState *)g_race_result_state)->player_panel;
            playerPanel->gauge.frame = 0;
            startTextSlotReveal(playerPanel->label, -1);
            playerPanel->frame = 0;
            recordPanel = &((struct ArcadeTimeTrialState *)g_race_result_state)->record_panel;
            recordPanel->gauge.frame = 0;
            startTextSlotReveal(recordPanel->label, -1);
            recordPanel->frame = 0;
            recordCarPanel = &((struct ArcadeTimeTrialState *)g_race_result_state)->record_car_panel;
            recordCarPanel->gauge.frame = 0;
            startTextSlotReveal(recordCarPanel->label, -1);
            recordCarPanel->frame = 0;
            recordNamePanel = &((struct ArcadeTimeTrialState *)g_race_result_state)->record_name_panel;
            recordNamePanel->gauge.frame = 0;
            startTextSlotReveal(recordNamePanel->label, -1);
            recordNamePanel->frame = 0;
            ((struct ArcadeTimeTrialState *)g_race_result_state)->footer.index = 0;
            break;
        }
    }
    handleMenuListInput(g_arcade_tt_split_list, input);
    menu_clamp_selection(g_arcade_tt_split_list, 3, ((struct ArcadeTimeTrialState *)g_race_result_state)->split_count - 3);
    menu_advance_rect_transition(&((struct ArcadeTimeTrialState *)g_race_result_state)->footer);
    menu_advance_gauge_transition(&((struct ArcadeTimeTrialState *)g_race_result_state)->player_gauge);
    race_update_value_panel(&((struct ArcadeTimeTrialState *)g_race_result_state)->player_panel);
    menu_advance_gauge_transition(&((struct ArcadeTimeTrialState *)g_race_result_state)->record_gauge);
    race_update_value_panel(&((struct ArcadeTimeTrialState *)g_race_result_state)->record_panel);
    race_update_value_panel(&((struct ArcadeTimeTrialState *)g_race_result_state)->record_car_panel);
    race_update_value_panel(&((struct ArcadeTimeTrialState *)g_race_result_state)->record_name_panel);
    p = (struct ArcadeTimeTrialState *)g_race_result_state;
    menu_advance_gauge_transition(&p->header_panel);
    updateTextSlotTimer(p->header_panel.label);

    if (!page[10] && (flags & 1)) {
        accept = (input->buttons & 0xa00) != 0;
        cancel = (input->buttons & 0x500) != 0;
        if (accept | cancel) {
            if (cancel) {
                if (((struct ArcadeTimeTrialState *)g_race_result_state)->show_results_mode) {
                    play_menu_sfx(0);
                    return result;
                }
                play_menu_sfx(4);
            } else if (accept) {
                play_menu_sfx(3);
            }
            header = &((struct ArcadeTimeTrialState *)g_race_result_state)->header_panel;
            header->gauge.frame = ~header->gauge.duration;
            startTextSlotFadeOut(header->label);
            startMenuListClose((struct UiAnimState *)g_arcade_tt_split_list);
            playerGauge = &((struct ArcadeTimeTrialState *)g_race_result_state)->player_gauge;
            playerGauge->frame = ~playerGauge->duration;
            fadePlayerPanel = &((struct ArcadeTimeTrialState *)g_race_result_state)->player_panel;
            fadePlayerPanel->gauge.frame = ~fadePlayerPanel->gauge.duration;
            startTextSlotFadeOut(fadePlayerPanel->label);
            fadePlayerPanel->frame = panel_offset;
            recordGauge = &((struct ArcadeTimeTrialState *)g_race_result_state)->record_gauge;
            recordGauge->frame = ~recordGauge->duration;
            fadeRecordPanel = &((struct ArcadeTimeTrialState *)g_race_result_state)->record_panel;
            fadeRecordPanel->gauge.frame = ~fadeRecordPanel->gauge.duration;
            startTextSlotFadeOut(fadeRecordPanel->label);
            fadeRecordPanel->frame = panel_offset;
            fadeRecordCarPanel = &((struct ArcadeTimeTrialState *)g_race_result_state)->record_car_panel;
            fadeRecordCarPanel->gauge.frame = ~fadeRecordCarPanel->gauge.duration;
            startTextSlotFadeOut(fadeRecordCarPanel->label);
            fadeRecordCarPanel->frame = panel_offset;
            fadeRecordNamePanel = &((struct ArcadeTimeTrialState *)g_race_result_state)->record_name_panel;
            fadeRecordNamePanel->gauge.frame = ~fadeRecordNamePanel->gauge.duration;
            startTextSlotFadeOut(fadeRecordNamePanel->label);
            fadeRecordNamePanel->frame = panel_offset;
            footer = &((struct ArcadeTimeTrialState *)g_race_result_state)->footer;
            footer->index = ~footer->duration;
            if (((struct ArcadeTimeTrialState *)g_race_result_state)->show_results_mode) {
                push_page__9QuickMenuP12BaseMenuPage(g_race_tail_menu, &g_arcade_tt_choice_page);
                result = ARCADE_TT_RESULT_OPEN;
            } else {
                result = ARCADE_TT_RESULT_EXIT;
            }
        }
    }
    return result;
}

/* Renders the time-trial split-sector table, top-speed readout, and course
 * record comparison panels with interpolated fade-in brightness. */
static void arcade_tt_draw_split_results(struct ArcadeTTDrawContext *drawContext)
{
    KeyText text, *p1, *p2;
    char speedText[64];
    char headingText[64];
    enum { SPEED_LABEL_OFFSET = GT2_RESULT_SPEED_LABEL_OFFSET };
    unsigned int draw = drawContext->draw;
    RaceMenuListState *panel_state;
    RaceTransitionGauge *panel;
    struct ArcadeTimeTrialState *state;
    int i, x;

    initKeyText(&text, 6);
    p1 = &text;
    p1->mode = 1;
    race_draw_centered_label_panel(&((struct ArcadeTimeTrialState *)g_race_result_state)->header_panel, (unsigned long *)draw, 176, 94, (int)p1);
    panel_state = (RaceMenuListState *)g_arcade_tt_split_list;
    draw_ui_list(panel_state, (unsigned long *)(draw + 8));
    if (panel_state->focus >= 0) {
        int fade = (panel_state->fade << 7) / panel_state->fade_frames;
        p1->orderingTable = (unsigned long *)draw;
        p1->flags = (p1->flags & ~0x600000) | 0x200000;
        p1->color = menu_interpolate_color((unsigned char *)&g_arcade_tt_fade_base_color, (unsigned char *)&g_arcade_tt_split_heading_color, fade, 128);
        applyFontStyle(&p1->font, (Vec3 *)&g_race_font_medium);
        drawSpacedTextRightAligned(p1, (const char *)&g_selected_race_text_record, 42, 136, 1);
        x = 74;
        for (i = 0; i < 4; i++, x += 60) {
            crt_sprintf_gtos_alias(headingText, g_arcade_tt_split_heading_format, i + 1);
            drawSpacedTextCentered(&text, headingText, x, 136, 1);
        }
        drawSpacedTextCentered(&text, g_arcade_tt_final_column_heading, x, 136, 1);
    }
    menu_draw_transition_gauge(&((struct ArcadeTimeTrialState *)g_race_result_state)->player_gauge, (unsigned long *)draw, 0, 304);
    gpu_alloc_draw_mode((unsigned long *)draw, 544);
    state = (struct ArcadeTimeTrialState *)g_race_result_state;
    panel = &state->player_gauge;
    {
        int timer = panel->frame;
        unsigned int visible = timer >= 0;
        visible |= timer < -1;
        if (visible) {
            char *unit;
            unsigned char *result_bytes;
            struct ArcadeTTLapResults *result;
            RaceSplitTimeRow *row = &state->player_row;
            race_draw_split_time_row((unsigned int)row, draw, (RaceSplitTextContext *)&text, 34, 320, menu_get_gauge_transition_level(panel));
            result_bytes = g_race_block_base;
            result_bytes += 0xc5a8;
            result = (struct ArcadeTTLapResults *)result_bytes;
            format_clamped_hundredths(speedText, result->current.info.top_speed);
            unit = (char *)&g_race_hundredths_unit_text;
            crt_strcat(speedText, unit);
            if (~result->current.info.best_time) {
                drawTextWithFixedWidthDigitsRightAligned(&text, speedText, 336, 300, 1, -3, 0);
                drawSpacedTextRightAligned(&text, unit + SPEED_LABEL_OFFSET, 264, 300, 1);
            }
        }
    }
    p2 = &text;
    race_draw_value_panel(&((struct ArcadeTimeTrialState *)g_race_result_state)->player_panel, (unsigned int *)draw, 20, 290, p2);
    menu_draw_centered_transition_rect(&((struct ArcadeTimeTrialState *)g_race_result_state)->footer, draw);
    menu_draw_transition_gauge(&((struct ArcadeTimeTrialState *)g_race_result_state)->record_gauge, (unsigned long *)draw, 0, 364);
    gpu_alloc_draw_mode((unsigned long *)draw, 544);
    state = (struct ArcadeTimeTrialState *)g_race_result_state;
    panel = &state->record_gauge;
    {
        int timer = panel->frame;
        unsigned int visible = timer >= 0;
        visible |= timer < -1;
        if (visible) {
            char *unit;
            ArcadeTimeTrialCourseRecord *entry;
            RaceSplitTimeRow *row = &state->record_row;
            race_draw_split_time_row((unsigned int)row, draw, (RaceSplitTextContext *)p2, 34, 380, menu_get_gauge_transition_level(panel));
            entry = get_current_course_record();
            format_clamped_hundredths(speedText, entry->speed);
            unit = (char *)&g_race_hundredths_unit_text;
            crt_strcat(speedText, unit);
            entry = get_current_course_record();
            if (~entry->time) {
                unsigned char *car_name;
                unsigned int color;
                short *rect;
                drawTextWithFixedWidthDigitsRightAligned(p2, speedText, 336, 360, 1, -3, 0);
                drawSpacedTextRightAligned(p2, unit + SPEED_LABEL_OFFSET, 264, 360, 1);
                car_name = g_race_block_base;
                car_name += 0xc4b8;
                color = menu_interpolate_color((unsigned char *)&g_arcade_tt_fade_base_color, (unsigned char *)&g_arcade_tt_record_detail_color, menu_get_gauge_transition_level(&((struct ArcadeTimeTrialState *)g_race_result_state)->record_gauge), 128);
                p2->color = color;
                drawSpacedText(p2, (char *)car_name, ((struct ArcadeTimeTrialState *)g_race_result_state)->detail_label_x + 6, 404, 1);
                rect = (short *)menu_alloc_clip((unsigned long *)draw, color);
                rect[0] = ((struct ArcadeTimeTrialState *)g_race_result_state)->detail_label_x;
                rect[1] = 392;
                rect[2] = 4;
                rect[3] = 6;
                entry = get_current_course_record();
                drawSpacedText(p2, entry->name, ((struct ArcadeTimeTrialState *)g_race_result_state)->detail_label_x + 6, 426, 1);
                rect = (short *)menu_alloc_clip((unsigned long *)draw, color);
                rect[0] = ((struct ArcadeTimeTrialState *)g_race_result_state)->detail_label_x;
                rect[1] = 414;
                rect[2] = 4;
                rect[3] = 6;
                gpu_alloc_draw_mode((unsigned long *)draw, 544);
                race_draw_value_panel(&((struct ArcadeTimeTrialState *)g_race_result_state)->record_car_panel, (unsigned int *)draw, 20, 396, p2);
                race_draw_value_panel(&((struct ArcadeTimeTrialState *)g_race_result_state)->record_name_panel, (unsigned int *)draw, 20, 418, p2);
            }
        }
    }
    race_draw_value_panel(&((struct ArcadeTimeTrialState *)g_race_result_state)->record_panel, (unsigned int *)draw, 20, 350, &text);
}

/* Actions 0 4 initialize, reveal, close, advance and draw a choice. Action 5 clears highlighting, 6 highlights immediately, 7 highlights normally and 8 queries availability. */
static int arcade_tt_choice_handler(int action, void *context, int index)
{
    int maxLabelWidth, i;
    unsigned long *ot;
    int x, y;
    struct ArcadeTimeTrialState *state = (struct ArcadeTimeTrialState *)g_race_result_state;
    KeyText text, *p;
    ArcadeTimeTrialChoiceLabel *label = &state->labels[index];
    RaceTransitionGauge *panel = &state->panels[index];

    int result;
    result = maxLabelWidth = 0;
    ot = ((ArcadeTimeTrialChoiceDrawArgs *)context)->ot;
    x = ((ArcadeTimeTrialChoiceDrawArgs *)context)->x;
    y = ((ArcadeTimeTrialChoiceDrawArgs *)context)->y;
    initKeyText(&text, 6);
    p = &text;
    p->mode = 1;
    applyFontStyle(&p->font, &g_race_font_body);
    switch (action) {
    case ARCADE_TT_EVENT_INIT: {
        struct RaceColorChoice *entries;
        i = 0;
        entries = g_arcade_tt_choices;
        for (; i < 9; i++, entries++) {
            int labelWidth = measureSpacedText(&text, entries->text, 2);
            if (maxLabelWidth < labelWidth) maxLabelWidth = labelWidth;
        }
        initTextSlot(label, &g_arcade_tt_choice_label_style, g_arcade_tt_choices[index].text);
        *panel = *(RaceTransitionGauge *)&g_arcade_tt_choice_panel_template;
        panel->width = maxLabelWidth + 16;
        panel->frame = -1;
        break;
    }
    case ARCADE_TT_EVENT_REVEAL:
        startTextSlotReveal(label, -1);
        panel->frame = 0;
        break;
    case ARCADE_TT_EVENT_FADE:
        startTextSlotFadeOut(label);
        panel->frame = ~panel->duration;
        break;
    case ARCADE_TT_EVENT_UPDATE:
        updateTextSlotTimer(label);
        menu_advance_gauge_transition(panel);
        break;
    case ARCADE_TT_EVENT_DRAW: {
        int value = ((ArcadeTimeTrialChoiceDrawArgs *)context)->value;
        label->value = value;
        drawTextSlot(label, ot, x, y + 24, &text);
        menu_draw_transition_gauge(panel, ot + 1, x - 8, y - 2);
        gpu_alloc_draw_mode(ot + 1, 544);
        break;
    }
    case ARCADE_TT_EVENT_DIM:
        label->color = 0x707070;
        label->flags &= ~8;
        break;
    case ARCADE_TT_EVENT_SHOW:
        label->color = 0x907040;
        label->flags |= 8;
        showTextSlotImmediately((struct SlotItem *)label);
        break;
    case ARCADE_TT_EVENT_HIGHLIGHT:
        label->color = 0x907040;
        label->flags |= 8;
        break;
    case ARCADE_TT_EVENT_QUERY: {
        struct RaceColorChoice *entry = g_arcade_tt_choices;
        result = entry[index].enabled;
        break;
    }
    }
    return result;
}

#if !GT2_LOCALE_EU
static int arcade_tt_option_handler(int event, void *context, int index);
#endif

/* Ignore reveal and close events (1 and 2), draw the animated race-type option on 4, and report it enabled on 8. */
int arcade_tt_option_handler(int event, void *context, int index)
{
    KeyText text, *p;
    unsigned base, highlight, fill, gray;
    int top;
    int x = ((ArcadeTimeTrialOptionArgs *)context)->x;
    short *item = (short *)((ArcadeTimeTrialOptionArgs *)context)->listState;
    int y = ((ArcadeTimeTrialOptionArgs *)context)->y;
    unsigned list = ((ArcadeTimeTrialOptionArgs *)context)->ot;
    int result = ARCADE_TT_RESULT_NONE;
    int scale, phase;
    unsigned color;
    ArcadeTimeTrialOptionRect *rect;
    ArcadeTimeTrialOptionOutline *poly;

    initKeyText(&text, 6);
    p = &text;
    p->orderingTable = (unsigned long *)list;
    p->flags = (p->flags & ~0x600000) | 0x200000;
    applyFontStyle(&p->font, (Vec3 *)&g_race_font_medium);
    top = y + 8;
    switch (event) {
    case ARCADE_TT_EVENT_REVEAL:
    case ARCADE_TT_EVENT_FADE: break;
    case ARCADE_TT_EVENT_QUERY:
        result = ARCADE_TT_RESULT_OPEN;
        break;
    case ARCADE_TT_EVENT_DRAW: {
        int visible = ((unsigned)~item[19] >> 31) | (item[19] < -1);
        if (visible) {
            scale = (item[18] << 7) / item[10];
            if (scale <= 0) break;
            base = 0x323c50;
            highlight = 0x2a2a2a2;
            gray = 0x646464;
            if (item[19] >= 0)
                x += (128 - scale) >> 1;
            fill = menu_interpolate_color((unsigned char *)&g_arcade_tt_fade_base_color, (unsigned char *)&base, scale, 512);
            color = menu_interpolate_color((unsigned char *)&g_arcade_tt_fade_base_color, (unsigned char *)&base, scale, 256);
            phase = g_arcade_tt_option_timer;
            if (phase > GT2_FADE_FRAMES) phase = GT2_FADE_FRAMES;
            if (index == item[3]) {
                fill = menu_interpolate_color((unsigned char *)&g_arcade_tt_fade_base_color, (unsigned char *)&base, scale, 128);
                color = menu_interpolate_color((unsigned char *)&highlight, (unsigned char *)&fill, phase, GT2_FADE_FRAMES);
            }
            p->color = menu_interpolate_color((unsigned char *)&g_arcade_tt_fade_base_color, (unsigned char *)&gray, scale, 128);
            drawSpacedTextCentered(p, g_arcade_tt_option_labels[index], x + 40, top + 20, 1);
            rect = (ArcadeTimeTrialOptionRect *)menu_alloc_clip((unsigned long *)list, color);
            rect->x = x + 2;
            rect->y = top + 2;
            rect->w = 77;
            rect->h = 21;
            poly = (ArcadeTimeTrialOptionOutline *)gpu_alloc_flat_polyline5((unsigned long *)list, fill);
            poly->point1X = poly->point4X = poly->point5X = x;
            poly->point2X = poly->point3X = x + 80;
            poly->point1Y = poly->point2Y = poly->point5Y = top;
            poly->point3Y = poly->point4Y = top + 24;
            gpu_alloc_draw_mode((unsigned long *)list, 544);
            rect = (ArcadeTimeTrialOptionRect *)menu_alloc_clip((unsigned long *)list, 0x2000000);
            rect->x = x;
            rect->y = top;
            rect->w = 80;
            rect->h = 24;
            gpu_alloc_draw_mode((unsigned long *)list, 512);
        }
        break;
    }
    }
    return result;
}

/* Preserve the choice list when resuming, refresh option availability and prepare the model preview. */
static void arcade_tt_init_choice_page(unsigned int resumePage, unsigned int unusedInitParam)
{
    struct TailMenu *menu = g_race_tail_menu;
    short *page = menu->currentPage;
    unsigned char *base, *settings;
    struct RaceBlock *data;
    int validSelection, type, index;
    short *entryCount;
    struct ArcadeTimeTrialState *state;
    struct RacePreviewIcon *icon;
    ((struct ArcadeTimeTrialState *)g_race_result_state)->show_results_mode = 0;
    page[10] = RACE_FPS * 4 / 15;
    page[11] = -1;
    page[12] = ARCADE_TT_PAGE_MAIN;
    if (!resumePage) {
        g_arcade_tt_settings_opened = 0;
        initMenuList(g_arcade_tt_choice_list, arcade_tt_choice_handler, 0);
    }
    initMenuList(g_arcade_tt_option_list, arcade_tt_option_handler, 0);
    validSelection = 1;
    base = g_race_block_base;
    data = (struct RaceBlock *)(base + 0xbf7c);
    type = data->garage_slots[0];
    index = data->garage_slots[1];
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
    settings = g_race_block_base;
    {
        struct ArcadeTTSessionFlags *options = (struct ArcadeTTSessionFlags *)(settings + 0xbcc4);
        if (options->retry)
            g_arcade_tt_choices[4].enabled = 0;
    }
    {
        struct ArcadeTimeTrialState *panel = (struct ArcadeTimeTrialState *)g_race_result_state;
        icon = &panel->icon;
        {
            int mode = 64;
            icon->mode = mode;
        }
        icon->flag = 1;
        icon->kind = 0x7fd7;
        icon->count = 9;
        icon->value = g_race_preview_icon_data[0];
        initArcadeRingGeometry((struct ArcadeRing *)panel->ring_geometry, 0x80000);
    }
    race_init_preview_view(&((struct ArcadeTimeTrialState *)g_race_result_state)->preview_view, 200, 200);
    race_init_centered_label_panel(&((struct ArcadeTimeTrialState *)g_race_result_state)->choice_header, settings + 0xbf9c, &menu->text);
    state = (struct ArcadeTimeTrialState *)g_race_result_state;
    state->choice_header.gauge.frame = 0;
    startTextSlotReveal(state->choice_header.label, -1);
}

/* List results distinguish idle (-2), movement (-3), cancel (-1) and rejected choices (-4). Actions open race types (-7), time-trial messages (-6), settings (-5), splits (-4), transition messages (-3) or shared messages (-2); other actions exit. */
static int arcade_tt_update_choice_page(int active)
{
    struct TailMenu *menu = g_race_tail_menu;
    short *page = menu->currentPage;
    TailPadInput *input = &menu->input;
    int result = ARCADE_TT_RESULT_NONE;
    struct ArcadeTimeTrialState *state;
    int choice;

    if (page[10] > 0 && --page[10] == 0) {
        startMenuListOpen(g_arcade_tt_choice_list);
        ((short *)g_arcade_tt_choice_list)[14] = -1;
        page[11] = 0;
    }
    state = (struct ArcadeTimeTrialState *)g_race_result_state;
    menu_advance_gauge_transition(&state->choice_header);
    updateTextSlotTimer(state->choice_header.label);
    race_animate_preview_view((unsigned int)&((struct ArcadeTimeTrialState *)g_race_result_state)->preview_view, menu->menu_animation_value);
    if (!active)
        input = 0;
    if (page[12] == ARCADE_TT_PAGE_OPTIONS) {
        if (++g_arcade_tt_option_timer > RACE_FPS * 3 / 4)
            g_arcade_tt_option_timer = 0;
        handleMenuListInput(g_arcade_tt_choice_list, 0);
        choice = handleMenuListInput(g_arcade_tt_option_list, input);
        switch (choice) {
        case ARCADE_TT_CODE_NONE: break;
        case ARCADE_TT_CODE_BACK_OR_TRANSITION:
            play_menu_sfx(5);
            break;
        case ARCADE_TT_CODE_CANCEL:
            play_menu_sfx(2);
            page[12] = ARCADE_TT_PAGE_MAIN;
            startMenuListClose((struct UiAnimState *)g_arcade_tt_option_list);
            break;
        default:
            g_race_type_selection = choice;
            play_menu_sfx(1);
            page[12] = ARCADE_TT_PAGE_MAIN;
            startMenuListClose((struct UiAnimState *)g_arcade_tt_option_list);
            break;
        }
    } else {
        handleMenuListInput(g_arcade_tt_option_list, 0);
        choice = handleMenuListInput(g_arcade_tt_choice_list, input);
        switch (choice) {
        case ARCADE_TT_CODE_NONE: break;
        case ARCADE_TT_CODE_BACK_OR_TRANSITION:
            play_menu_sfx(6);
            break;
        case ARCADE_TT_CODE_EXIT_OR_RESULTS:
        case ARCADE_TT_CODE_CANCEL:
            play_menu_sfx(0);
            break;
        default: {
            int close = 1;
            char action = g_arcade_tt_choices[choice].action;
            switch (action) {
            case ARCADE_TT_ACTION_OPTIONS: {
                unsigned char *base = g_race_block_base;
                g_arcade_tt_option_timer = 0;
                play_menu_sfx(1);
                page[12] = ARCADE_TT_PAGE_OPTIONS;
                {
                    short *list = (short *)g_arcade_tt_option_list;
                    list[3] = base[181];
                    startMenuListOpen(list);
                }
                close = 0;
                break;
            }
            case ARCADE_TT_ACTION_SETTINGS:
                g_arcade_tt_settings_opened = 1;
                push_page__9QuickMenuP12BaseMenuPage(g_race_tail_menu, &g_race_settings_menu_page);
                result = ARCADE_TT_RESULT_OPEN;
                break;
            case ARCADE_TT_CODE_EXIT_OR_RESULTS:
                push_page__9QuickMenuP12BaseMenuPage(g_race_tail_menu, &g_arcade_tt_split_results_page);
                result = ARCADE_TT_RESULT_OPEN;
                break;
            case ARCADE_TT_CODE_NONE:
                push_page__9QuickMenuP12BaseMenuPage(menu, &g_race_shared_message_page);
                result = ARCADE_TT_RESULT_OPEN;
                race_init_message_buffer(g_arcade_tt_transition_handle);
                break;
            case ARCADE_TT_ACTION_TIME_TRIAL_MESSAGE:
                push_page__9QuickMenuP12BaseMenuPage(menu, &g_race_time_trial_message_page);
                result = ARCADE_TT_RESULT_OPEN;
                race_init_secondary_message_buffer(g_arcade_tt_transition_handle);
                break;
            case ARCADE_TT_CODE_BACK_OR_TRANSITION:
                push_page__9QuickMenuP12BaseMenuPage(menu, &g_race_transition_message_page);
                result = ARCADE_TT_RESULT_OPEN;
                break;
            default:
                menu->choice = action;
                push_page__9QuickMenuP12BaseMenuPage(menu, &g_arcade_tt_exit_page);
                result = ARCADE_TT_RESULT_OPEN;
                break;
            }
            if (close) {
                RaceCenteredLabelPanel *panel;
                struct ArcadeTimeTrialState *race_state;
                play_menu_sfx(3);
                race_state = (struct ArcadeTimeTrialState *)g_race_result_state;
                panel = &race_state->choice_header;
                panel->gauge.frame = ~panel->gauge.duration;
                startTextSlotFadeOut(panel->label);
                startMenuListClose((struct UiAnimState *)g_arcade_tt_choice_list);
                page[11] = -1;
            }
            break;
        }
        }
    }
    return result;
}

/* Draw the choice and option lists, showing the model preview only while the page permits it. */
static void arcade_tt_draw_choice_page(unsigned long **ctx)
{
    struct ArcadeTTSpritePrim *sprite;
    unsigned long *ot = ctx[2];
    char *state = (char *)g_race_tail_menu;
    short *page = ((struct TailMenu *)state)->currentPage;
    short *menu;
    char *draw;
    unsigned long *layer;
    short rect[4];
    int shade;

    draw_ui_list(g_arcade_tt_option_list, ot);
    race_draw_centered_label_panel(&((struct ArcadeTimeTrialState *)g_race_result_state)->choice_header, ot, 176, 94, (int)&((struct TailMenu *)state)->text);
    menu = (short *)g_arcade_tt_choice_list;
    draw_ui_list(menu, ot);
    draw = state;
    if (page[11] >= 0) {
        char *other = state + 208;
        state += 192;
        race_draw_model_preview((struct RacePreviewModel *)&((struct ArcadeTimeTrialState *)g_race_result_state)->icon, (struct RacePreviewCtx *)state, other, (struct RacePreviewView *)&((struct ArcadeTimeTrialState *)g_race_result_state)->preview_view, 0);
    }
    rect[0] = 138;
    rect[1] = 240;
    rect[2] = 200;
    rect[3] = 200;
    state = draw + 192;
    ot_layer_set_clip(state, rect);
    shade = (menu[18] << 7) / menu[10];
    layer = ot + 2;
    sprite = (struct ArcadeTTSpritePrim *)ot_alloc_sprite(layer, shade | shade << 8 | shade << 16 | 0x2000000);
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

RaceTransitionGauge g_arcade_tt_split_panel_template = {
    0x160, 0x10, GT2_RACE_TIMING(12, 10), 0, 0x2000000, 0, 0xbcbcbc, 0, 0
};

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
