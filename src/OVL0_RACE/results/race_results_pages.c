/*
 * Post-race results tables, Arcade/Machine Test record updates, credit roll-up,
 * and on-screen driver name entry (bounded on GT2_BOUNDED_RANKING_SLOTS builds).
 */
#include "../race_late_internal.h"
#include "race_ui/race_result_state.h"

enum {
    RACE_RESULTS_EVENT_OPEN = 1,
    RACE_RESULTS_EVENT_DRAW = 4,
    RACE_RESULTS_EVENT_CLOSE = 8,
    RACE_RESULTS_MENU_MODE_RECORDS = 1,
    RACE_RESULTS_ACTION_NONE = 0,
    RACE_RESULTS_ACTION_SHOW_RECORDS = 4,
    RACE_RESULTS_ACTION_OPEN_PAGE = 1,
    RACE_RESULTS_CHOICE_NONE = -2,
    RACE_RESULTS_CHOICE_CANCEL = -1,
    RACE_RESULTS_CHOICE_SHARED_RECORD = 0,
    RACE_RESULTS_CHOICE_CONTINUE = 1
};

static int race_results_lap_list_callback(int event, void *context, int row_index)
{
    int result = 0;
    int level;
    int *ot = ((struct RaceResultsLapListItem *)context)->ot;
    struct RaceLapListAnimation *anim = ((struct RaceResultsLapListItem *)context)->anim;
    int brightness = ((struct RaceResultsLapListItem *)context)->brightness;
    int x = 250, x2, y;
    int *colors = (int *)&g_race_results_panel_number_style;
    struct RaceResultsKeyText storage, *text;
    struct RaceResultsLapEntry left, right;
    initKeyText(&storage, 6);
    text = &storage;
    text->flag = 1;
    if (((struct RaceResultsLapListState *)g_race_result_state)->dual)
        x = 210;
    x2 = x + 90;
    switch (event) {
    case RACE_RESULTS_EVENT_OPEN: {
        level = (short)(++((struct RaceResultsLapListState *)g_race_result_state)->count / 10);
        if (level > 4)
            level = 4;
        anim->delay = ((struct RaceResultsLapListState *)g_race_result_state)->delay = g_race_results_third_panel_timing_steps[level];
        g_race_results_third_panel_timing[1] = 0;
        ((struct RaceResultsLapListState *)g_race_result_state)->panel = g_race_results_third_panel;
        ((struct RaceResultsLapListState *)g_race_result_state)->panel.index = 0;
        setMenuListCursor(anim, row_index - 2);
        break;
    }
    case RACE_RESULTS_EVENT_DRAW:
        y = ((struct RaceResultsLapListItem *)context)->y + 8;
        if (anim->phase >= 0) {
            if (row_index < ((struct RaceResultsLapListState *)g_race_result_state)->count) {
                int label = ((struct RaceResultsLapListState *)g_race_result_state)->labels[row_index];
                int value = ((struct RaceResultsLapListState *)g_race_result_state)->left[row_index];
                left.label = label;
                left.value = value;
                if (((struct RaceResultsLapListState *)g_race_result_state)->dual) {
                    right.value = ((struct RaceResultsLapListState *)g_race_result_state)->right[row_index];
                    right.label = -1;
                }
                brightness = brightness * 100 >> 7;
                if (row_index == ((struct RaceResultsLapListState *)g_race_result_state)->count - 1) {
                    brightness = brightness * (int)menu_get_transition_level(g_race_results_third_panel_timing) >> 7;
                    if (g_race_results_third_panel_timing[1] != g_race_results_third_panel_timing[0]) {
                        int offset;
                        level = 128 - brightness;
                        if (level < 0) level = 0;
                        if (level > 128) level = 128;
                        offset = level >> 2;
                        colors[0] = colors[1] = level | level << 8 | level << 16 | 0x2000000;
                        race_draw_time_with_optional_number(&left, (unsigned int)(ot + 1), text, x - offset, y, colors, 1);
                        race_draw_time_with_optional_number(&left, (unsigned int)(ot + 1), text, x + offset, y, colors, 1);
                        if (((struct RaceResultsLapListState *)g_race_result_state)->dual) {
                            race_draw_time_with_optional_number(&left, (unsigned int)(ot + 1), text, x2 - offset, y, colors, 1);
                            race_draw_time_with_optional_number(&left, (unsigned int)(ot + 1), text, x2 + offset, y, colors, 1);
                        }
                    }
                }
                colors[0] = brightness | brightness << 8 | brightness << 16;
                colors[1] = (brightness >> 1) | (brightness >> 1) << 8 | brightness << 16;
                race_draw_time_with_optional_number(&left, (unsigned int)(ot + 1), &storage, x, y, colors, 0);
                if (((struct RaceResultsLapListState *)g_race_result_state)->dual)
                    race_draw_time_with_optional_number(&right, (unsigned int)(ot + 1), &storage, x2, y, colors, 0);
            }
            if (row_index == ((struct RaceResultsLapListState *)g_race_result_state)->count - 1) {
                menu_draw_transition_gauge(&((struct RaceResultsLapListState *)g_race_result_state)->panel, ot, ((struct RaceResultsLapListItem *)context)->x - 70, y - 16);
                gpu_alloc_draw_mode(ot, 544);
            }
        }
        if (anim->phase < -1) {
            int label, value;
            level = getMenuListFadeLevel(anim);
            label = ((struct RaceResultsLapListState *)g_race_result_state)->labels[row_index];
            value = ((struct RaceResultsLapListState *)g_race_result_state)->left[row_index];
            left.label = label;
            left.value = value;
            if (((struct RaceResultsLapListState *)g_race_result_state)->dual) {
                right.value = ((struct RaceResultsLapListState *)g_race_result_state)->right[row_index];
                right.label = -1;
            }
            brightness = brightness * 100 >> 7;
            brightness = brightness * level >> 7;
            colors[0] = brightness | brightness << 8 | brightness << 16;
            colors[1] = (brightness >> 1) | (brightness >> 1) << 8 | brightness << 16;
            race_draw_time_with_optional_number(&left, (unsigned int)(ot + 1), &storage, x, y, colors, 0);
            if (((struct RaceResultsLapListState *)g_race_result_state)->dual)
                race_draw_time_with_optional_number(&right, (unsigned int)(ot + 1), &storage, x2, y, colors, 0);
            menu_draw_transition_gauge(&((struct RaceResultsLapListState *)g_race_result_state)->panel, ot, ((struct RaceResultsLapListItem *)context)->x - 70, y - 16);
            gpu_alloc_draw_mode(ot, 544);
        }
        break;
    case RACE_RESULTS_EVENT_CLOSE:
        result = 1;
        break;
    }
    return result;
}


static void race_results_init_player_icon(unsigned int player_index)
{
    struct RaceResultsPrizeIcon *icon;
    char *state = (char *)g_race_result_state;
    char *base = (char *)&g_race_context;
    struct RaceSimulationCarEntry *car;

    icon = (struct RaceResultsPrizeIcon *)(state + 148);
    icon->mode = 64;
    icon->flag = 1;
    icon->kind = 0x7fd7;
    icon->count = 9;
    car = (struct RaceSimulationCarEntry *)(base - (int)player_index * -2880 + 392);
    icon->value = (unsigned int)car->motion.car_model;
    initArcadeRingGeometry((struct ArcadeRing *)(state + 160), 0x60000);
}

static void race_results_init_view(RacePreviewViewState *view)
{
    unsigned short *pitch_ptr;
    unsigned short *yaw_ptr;
    unsigned int vsync_count;
    unsigned int yaw_sample;
    unsigned int pitch_sample;
    unsigned int random_seed;

    view->ringEnabled = 1;
    pitch_ptr = &view->rotationX;
    *pitch_ptr = 94;
    yaw_ptr = &view->rotationY;
    *yaw_ptr = 0x1500;
    view->positionZ = 0x80000;
    view->screenWidth = 352;
    view->screenHeight = 300;
    view->clipLeft = -176;
    view->clipRight = 176;
    view->clipMaxY = 133;
    view->clipMinY = -52;
    view->clipNear = 400;
    view->ringMode = 0;
    view->tint = 0x3e3e3e;
    view->rotationZ = 0;
    view->offsetX = 0;
    view->offsetY = 0;
    view->offsetZ = 0;
    view->positionY = 0;
    view->positionX = 0;
    view->screenOffsetX = 0;
    view->screenOffsetY = 0;
    view->clipFar = 0x7fff;
    view->active_flags = 0;
    vsync_count = disp_wait_vsync(0);
    random_seed = vsync_count;
    yaw_sample = next_seeded_random(&random_seed);
    *yaw_ptr = yaw_sample & 4095;
    next_seeded_random(&random_seed);
    next_seeded_random(&random_seed);
    pitch_sample = next_seeded_random(&random_seed);
    *pitch_ptr = (pitch_sample & 127) + 80;
}

static void race_results_update_view(RacePreviewViewState *previewView, int menuAnimationValue)
{
    previewView->rotationY = (previewView->rotationY + 12) & 0x3fff;
    if (menuAnimationValue > 64400)
        previewView->positionZ += 0x8000;
}

static unsigned int race_results_has_record_choice(void)
{
    unsigned int result = 1;

    switch (get_race_mode()) {
    case RACE_TYPE_SPLIT_SCREEN:
    case RACE_TYPE_EVENT_RACE:
    case RACE_TYPE_SPECIAL_EVENT:
        result = 0;
    }
    if (get_race_setup_block()[9] == 0)
        result = 0;
    return result;
}

static void race_results_prepare_record_entry(void)
{
    struct RaceResultsRecordCandidate msg;
    char *base = (char *)g_race_block_base;
    struct RaceBlock *setup;
    struct RaceResultsRecordCandidate *ptr;
    struct RaceResultsPlayerLog *rec;
    int id = -1;
    int money;
    int points, mode;

    setup = (struct RaceBlock *)get_race_setup_block();
    msg.car_id = setup->cars[0].body;
    rec = (struct RaceResultsPlayerLog *)(base + 0xc5a8);
    money = rec->best_lap;
    points = rec->peak_speed;
    ptr = &msg;
    strcpy(ptr->name, g_license_empty_prefix);
    mode = get_race_mode();
    switch (mode) {
    case RACE_TYPE_MACHINE_TEST_400M:
        ptr->amount = money;
        id = insert_ranked_record_if_better(base + 14984, ptr, 0);
        break;
    case RACE_TYPE_MACHINE_TEST_1000M:
        ptr->amount = money;
        id = insert_ranked_record_if_better(base + 15148, ptr, 0);
        break;
    case RACE_TYPE_MACHINE_TEST_MAX_SPEED:
        ptr->amount = points;
        id = insert_ranked_record_if_better(base + 15312, ptr, 1);
        break;
    }
    ((struct RaceDetailedResultsState *)g_race_result_state)->count = id;
    g_race_result_state->number[0] = money;
    g_race_result_state->number[1] = points;
}

void race_results_menu_init(int mode)
{
    LatePageState *state = tail_page_state(late_menu());
    unsigned int buf = ((unsigned int)g_race_result_state + 1603) & ~3;

    state->countdown = 24;
    state->mode = mode;
    race_init_message_buffer_with_next_page((unsigned int)g_race_champion_next_page, buf);
}

int race_results_menu_update(void)
{
    LatePageState *state = tail_page_state(late_menu());
    int action = RACE_RESULTS_ACTION_NONE;

    if (state->countdown > 0 && --state->countdown == 0) {
        if (state->mode == RACE_RESULTS_MENU_MODE_RECORDS) {
            action = RACE_RESULTS_ACTION_SHOW_RECORDS;
        } else {
            char *page = (char *)&g_race_detailed_results_page;
            switch (get_race_mode()) {
            case RACE_TYPE_MACHINE_TEST_400M:
            case RACE_TYPE_MACHINE_TEST_1000M:
            case RACE_TYPE_MACHINE_TEST_MAX_SPEED:
                page = (char *)&g_race_compact_results_page;
                race_results_prepare_record_entry();
                if (((struct RaceDetailedResultsState *)g_race_result_state)->count >= 0)
                    page = (char *)&g_race_results_name_entry_page;
                call_cd_stream_play_track(8);
                break;
            }
            push_page__9QuickMenuP12BaseMenuPage(late_menu(), page);
            action = RACE_RESULTS_ACTION_OPEN_PAGE;
        }
    }
    return action;
}

void race_results_menu_draw(void)
{
}

/* Configures post-race finish rankings, lap-time rows, win/lose BGM track,
 * and progress unlock flags before revealing the detailed results screen. */
void race_detailed_results_init(void)
{
    TailMenu *menu;
    unsigned char *base;
    short *page;
    unsigned char *setup;
    struct RaceResultsPlayerLog *p1, *p2;
    int winner;
    int bgm;
    int is_vs;
    struct RaceResultState *state;

    winner = 0;
    bgm = 8;
    menu = g_race_tail_menu;
    base = g_race_block_base;
    page = menu->currentPage;
    setup = base + 0xbf7c;
    p1 = (struct RaceResultsPlayerLog *)(base + 0xc5a8);
    p2 = (struct RaceResultsPlayerLog *)(base + 0x10ac0);
    is_vs = setup[10] == 0;

    g_race_result_state->phase = is_vs;
    if (is_vs) {
        char *label = g_race_vs_winner_messages;
        int player_one_rank = p1->rank;
        int player_two_rank = p2->rank;
        if ((player_one_rank > 0) & (player_two_rank > 0)) {
            if (player_one_rank >= player_two_rank) {
                unsigned short *scores = (unsigned short *)(base + 184);
                label += GT2_RESULT_NEXT_LABEL_OFFSET;
                scores[35]++;
                winner = 1;
            } else {
                unsigned short *scores = (unsigned short *)(base + 184);
                scores[34]++;
            }
        } else {
            int finished = player_one_rank > 0;
            if (finished) {
                unsigned short *scores = (unsigned short *)(base + 184);
                scores[34]++;
            } else {
                unsigned short *scores = (unsigned short *)(base + 184);
                label += GT2_RESULT_NEXT_LABEL_OFFSET;
                scores[35]++;
                winner = 1;
            }
        }
        initTextSlot(((struct RaceDetailedResultsState *)g_race_result_state)->label, &g_race_results_text_box, label);
        ((struct RaceDetailedResultsState *)g_race_result_state)->label_color = g_race_results_rank_colors[0];
        *(struct RaceResultsPanel *)&((struct RaceDetailedResultsState *)g_race_result_state)->left_panel = g_race_results_main_panel;
        ((struct RaceDetailedResultsState *)g_race_result_state)->left_panel.frame = -1;
    } else {
        int place = p1->rank - 1;
        if ((setup[9] == 0) & (setup[10] == 4)) {
            if ((place == 0) & (((signed char *)setup)[1406] >= 0)) {
                update_progress_flags_and_count(base + 184, ((signed char *)setup)[1406], ((signed char *)setup)[1407]);
            }
        }
        if ((unsigned)place >= 6)
            place = 0;
        initTextSlot(((struct RaceDetailedResultsState *)g_race_result_state)->label, &g_race_results_text_box, g_race_results_rank_labels[place]);
        ((struct RaceDetailedResultsState *)g_race_result_state)->label_color = g_race_results_rank_colors[place];
        *(struct RaceResultsPanel *)&((struct RaceDetailedResultsState *)g_race_result_state)->left_panel = g_race_results_main_panel;
        ((struct RaceDetailedResultsState *)g_race_result_state)->left_panel.frame = -1;
        if (place != 0)
            bgm = 19;
    }
    state = (struct RaceResultState *)g_race_result_state;
    state->total[0] = p1->total_time;
    state->total[1] = p2->total_time;
    state->best[0] = p1->best_lap;
    state->best[1] = p2->best_lap;
    if (is_vs) {
        int count = p1->lap_count;
        int start = p1->total_laps - count;
        int i;
        if (count < p2->lap_count) {
            count = p2->lap_count;
            start = p2->total_laps - count;
        }
        state->entry_count = count;
        for (i = 0; ; i++) {
            int lap;
            struct RaceResultState *left, *right;
            if (i >= count) break;
            lap = i + start;
            left = (struct RaceResultState *)g_race_result_state;
            left->left[i] = race_get_logged_lap_time(p1, lap);
            right = (struct RaceResultState *)g_race_result_state;
            right->labels[i] = lap + 1;
            right->right[i] = race_get_logged_lap_time(p2, lap);
            ((struct RaceResultState *)g_race_result_state)->secondary_labels[i] = lap + 1;
        }
    } else {
        int i = 0;
        int count;
        struct RaceResultState *single;
        count = p1->lap_count;
        ((struct RaceResultState *)g_race_result_state)->entry_count = count;
        for (;;) {
            single = (struct RaceResultState *)g_race_result_state;
            if (i < single->entry_count) {
                int offset = 8 + i * sizeof(struct RaceResultsLoggedLap);
                int lap;
                int number;
                int second;
                struct RaceResultsLoggedLap *lap1 = (struct RaceResultsLoggedLap *)((char *)p1 + offset);
                struct RaceResultsLoggedLap *lap2 = (struct RaceResultsLoggedLap *)((char *)p2 + offset);

                single->left[i] = lap1->time;
                lap = p1->total_laps - p1->lap_count;
                single->labels[i] = lap + (number = i + 1);
                single->right[i] = lap2->time;
                second = p2->total_laps - p2->lap_count + number;
                single->secondary_labels[i] = second;
                i = number;
            } else {
                break;
            }
        }
    }
    page[10] = 0;
    page[11] = -1;
    page[12] = 0;
    race_results_init_player_icon(winner);
    race_results_init_view(&((struct RaceDetailedResultsState *)g_race_result_state)->view);
    {
        unsigned char *data = g_race_block_base;
        race_init_centered_label_panel(&((struct RaceDetailedResultsState *)g_race_result_state)->top, data + 0xbf9c, &menu->text);
    }
    ((struct RaceDetailedResultsState *)g_race_result_state)->top.gauge.frame = 0;
    startTextSlotReveal(((struct RaceDetailedResultsState *)g_race_result_state)->top.label, -1);
    race_init_value_panel(&((struct RaceDetailedResultsState *)g_race_result_state)->first, &g_race_results_title_label);
    {
        RacePageLabel *row = &g_race_results_shared_panel_label;
        row->label = g_race_detailed_results_shared_panel_text;
        race_init_value_panel(&((struct RaceDetailedResultsState *)g_race_result_state)->second, row);
    }
    g_race_results_shared_panel_timing[1] = -1;
    *(struct RaceResultsPanel *)&((struct RaceDetailedResultsState *)g_race_result_state)->right_panel = g_race_results_shared_panel;
    ((struct RaceDetailedResultsState *)g_race_result_state)->right_panel.frame = -1;
    race_init_value_panel(&((struct RaceDetailedResultsState *)g_race_result_state)->third, &g_race_results_second_panel_label);
    g_race_results_second_panel_timing[1] = -1;
    *(struct RaceResultsPanel *)&((struct RaceDetailedResultsState *)g_race_result_state)->middle_panel = g_race_results_second_panel;
    {
        struct RaceResultState *panel = (struct RaceResultState *)g_race_result_state;
        int count = panel->entry_count;
        ((struct RaceDetailedResultsState *)panel)->middle_panel.frame = -1;
        panel->shown_count = 0;
        panel->delay = 0;
        *(short *)g_race_detailed_results_page_state = count;
    }
    initMenuList(g_race_detailed_results_page_state, race_results_lap_list_callback, 0);
    {
        struct RaceDetailedPageDelayView {
            unsigned char pad_00[28];
            short delay;
        };
        int delay = ((struct RaceResultState *)g_race_result_state)->delay;
        ((struct RaceDetailedPageDelayView *)g_race_detailed_results_page_state)->delay = delay;
    }
    race_init_value_panel(&((struct RaceDetailedResultsState *)g_race_result_state)->fourth, &g_race_results_third_panel_label);
    g_race_results_third_panel_timing[1] = -1;
    *(struct RaceResultsPanel *)&((struct RaceDetailedResultsState *)g_race_result_state)->bottom.gauge = g_race_results_third_panel;
    ((struct RaceDetailedResultsState *)g_race_result_state)->bottom.gauge.frame = -1;
    slot_menu_init(((struct RaceDetailedResultsState *)g_race_result_state)->choice, &g_race_results_notice, 0);
    initMenuDialog(((struct RaceDetailedResultsState *)g_race_result_state)->confirm, &g_race_results_prompt);
    call_cd_stream_play_track(bgm);
}

/* Drives timed row reveals, ranking-list scrolling, and save-record or exit
 * prompt handoffs for the detailed post-race results page. */
int race_detailed_results_update(int active)
{
    TailMenu *menu = g_race_tail_menu;
    short *page = menu->currentPage;
    enum { readyFrame = GT2_RESULT_READY_FRAME, exitDelay = GT2_EXIT_DELAY_FRAMES };
    TailPadInput *input = 0;
    int done = 0;
    int frame = page[10];
    RacePage *next;
    int result;
    int blocked, ready;

    if (!page[12])
        frame++;
    switch (frame) {
    case 2 * RACE_FADE_FRAMES:
        page[11] = 0;
        break;
    case 4 * RACE_FADE_FRAMES:
        {
            RaceValuePanel *row = &((struct RaceDetailedResultsState *)g_race_result_state)->first;
            row->gauge.frame = 0;
            startTextSlotReveal(row->label, -1);
            row->frame = 0;
        }
        break;
    case 5 * RACE_FADE_FRAMES:
        startTextSlotReveal(((struct RaceDetailedResultsState *)g_race_result_state)->label, -1);
        ((struct RaceDetailedResultsState *)g_race_result_state)->left_panel.frame = 0;
        break;
    case 6 * RACE_FADE_FRAMES:
        {
            RaceValuePanel *row = &((struct RaceDetailedResultsState *)g_race_result_state)->second;
            row->gauge.frame = 0;
            startTextSlotReveal(row->label, -1);
            row->frame = 0;
        }
        break;
    case 7 * RACE_FADE_FRAMES:
        g_race_results_shared_panel_timing[1] = 0;
        ((struct RaceDetailedResultsState *)g_race_result_state)->right_panel.frame = 0;
        break;
    case 8 * RACE_FADE_FRAMES:
        {
            RaceValuePanel *row = &((struct RaceDetailedResultsState *)g_race_result_state)->third;
            row->gauge.frame = 0;
            startTextSlotReveal(row->label, -1);
            row->frame = 0;
        }
        break;
    case 9 * RACE_FADE_FRAMES:
        g_race_results_second_panel_timing[1] = 0;
        ((struct RaceDetailedResultsState *)g_race_result_state)->middle_panel.frame = 0;
        break;
    case 10 * RACE_FADE_FRAMES:
        {
            RaceValuePanel *row = &((struct RaceDetailedResultsState *)g_race_result_state)->fourth;
            row->gauge.frame = 0;
            startTextSlotReveal(row->label, -1);
            row->frame = 0;
        }
        break;
    case 11 * RACE_FADE_FRAMES:
        startMenuListOpen(g_race_detailed_results_page_state);
        break;
    case 11 * RACE_FADE_FRAMES + 1:
        frame = 11 * RACE_FADE_FRAMES;
        ready = ((struct RaceDetailedResultsState *)g_race_result_state)->limit >= ((struct RaceDetailedResultsState *)g_race_result_state)->count;
        if (ready) {
            menu_clamp_selection(g_race_detailed_results_page_state, 2, ((struct RaceDetailedResultsState *)g_race_result_state)->count - 3);
            frame++;
        }
        break;
    case readyFrame:
        page[12] = 1;
        if (race_results_has_record_choice()) {
            slot_menu_open(((struct RaceDetailedResultsState *)g_race_result_state)->choice);
            ((struct RaceDetailedResultsState *)g_race_result_state)->choice[125] = 1;
        } else
            openMenuDialog(((struct RaceDetailedResultsState *)g_race_result_state)->confirm);
        frame++;
        break;
    }
    page[10] = frame;
    {
        struct RaceDetailedResultsState *state = (struct RaceDetailedResultsState *)g_race_result_state;
        menu_advance_gauge_transition(&state->top.gauge);
        updateTextSlotTimer(state->top.label);
    }
    race_update_value_panel(&((struct RaceDetailedResultsState *)g_race_result_state)->first);
    updateTextSlotTimer(((struct RaceDetailedResultsState *)g_race_result_state)->label);
    menu_advance_gauge_transition(&((struct RaceDetailedResultsState *)g_race_result_state)->left_panel);
    race_update_value_panel(&((struct RaceDetailedResultsState *)g_race_result_state)->second);
    race_advance_text_animation_timer((unsigned int)g_race_results_shared_panel_timing);
    menu_advance_gauge_transition(&((struct RaceDetailedResultsState *)g_race_result_state)->right_panel);
    race_update_value_panel(&((struct RaceDetailedResultsState *)g_race_result_state)->third);
    race_advance_text_animation_timer((unsigned int)g_race_results_second_panel_timing);
    menu_advance_gauge_transition(&((struct RaceDetailedResultsState *)g_race_result_state)->middle_panel);
    race_update_value_panel(&((struct RaceDetailedResultsState *)g_race_result_state)->fourth);
    ready = ((struct RaceDetailedResultsState *)g_race_result_state)->limit >= ((struct RaceDetailedResultsState *)g_race_result_state)->count;
    if (ready)
        input = &menu->input;
    handleMenuListInput(g_race_detailed_results_page_state, input);
    menu_advance_transition_timer(g_race_results_third_panel_timing);
    menu_advance_gauge_transition(&((struct RaceDetailedResultsState *)g_race_result_state)->bottom.gauge);
    blocked = frame < readyFrame;
    blocked |= active ^ 1;
    input = &menu->input;
    if (blocked)
        input = 0;
    next = g_race_champion_next_page;
    if (race_results_has_record_choice())
        result = slot_menu_update(((struct RaceDetailedResultsState *)g_race_result_state)->choice, input);
    else {
        result = updateMenuDialog((struct MenuDialogState *)((struct RaceDetailedResultsState *)g_race_result_state)->confirm, (const unsigned int *)input);
        switch (result) {
        case RACE_RESULTS_CHOICE_NONE: break;
        case RACE_RESULTS_CHOICE_CANCEL: result = RACE_RESULTS_CHOICE_CANCEL; break;
        case RACE_RESULTS_CHOICE_SHARED_RECORD: result = RACE_RESULTS_CHOICE_CONTINUE; break;
        }
    }
    switch (result) {
    case RACE_RESULTS_CHOICE_CANCEL:
        play_menu_sfx(0);
        break;
    case RACE_RESULTS_CHOICE_SHARED_RECORD:
        next = &g_race_shared_record_page;
    case RACE_RESULTS_CHOICE_CONTINUE:
        if (race_results_has_record_choice())
            slot_menu_begin_close(((struct RaceDetailedResultsState *)g_race_result_state)->choice);
        else
            startMenuDialogClose(((struct RaceDetailedResultsState *)g_race_result_state)->confirm);
        play_menu_sfx(3);
        {
            struct RaceDetailedResultsState *state = (struct RaceDetailedResultsState *)g_race_result_state;
            RaceTransitionGauge *panel = &state->top.gauge;
            panel->frame = ~panel->duration;
            startTextSlotFadeOut(state->top.label);
        }
        {
            RaceValuePanel *row = &((struct RaceDetailedResultsState *)g_race_result_state)->first;
            row->gauge.frame = ~row->gauge.duration;
            startTextSlotFadeOut(row->label);
            row->frame = exitDelay;
        }
        startTextSlotFadeOut(((struct RaceDetailedResultsState *)g_race_result_state)->label);
        {
            RaceTransitionGauge *panel = &((struct RaceDetailedResultsState *)g_race_result_state)->left_panel;
            panel->frame = ~panel->duration;
        }
        {
            RaceValuePanel *row = &((struct RaceDetailedResultsState *)g_race_result_state)->second;
            row->gauge.frame = ~row->gauge.duration;
            startTextSlotFadeOut(row->label);
            row->frame = exitDelay;
        }
        {
            struct RaceResultsTimingLabel *label = (struct RaceResultsTimingLabel *)g_race_results_shared_panel_timing;
            label->offset = ~label->height;
        }
        {
            RaceTransitionGauge *panel = &((struct RaceDetailedResultsState *)g_race_result_state)->right_panel;
            panel->frame = ~panel->duration;
        }
        {
            RaceValuePanel *row = &((struct RaceDetailedResultsState *)g_race_result_state)->third;
            row->gauge.frame = ~row->gauge.duration;
            startTextSlotFadeOut(row->label);
            row->frame = exitDelay;
        }
        {
            struct RaceResultsTimingLabel *label = (struct RaceResultsTimingLabel *)g_race_results_second_panel_timing;
            label->offset = ~label->height;
        }
        {
            RaceTransitionGauge *panel = &((struct RaceDetailedResultsState *)g_race_result_state)->middle_panel;
            panel->frame = ~panel->duration;
        }
        {
            RaceValuePanel *row = &((struct RaceDetailedResultsState *)g_race_result_state)->fourth;
            row->gauge.frame = ~row->gauge.duration;
            startTextSlotFadeOut(row->label);
            row->frame = exitDelay;
        }
        startMenuListClose((struct UiAnimState *)g_race_detailed_results_page_state);
        {
            struct RaceResultsTimingLabel *label = (struct RaceResultsTimingLabel *)g_race_results_third_panel_timing;
            label->offset = ~label->height;
        }
        {
            RaceTransitionGauge *panel = &((struct RaceDetailedResultsState *)g_race_result_state)->bottom.gauge;
            panel->frame = ~panel->duration;
        }
        page[11] = -1;
        push_page__9QuickMenuP12BaseMenuPage(menu, next);
        done = 1;
        break;
    }
    race_results_update_view(&((struct RaceDetailedResultsState *)g_race_result_state)->view, menu->menu_animation_value);
    return done;
}

void race_detailed_results_draw(TailPage *page)
{
    TailMenu *menu = quick_menu();
    LatePageState *sub = tail_page_state(menu);
    KeyText *text = ({ &menu->text; });
    unsigned long *draw = page->draw;
    int x = 250;
    int x2;
    short rect[4];

    if (g_race_result_state->phase)
        x = 210;
    race_draw_centered_label_panel(&((struct RaceDetailedResultsState *)g_race_result_state)->top, draw, 176, 100, (int)text);
    slot_menu_draw(((struct RaceDetailedResultsState *)g_race_result_state)->choice, draw, text);
    slot_button_draw(((struct RaceDetailedResultsState *)g_race_result_state)->confirm, draw, text);
    race_draw_value_panel(&((struct RaceDetailedResultsState *)g_race_result_state)->first, (unsigned int *)(draw + 2), 40, 136, text);
    drawTextSlot(((struct RaceDetailedResultsState *)g_race_result_state)->label, draw, 176, 184, text);
    menu_draw_transition_gauge(&((struct RaceDetailedResultsState *)g_race_result_state)->left_panel, draw + 1, 96, 136);
    gpu_alloc_draw_mode(draw + 1, 544);
    race_draw_value_panel(&((struct RaceDetailedResultsState *)g_race_result_state)->second, (unsigned int *)(draw + 2), 40, 210, text);
    menu_draw_transition_gauge(&((struct RaceDetailedResultsState *)g_race_result_state)->right_panel, draw + 1, 116, 226);
    gpu_alloc_draw_mode(draw + 1, 544);
    race_draw_animated_time_or_speed(g_race_results_shared_panel_timing, (int)(draw + 1), (unsigned int *)text, g_race_result_state->number[0], x, 242, 0, (short *)&g_race_results_medium_number_style, 0, 0);
    x2 = x + 90;
    if (g_race_result_state->phase) {
        race_draw_animated_time_or_speed(g_race_results_shared_panel_timing, (int)(draw + 1), (unsigned int *)text, g_race_result_state->number[1], x2, 242, 0, (short *)&g_race_results_medium_number_style, 0, 0);
    }
    race_draw_value_panel(&((struct RaceDetailedResultsState *)g_race_result_state)->third, (unsigned int *)(draw + 2), 40, 257, text);
    menu_draw_transition_gauge(&((struct RaceDetailedResultsState *)g_race_result_state)->middle_panel, draw + 1, 116, 273);
    gpu_alloc_draw_mode(draw + 1, 544);
    race_draw_animated_time_or_speed(g_race_results_second_panel_timing, (int)(draw + 1), (unsigned int *)text, g_race_result_state->extra, x, 289, 0, (short *)&g_race_results_medium_number_style, 0, 0);
    if (g_race_result_state->phase) {
        race_draw_animated_time_or_speed(g_race_results_second_panel_timing, (int)(draw + 1), (unsigned int *)text, g_race_result_state->ready, x2, 289, 0, (short *)&g_race_results_medium_number_style, 0, 0);
    }
    race_draw_value_panel(&((struct RaceDetailedResultsState *)g_race_result_state)->fourth, (unsigned int *)(draw + 1), 40, 304, text);
    draw_ui_list(g_race_detailed_results_page_state, draw + 2);
    if (sub->mode >= 0) {
        race_draw_model_preview((struct RacePreviewModel *)((struct RaceDetailedResultsState *)g_race_result_state)->icon_state, (struct RacePreviewCtx *)((char *)menu + 192), (char *)menu + 208, (struct RacePreviewView *)&((struct RaceDetailedResultsState *)g_race_result_state)->view, 0);
    }
    rect[0] = 0;
    rect[1] = 150;
    rect[2] = 352;
    rect[3] = 300;
    ot_layer_set_clip((char *)menu + 192, rect);
    ot_layer_set_clip((char *)menu + 208, rect);
}

void race_results_name_entry_init(void)
{
    LateNameField *field;
    char *base;

    tail_page_state(late_menu())->countdown = RACE_FADE_FRAMES * 2;
    initMenuChoiceList((unsigned int)g_race_result_state + 1480, &g_race_results_name_input);
    field = (LateNameField *)((char *)g_race_result_state + 1480);
    base = (char *)g_race_block_base;
    field->text = base + 0x7c8f;
    field->length = 11;
    field->scale = 256;
}

int race_results_name_entry_update(void)
{
    TailMenu *menu = late_menu();
    LatePageState *state = tail_page_state(menu);
    TailPadInput *input = &menu->input;
    int changed = 0;

    if (state->countdown > 0 && --state->countdown == 0) {
        LateNameField *field;
        openTextEntryKeyboard((char *)g_race_result_state + 1480);
        field = (LateNameField *)(1480 + (char *)g_race_result_state);
        field->textLength = strlen(field->text);
    }
    switch (handleMenuChoiceListInput((char *)g_race_result_state + 1480, input)) {
    case RACE_RESULTS_CHOICE_NONE:
        break;
    case RACE_RESULTS_CHOICE_CANCEL:
        play_menu_sfx(0);
        break;
    case RACE_RESULTS_CHOICE_SHARED_RECORD:
        {
            char *base;
/* NTSC Arcade wrote directly by slot index without bounds checking (index == 8
 * overwrote Player 1 Garage at base + 15484); later builds use set_name_slot_text. */
#if !GT2_BOUNDED_RANKING_SLOTS
            char *entry;

            play_menu_sfx(3);
            base = (char *)g_race_block_base;
            switch (get_race_mode()) {
            case RACE_TYPE_MACHINE_TEST_400M:
                entry = base - ((struct RaceDetailedResultsState *)g_race_result_state)->count * -20;
                strcpy(entry + 14996, base + 0x7c8f);
                break;
            case RACE_TYPE_MACHINE_TEST_1000M:
                entry = base - ((struct RaceDetailedResultsState *)g_race_result_state)->count * -20;
                strcpy(entry + 15160, base + 0x7c8f);
                break;
            case RACE_TYPE_MACHINE_TEST_MAX_SPEED:
                entry = base - ((struct RaceDetailedResultsState *)g_race_result_state)->count * -20;
                strcpy(entry + 15324, base + 0x7c8f);
                break;
            }
            changed = 1;
            closeTextEntryKeyboard((KeyEntry *)((char *)g_race_result_state + 1480));
            push_page__9QuickMenuP12BaseMenuPage(g_race_tail_menu, &g_race_compact_results_page);
#else
            unsigned char *setup;

            play_menu_sfx(3);
            base = (char *)g_race_block_base;
            setup = (unsigned char *)(base + 0xbf7c);
            switch (setup[10]) {
            case RACE_TYPE_MACHINE_TEST_400M:
                set_name_slot_text((struct NameSlots *)(base + 14984), ((struct RaceDetailedResultsState *)g_race_result_state)->count, base + 0x7c8f);
                break;
            case RACE_TYPE_MACHINE_TEST_1000M:
                set_name_slot_text((struct NameSlots *)(base + 15148), ((struct RaceDetailedResultsState *)g_race_result_state)->count, base + 0x7c8f);
                break;
            case RACE_TYPE_MACHINE_TEST_MAX_SPEED:
                set_name_slot_text((struct NameSlots *)(base + 15312), ((struct RaceDetailedResultsState *)g_race_result_state)->count, base + 0x7c8f);
                break;
            }
            closeTextEntryKeyboard((KeyEntry *)((char *)g_race_result_state + 1480));
            push_page__9QuickMenuP12BaseMenuPage(g_race_tail_menu, &g_race_compact_results_page);
            changed = 1;
#endif
        }
        break;
    }
    return changed;
}

unsigned int race_results_name_entry_draw(struct RaceLateHookContext *draw_context, unsigned int unused, unsigned int transition_detail_arg3, unsigned int transition_detail_arg4)
{
    unsigned int value = draw_context->draw;

    return drawTransitionScreenDetail((char *)g_race_result_state + 1480, value);
}

void race_compact_results_init(void)
{
    TailMenu *menu = g_race_tail_menu;
    short *page = menu->currentPage;
    int rank = ((struct RaceDetailedResultsState *)g_race_result_state)->count;
    int color;
    char *label;
    RaceTextBox *cfg;
    struct RaceResultsValueRowConfig *row;

    page[10] = 0;
    page[11] = -1;
    page[12] = 0;
    race_init_value_panel(&((struct RaceDetailedResultsState *)g_race_result_state)->first, &g_race_results_title_label);
    label = g_race_compact_results_unranked_text;
    color = 0x1652c4;
    cfg = &g_race_results_text_box;
    ((short *)&cfg->layout[3])[0] = 225;
    if ((unsigned)rank < 10) {
        label = g_race_results_rank_labels[rank];
        color = g_race_results_rank_colors[rank];
        ((short *)&cfg->layout[3])[0] = 200;
    }
    initTextSlot(((struct RaceDetailedResultsState *)g_race_result_state)->label, cfg, label);
    ((struct RaceDetailedResultsState *)g_race_result_state)->label_color = color;
    *(struct RaceResultsPanel *)&((struct RaceDetailedResultsState *)g_race_result_state)->left_panel = g_race_results_main_panel;
    ((struct RaceDetailedResultsState *)g_race_result_state)->left_panel.frame = -1;
    row = (struct RaceResultsValueRowConfig *)&g_race_results_shared_panel_label;
    row->text = g_race_compact_results_second_panel_text;
    race_init_value_panel(&((struct RaceDetailedResultsState *)g_race_result_state)->second, row);
    g_race_results_shared_panel_timing[1] = -1;
    *(struct RaceResultsPanel *)&((struct RaceDetailedResultsState *)g_race_result_state)->right_panel = g_race_results_shared_panel;
    ((struct RaceDetailedResultsState *)g_race_result_state)->right_panel.frame = -1;
    slot_menu_init(((struct RaceDetailedResultsState *)g_race_result_state)->choice, &g_race_results_notice, 0);
    race_results_init_player_icon(0);
    race_results_init_view(&((struct RaceDetailedResultsState *)g_race_result_state)->view);
}

int race_compact_results_update(int active)
{
    TailMenu *menu = g_race_tail_menu;
    short *page = menu->currentPage;
    enum { readyFrame = GT2_COMPACT_RESULT_READY_FRAME, exitDelay = GT2_EXIT_DELAY_FRAMES };
    int done = 0;
    int frame = page[10];
    RacePage *next;
    int result;
    int blocked;
    TailPadInput *input;

    if (!page[12])
        frame++;
    switch (frame) {
    case 2 * RACE_FADE_FRAMES:
        page[11] = 0;
        break;
    case 4 * RACE_FADE_FRAMES:
        {
            RaceValuePanel *row = &((struct RaceDetailedResultsState *)g_race_result_state)->first;
            row->gauge.frame = 0;
            startTextSlotReveal(row->label, -1);
            row->frame = 0;
        }
        break;
    case 5 * RACE_FADE_FRAMES:
        startTextSlotReveal(((struct RaceDetailedResultsState *)g_race_result_state)->label, -1);
        ((struct RaceDetailedResultsState *)g_race_result_state)->left_panel.frame = 0;
        break;
    case 6 * RACE_FADE_FRAMES:
        {
            RaceValuePanel *row = &((struct RaceDetailedResultsState *)g_race_result_state)->second;
            row->gauge.frame = 0;
            startTextSlotReveal(row->label, -1);
            row->frame = 0;
        }
        break;
    case 7 * RACE_FADE_FRAMES:
        g_race_results_shared_panel_timing[1] = 0;
        ((struct RaceDetailedResultsState *)g_race_result_state)->right_panel.frame = 0;
        break;
    case readyFrame:
        page[12] = 1;
        slot_menu_open(((struct RaceDetailedResultsState *)g_race_result_state)->choice);
        ((struct RaceDetailedResultsState *)g_race_result_state)->choice[125] = 1;
        frame = readyFrame + 1;
        break;
    }
    page[10] = frame;
    race_update_value_panel(&((struct RaceDetailedResultsState *)g_race_result_state)->first);
    updateTextSlotTimer(((struct RaceDetailedResultsState *)g_race_result_state)->label);
    menu_advance_gauge_transition(&((struct RaceDetailedResultsState *)g_race_result_state)->left_panel);
    race_update_value_panel(&((struct RaceDetailedResultsState *)g_race_result_state)->second);
    race_advance_text_animation_timer((unsigned int)g_race_results_shared_panel_timing);
    menu_advance_gauge_transition(&((struct RaceDetailedResultsState *)g_race_result_state)->right_panel);
    blocked = frame < readyFrame;
    blocked |= active ^ 1;
    input = &menu->input;
    if (blocked)
        input = 0;
    next = g_race_champion_next_page;
    result = slot_menu_update(((struct RaceDetailedResultsState *)g_race_result_state)->choice, input);
    switch (result) {
    case RACE_RESULTS_CHOICE_CANCEL:
        play_menu_sfx(0);
        break;
    case RACE_RESULTS_CHOICE_SHARED_RECORD:
        next = &g_race_shared_record_page;
    case RACE_RESULTS_CHOICE_CONTINUE:
        slot_menu_begin_close(((struct RaceDetailedResultsState *)g_race_result_state)->choice);
        play_menu_sfx(3);
        {
            RaceValuePanel *row = &((struct RaceDetailedResultsState *)g_race_result_state)->first;
            row->gauge.frame = ~row->gauge.duration;
            startTextSlotFadeOut(row->label);
            row->frame = exitDelay;
        }
        startTextSlotFadeOut(((struct RaceDetailedResultsState *)g_race_result_state)->label);
        {
            RaceTransitionGauge *panel = &((struct RaceDetailedResultsState *)g_race_result_state)->left_panel;
            panel->frame = ~panel->duration;
        }
        {
            RaceValuePanel *row = &((struct RaceDetailedResultsState *)g_race_result_state)->second;
            row->gauge.frame = ~row->gauge.duration;
            startTextSlotFadeOut(row->label);
            row->frame = exitDelay;
        }
        {
            struct RaceResultsTimingLabel *label = (struct RaceResultsTimingLabel *)g_race_results_shared_panel_timing;
            label->offset = ~label->height;
        }
        {
            RaceTransitionGauge *panel = &((struct RaceDetailedResultsState *)g_race_result_state)->right_panel;
            panel->frame = ~panel->duration;
        }
        page[11] = -1;
        push_page__9QuickMenuP12BaseMenuPage(menu, next);
        done = 1;
        break;
    }
    race_results_update_view(&((struct RaceDetailedResultsState *)g_race_result_state)->view, menu->menu_animation_value);
    return done;
}

void race_compact_results_draw(TailPage *page)
{
    unsigned long *draw = page->draw;
    TailMenu *menu = g_race_tail_menu;
    KeyText *text = &menu->text;
    short *sub = menu->currentPage;
    int flag = 1;
    int mode;
    unsigned int val;
    short rect[4];

    slot_menu_draw(((struct RaceDetailedResultsState *)g_race_result_state)->choice, draw, text);
    race_draw_value_panel(&((struct RaceDetailedResultsState *)g_race_result_state)->first, (unsigned int *)(draw + 2), 40, 136, text);
    drawTextSlot(((struct RaceDetailedResultsState *)g_race_result_state)->label, draw, 176, 184, text);
    menu_draw_transition_gauge(&((struct RaceDetailedResultsState *)g_race_result_state)->left_panel, draw + 1, 96, 136);
    gpu_alloc_draw_mode(draw + 1, 544);
    race_draw_value_panel(&((struct RaceDetailedResultsState *)g_race_result_state)->second, (unsigned int *)(draw + 2), 40, 240, text);
    menu_draw_transition_gauge(&((struct RaceDetailedResultsState *)g_race_result_state)->right_panel, draw + 1, 116, 256);
    gpu_alloc_draw_mode(draw + 1, 544);
    mode = get_race_mode();
    val = g_race_result_state->number[1];
    switch (mode) {
    case RACE_TYPE_MACHINE_TEST_400M:
    case RACE_TYPE_MACHINE_TEST_1000M:
        val = g_race_result_state->number[0];
        flag = 0;
        break;
    }
    race_draw_animated_time_or_speed(g_race_results_shared_panel_timing, (int)(draw + 1), (unsigned int *)text, val, 176, 272, 0, (short *)&g_race_results_body_number_style, flag, 1);
    if (sub[11] >= 0) {
        race_draw_model_preview((struct RacePreviewModel *)((struct RaceDetailedResultsState *)g_race_result_state)->icon_state, (struct RacePreviewCtx *)((char *)menu + 192), (char *)menu + 208, (struct RacePreviewView *)&((struct RaceDetailedResultsState *)g_race_result_state)->view, 0);
    }
    rect[0] = 0;
    rect[1] = 150;
    rect[2] = 352;
    rect[3] = 300;
    ot_layer_set_clip((char *)menu + 192, rect);
    ot_layer_set_clip((char *)menu + 208, rect);
}
