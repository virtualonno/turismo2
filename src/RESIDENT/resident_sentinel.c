#include "save_block.h"
#include "resident_boot_common.h"
#include "display_state.h"
#include "global_text.h"
#include "gt2_config.h"
#include "gt2_timing.h"
#include "screen_transition.h"
#include "race_key_text.h"
#include "resident_sentinel.h"
#include "menu_handlers.h"
#include "resident_hooks.h"
#include "transition_texture.h"
#include "event_panel.h"
#include "transition_triple.h"

struct CardMenuChoiceListConfig {
    void *font;
    short f4, f6, f8, fa, fc, fe, f10, f12;
};
extern struct CardMenuChoiceListConfig g_mc_choice_list_config;
extern unsigned int g_mc_slot_set_template[14];


static unsigned int (*s_cardMenuStateHandlers[38])();

struct SlotSet;
extern void slot_menu_begin_close(struct SlotSet *);
int card_begin_format(int);

/* Starts game file creation and waits for completion before writing the save block. Creation errors enter the save failure flow. */
static unsigned int mc_menu_handle_game_file_creation(int phase)
{
    ScreenTransitionState *state = g_screen_transition_state;
    unsigned int next = -1;
    switch (phase) {
    case 0:
        if (card_start_game_save_creation(state->work_ptr, state->cardSlotIndex))
            goto error;
        state->messageLine1 = (unsigned int)g_global_text_table.saving;
        state->messageLine2 = (unsigned int)g_global_text_table.please_do_not_remove_memory_card;
        apply_paired_screen_transition();
        break;
    case 1:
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
    case 2: break;
    }
    return next;
}

extern void play_menu_sfx(int);
extern void slot_menu_open(void *);
/* Asks whether to replace an existing game file and rechecks the slot if its status changes. */
static unsigned int mc_menu_handle_overwrite_confirmation(int phase)
{
    ScreenTransitionState *state = g_screen_transition_state;
    int choice = state->slots[7].choice;
    unsigned int next = -1;
    unsigned char *slot;
    short *entry;

    switch (phase) {
    case 0:
        slot = state->slots[7].data;
        slot_menu_open(slot);
        slot[0x7d] = 1;
        state->messageLine1 = (unsigned int)g_global_text_table.game_file_already_exists;
        state->messageLine2 = (unsigned int)g_global_text_table.overwrite_file;
        apply_paired_screen_transition();
        break;
    case 1:
        entry = (short *)state->cardSlotStatusTable;
        entry += state->cardSlotIndex;
        if (*entry) {
            slot_menu_begin_close((struct SlotSet *)state->slots[7].data);
            next = 3;
        } else {
            switch (choice) {
            case -1:
                play_menu_sfx(2);
                next = 2;
                break;
            case 0:
                play_menu_sfx(1);
                next = 30;
                break;
            case 1:
                play_menu_sfx(1);
                next = 2;
                break;
            }
        }
        break;
    case 2:
        break;
    }
    return next;
}

extern void menu_reset_meter_slots(void *);
extern void level_meter_update(void *, int);
extern void level_meter_draw(void *, unsigned int *);

/* Starts the save block write, tracks transfer progress and draws the meter during the draw phase. */
static unsigned int mc_menu_handle_game_save_write(int phase, unsigned int *ot)
{
    ScreenTransitionState *state = g_screen_transition_state;
    unsigned int next = -1;
    char *meter;
    unsigned int message;
    switch (phase) {
    case 0:
        if (card_start_block_write(state->work_ptr, state->cardSlotIndex, state->work_ptr))
        {
            message = (unsigned int)g_global_text_table.saving_data_failed;
            goto failed;
        }
        meter = (char *)state + 2136;
        *(int *)(meter + 16) = GetCardTransferTotal(state->work_ptr);
        *(int *)(meter + 12) = 0xc5090;
        menu_reset_meter_slots(meter);
        state->messageLine1 = (unsigned int)g_global_text_table.saving;
        state->messageLine2 = (unsigned int)g_global_text_table.please_do_not_remove_memory_card;
        apply_paired_screen_transition();
        break;
    case 1:
        switch (card_poll_operation_status()) {
        case 1:
            level_meter_update((char *)state + 2136, g_card_op_state.count);
            break;
        case 0:
            *(short *)((char *)state + 2188) = -1;
            next = 16;
            break;
        default:
            message = (unsigned int)g_global_text_table.saving_data_failed;
            *(short *)((char *)state + 2188) = -1;
        failed:
            state->singleMessage = message;
            apply_single_screen_transition();
            next = 33;
        }
        break;
    case 2:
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
    case 0:
        play_menu_sfx(0);
        slot = state->slots[5].data;
        slot_menu_open(slot);
        slot[0x7d] = 0;
        state->messageLine1 = (unsigned int)g_global_text_table.saving_data_failed;
        state->messageLine2 = (unsigned int)g_empty_menu_text;
        apply_paired_screen_transition();
        break;
    case 1:
        switch (choice) {
        case -1:
            play_menu_sfx(0);
            break;
        case 1:
            slot_menu_begin_close((struct SlotSet *)state->slots[5].data);
            play_menu_sfx(1);
            next = 39;
            break;
        case 0:
            slot_menu_begin_close((struct SlotSet *)state->slots[5].data);
            play_menu_sfx(1);
            next = 2;
            break;
        }
        break;
    case 2:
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
    case 0:
        slot = state->slots[9].data;
        slot_menu_open(slot);
        slot[0x7d] = 1;
        state->messageLine1 = (unsigned int)g_global_text_table.start_loading;
        state->messageLine2 = (unsigned int)g_empty_menu_text;
        apply_paired_screen_transition();
        break;
    case 1:
        offset = state->cardSlotIndex * 2;
        entry = state->cardSlotStatusTable;
        entry += offset;
        if (*(short *)entry != 0) {
            slot_menu_begin_close((struct SlotSet *)state->slots[9].data);
            next = 3;
        } else {
            switch (choice) {
            case -1:
                play_menu_sfx(2);
                next = 2;
                break;
            case 0:
                play_menu_sfx(1);
                next = 35;
                break;
            case 1:
                play_menu_sfx(1);
                next = 2;
                break;
            }
        }
        break;
    case 2:
        break;
    }
    return next;
}


/* Reads the game save with progress feedback and restores it only after block validation succeeds. */
static unsigned int mc_menu_handle_game_save_load(int phase, unsigned int *ot)
{
    ScreenTransitionState *state = g_screen_transition_state;
    unsigned int next = -1;
    char *meter;
    unsigned int message;
    switch (phase) {
    case 0:
        if (card_start_block_read(state->work_ptr, state->cardSlotIndex, state->work_ptr))
        {
            message = (unsigned int)g_global_text_table.loading_data_failed;
            goto failed;
        }
        meter = (char *)state + 2136;
        *(int *)(meter + 16) = GetCardTransferTotal(state->work_ptr);
        *(int *)(meter + 12) = 0x90500c;
        menu_reset_meter_slots(meter);
        state->messageLine1 = (unsigned int)g_global_text_table.loading;
        state->messageLine2 = (unsigned int)g_global_text_table.please_do_not_remove_memory_card;
        apply_paired_screen_transition();
        break;
    case 1:
        switch (card_poll_operation_status()) {
        case 1:
            level_meter_update((char *)state + 2136, g_card_op_state.count);
            break;
        case 0:
            *(short *)((char *)state + 2188) = -1;
            if (card_validate_read_block(state->work_ptr, state->work_ptr)) {
                card_restore_game_save(state->work_ptr, state->work_ptr);
                next = 37;
                break;
            }
            message = (unsigned int)g_global_text_table.loading_failed;
            goto failed;
        default:
            message = (unsigned int)g_global_text_table.loading_data_failed;
            *(short *)((char *)state + 2188) = -1;
        failed:
            state->singleMessage = message;
            apply_single_screen_transition();
            next = 1;
        }
        break;
    case 2:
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
    case 0:
        slot = state->slots[6].data;
        slot_menu_open(slot);
        slot[0x7d] = 1;
        state->messageLine1 = (unsigned int)g_global_text_table.loading_complete;
        state->messageLine2 = (unsigned int)g_empty_menu_text;
        apply_paired_screen_transition();
        break;
    case 1:
        switch (choice) {
        case 1:
        case -1:
            next = 39;
            break;
        case 0:
            play_menu_sfx(1);
            next = 2;
            break;
        }
        break;
    case 2: break;
    }
    return next;
}

/* Counts down the initial menu delay before opening slot selection. */
static unsigned int mc_menu_handle_initial_delay(int phase)
{
    ScreenTransitionState *state = g_screen_transition_state;
    unsigned int next = -1;

    switch (phase) {
    case 0:
        *(short *)((char *)state + 0x32) = GT2_MENU_DELAY_FRAMES;
        break;
    case 1:
        if (--*(short *)((char *)state + 0x32) < 0)
            next = 2;
        break;
    case 2:
        break;
    }
    return next;
}

extern Vec3 g_screen_transition_third_vec __attribute__((section(".bss"), aligned(8)));
extern void drawSpacedTextCentered(KeyText *, char *, int, int, int);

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
    case 0:
        play_menu_sfx(0);
        slot = state->slots[0].data;
        slot_menu_open(slot);
        slot[0x7d] = 0;
        state->messageLine1 = (unsigned int)g_empty_menu_text;
        state->messageLine2 = (unsigned int)g_empty_menu_text;
        apply_paired_screen_transition();
        break;
    case 1:
        switch (choice) {
        case 1:
        case -1:
            next = 39;
            break;
        case 0:
            play_menu_sfx(1);
            next = 2;
            break;
        }
        break;
    case 2:
        initKeyText(&text, state->textStyle);
        applyFontStyle(&text.font, &g_screen_transition_third_vec);
        t = &text;
        ((unsigned char *)t->rest)[4] = 1;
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
    case 0: {
        ScreenCursor *cursor = &state->cursor;
        if (cursor->field_0x18 >= 0)
            cursor->field_0x18 = ~cursor->field_0x4;
        slot_menu_open(&state->slots[1]);
        state->messageLine1 = (unsigned int)g_global_text_table.select_a_slot;
        state->messageLine2 = (unsigned int)g_empty_menu_text;
        apply_paired_screen_transition();
        break;
    }
    case 1:
        switch (choice) {
        case -1:
            next = 39;
            break;
        case 0:
        case 1:
            play_menu_sfx(1);
            state->cardSlotIndex = choice;
            next = 3;
            break;
        }
        break;
    case 2:
        break;
    }
    return next;
}

/* Inspects the chosen memory-card slot for save/replay presence and free block
 * capacity, branching to format, overwrite, error, or proceed transitions. */
static unsigned int card_menu_check_slot(int phase)
{
    extern const unsigned char g_empty_menu_text[];
    struct CardData { unsigned char pad[670], count; };
    extern struct CardManagerState g_card_manager_state;
    extern unsigned int card_has_save_block(void *, int);
    extern unsigned int GetGameSaveBlockCount(void);
    extern unsigned int card_has_replay_file(void *, int);
    extern void apply_single_screen_transition(void);
    auto int choice(ScreenTransitionState *);
    __inline__ int choice(ScreenTransitionState *state)
    {
        return *(short *)((char *)state->cardSlotStatusTable + (state->cardSlotIndex << 1));
    }
    unsigned int next = -1;
    ScreenTransitionState *state = g_screen_transition_state;

    switch (phase) {
    case 0:
        state->messageLine1 = (unsigned int)g_global_text_table.checking_slot;
        state->cursor.field_0x18 = 0;
        state->messageLine2 = (unsigned int)g_empty_menu_text;
        apply_paired_screen_transition();
    case 1:
        switch (state->mode) {
        case 4:
            switch (choice(state)) {
            case 1:
                break;
            case 2:
                next = 4;
                break;
            case 3:
                next = 5;
                break;
            case 4:
                state->singleMessage = (unsigned int)g_global_text_table.failed_to_read_memory_card;
                apply_single_screen_transition();
                next = 1;
                break;
            case 0:
                if (card_has_save_block(state->work_ptr, state->cardSlotIndex))
                    next = 29;
                else if (((struct CardData *)((unsigned char *)&g_card_manager_state + state->cardSlotIndex * 612))->count < (int)((unsigned int (*)(void *))GetGameSaveBlockCount)(state->work_ptr))
                    next = 9;
                else
                    next = 32;
                break;
            }
            break;
        case 5:
            switch (choice(state)) {
            case 1:
                break;
            case 2:
                next = 4;
                break;
            case 4:
                state->singleMessage = (unsigned int)g_global_text_table.failed_to_read_memory_card;
                apply_single_screen_transition();
                next = 1;
                break;
            case 0:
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
        case 0:
            switch (choice(state)) {
            case 1:
                break;
            case 2:
                next = 4;
                break;
            case 3:
                next = 5;
                break;
            case 4:
                state->singleMessage = (unsigned int)g_global_text_table.failed_to_read_memory_card;
                apply_single_screen_transition();
                next = 1;
                break;
            case 0:
                if (!card_has_replay_file(&state->pad_0x856[0xe2], state->cardSlotIndex))
                    next = 8;
                else
                    next = 7;
                break;
            }
            break;
        case 1:
        case 3:
            switch (choice(state)) {
            case 1:
                break;
            case 2:
                next = 4;
                break;
            case 4:
                state->singleMessage = (unsigned int)g_global_text_table.failed_to_read_memory_card;
                apply_single_screen_transition();
                next = 1;
                break;
            case 0:
                if (!card_has_replay_file(&state->pad_0x856[0xe2], state->cardSlotIndex))
                    next = 17;
                else
                    next = 7;
                break;
            default:
                next = 17;
                break;
            }
            break;
        case 2:
            switch (choice(state)) {
            case 1:
                break;
            case 2:
                next = 4;
                break;
            case 4:
                state->singleMessage = (unsigned int)g_global_text_table.failed_to_read_memory_card;
                apply_single_screen_transition();
                next = 1;
                break;
            case 0:
                if (!card_has_replay_file(&state->pad_0x856[0xe2], state->cardSlotIndex))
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
    case 2:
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
    case 0:
        slot_menu_open(state->slots[2].data);
        state->messageLine1 = (unsigned int)g_global_text_table.no_memory_card_detected;
        state->messageLine2 = (unsigned int)g_empty_menu_text;
        apply_paired_screen_transition();
        break;
    case 1:
        offset = state->cardSlotIndex * 2;
        entry = state->cardSlotStatusTable;
        entry += offset;
        if (*(short *)entry != 2) {
            slot_menu_begin_close((struct SlotSet *)state->slots[2].data);
            next = 3;
        } else {
            switch (choice) {
            case 1:
            case -1:
                next = 39;
                break;
            case 0:
                play_menu_sfx(1);
                next = 2;
                break;
            }
        }
        break;
    case 2:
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
    case 0:
        slot = state->slots[3].data;
        slot_menu_open(slot);
        slot[0x7d] = 1;
        state->messageLine1 = (unsigned int)g_global_text_table.memory_card_is_not_formatted;
        state->messageLine2 = (unsigned int)g_global_text_table.do_you_want_to_format;
        apply_paired_screen_transition();
        break;
    case 1:
        table = (short *)state->cardSlotStatusTable;
        table += state->cardSlotIndex;
        if (*table != 3) {
            slot_menu_begin_close((struct SlotSet *)state->slots[3].data);
            next = 3;
        } else {
            switch (choice) {
            case 1:
            case -1:
                play_menu_sfx(1);
                next = 2;
                break;
            case 0:
                play_menu_sfx(1);
                next = 6;
                break;
            }
        }
        break;
    case 2:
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
    case 0:
        card_begin_format(state->cardSlotIndex);
        state->messageLine1 = (unsigned int)g_global_text_table.formatting;
        state->messageLine2 = (unsigned int)g_global_text_table.please_do_not_remove_memory_card;
        apply_paired_screen_transition();
        break;
    case 1:
        switch (card_poll_operation_status()) {
        case 1:
            break;
        case 0:
            result = 3;
            if (state->mode == 4)
                result = 31;
            break;
        default:
            state->singleMessage = (unsigned int)g_global_text_table.formatting_failed;
            apply_single_screen_transition();
            result = 1;
        }
        break;
    case 2:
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
    case 0:
        play_menu_sfx(0);
        slot = state->slots[0].data;
        slot_menu_open(slot);
        slot[0x7d] = 0;
        switch (state->mode) {
        case 0:
        case 4:
            message = (unsigned int)g_global_text_table.not_enough_empty_blocks;
            break;
        case 1:
        case 2:
        case 3:
            message = (unsigned int)g_global_text_table.no_replay_files_found;
            break;
        default:
            goto done;
        }
        state->messageLine1 = message;
        state->messageLine2 = (unsigned int)g_empty_menu_text;
        apply_paired_screen_transition();
        break;
    case 1:
        offset = state->cardSlotIndex * 2;
        entry = state->cardSlotStatusTable;
        entry += offset;
        status = *(short *)entry;
        switch (state->mode) {
        case 0:
        case 4:
            if (status != 0) {
                slot_menu_begin_close((struct SlotSet *)state->slots[0].data);
                next = 3;
                goto done;
            }
            break;
        case 1:
        case 2:
        case 3:
            if (status != 0 && status != 3) {
                slot_menu_begin_close((struct SlotSet *)state->slots[0].data);
                next = 3;
                goto done;
            }
            break;
        }
        switch (choice) {
        case 1:
        case -1:
            next = 39;
            break;
        case 0:
            play_menu_sfx(1);
            next = 2;
            break;
        }
        break;
    case 2:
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
    case 0:
        play_menu_sfx(0);
        slot = state->slots[0].data;
        slot_menu_open(slot);
        slot[0x7d] = 0;
        break;
    case 1: {
        short *entry = (short *)state->cardSlotStatusTable;
        entry += state->cardSlotIndex;
        if (*entry) {
            slot_menu_begin_close((struct SlotSet *)state->slots[0].data);
            next = 3;
        } else {
            switch (choice) {
            case 1:
            case -1:
                next = 39;
                break;
            case 0:
                play_menu_sfx(1);
                next = 2;
                break;
            }
        }
        break;
    }
    case 2:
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
    case 0:
        play_menu_sfx(0);
        slot = state->slots[0].data;
        slot_menu_open(slot);
        slot[0x7d] = 0;
        state->messageLine1 = (unsigned int)g_global_text_table.no_game_file_found;
        state->messageLine2 = (unsigned int)g_empty_menu_text;
        apply_paired_screen_transition();
        break;
    case 1: {
        short *entry = (short *)state->cardSlotStatusTable;
        entry += state->cardSlotIndex;
        if (*entry == 2 || *entry == 4) {
            slot_menu_begin_close((struct SlotSet *)state->slots[0].data);
            next = 3;
        } else {
            switch (choice) {
            case 1:
            case -1:
                next = 39;
                break;
            case 0:
                play_menu_sfx(1);
                next = 2;
                break;
            }
        }
        break;
    }
    case 2:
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
    unsigned int field_0x4, field_0x8;
    struct TransitionTriple *first, *second;
    Vec3 *third;
    short field_0x18;
};
extern struct TransitionTriple g_screen_transition_first_triple, g_screen_transition_second_triple;

static const char s_defaultReplayEntryName[8] = "No Name";

struct ReplayCardEntryMetadata {
    unsigned char pad_00[64];
    unsigned char field_40;
    unsigned char field_41;
    unsigned char field_42;
    unsigned char pad_43;
    unsigned int field_44;
    unsigned int field_48;
};

struct RaceReplayMetadataSource {
    unsigned char pad_00[9];
    unsigned char field_09;
    unsigned char field_0a;
    unsigned char pad_0b[53];
    unsigned int field_40;
    unsigned char pad_44[24];
    unsigned int field_5c;
    unsigned char pad_60[140];
    unsigned char field_ec;
};

/* Packs a race replay and initializes its card entry with the default name, race metadata and display text. */
void prepare_race_replay_card_entry(void)
{
    unsigned char *base = (unsigned char *)g_screen_transition_state;
    unsigned char *state = g_race_block_base;
    struct RaceReplayMetadataSource *hdr = (struct RaceReplayMetadataSource *)(state + 0xbf7c);
    struct ReplayCardEntryMetadata *dst = (struct ReplayCardEntryMetadata *)(base + 0x1ec4);

    *(unsigned int *)(base + 0xa6a4) = pack_race_replay((unsigned int)(base + 0x26a4));
    CopyCardEntryName((char *)dst, s_defaultReplayEntryName);
    dst->field_40 = hdr->field_09;
    dst->field_41 = hdr->field_0a;
    dst->field_42 = 0;
    dst->field_44 = hdr->field_40;
    dst->field_48 = hdr->field_5c;
    SetReplayEntryDisplayText(dst, (const char *)&hdr->field_ec);
}

/* Packs a single-car replay and marks its card entry as single-car while copying the race metadata and display text. */
void prepare_single_car_replay_card_entry(void)
{
    unsigned char *base = (unsigned char *)g_screen_transition_state;
    unsigned char *state = g_race_block_base;
    struct RaceReplayMetadataSource *hdr = (struct RaceReplayMetadataSource *)(state + 0xbf7c);
    struct ReplayCardEntryMetadata *dst = (struct ReplayCardEntryMetadata *)(base + 0x1ec4);

    *(unsigned int *)(base + 0xa6a4) = pack_single_car_replay((unsigned int)(base + 0x26a4));
    CopyCardEntryName((char *)dst, s_defaultReplayEntryName);
    dst->field_40 = hdr->field_09;
    dst->field_41 = hdr->field_0a;
    dst->field_42 = 1;
    dst->field_44 = hdr->field_40;
    dst->field_48 = hdr->field_5c;
    SetReplayEntryDisplayText(dst, (const char *)&hdr->field_ec);
}

/* Initializes the card dialogs, replay list, slider, transfer meter template and choice list text buffer. */
void card_menu_init_controls(void)
{
    struct SlotSet { unsigned int words[14]; };
    struct List { short pad[15], field_1e, size, pad22; unsigned char *buffer; };
    extern const unsigned char g_empty_menu_text[];
    extern struct McDialogDesc g_mc_retry_or_change_slot_dialog, g_mc_error_change_slot_or_exit_dialog, g_mc_success_change_slot_or_exit_dialog, g_mc_confirm_overwrite_dialog, g_mc_confirm_save_dialog, g_mc_confirm_load_dialog, g_mc_confirm_cancel_dialog;
    extern void slot_menu_init(void *, void *, int);
    extern void resetMenuSlider(void *);
    extern int replay_menu_row_callback(int, void *, int);
    extern void initMenuList(void *, int (*)(int, void *, int), int);
    extern void initMenuChoiceList(void *, void *);
    ScreenTransitionState *state = g_screen_transition_state;
    struct List *list;

    *(struct CursorData *)&state->cursor = g_menu_cursor_data;
    state->cursor.field_0x18 = -1;
    slot_menu_init(&state->slots[0], &g_mc_dialog_desc_0, 0);
    slot_menu_init(&state->slots[1], &g_mc_dialog_desc_1, 0);
    slot_menu_init(&state->slots[2], &g_mc_dialog_desc_2, 0);
    slot_menu_init(&state->slots[3], &g_mc_dialog_desc_3, 0);
    resetMenuSlider(&g_menu_grid_box);
    initMenuList(g_mc_menu_list, replay_menu_row_callback, 0);
    slot_menu_init(&state->slots[4], &g_mc_retry_or_change_slot_dialog, 0);
    slot_menu_init(&state->slots[5], &g_mc_error_change_slot_or_exit_dialog, 0);
    slot_menu_init(&state->slots[6], &g_mc_success_change_slot_or_exit_dialog, 0);
    *(struct SlotSet *)&state->pad_0x856[2] = *(struct SlotSet *)g_mc_slot_set_template;
    slot_menu_init(&state->slots[7], &g_mc_confirm_overwrite_dialog, 0);
    slot_menu_init(&state->slots[8], &g_mc_confirm_save_dialog, 0);
    slot_menu_init(&state->slots[9], &g_mc_confirm_load_dialog, 0);
    slot_menu_init(&state->slots[10], &g_mc_confirm_cancel_dialog, 0);
    list = (struct List *)state->list;
    g_mc_choice_list_config.f8 = state->textStyle;
    initMenuChoiceList(list, &g_mc_choice_list_config);
    list->buffer = state->choiceListBuffer;
    list->field_1e = 31;
    list->size = 256;
    state->choiceListBuffer[0] = 0;
    state->messageLine2 = state->messageLine1 = (unsigned int)g_empty_menu_text;
    apply_paired_screen_transition();
}

/* Binds the card menu state, slot status table and drawing styles, then returns the first byte after the state workspace. */
void *card_menu_bind_transition_state(struct TransitionSetup *setup)
{
    ScreenTransitionState *state = setup->state;
    g_screen_transition_first_triple = *setup->first;
    g_screen_transition_second_triple = *setup->second;
    g_screen_transition_third_vec = *setup->third;
    state->field_0x8 = setup->field_0x4;
    state->cardSlotStatusTable = setup->field_0x8;
    g_screen_transition_state = state;
    state->textStyle = setup->field_0x18;
    return (char *)state + 0xa6ac;
}

void menu_advance_gauge_transition(void *);
int slot_menu_update(void *, unsigned int *);
int updateMenuSlider(short *, unsigned int *);
int handleMenuListInput(short *, unsigned int *);
int handleMenuChoiceListInput(void *, unsigned int *);

/* Updates input and menu controls, then follows immediate state transitions until the handler waits or exits. Returns 0 while active and 1 or 2 on exit. */
int card_menu_update(unsigned int *input)
{
    ScreenTransitionState *state = g_screen_transition_state;
    int result = 0;
    int index;
    unsigned int keys;

    state->field_0x1c = 0;
    state->field_0x14 = 0;
    state->field_0x18 = 0;
    state->replayKeyChordActive = 0;
    if (input) {
        keys = input[0];
        state->field_0x18 = keys;
        state->field_0x14 = input[1];
        state->field_0x1c = input[3];
        switch (state->mode) {
        case 0:
        case 2:
            state->replayKeyChordActive = (keys & 0x1010) == 0x1010;
            break;
        case 1:
        case 3:
        case 4:
        case 5:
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
    case 39:
        {
            ScreenCursor *cursor = &state->cursor;
            if (cursor->field_0x18 >= 0)
                cursor->field_0x18 = ~cursor->field_0x4;
        }
        state->messageLine1 = (unsigned int)g_empty_menu_text;
        state->messageLine2 = (unsigned int)g_empty_menu_text;
        apply_paired_screen_transition();
        card_menu_enter_state(-1);
        result = 1;
        break;
    case 40:
        {
            ScreenCursor *cursor = &state->cursor;
            if (cursor->field_0x18 >= 0)
                cursor->field_0x18 = ~cursor->field_0x4;
        }
        state->messageLine1 = (unsigned int)g_empty_menu_text;
        state->messageLine2 = (unsigned int)g_empty_menu_text;
        apply_paired_screen_transition();
        card_menu_enter_state(-1);
        result = 2;
        break;
    case -1:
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
char *g_transitionGaugeLabelNames[2] = { (void *)&g_global_text_table.memory_card_1, (void *)&g_global_text_table.memory_card_2 };
struct MenuDrawStyle g_mc_list_panel_draw_style = {
    &g_screen_transition_third_vec, 0x18, 1, (Vec3 *)&g_screen_transition_second_triple, 0x10, 1, 0x0050362A, 6, 5,
};

extern unsigned int handle_replay_directory_read(int phase, unsigned int *ot);
extern unsigned int handle_replay_save_and_edit_list(int phase, unsigned long *ot);
extern unsigned int handle_replay_title_entry(int phase, unsigned int draw);
extern int handle_replay_file_creation(int phase);
extern int handle_replay_entry_write(int phase, unsigned int *ot);
extern int handle_replay_directory_write(int phase, unsigned int *ot);
extern unsigned int handle_replay_save_retry_prompt(int phase);
extern int handle_replay_save_complete_prompt(int phase);
extern int handle_race_replay_selection(int phase, unsigned long *ot);
extern unsigned int handle_race_replay_load(int phase, unsigned int *ot);
extern unsigned int handle_single_car_replay_selection(int phase);
extern unsigned int handle_single_car_replay_load(int phase, unsigned int *ot);
extern int handle_start_saving_prompt(int phase);

static unsigned int (*s_cardMenuStateHandlers[38])() = {
    (void *)&mc_menu_handle_initial_delay, (void *)&mc_menu_handle_error_message, (void *)&mc_menu_handle_slot_selection, (void *)&card_menu_check_slot,
    (void *)&card_menu_handle_missing_card, (void *)&card_menu_confirm_format, (void *)&card_menu_format_card, (void *)&handle_replay_directory_read,
    (void *)&handle_replay_block_count_selection, (void *)&card_menu_handle_insufficient_space_or_missing_replays, (void *)&handle_replay_save_and_edit_list, (void *)&handle_replay_title_entry,
    (void *)&handle_replay_file_creation, (void *)&handle_replay_entry_write, (void *)&handle_replay_directory_write, (void *)&handle_replay_save_retry_prompt,
    (void *)&handle_replay_save_complete_prompt, (void *)&card_menu_handle_insufficient_space_or_missing_replays, (void *)&handle_race_replay_selection, (void *)&handle_race_replay_load,
    (void *)&card_menu_handle_retry_or_exit, (void *)&handle_replay_discard_changes_prompt, (void *)&card_menu_handle_insufficient_space_or_missing_replays, (void *)&handle_replay_save_and_edit_list,
    (void *)&card_menu_handle_retry_or_exit, (void *)&handle_replay_entry_write, (void *)&handle_single_car_replay_selection, (void *)&handle_single_car_replay_load,
    (void *)&mc_menu_handle_loading_complete,
    (void *)&mc_menu_handle_overwrite_confirmation,
    (void *)&mc_menu_handle_game_save_write,
    (void *)&mc_menu_handle_game_file_creation,
    (void *)&handle_start_saving_prompt, (void *)&mc_menu_handle_save_failure, (void *)&mc_menu_handle_game_load_confirmation, (void *)&mc_menu_handle_game_save_load,
    (void *)&card_menu_handle_missing_game_file, (void *)&mc_menu_handle_loading_complete,
};

