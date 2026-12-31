#include "save/save_block.h"
#include "gt2_config.h"
#include "gt2_timing.h"
#include "arcade/arcade_hooks.h"
#include "menu/screen_transition.h"
#include "../arcade_internal.h"
#include "routine_api.h"

struct ArcadeConfirmSelectionView {
    short selection;
};

struct ArcadeConfirmPromptView {
    unsigned char *primary_prompt;
    unsigned char *secondary_prompt;
};

struct ArcadeConfirmTableView {
    short *table;
    short index;
};

enum {
    ARCADE_RECORD_PHASE_INIT = 0,
    ARCADE_RECORD_PHASE_UPDATE = 1,
    ARCADE_RECORD_PHASE_DRAW = 2,
    ARCADE_RECORD_SELECTION_CANCEL = -1,
    ARCADE_RECORD_SELECTION_PRIMARY = 0,
    ARCADE_RECORD_SELECTION_SECONDARY = 1,
    ARCADE_RECORD_POLL_COMPLETE = 0,
    ARCADE_RECORD_POLL_ACTIVE = 1,
    ARCADE_RECORD_CARD_STATUS_EMPTY = 0,
    ARCADE_RECORD_CARD_STATUS_READY = 1,
    ARCADE_RECORD_CARD_STATUS_UNAVAILABLE = 2,
    ARCADE_RECORD_CARD_STATUS_ERROR = 4
};

int arcade_record_confirm_load(int phase)
{
    unsigned char *state = (unsigned char *)g_screen_transition_state;
    int confirmationSelection = ((struct ArcadeConfirmSelectionView *)(state + 836))->selection;
    int nextState = -1;

    switch (phase) {
    case ARCADE_RECORD_PHASE_INIT: {
        unsigned char *confirmationMenu = state + 688;
        slot_menu_open(confirmationMenu);
        confirmationMenu[125] = 1;
        ((struct ArcadeConfirmPromptView *)(state + 40))->primary_prompt = g_arcadeRecordConfirmLoadPromptText;
        ((struct ArcadeConfirmPromptView *)(state + 40))->secondary_prompt = g_arcadeRecordDefaultPromptText;
        apply_paired_screen_transition();
        break;
    }
    case ARCADE_RECORD_PHASE_UPDATE: {
        struct ArcadeConfirmTableView *table_state = (struct ArcadeConfirmTableView *)(state + 12);
        short *table = table_state->table;
        table += table_state->index;
        if (*table != 0) {
            slot_menu_begin_close(state + 688);
            nextState = 3;
        } else {
            switch (confirmationSelection) {
            case ARCADE_RECORD_SELECTION_CANCEL:
                play_menu_sfx(2);
                nextState = 2;
                break;
            case ARCADE_RECORD_SELECTION_PRIMARY:
                play_menu_sfx(1);
                nextState = 7;
                break;
            case ARCADE_RECORD_SELECTION_SECONDARY:
                play_menu_sfx(1);
                nextState = 2;
                break;
            }
        }
        break;
    }
    case ARCADE_RECORD_PHASE_DRAW:
        break;
    }
    return nextState;
}

int arcade_record_read_card_block(int phase, unsigned int *orderingTable)
{
    struct ArcadeRecordHandlerState *state = (struct ArcadeRecordHandlerState *)g_screen_transition_state;
    unsigned char *cardBlock;
    int nextState = -1;

    switch (phase) {
    case ARCADE_RECORD_PHASE_INIT:
        cardBlock = state->cardBlock;
        if (card_start_block_read(cardBlock, state->selectedPort, cardBlock)) {
            state->errorMessage = g_arcadeRecordCardReadErrorText;
            apply_single_screen_transition();
            nextState = 1;
        } else {
            int size = GetCardTransferTotal(state->cardBlock);
            struct ArcadeLoadMeter *transferMeter = &state->transferMeter;
            unsigned char *loadingPrompt;
            transferMeter->size = size;
            transferMeter->color = 0x90500c;
            menu_reset_meter_slots((struct ResidentSlots *)transferMeter);
            loadingPrompt = g_arcadeRecordLoadingPromptText;
            state->primaryPrompt = loadingPrompt;
            state->secondaryPrompt = loadingPrompt - 337;
            apply_paired_screen_transition();
        }
        break;
    case ARCADE_RECORD_PHASE_UPDATE:
        switch (card_poll_operation_status()) {
        case ARCADE_RECORD_POLL_ACTIVE:
            level_meter_update((struct LevelMeter *)&state->transferMeter, g_cardTransferProgress);
            break;
        case ARCADE_RECORD_POLL_COMPLETE:
            state->transferStatus = -1;
            cardBlock = state->cardBlock;
            if (card_validate_read_block(cardBlock, cardBlock)) {
                cardBlock = state->cardBlock;
                card_copy_saved_best_records((int)cardBlock, cardBlock);
                nextState = 8;
            } else {
                state->errorMessage = g_arcadeRecordInvalidBlockErrorText;
                apply_single_screen_transition();
                nextState = 1;
            }
            break;
        default:
            state->transferStatus = -1;
            state->errorMessage = g_arcadeRecordCardReadErrorText;
            apply_single_screen_transition();
            nextState = 1;
            break;
        }
        break;
    case ARCADE_RECORD_PHASE_DRAW:
        level_meter_draw(&state->transferMeter, orderingTable);
        break;
    }
    return nextState;
}

int arcade_record_handle_load_result(int phase)
{
    struct ArcadeRecordHandlerState *state = (struct ArcadeRecordHandlerState *)g_screen_transition_state;
    int resultSelection = state->menus[3].choice;
    int nextState = -1;

    switch (phase) {
    case ARCADE_RECORD_PHASE_INIT: {
        ScreenSlot *resultMenu = &state->menus[3];
        unsigned char *cardBlock;
        slot_menu_open(resultMenu);
        resultMenu->data[125] = 1;
        cardBlock = state->cardBlock;
        state->primaryPrompt = *(short *)card_get_saved_best_records(cardBlock, cardBlock) > 0 ? g_arcadeRecordLoadedRecordsPromptText : g_arcadeEmptyGarageMessage;
        state->secondaryPrompt = g_arcadeRecordDefaultPromptText;
        apply_paired_screen_transition();
        break;
    }
    case ARCADE_RECORD_PHASE_UPDATE:
        switch (resultSelection) {
        case ARCADE_RECORD_SELECTION_CANCEL:
        case ARCADE_RECORD_SELECTION_SECONDARY:
            nextState = 10;
            break;
        case ARCADE_RECORD_SELECTION_PRIMARY:
            play_menu_sfx(1);
            nextState = 2;
            break;
        }
        break;
    case ARCADE_RECORD_PHASE_DRAW:
        break;
    }
    return nextState;
}

int arcade_record_wait_initial_delay(int phase)
{
    struct ArcadeRecordHandlerState *state = (struct ArcadeRecordHandlerState *)g_screen_transition_state;
    short *delayFrames = &state->delayFrames;
    int nextState = -1;

    switch (phase) {
    case ARCADE_RECORD_PHASE_INIT:
        *delayFrames = GT2_MENU_DELAY_FRAMES;
        break;
    case ARCADE_RECORD_PHASE_UPDATE:
        if (--*delayFrames < 0)
            nextState = 2;
        break;
    case ARCADE_RECORD_PHASE_DRAW:
        break;
    }
    return nextState;
}

int arcade_record_handle_error_prompt(int phase, unsigned long *orderingTable)
{
    struct ArcadeRecordHandlerState *state = (struct ArcadeRecordHandlerState *)g_screen_transition_state;
    int errorPromptSelection = state->menus[0].choice;
    int nextState = -1;
    KeyText text, *t;

    switch (phase) {
    case ARCADE_RECORD_PHASE_INIT: {
        ScreenSlot *errorMenu;
        play_menu_sfx(0);
        errorMenu = &state->menus[0];
        slot_menu_open(errorMenu);
        errorMenu->data[125] = 0;
        state->primaryPrompt = g_arcadeRecordDefaultPromptText;
        state->secondaryPrompt = g_arcadeRecordDefaultPromptText;
        apply_paired_screen_transition();
        break;
    }
    case ARCADE_RECORD_PHASE_UPDATE:
        switch (errorPromptSelection) {
        case ARCADE_RECORD_SELECTION_CANCEL:
        case ARCADE_RECORD_SELECTION_SECONDARY:
            nextState = 10;
            break;
        case ARCADE_RECORD_SELECTION_PRIMARY:
            play_menu_sfx(1);
            nextState = 2;
            break;
        }
        break;
    case ARCADE_RECORD_PHASE_DRAW:
        initKeyText(&text, state->textStyle);
        applyFontStyle(&text.font, &g_record_third);
        t = &text;
        t->mode = 1;
        t->orderingTable = orderingTable;
        t->color = 0x6f6f6f;
        if (!g_race_block_base[0])
            ArcadeDrawAlignedText(orderingTable, state->errorMessage, 176, 234, 1, 0x606060);
        else
            drawSpacedTextCentered(t, (char *)state->errorMessage, 176, 250, 1);
        break;
    }
    return nextState;
}

int arcade_record_select_card_port(int phase)
{
    struct ArcadeRecordHandlerState *state = (struct ArcadeRecordHandlerState *)g_screen_transition_state;
    int portSelection = state->menus[1].choice;
    int nextState = -1;

    switch (phase) {
    case ARCADE_RECORD_PHASE_INIT: {
        struct ArcadeRecordMenuPanel *cardMenuPanel = &state->menuPanel;
        if (cardMenuPanel->panelState >= 0)
            cardMenuPanel->panelState = ~cardMenuPanel->fade_code;
        slot_menu_open(&state->menus[1]);
        state->primaryPrompt = g_arcadeRecordSelectCardPortPromptText;
        state->secondaryPrompt = g_arcadeRecordDefaultPromptText;
        apply_paired_screen_transition();
        break;
    }
    case ARCADE_RECORD_PHASE_UPDATE:
        switch (portSelection) {
        case ARCADE_RECORD_SELECTION_CANCEL:
            nextState = 10;
            break;
        case ARCADE_RECORD_SELECTION_PRIMARY:
        case ARCADE_RECORD_SELECTION_SECONDARY:
            play_menu_sfx(1);
            state->selectedPort = portSelection;
            nextState = 3;
            break;
        }
        break;
    case ARCADE_RECORD_PHASE_DRAW:
        break;
    }
    return nextState;
}

int arcade_record_check_card_status(int phase)
{
    struct ArcadeRecordHandlerState *state = (struct ArcadeRecordHandlerState *)g_screen_transition_state;
    int nextState = -1;

    switch (phase) {
    case ARCADE_RECORD_PHASE_INIT:
        state->menuPanel.panelState = 0;
        state->primaryPrompt = g_arcadeRecordCheckingCardPromptText;
        state->secondaryPrompt = g_arcadeRecordDefaultPromptText;
        apply_paired_screen_transition();
    case ARCADE_RECORD_PHASE_UPDATE: {
        short *table = state->cardPortStatuses;
        int port = state->selectedPort;
        table += port;
        switch (*table) {
        case ARCADE_RECORD_CARD_STATUS_READY:
            break;
        case ARCADE_RECORD_CARD_STATUS_UNAVAILABLE:
            nextState = 4;
            break;
        case ARCADE_RECORD_CARD_STATUS_ERROR:
            state->errorMessage = g_arcadeRecordCardStatusErrorText;
            apply_single_screen_transition();
            nextState = 1;
            break;
        case ARCADE_RECORD_CARD_STATUS_EMPTY:
            nextState = 6;
            if (!card_has_save_block(state->cardBlock, port))
                nextState = 5;
            break;
        default:
            nextState = 5;
            break;
        }
        break;
    }
    case ARCADE_RECORD_PHASE_DRAW:
        break;
    }
    return nextState;
}

int arcade_record_handle_unavailable_card(int phase)
{
    struct ArcadeRecordCardState *state = (struct ArcadeRecordCardState *)(g_screen_transition_state);
    int selection = state->unavailableCardSelection;
    int nextState = -1;

    switch (phase) {
    case ARCADE_RECORD_PHASE_INIT:
        slot_menu_open(&state->unavailableCardMenu);
        state->primaryPrompt = g_arcadeRecordUnavailableCardPromptText;
        state->secondaryPrompt = g_arcadeRecordDefaultPromptText;
        apply_paired_screen_transition();
        break;
    case ARCADE_RECORD_PHASE_UPDATE: {
        short *table = state->cardPortStatuses;
        table += state->selectedPort;
        if (*table != 2) {
            slot_menu_begin_close(&state->unavailableCardMenu);
            nextState = 3;
        } else {
            switch (selection) {
            case ARCADE_RECORD_SELECTION_CANCEL:
            case ARCADE_RECORD_SELECTION_SECONDARY:
                nextState = 10;
                break;
            case ARCADE_RECORD_SELECTION_PRIMARY:
                play_menu_sfx(1);
                nextState = 2;
                break;
            }
        }
        break;
    }
    case ARCADE_RECORD_PHASE_DRAW:
        break;
    }
    return nextState;
}

int arcade_record_handle_missing_save(int phase)
{
    struct ArcadeRecordHandlerState *state = (struct ArcadeRecordHandlerState *)g_screen_transition_state;
    int missingSaveSelection = state->menus[0].choice;
    int nextState = -1;

    switch (phase) {
    case ARCADE_RECORD_PHASE_INIT: {
        unsigned char *missingSaveMenu;
        play_menu_sfx(0);
        missingSaveMenu = (unsigned char *)&state->menus[0];
        slot_menu_open(missingSaveMenu);
        missingSaveMenu[125] = 0;
        state->primaryPrompt = g_arcadeRecordMissingSavePromptText;
        state->secondaryPrompt = g_arcadeRecordDefaultPromptText;
        apply_paired_screen_transition();
        break;
    }
    case ARCADE_RECORD_PHASE_UPDATE: {
        short *table = state->cardPortStatuses;
        table += state->selectedPort;
        if (*table == 2 || *table == 4) {
            slot_menu_begin_close(&state->menus[0]);
            nextState = 3;
            break;
        }
        switch (missingSaveSelection) {
        case ARCADE_RECORD_SELECTION_CANCEL:
        case ARCADE_RECORD_SELECTION_SECONDARY:
            nextState = 10;
            break;
        case ARCADE_RECORD_SELECTION_PRIMARY:
            play_menu_sfx(1);
            nextState = 2;
            break;
        }
        break;
    }
    case ARCADE_RECORD_PHASE_DRAW:
        break;
    }
    return nextState;
}
