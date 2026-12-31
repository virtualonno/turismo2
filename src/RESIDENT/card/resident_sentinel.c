#include "save/save_block.h"
#include "card/card_manager.h"
#include "boot/resident_boot_common.h"
#include "render/display_state.h"
#include "menu/global_text.h"
#include "gt2_config.h"
#include "gt2_timing.h"
#include "menu/screen_transition.h"
#include "menu/screen_transition_modes.h"
#include "race_ui/race_key_text.h"
#include "card/resident_sentinel.h"
#include "menu/menu_handlers.h"
#include "menu/menu_slider_reset_state.h"
#include "runtime/resident_hooks.h"
#include "menu/transition_texture.h"
#include "menu/event_panel.h"
#include "menu/transition_triple.h"
#include "../resident_internal.h"
#include "compiler.h"

enum McMenuPhase {
    MC_MENU_PHASE_INIT = 0,
    MC_MENU_PHASE_UPDATE = 1,
    MC_MENU_PHASE_DRAW = 2
};

enum {
    MC_CHOICE_CANCEL = -1,
    MC_CHOICE_PRIMARY = 0,
    MC_CHOICE_SECONDARY = 1,
    CARD_MENU_CHOICE_ACCEPT = 0,
    CARD_MENU_CHOICE_IDLE = 1,
    CARD_MENU_CHOICE_BACK = 2,
    CARD_MENU_CHOICE_ALTERNATE = 3,
    CARD_MENU_CHOICE_ERROR = 4,
    CARD_MENU_MODE_SAVE_GAME = 0,
    CARD_MENU_MODE_SAVE_REPLAY = 1,
    CARD_MENU_MODE_COPY_REPLAY = 2,
    CARD_MENU_MODE_DELETE_REPLAY = 3,
    CARD_MENU_MODE_FORMAT_SAVE = 4,
    CARD_MENU_MODE_LOAD_GAME = 5,
    CARD_MENU_DISPATCH_IDLE = -1,
    CARD_MENU_DISPATCH_CHANGE_SLOT = 39,
    CARD_MENU_DISPATCH_EXIT = 40
};

struct CardMenuChoiceListConfig {
    void *font;
    short cell_dims, cell_spacing, text_style, baseline, char_spacing, center_x, top_y, flags;
};

static struct McDialogDesc g_mc_retry_or_change_slot_dialog;
static struct McDialogDesc g_mc_error_change_slot_or_exit_dialog;
static struct McDialogDesc g_mc_success_change_slot_or_exit_dialog;
static struct McDialogDesc g_mc_confirm_overwrite_dialog;
static struct McDialogDesc g_mc_confirm_save_dialog;
static struct McDialogDesc g_mc_confirm_load_dialog;
static struct McDialogDesc g_mc_confirm_cancel_dialog;

static __inline__ int card_menu_choice(ScreenTransitionState *state)
{
    short *slot = (short *)((char *)state->cardSlotStatusTable + (state->cardSlotIndex << 1));
    return *slot;
}

static unsigned int (*s_cardMenuStateHandlers[38])();

int card_begin_format(int port);

/* Starts game file creation and waits for completion before writing the save block. Creation errors enter the save failure flow. */
static unsigned int mc_menu_handle_game_file_creation(int phase)
{
    ScreenTransitionState *state = g_screen_transition_state;
    unsigned int next = -1;
    switch (phase) {
    case MC_MENU_PHASE_INIT:
        if (card_start_game_save_creation(state->work_ptr, state->cardSlotIndex))
            goto error;
        state->messageLine1 = (unsigned int)g_global_text_table.saving;
        state->messageLine2 = (unsigned int)g_global_text_table.please_do_not_remove_memory_card;
        apply_paired_screen_transition();
        break;
    case MC_MENU_PHASE_UPDATE:
        switch (card_poll_operation_status()) {
        case 1: break;
        case 0: next = 30; break;
        default:
        error:
            state->singleMessage = (unsigned int)g_global_text_table.failed_to_create_game_file;
            apply_single_screen_transition();
            next = 33;
        }
        break;
    case MC_MENU_PHASE_DRAW: break;
    }
    return next;
}

/* Asks whether to replace an existing game file and rechecks the slot if its status changes. */
static unsigned int mc_menu_handle_overwrite_confirmation(int phase)
{
    ScreenTransitionState *state = g_screen_transition_state;
    int choice = state->slots[7].choice;
    unsigned int next = -1;
    unsigned char *slot;
    short *entry;

    switch (phase) {
    case MC_MENU_PHASE_INIT:
        slot = state->slots[7].data;
        slot_menu_open(slot);
        slot[0x7d] = 1;
        state->messageLine1 = (unsigned int)g_global_text_table.game_file_already_exists;
        state->messageLine2 = (unsigned int)g_global_text_table.overwrite_file;
        apply_paired_screen_transition();
        break;
    case MC_MENU_PHASE_UPDATE:
        entry = (short *)state->cardSlotStatusTable;
        entry += state->cardSlotIndex;
        if (*entry) {
            slot_menu_begin_close((struct SlotSet *)state->slots[7].data);
            next = 3;
        } else {
            switch (choice) {
            case MC_CHOICE_CANCEL:
                play_menu_sfx(2);
                next = 2;
                break;
            case MC_CHOICE_PRIMARY:
                play_menu_sfx(1);
                next = 30;
                break;
            case MC_CHOICE_SECONDARY:
                play_menu_sfx(1);
                next = 2;
                break;
            }
        }
        break;
    case MC_MENU_PHASE_DRAW:
        break;
    }
    return next;
}

/* Starts the save block write, tracks transfer progress and draws the meter during the draw phase. */
static unsigned int mc_menu_handle_game_save_write(int phase, unsigned int *ot)
{
    ScreenTransitionState *state = g_screen_transition_state;
    unsigned int next = -1;
    ScreenProgressMeter *meter;
    unsigned int message;
    switch (phase) {
    case MC_MENU_PHASE_INIT:
        if (card_start_block_write(state->work_ptr, state->cardSlotIndex, state->work_ptr))
        {
            message = (unsigned int)g_global_text_table.saving_data_failed;
            goto failed;
        }
        meter = &state->meter;
        meter->total = GetCardTransferTotal(state->work_ptr);
        meter->color_mode = 0xc5090;
        menu_reset_meter_slots((struct ResidentSlots *)meter);
        state->messageLine1 = (unsigned int)g_global_text_table.saving;
        state->messageLine2 = (unsigned int)g_global_text_table.please_do_not_remove_memory_card;
        apply_paired_screen_transition();
        break;
    case MC_MENU_PHASE_UPDATE:
        switch (card_poll_operation_status()) {
        case 1:
            level_meter_update(&state->meter, g_card_op_state.count);
            break;
        case 0:
            state->meter.state = -1;
            next = 16;
            break;
        default:
            message = (unsigned int)g_global_text_table.saving_data_failed;
            state->meter.state = -1;
        failed:
            state->singleMessage = message;
            apply_single_screen_transition();
            next = 33;
        }
        break;
    case MC_MENU_PHASE_DRAW:
        level_meter_draw((char *)state + 2136, ot);
        break;
    }
    return next;
}

/* Offers a change of slot or exit after a failed save. */
static unsigned int mc_menu_handle_save_failure(int phase)
{
    ScreenTransitionState *state = g_screen_transition_state;
    int choice = state->slots[5].choice;
    unsigned int next = -1;
    unsigned char *slot;

    switch (phase) {
    case MC_MENU_PHASE_INIT:
        play_menu_sfx(0);
        slot = state->slots[5].data;
        slot_menu_open(slot);
        slot[0x7d] = 0;
        state->messageLine1 = (unsigned int)g_global_text_table.saving_data_failed;
        state->messageLine2 = (unsigned int)g_empty_menu_text;
        apply_paired_screen_transition();
        break;
    case MC_MENU_PHASE_UPDATE:
        switch (choice) {
        case MC_CHOICE_CANCEL:
            play_menu_sfx(0);
            break;
        case MC_CHOICE_SECONDARY:
            slot_menu_begin_close((struct SlotSet *)state->slots[5].data);
            play_menu_sfx(1);
            next = 39;
            break;
        case MC_CHOICE_PRIMARY:
            slot_menu_begin_close((struct SlotSet *)state->slots[5].data);
            play_menu_sfx(1);
            next = 2;
            break;
        }
        break;
    case MC_MENU_PHASE_DRAW:
        break;
    }
    return next;
}

/* Confirms loading from the selected slot while monitoring its readiness. */
static unsigned int mc_menu_handle_game_load_confirmation(int phase)
{
    ScreenTransitionState *state = g_screen_transition_state;
    int choice = state->slots[9].choice;
    unsigned int next = -1;
    unsigned char *slot;
    unsigned int entry;
    int offset;

    switch (phase) {
    case MC_MENU_PHASE_INIT:
        slot = state->slots[9].data;
        slot_menu_open(slot);
        slot[0x7d] = 1;
        state->messageLine1 = (unsigned int)g_global_text_table.start_loading;
        state->messageLine2 = (unsigned int)g_empty_menu_text;
        apply_paired_screen_transition();
        break;
    case MC_MENU_PHASE_UPDATE:
        offset = state->cardSlotIndex * 2;
        entry = state->cardSlotStatusTable;
        entry += offset;
        if (*(short *)entry != 0) {
            slot_menu_begin_close((struct SlotSet *)state->slots[9].data);
            next = 3;
        } else {
            switch (choice) {
            case MC_CHOICE_CANCEL:
                play_menu_sfx(2);
                next = 2;
                break;
            case MC_CHOICE_PRIMARY:
                play_menu_sfx(1);
                next = 35;
                break;
            case MC_CHOICE_SECONDARY:
                play_menu_sfx(1);
                next = 2;
                break;
            }
        }
        break;
    case MC_MENU_PHASE_DRAW:
        break;
    }
    return next;
}


/* Reads the game save with progress feedback and restores it only after block validation succeeds. */
static unsigned int mc_menu_handle_game_save_load(int phase, unsigned int *ot)
{
    ScreenTransitionState *state = g_screen_transition_state;
    unsigned int next = -1;
    ScreenProgressMeter *meter;
    unsigned int message;
    switch (phase) {
    case MC_MENU_PHASE_INIT:
        if (card_start_block_read(state->work_ptr, state->cardSlotIndex, state->work_ptr))
        {
            message = (unsigned int)g_global_text_table.loading_data_failed;
            goto failed;
        }
        meter = &state->meter;
        meter->total = GetCardTransferTotal(state->work_ptr);
        meter->color_mode = 0x90500c;
        menu_reset_meter_slots((struct ResidentSlots *)meter);
        state->messageLine1 = (unsigned int)g_global_text_table.loading;
        state->messageLine2 = (unsigned int)g_global_text_table.please_do_not_remove_memory_card;
        apply_paired_screen_transition();
        break;
    case MC_MENU_PHASE_UPDATE:
        switch (card_poll_operation_status()) {
        case 1:
            level_meter_update(&state->meter, g_card_op_state.count);
            break;
        case 0:
            state->meter.state = -1;
            if (card_validate_read_block(state->work_ptr, state->work_ptr)) {
                card_restore_game_save(state->work_ptr, state->work_ptr);
                next = 37;
                break;
            }
            message = (unsigned int)g_global_text_table.loading_failed;
            goto failed;
        default:
            message = (unsigned int)g_global_text_table.loading_data_failed;
            state->meter.state = -1;
        failed:
            state->singleMessage = message;
            apply_single_screen_transition();
            next = 1;
        }
        break;
    case MC_MENU_PHASE_DRAW:
        level_meter_draw((char *)state + 2136, ot);
        break;
    }
    return next;
}

/* Offers a change of slot or exit after loading completes. */
static unsigned int mc_menu_handle_loading_complete(int phase)
{
    ScreenTransitionState *state = g_screen_transition_state;
    int choice = state->slots[6].choice;
    unsigned int next = -1;
    unsigned char *slot;

    switch (phase) {
    case MC_MENU_PHASE_INIT:
        slot = state->slots[6].data;
        slot_menu_open(slot);
        slot[0x7d] = 1;
        state->messageLine1 = (unsigned int)g_global_text_table.loading_complete;
        state->messageLine2 = (unsigned int)g_empty_menu_text;
        apply_paired_screen_transition();
        break;
    case MC_MENU_PHASE_UPDATE:
        switch (choice) {
        case MC_CHOICE_SECONDARY:
        case MC_CHOICE_CANCEL:
            next = 39;
            break;
        case MC_CHOICE_PRIMARY:
            play_menu_sfx(1);
            next = 2;
            break;
        }
        break;
    case MC_MENU_PHASE_DRAW: break;
    }
    return next;
}

/* Counts down the initial menu delay before opening slot selection. */
static unsigned int mc_menu_handle_initial_delay(int phase)
{
    ScreenTransitionState *state = g_screen_transition_state;
    unsigned int next = -1;

    switch (phase) {
    case MC_MENU_PHASE_INIT:
        state->delayTimer = GT2_MENU_DELAY_FRAMES;
        break;
    case MC_MENU_PHASE_UPDATE:
        if (--state->delayTimer < 0)
            next = 2;
        break;
    case MC_MENU_PHASE_DRAW:
        break;
    }
    return next;
}

/* Draws the pending error message and lets the user return to slot selection or exit. */
static unsigned int mc_menu_handle_error_message(int phase, unsigned long *ot)
{
    ScreenTransitionState *state = g_screen_transition_state;
    int choice = state->slots[0].choice;
    unsigned int next = -1;
    unsigned char *slot;
    KeyText text;
    KeyText *t;

    switch (phase) {
    case MC_MENU_PHASE_INIT:
        play_menu_sfx(0);
        slot = state->slots[0].data;
        slot_menu_open(slot);
        slot[0x7d] = 0;
        state->messageLine1 = (unsigned int)g_empty_menu_text;
        state->messageLine2 = (unsigned int)g_empty_menu_text;
        apply_paired_screen_transition();
        break;
    case MC_MENU_PHASE_UPDATE:
        switch (choice) {
        case MC_CHOICE_SECONDARY:
        case MC_CHOICE_CANCEL:
            next = 39;
            break;
        case MC_CHOICE_PRIMARY:
            play_menu_sfx(1);
            next = 2;
            break;
        }
        break;
    case MC_MENU_PHASE_DRAW:
        initKeyText(&text, state->textStyle);
        applyFontStyle(&text.font, &g_screen_transition_third_vec);
        t = &text;
        t->mode = 1;
        t->orderingTable = ot;
        t->color = 0x6f6f6f;
        if (!g_race_block_base[0])
            drawTransitionText(ot, (unsigned char *)state->singleMessage, 176, 234, 1, 0x808080);
        else
            drawSpacedTextCentered(t, (char *)state->singleMessage, 176, 250, 1);
        break;
    }
    return next;
}

/* Records the selected memory-card slot and requests a status check, or exits on cancellation. */
static unsigned int mc_menu_handle_slot_selection(int phase)
{
    ScreenTransitionState *state = g_screen_transition_state;
    int choice = state->slots[1].choice;
    int next = -1;

    switch (phase) {
    case MC_MENU_PHASE_INIT: {
        ScreenCursor *cursor = &state->cursor;
        if (cursor->timer >= 0)
            cursor->timer = ~cursor->duration;
        slot_menu_open(&state->slots[1]);
        state->messageLine1 = (unsigned int)g_global_text_table.select_a_slot;
        state->messageLine2 = (unsigned int)g_empty_menu_text;
        apply_paired_screen_transition();
        break;
    }
    case MC_MENU_PHASE_UPDATE:
        switch (choice) {
        case MC_CHOICE_CANCEL:
            next = 39;
            break;
        case MC_CHOICE_PRIMARY:
        case MC_CHOICE_SECONDARY:
            play_menu_sfx(1);
            state->cardSlotIndex = choice;
            next = 3;
            break;
        }
        break;
    case MC_MENU_PHASE_DRAW:
        break;
    }
    return next;
}

/* Inspects the chosen memory-card slot for save/replay presence and free block
 * capacity, branching to format, overwrite, error, or proceed transitions. */
static unsigned int card_menu_check_slot(int phase)
{
    struct CardData { unsigned char card_data_state[670], count; };

    unsigned int next = -1;
    ScreenTransitionState *state = g_screen_transition_state;

    switch (phase) {
    case MC_MENU_PHASE_INIT:
        state->messageLine1 = (unsigned int)g_global_text_table.checking_slot;
        state->cursor.timer = 0;
        state->messageLine2 = (unsigned int)g_empty_menu_text;
        apply_paired_screen_transition();
    case MC_MENU_PHASE_UPDATE:
        switch (state->mode) {
        case CARD_MENU_MODE_FORMAT_SAVE:
            switch (card_menu_choice(state)) {
            case CARD_MENU_CHOICE_IDLE:
                break;
            case CARD_MENU_CHOICE_BACK:
                next = 4;
                break;
            case CARD_MENU_CHOICE_ALTERNATE:
                next = 5;
                break;
            case CARD_MENU_CHOICE_ERROR:
                state->singleMessage = (unsigned int)g_global_text_table.failed_to_read_memory_card;
                apply_single_screen_transition();
                next = 1;
                break;
            case CARD_MENU_CHOICE_ACCEPT:
                if (card_has_save_block(state->work_ptr, state->cardSlotIndex))
                    next = 29;
                else if (((struct CardData *)((unsigned char *)&g_card_manager_state + state->cardSlotIndex * 612))->count < (int)GetGameSaveBlockCount(state->work_ptr))
                    next = 9;
                else
                    next = 32;
                break;
            }
            break;
        case CARD_MENU_MODE_LOAD_GAME:
            switch (card_menu_choice(state)) {
            case CARD_MENU_CHOICE_IDLE:
                break;
            case CARD_MENU_CHOICE_BACK:
                next = 4;
                break;
            case CARD_MENU_CHOICE_ERROR:
                state->singleMessage = (unsigned int)g_global_text_table.failed_to_read_memory_card;
                apply_single_screen_transition();
                next = 1;
                break;
            case CARD_MENU_CHOICE_ACCEPT:
                if (!card_has_save_block(state->work_ptr, state->cardSlotIndex))
                    next = 36;
                else
                    next = 34;
                break;
            default:
                next = 36;
                break;
            }
            break;
        case CARD_MENU_MODE_SAVE_GAME:
            switch (card_menu_choice(state)) {
            case CARD_MENU_CHOICE_IDLE:
                break;
            case CARD_MENU_CHOICE_BACK:
                next = 4;
                break;
            case CARD_MENU_CHOICE_ALTERNATE:
                next = 5;
                break;
            case CARD_MENU_CHOICE_ERROR:
                state->singleMessage = (unsigned int)g_global_text_table.failed_to_read_memory_card;
                apply_single_screen_transition();
                next = 1;
                break;
            case CARD_MENU_CHOICE_ACCEPT:
                if (!card_has_replay_file(&state->replayDir, state->cardSlotIndex))
                    next = 8;
                else
                    next = 7;
                break;
            }
            break;
        case CARD_MENU_MODE_SAVE_REPLAY:
        case CARD_MENU_MODE_DELETE_REPLAY:
            switch (card_menu_choice(state)) {
            case CARD_MENU_CHOICE_IDLE:
                break;
            case CARD_MENU_CHOICE_BACK:
                next = 4;
                break;
            case CARD_MENU_CHOICE_ERROR:
                state->singleMessage = (unsigned int)g_global_text_table.failed_to_read_memory_card;
                apply_single_screen_transition();
                next = 1;
                break;
            case CARD_MENU_CHOICE_ACCEPT:
                if (!card_has_replay_file(&state->replayDir, state->cardSlotIndex))
                    next = 17;
                else
                    next = 7;
                break;
            default:
                next = 17;
                break;
            }
            break;
        case CARD_MENU_MODE_COPY_REPLAY:
            switch (card_menu_choice(state)) {
            case CARD_MENU_CHOICE_IDLE:
                break;
            case CARD_MENU_CHOICE_BACK:
                next = 4;
                break;
            case CARD_MENU_CHOICE_ERROR:
                state->singleMessage = (unsigned int)g_global_text_table.failed_to_read_memory_card;
                apply_single_screen_transition();
                next = 1;
                break;
            case CARD_MENU_CHOICE_ACCEPT:
                if (!card_has_replay_file(&state->replayDir, state->cardSlotIndex))
                    next = 22;
                else
                    next = 7;
                break;
            default:
                next = 22;
                break;
            }
            break;
        }
        break;
    case MC_MENU_PHASE_DRAW:
        break;
    }
    return next;
}

/* Keeps the missing-card prompt open while slot status is 2 and rechecks the slot when that status changes. */
static unsigned int card_menu_handle_missing_card(int phase)
{
    ScreenTransitionState *state = g_screen_transition_state;
    int choice = state->slots[2].choice;
    unsigned int next = -1;
    unsigned int entry;
    int offset;

    switch (phase) {
    case MC_MENU_PHASE_INIT:
        slot_menu_open(state->slots[2].data);
        state->messageLine1 = (unsigned int)g_global_text_table.no_memory_card_detected;
        state->messageLine2 = (unsigned int)g_empty_menu_text;
        apply_paired_screen_transition();
        break;
    case MC_MENU_PHASE_UPDATE:
        offset = state->cardSlotIndex * 2;
        entry = state->cardSlotStatusTable;
        entry += offset;
        if (*(short *)entry != 2) {
            slot_menu_begin_close((struct SlotSet *)state->slots[2].data);
            next = 3;
        } else {
            switch (choice) {
            case MC_CHOICE_SECONDARY:
            case MC_CHOICE_CANCEL:
                next = 39;
                break;
            case MC_CHOICE_PRIMARY:
                play_menu_sfx(1);
                next = 2;
                break;
            }
        }
        break;
    case MC_MENU_PHASE_DRAW:
        break;
    }
    return next;
}

/* Requests format confirmation only while the selected card remains unformatted. */
static unsigned int card_menu_confirm_format(int phase)
{
    ScreenTransitionState *state = g_screen_transition_state;
    int choice = state->slots[3].choice;
    unsigned int next = -1;
    short *table;
    unsigned char *slot;

    switch (phase) {
    case MC_MENU_PHASE_INIT:
        slot = state->slots[3].data;
        slot_menu_open(slot);
        slot[0x7d] = 1;
        state->messageLine1 = (unsigned int)g_global_text_table.memory_card_is_not_formatted;
        state->messageLine2 = (unsigned int)g_global_text_table.do_you_want_to_format;
        apply_paired_screen_transition();
        break;
    case MC_MENU_PHASE_UPDATE:
        table = (short *)state->cardSlotStatusTable;
        table += state->cardSlotIndex;
        if (*table != 3) {
            slot_menu_begin_close((struct SlotSet *)state->slots[3].data);
            next = 3;
        } else {
            switch (choice) {
            case MC_CHOICE_SECONDARY:
            case MC_CHOICE_CANCEL:
                play_menu_sfx(1);
                next = 2;
                break;
            case MC_CHOICE_PRIMARY:
                play_menu_sfx(1);
                next = 6;
                break;
            }
        }
        break;
    case MC_MENU_PHASE_DRAW:
        break;
    }
    return next;
}

/* Formats the selected card asynchronously. Success proceeds to game file creation in save mode or rechecks the slot otherwise. */
static unsigned int card_menu_format_card(int phase)
{
    ScreenTransitionState *state = g_screen_transition_state;
    unsigned int result = -1;

    switch (phase) {
    case MC_MENU_PHASE_INIT:
        card_begin_format(state->cardSlotIndex);
        state->messageLine1 = (unsigned int)g_global_text_table.formatting;
        state->messageLine2 = (unsigned int)g_global_text_table.please_do_not_remove_memory_card;
        apply_paired_screen_transition();
        break;
    case MC_MENU_PHASE_UPDATE:
        switch (card_poll_operation_status()) {
        case 1:
            break;
        case 0:
            result = 3;
            if (state->mode == CARD_MENU_MODE_FORMAT_SAVE)
                result = 31;
            break;
        default:
            state->singleMessage = (unsigned int)g_global_text_table.formatting_failed;
            apply_single_screen_transition();
            result = 1;
        }
        break;
    case MC_MENU_PHASE_DRAW:
        break;
    }
    return result;
}

/* Reports insufficient blocks in save modes 0 and 4 or missing replays in modes 1 through 3. Rechecks the slot when its status invalidates the prompt. */
static unsigned int card_menu_handle_insufficient_space_or_missing_replays(int phase)
{
    ScreenTransitionState *state = g_screen_transition_state;
    int choice = state->slots[0].choice;
    unsigned int next = -1;
    unsigned char *slot;
    unsigned int message;
    unsigned int entry;
    int offset;
    int status;

    switch (phase) {
    case MC_MENU_PHASE_INIT:
        play_menu_sfx(0);
        slot = state->slots[0].data;
        slot_menu_open(slot);
        slot[0x7d] = 0;
        switch (state->mode) {
        case CARD_MENU_MODE_SAVE_GAME:
        case CARD_MENU_MODE_FORMAT_SAVE:
            message = (unsigned int)g_global_text_table.not_enough_empty_blocks;
            break;
        case CARD_MENU_MODE_SAVE_REPLAY:
        case CARD_MENU_MODE_COPY_REPLAY:
        case CARD_MENU_MODE_DELETE_REPLAY:
            message = (unsigned int)g_global_text_table.no_replay_files_found;
            break;
        default:
            goto done;
        }
        state->messageLine1 = message;
        state->messageLine2 = (unsigned int)g_empty_menu_text;
        apply_paired_screen_transition();
        break;
    case MC_MENU_PHASE_UPDATE:
        offset = state->cardSlotIndex * 2;
        entry = state->cardSlotStatusTable;
        entry += offset;
        status = *(short *)entry;
        switch (state->mode) {
        case CARD_MENU_MODE_SAVE_GAME:
        case CARD_MENU_MODE_FORMAT_SAVE:
            if (status != 0) {
                slot_menu_begin_close((struct SlotSet *)state->slots[0].data);
                next = 3;
                goto done;
            }
            break;
        case CARD_MENU_MODE_SAVE_REPLAY:
        case CARD_MENU_MODE_COPY_REPLAY:
        case CARD_MENU_MODE_DELETE_REPLAY:
            if (status != 0 && status != 3) {
                slot_menu_begin_close((struct SlotSet *)state->slots[0].data);
                next = 3;
                goto done;
            }
            break;
        }
        switch (choice) {
        case MC_CHOICE_SECONDARY:
        case MC_CHOICE_CANCEL:
            next = 39;
            break;
        case MC_CHOICE_PRIMARY:
            play_menu_sfx(1);
            next = 2;
            break;
        }
        break;
    case MC_MENU_PHASE_DRAW:
        break;
    }
done:
    return next;
}


/* Returns to slot selection or exits, rechecking the card first if it is no longer ready. */
static unsigned int card_menu_handle_retry_or_exit(int phase)
{
    ScreenTransitionState *state = g_screen_transition_state;
    int choice = state->slots[0].choice;
    unsigned int next = -1;
    unsigned char *slot;

    switch (phase) {
    case MC_MENU_PHASE_INIT:
        play_menu_sfx(0);
        slot = state->slots[0].data;
        slot_menu_open(slot);
        slot[0x7d] = 0;
        break;
    case MC_MENU_PHASE_UPDATE: {
        short *entry = (short *)state->cardSlotStatusTable;
        entry += state->cardSlotIndex;
        if (*entry) {
            slot_menu_begin_close((struct SlotSet *)state->slots[0].data);
            next = 3;
        } else {
            switch (choice) {
            case MC_CHOICE_SECONDARY:
            case MC_CHOICE_CANCEL:
                next = 39;
                break;
            case MC_CHOICE_PRIMARY:
                play_menu_sfx(1);
                next = 2;
                break;
            }
        }
        break;
    }
    case MC_MENU_PHASE_DRAW:
        break;
    }
    return next;
}

/* Reports a missing game file and rechecks the slot on card removal or a read error. */
static unsigned int card_menu_handle_missing_game_file(int phase)
{
    ScreenTransitionState *state = g_screen_transition_state;
    int choice = state->slots[0].choice;
    unsigned int next = -1;
    unsigned char *slot;

    switch (phase) {
    case MC_MENU_PHASE_INIT:
        play_menu_sfx(0);
        slot = state->slots[0].data;
        slot_menu_open(slot);
        slot[0x7d] = 0;
        state->messageLine1 = (unsigned int)g_global_text_table.no_game_file_found;
        state->messageLine2 = (unsigned int)g_empty_menu_text;
        apply_paired_screen_transition();
        break;
    case MC_MENU_PHASE_UPDATE: {
        short *entry = (short *)state->cardSlotStatusTable;
        entry += state->cardSlotIndex;
        if (*entry == 2 || *entry == 4) {
            slot_menu_begin_close((struct SlotSet *)state->slots[0].data);
            next = 3;
        } else {
            switch (choice) {
            case MC_CHOICE_SECONDARY:
            case MC_CHOICE_CANCEL:
                next = 39;
                break;
            case MC_CHOICE_PRIMARY:
                play_menu_sfx(1);
                next = 2;
                break;
            }
        }
        break;
    }
    case MC_MENU_PHASE_DRAW:
        break;
    }
    return next;
}

/* Returns the no-transition sentinel while the card menu is inactive. */
unsigned int card_menu_idle_handler(void)
{
    return 0xffffffff;
}

/* Installs the indexed handler and returns its entry-phase result. A negative index installs the idle handler. */
unsigned int card_menu_enter_state(int index)
{
    ScreenTransitionState *state = g_screen_transition_state;

    if (index < 0) {
        state->handler = card_menu_idle_handler;
    } else {
        state->handler = s_cardMenuStateHandlers[index];
    }
    state->index = index;
    return state->handler(0, 0);
}

struct TransitionSetup {
    ScreenTransitionState *state;
    unsigned int menu_state_arg, card_slot_status_table;
    struct TransitionTriple *first, *second;
    Vec3 *third;
    short text_style;
};

static const char s_defaultReplayEntryName[8] = "No Name";

struct ReplayCardEntryMetadata {
    unsigned char pad_00[64];
    unsigned char race_mode;
    unsigned char race_subtype;
    unsigned char is_single_car;
    unsigned char replay_entry_reserved[1];
    unsigned int course_id;
    unsigned int event_or_car_id;
};

struct RaceReplayMetadataSource {
    unsigned char pad_00[9];
    unsigned char race_mode;
    unsigned char race_subtype;
    unsigned char pad_0b[53];
    unsigned int course_id;
    unsigned char pad_44[24];
    unsigned int event_or_car_id;
    unsigned char pad_60[140];
    unsigned char display_text;
};

/* Packs a race replay and initializes its card entry with the default name, race metadata and display text. */
void prepare_race_replay_card_entry(void)
{
    ScreenTransitionState *st = g_screen_transition_state;
    unsigned char *state = g_race_block_base;
    struct RaceReplayMetadataSource *hdr = (struct RaceReplayMetadataSource *)(state + 0xbf7c);
    struct ReplayCardEntryMetadata *dst = (struct ReplayCardEntryMetadata *)st->replayEntryMeta;

    st->replayDataSize = pack_race_replay((unsigned int)st->work);
    CopyCardEntryName((char *)dst, s_defaultReplayEntryName);
    dst->race_mode = hdr->race_mode;
    dst->race_subtype = hdr->race_subtype;
    dst->is_single_car = 0;
    dst->course_id = hdr->course_id;
    dst->event_or_car_id = hdr->event_or_car_id;
    SetReplayEntryDisplayText(dst, (const char *)&hdr->display_text);
}

/* Packs a single-car replay and marks its card entry as single-car while copying the race metadata and display text. */
void prepare_single_car_replay_card_entry(void)
{
    ScreenTransitionState *st = g_screen_transition_state;
    unsigned char *state = g_race_block_base;
    struct RaceReplayMetadataSource *hdr = (struct RaceReplayMetadataSource *)(state + 0xbf7c);
    struct ReplayCardEntryMetadata *dst = (struct ReplayCardEntryMetadata *)st->replayEntryMeta;

    st->replayDataSize = pack_single_car_replay((unsigned int)st->work);
    CopyCardEntryName((char *)dst, s_defaultReplayEntryName);
    dst->race_mode = hdr->race_mode;
    dst->race_subtype = hdr->race_subtype;
    dst->is_single_car = 1;
    dst->course_id = hdr->course_id;
    dst->event_or_car_id = hdr->event_or_car_id;
    SetReplayEntryDisplayText(dst, (const char *)&hdr->display_text);
}

/* Initializes the card dialogs, replay list, slider, transfer meter template and choice list text buffer. */
void card_menu_init_controls(void)
{
    struct CardMenuSlotWords { unsigned int words[14]; };
    ScreenTransitionState *state = g_screen_transition_state;
    CardMenuChoiceList *list;

    *(struct CursorData *)&state->cursor = g_menu_cursor_data;
    state->cursor.timer = -1;
    slot_menu_init(&state->slots[0], &g_mc_dialog_desc_0, 0);
    slot_menu_init(&state->slots[1], &g_mc_dialog_desc_1, 0);
    slot_menu_init(&state->slots[2], &g_mc_dialog_desc_2, 0);
    slot_menu_init(&state->slots[3], &g_mc_dialog_desc_3, 0);
    resetMenuSlider(&g_menu_grid_box);
    initMenuList((struct UiAnimState *)g_mc_menu_list, (int (*)(int, struct UiAnimEvent *, int))replay_menu_row_callback, 0);
    slot_menu_init(&state->slots[4], &g_mc_retry_or_change_slot_dialog, 0);
    slot_menu_init(&state->slots[5], &g_mc_error_change_slot_or_exit_dialog, 0);
    slot_menu_init(&state->slots[6], &g_mc_success_change_slot_or_exit_dialog, 0);
    *(struct CardMenuSlotWords *)&state->meter = *(struct CardMenuSlotWords *)g_mc_slot_set_template;
    slot_menu_init(&state->slots[7], &g_mc_confirm_overwrite_dialog, 0);
    slot_menu_init(&state->slots[8], &g_mc_confirm_save_dialog, 0);
    slot_menu_init(&state->slots[9], &g_mc_confirm_load_dialog, 0);
    slot_menu_init(&state->slots[10], &g_mc_confirm_cancel_dialog, 0);
    list = (CardMenuChoiceList *)state->list;
    g_mc_choice_list_config.text_style = state->textStyle;
    initMenuChoiceList(list, &g_mc_choice_list_config);
    list->buffer = state->choiceListBuffer;
    list->max_characters = 31;
    list->width = 256;
    state->choiceListBuffer[0] = 0;
    state->messageLine2 = state->messageLine1 = (unsigned int)g_empty_menu_text;
    apply_paired_screen_transition();
}

/* Binds the card menu state, slot status table and drawing styles, then returns the first byte after the state workspace. */
unsigned char *card_menu_bind_transition_state(struct TransitionSetup *setup)
{
    ScreenTransitionState *state = setup->state;
    g_screen_transition_first_triple = *setup->first;
    g_screen_transition_second_triple = *setup->second;
    g_screen_transition_third_vec = *setup->third;
    state->textureState = setup->menu_state_arg;
    state->cardSlotStatusTable = setup->card_slot_status_table;
    g_screen_transition_state = state;
    state->textStyle = setup->text_style;
    return (unsigned char *)state + 0xa6ac;
}

struct MenuSlotSet;
int slot_menu_update(struct MenuSlotSet *, unsigned int *);
int updateMenuSlider(short *slider, unsigned int *input);
struct KeyEntry;
int handleMenuChoiceListInput(struct KeyEntry *, unsigned int *);

/* Updates input and menu controls, then follows immediate state transitions until the handler waits or exits. Returns 0 while active and 1 or 2 on exit. */
int card_menu_update(unsigned int *input)
{
    ScreenTransitionState *state = g_screen_transition_state;
    int result = 0;
    int index;
    unsigned int keys;

    state->buttonsRepeat = 0;
    state->buttonsPressed = 0;
    state->buttonsHeld = 0;
    state->replayKeyChordActive = 0;
    if (input) {
        keys = input[0];
        state->buttonsHeld = keys;
        state->buttonsPressed = input[1];
        state->buttonsRepeat = input[3];
        switch (state->mode) {
        case CARD_MENU_MODE_SAVE_GAME:
        case CARD_MENU_MODE_COPY_REPLAY:
            state->replayKeyChordActive = (keys & 0x1010) == 0x1010;
            break;
        case CARD_MENU_MODE_SAVE_REPLAY:
        case CARD_MENU_MODE_DELETE_REPLAY:
        case CARD_MENU_MODE_FORMAT_SAVE:
        case CARD_MENU_MODE_LOAD_GAME:
            break;
        }
    }
    menu_advance_gauge_transition(&state->cursor);
    state->slots[0].choice = slot_menu_update(state->slots[0].data, input);
    state->slots[1].choice = slot_menu_update(state->slots[1].data, input);
    state->slots[2].choice = slot_menu_update(state->slots[2].data, input);
    state->slots[3].choice = slot_menu_update(state->slots[3].data, input);
    state->sliderChoice = updateMenuSlider((short *)&g_menu_grid_box, input);
    state->replayListChoice = handleMenuListInput(g_mc_menu_list, input);
    state->slots[4].choice = slot_menu_update(state->slots[4].data, input);
    state->slots[5].choice = slot_menu_update(state->slots[5].data, input);
    state->slots[6].choice = slot_menu_update(state->slots[6].data, input);
    state->list_choice = handleMenuChoiceListInput(state->list, input);
    state->slots[7].choice = slot_menu_update(state->slots[7].data, input);
    state->slots[8].choice = slot_menu_update(state->slots[8].data, input);
    state->slots[9].choice = slot_menu_update(state->slots[9].data, input);
    state->slots[10].choice = slot_menu_update(state->slots[10].data, input);

    index = state->handler(1, 0);
dispatch:
    switch (index) {
    case CARD_MENU_DISPATCH_CHANGE_SLOT:
        {
            ScreenCursor *cursor = &state->cursor;
            if (cursor->timer >= 0)
                cursor->timer = ~cursor->duration;
        }
        state->messageLine1 = (unsigned int)g_empty_menu_text;
        state->messageLine2 = (unsigned int)g_empty_menu_text;
        apply_paired_screen_transition();
        card_menu_enter_state(-1);
        result = 1;
        break;
    case CARD_MENU_DISPATCH_EXIT:
        {
            ScreenCursor *cursor = &state->cursor;
            if (cursor->timer >= 0)
                cursor->timer = ~cursor->duration;
        }
        state->messageLine1 = (unsigned int)g_empty_menu_text;
        state->messageLine2 = (unsigned int)g_empty_menu_text;
        apply_paired_screen_transition();
        card_menu_enter_state(-1);
        result = 2;
        break;
    case CARD_MENU_DISPATCH_IDLE:
        break;
    default:
        index = card_menu_enter_state(index);
        goto dispatch;
    }
    return result;
}
short g_mc_menu_list[26] = {
    3, 12, 3, 0, 288, 84, 4, 2566, 176, 140,
    GT2_FADE_FRAMES,
    0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
};
static struct McDialogDesc g_mc_retry_or_change_slot_dialog = {
    0x017c00b0U, g_global_text_table.error, g_global_text_table.retry, g_global_text_table.change_slot,
    0x020000c0U, 0x02c8c8c8U, 0x020000c0U, 0x02a08c78U, 0x00010004U, 0x00000010U, &g_screen_transition_second_triple, 6,
};
static struct McDialogDesc g_mc_error_change_slot_or_exit_dialog = {
    0x017c00b0U, g_global_text_table.error, g_global_text_table.change_slot, g_global_text_table.exit_2,
    0x020000c0U, 0x02c8c8c8U, 0x020000c0U, 0x02a08c78U, 0x00010004U, 0x00000010U, &g_screen_transition_second_triple, 6,
};
static struct McDialogDesc g_mc_success_change_slot_or_exit_dialog = {
    0x017c00b0U, g_global_text_table.ok, g_global_text_table.change_slot, g_global_text_table.exit_2,
    0x020c82aaU, 0x02c8c8c8U, 0x0280400cU, 0x02a08c78U, 0x0001000cU, 0x00000010U, &g_screen_transition_second_triple, 6,
};
static struct McDialogDesc g_mc_confirm_overwrite_dialog = {
    0x017c00b0U, g_global_text_table.do_you_want_to_overwrite, g_global_text_table.yes, g_global_text_table.no,
    0x020000c0U, 0x02c8c8c8U, 0x020000c0U, 0x02a08c78U, 0x0001000cU, 0x00000010U, &g_screen_transition_second_triple, 6,
};
static struct McDialogDesc g_mc_confirm_save_dialog = {
    0x017c00b0U, g_global_text_table.save, g_global_text_table.yes, g_global_text_table.no,
    0x020000c0U, 0x02c8c8c8U, 0x020000c0U, 0x02a08c78U, 0x0001000cU, 0x00000010U, &g_screen_transition_second_triple, 6,
};
static struct McDialogDesc g_mc_confirm_load_dialog = {
    0x017c00b0U, g_global_text_table.load, g_global_text_table.yes, g_global_text_table.no,
    0x020c82aaU, 0x02c8c8c8U, 0x0280400cU, 0x02a08c78U, 0x0001000cU, 0x00000010U, &g_screen_transition_second_triple, 6,
};
static struct McDialogDesc g_mc_confirm_cancel_dialog = {
    0x017c00b0U, g_global_text_table.cancel, g_global_text_table.yes, g_global_text_table.no,
    0x020000c0U, 0x02c8c8c8U, 0x020000c0U, 0x02a08c78U, 0x0001000cU, 0x00000010U, &g_screen_transition_second_triple, 6,
};
unsigned int g_mc_slot_set_template[14] = {
    0x01180060U, 0x00180004U, 0x00000005U, 0x0090500CU,
    0x00000000U, 0x00000000U, 0x00000000U, 0x00000000U,
    0x00000000U, 0x00000000U, 0x00000000U, 0x00000000U,
    0x00000000U, 0x00000000U,
};
struct CardMenuChoiceListConfig g_mc_choice_list_config = {
    &g_screen_transition_third_vec, 0x2610, 0x0201, 0x0000, 0x001E, 0x0001, 0x00B0, 0x00B0, 0x0000,
};
char *g_transitionGaugeLabelNames[2] = { (char *)&g_global_text_table.memory_card_1, (char *)&g_global_text_table.memory_card_2 };
struct MenuDrawStyle g_mc_list_panel_draw_style = {
    &g_screen_transition_third_vec, 0x18, 1, (Vec3 *)&g_screen_transition_second_triple, 0x10, 1, 0x0050362A, 6, 5,
};


typedef unsigned int (*CardMenuStateHandler)();
static CardMenuStateHandler s_cardMenuStateHandlers[38] = {
    (CardMenuStateHandler)mc_menu_handle_initial_delay, (CardMenuStateHandler)mc_menu_handle_error_message, (CardMenuStateHandler)mc_menu_handle_slot_selection, (CardMenuStateHandler)card_menu_check_slot,
    (CardMenuStateHandler)card_menu_handle_missing_card, (CardMenuStateHandler)card_menu_confirm_format, (CardMenuStateHandler)card_menu_format_card, (CardMenuStateHandler)handle_replay_directory_read,
    (CardMenuStateHandler)handle_replay_block_count_selection, (CardMenuStateHandler)card_menu_handle_insufficient_space_or_missing_replays, (CardMenuStateHandler)handle_replay_save_and_edit_list, (CardMenuStateHandler)handle_replay_title_entry,
    (CardMenuStateHandler)handle_replay_file_creation, (CardMenuStateHandler)handle_replay_entry_write, (CardMenuStateHandler)handle_replay_directory_write, (CardMenuStateHandler)handle_replay_save_retry_prompt,
    (CardMenuStateHandler)handle_replay_save_complete_prompt, (CardMenuStateHandler)card_menu_handle_insufficient_space_or_missing_replays, (CardMenuStateHandler)handle_race_replay_selection, (CardMenuStateHandler)handle_race_replay_load,
    (CardMenuStateHandler)card_menu_handle_retry_or_exit, (CardMenuStateHandler)handle_replay_discard_changes_prompt, (CardMenuStateHandler)card_menu_handle_insufficient_space_or_missing_replays, (CardMenuStateHandler)handle_replay_save_and_edit_list,
    (CardMenuStateHandler)card_menu_handle_retry_or_exit, (CardMenuStateHandler)handle_replay_entry_write, (CardMenuStateHandler)handle_single_car_replay_selection, (CardMenuStateHandler)handle_single_car_replay_load,
    (CardMenuStateHandler)mc_menu_handle_loading_complete,
    (CardMenuStateHandler)mc_menu_handle_overwrite_confirmation,
    (CardMenuStateHandler)mc_menu_handle_game_save_write,
    (CardMenuStateHandler)mc_menu_handle_game_file_creation,
    (CardMenuStateHandler)handle_start_saving_prompt, (CardMenuStateHandler)mc_menu_handle_save_failure, (CardMenuStateHandler)mc_menu_handle_game_load_confirmation, (CardMenuStateHandler)mc_menu_handle_game_save_load,
    (CardMenuStateHandler)card_menu_handle_missing_game_file, (CardMenuStateHandler)mc_menu_handle_loading_complete,
};

