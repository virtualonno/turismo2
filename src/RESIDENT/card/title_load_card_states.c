#include "save/save_block.h"
#include "gt2_config.h"
#include "gt2_text_layout.h"
#include "gt2_timing.h"
#include "race/race_game_state.h"
#include "menu/screen_transition.h"
#include "title_ui/title_card_prompts.h"
#include "title/title_load_state.h"
#include "title_ui/title_menu_data.h"
#include "title_ui/title_texture.h"
#include "../resident_internal.h"

enum {
    TITLE_LOAD_PHASE_INIT = 0,
    TITLE_LOAD_PHASE_UPDATE = 1,
    TITLE_LOAD_PHASE_DRAW = 2,
    TITLE_LOAD_SELECTION_CANCEL = -1,
    TITLE_LOAD_SELECTION_PRIMARY = 0,
    TITLE_LOAD_SELECTION_SECONDARY = 1,
    TITLE_LOAD_MODE_STANDARD = 0,
    TITLE_LOAD_MODE_REPLAY = 1,
    TITLE_LOAD_MODE_SAVE = 2,
    TITLE_LOAD_CARD_STATUS_EMPTY = 0,
    TITLE_LOAD_CARD_STATUS_READY = 1,
    TITLE_LOAD_CARD_STATUS_MISSING = 2,
    TITLE_LOAD_CARD_STATUS_ERROR = 4
};

int title_load_confirm_block_read(int phase)
{
    TitleLoadState *state = (TitleLoadState *)g_title_load_state_ptr;
    int selection = state->menus[4].selection;
    int next = -1;

    switch (phase) {
    case TITLE_LOAD_PHASE_INIT: {
        TitleMenuBox *menu = &state->menus[4];
        slot_menu_open(menu);
        menu->flag = 1;
        state->header_text = g_arcadeRecordConfirmLoadPromptText;
        state->sub_text = g_title_menu_default_line_text;
        apply_paired_screen_transition();
        break;
    }
    case TITLE_LOAD_PHASE_UPDATE: {
        short *slot_status = state->status;
        slot_status += state->slot;
        if (*slot_status != 0) {
            slot_menu_begin_close(&state->menus[4]);
            next = 3;
        } else {
            switch (selection) {
            case TITLE_LOAD_SELECTION_CANCEL:
                play_menu_sfx(2);
                next = 2;
                break;
            case TITLE_LOAD_SELECTION_PRIMARY:
                play_menu_sfx(1);
                next = 7;
                break;
            case TITLE_LOAD_SELECTION_SECONDARY:
                play_menu_sfx(1);
                next = 2;
                break;
            }
        }
        break;
    }
    case TITLE_LOAD_PHASE_DRAW:
        break;
    }
    return next;
}

int title_load_read_block(int phase, int ot)
{
    TitleLoadState *state = (TitleLoadState *)g_title_load_state_ptr;
    int next = -1;
    void *block_buffer;
    TitleProgressMeter *meter;
    short *best;
    switch (phase) {
    case TITLE_LOAD_PHASE_INIT:
        block_buffer = state->block;
        if (card_start_block_read(block_buffer, state->slot, block_buffer)) {
            state->error_text = &g_titleCardOperationSecondaryText + 379;
            apply_single_screen_transition();
            next = 1;
            break;
        }
        meter = &state->meter;
        meter->total = GetCardTransferTotal(state->block);
        meter->color_mode = 0x90500c;
        menu_reset_meter_slots((struct ResidentSlots *)meter);
        state->header_text = (unsigned char *)(&g_titleCardOperationSecondaryText + 337);
        state->sub_text = &g_titleCardOperationSecondaryText;
        apply_paired_screen_transition();
        break;
    case TITLE_LOAD_PHASE_UPDATE:
        switch (card_poll_operation_status()) {
        case 1:
            level_meter_update(&state->meter, g_cardTransferProgress);
            break;
        case 0:
            state->meter.state = -1;
            block_buffer = state->block;
            if (card_validate_read_block(block_buffer, block_buffer)) {
                block_buffer = state->block;
                best = (short *)card_get_saved_best_records(block_buffer, block_buffer);
                switch (state->mode) {
                case TITLE_LOAD_MODE_REPLAY: next = 8; break;
                case TITLE_LOAD_MODE_STANDARD: next = *best > TITLE_LOAD_MODE_STANDARD ? 8 : 9; break;
                }
                break;
            }
            state->error_text = &g_titleCardOperationSecondaryText + GT2_CARD_ERROR_TEXT_OFFSET;
            apply_single_screen_transition();
            next = 1;
            break;
        default:
            state->meter.state = -1;
            state->error_text = &g_titleCardOperationSecondaryText + 379;
            apply_single_screen_transition();
            next = 1;
            break;
        }
        break;
    case TITLE_LOAD_PHASE_DRAW:
        level_meter_draw(&state->meter, (void *)ot);
        break;
    }
    return next;
}

int title_load_mode_prompt(int phase)
{
    TitleLoadState *state = (TitleLoadState *)g_title_load_state_ptr;
    int selection = state->menus[3].selection;
    int next = -1;

    switch (phase) {
    case TITLE_LOAD_PHASE_INIT: {
        TitleMenuBox *menu = &state->menus[3];
        unsigned char *prompt_text;
        slot_menu_open(menu);
        menu->flag = 1;
        switch (state->mode) {
        case TITLE_LOAD_MODE_REPLAY:
            prompt_text = g_titleLoadReplayPromptText;
            break;
        case TITLE_LOAD_MODE_SAVE:
            prompt_text = g_titleLoadGT1PromptText;
            break;
        default:
            return next;
        }
        state->header_text = prompt_text;
        state->sub_text = g_title_menu_default_line_text;
        apply_paired_screen_transition();
        break;
    }
    case TITLE_LOAD_PHASE_UPDATE:
        switch (selection) {
        case TITLE_LOAD_SELECTION_CANCEL:
        case TITLE_LOAD_SELECTION_SECONDARY:
            next = 13;
            break;
        case TITLE_LOAD_SELECTION_PRIMARY:
            play_menu_sfx(1);
            next = 2;
            break;
        }
        break;
    case TITLE_LOAD_PHASE_DRAW:
        break;
    }
    return next;
}

int title_load_continue_prompt(int phase)
{
    TitleLoadState *state = (TitleLoadState *)g_title_load_state_ptr;
    int selection = state->menus[5].selection;
    int next = -1;

    switch (phase) {
    case TITLE_LOAD_PHASE_INIT: {
        TitleMenuBox *menu;
        play_menu_sfx(0);
        menu = &state->menus[5];
        slot_menu_open(menu);
        menu->flag = 1;
        state->header_text = g_titleLoadContinuePromptText;
        state->sub_text = g_title_menu_default_line_text;
        apply_paired_screen_transition();
        break;
    }
    case TITLE_LOAD_PHASE_UPDATE:
        switch (selection) {
        case TITLE_LOAD_SELECTION_CANCEL:
        case TITLE_LOAD_SELECTION_SECONDARY:
            next = 13;
            break;
        case TITLE_LOAD_SELECTION_PRIMARY:
            play_menu_sfx(1);
            next = 2;
            break;
        }
        break;
    case TITLE_LOAD_PHASE_DRAW:
        break;
    }
    return next;
}

static unsigned int title_save_compute_checksum(unsigned char *data, unsigned int size)
{
    unsigned int sum = 0xaaaa;
    unsigned int crc = 0x3770;
    unsigned int byte_index;

    for (byte_index = 0; byte_index < size; byte_index++) {
        unsigned int data_byte = data[byte_index];
        unsigned int bit_index;

        sum += data_byte;
        sum ^= data_byte << 8;
        for (bit_index = 0; bit_index < 8; bit_index++) {
            crc <<= 1;
            if (crc & 0x10000) {
                crc ^= 0x11021;
            }
            crc |= (data_byte >> 7) & 1;
            data_byte <<= 1;
        }
    }
    return (crc & 0xffff) | (sum << 16);
}

static int title_save_verify_checksum(TitleSaveBuffer *save)
{
    return save->checksum == title_save_compute_checksum(save->data, sizeof(save->data));
}

int title_load_confirm_save_read(int phase)
{
    TitleLoadState *state = (TitleLoadState *)g_title_load_state_ptr;
    int selection = state->menus[4].selection;
    int next = -1;

    switch (phase) {
    case TITLE_LOAD_PHASE_INIT: {
        TitleMenuBox *menu = &state->menus[4];
        slot_menu_open(menu);
        menu->flag = 1;
        state->header_text = g_arcadeRecordConfirmLoadPromptText;
        state->sub_text = g_title_menu_default_line_text;
        apply_paired_screen_transition();
        break;
    }
    case TITLE_LOAD_PHASE_UPDATE: {
        short *slot_status = state->status;
        slot_status += state->slot;
        if (*slot_status != 0) {
            slot_menu_begin_close(&state->menus[4]);
            next = 3;
        } else {
            switch (selection) {
            case TITLE_LOAD_SELECTION_CANCEL:
                play_menu_sfx(2);
                next = 2;
                break;
            case TITLE_LOAD_SELECTION_PRIMARY:
                play_menu_sfx(1);
                next = 11;
                break;
            case TITLE_LOAD_SELECTION_SECONDARY:
                play_menu_sfx(1);
                next = 2;
                break;
            }
        }
        break;
    }
    case TITLE_LOAD_PHASE_DRAW:
        break;
    }
    return next;
}

int title_load_read_save(int phase, int ot)
{
    TitleLoadState *state = (TitleLoadState *)g_title_load_state_ptr;
    int next = -1;

    switch (phase) {
    case TITLE_LOAD_PHASE_INIT:
        if (card_begin_file_transfer(6, state->slot, g_title_gt1_save_filename, state->header, 0, 0xa000, 0)) {
            state->error_text = (char *)g_arcadeRecordCardReadErrorText;
            apply_single_screen_transition();
            next = 1;
        } else {
            TitleProgressMeter *meter = &state->meter;
            meter->total = 0xa000;
            meter->color_mode = 0x90500c;
            menu_reset_meter_slots((struct ResidentSlots *)meter);
            state->header_text = (unsigned char *)(&g_titleCardOperationSecondaryText + 337);
            state->sub_text = &g_titleCardOperationSecondaryText;
            apply_paired_screen_transition();
        }
        break;
    case TITLE_LOAD_PHASE_UPDATE:
        switch (card_poll_operation_status()) {
        case 1:
            level_meter_update(&state->meter, g_cardTransferProgress);
            break;
        case 0:
            state->meter.state = -1;
            if (title_save_verify_checksum(&state->save)) {
                next = 8;
            } else {
                state->error_text = (char *)g_titleLoadGT1ChecksumErrorText;
                apply_single_screen_transition();
                next = 1;
            }
            break;
        default:
            state->meter.state = -1;
            state->error_text = (char *)g_arcadeRecordCardReadErrorText;
            apply_single_screen_transition();
            next = 1;
            break;
        }
        break;
    case TITLE_LOAD_PHASE_DRAW:
        level_meter_draw(&state->meter, (void *)ot);
        break;
    }
    return next;
}

int title_load_delay_before_slot_selection(int phase)
{
    TitleLoadState *state = (TitleLoadState *)g_title_load_state_ptr;
    int next = -1;

    switch (phase) {
    case TITLE_LOAD_PHASE_INIT:
        state->timer = GT2_MENU_DELAY_FRAMES;
        break;
    case TITLE_LOAD_PHASE_UPDATE:
        if (--state->timer < 0)
            next = 2;
        break;
    case TITLE_LOAD_PHASE_DRAW:
        break;
    }
    return next;
}

int title_load_error_prompt(int phase, unsigned int *draw)
{
    TitleLoadState *state = (TitleLoadState *)g_title_load_state_ptr;
    int selection = state->menus[0].selection;
    int next = -1;

    switch (phase) {
    case TITLE_LOAD_PHASE_INIT: {
        TitleMenuBox *menu;
        play_menu_sfx(0);
        menu = &state->menus[0];
        slot_menu_open(menu);
        menu->flag = 0;
        state->header_text = (unsigned char *)g_title_menu_default_line_text;
        state->sub_text = g_title_menu_default_line_text;
        apply_paired_screen_transition();
        break;
    }
    case TITLE_LOAD_PHASE_UPDATE:
        switch (selection) {
        case TITLE_LOAD_SELECTION_CANCEL:
        case TITLE_LOAD_SELECTION_SECONDARY:
            next = 13;
            break;
        case TITLE_LOAD_SELECTION_PRIMARY:
            play_menu_sfx(1);
            next = 2;
            break;
        }
        break;
    case TITLE_LOAD_PHASE_DRAW: {
        struct Label { int data[4]; unsigned int *draw, color; unsigned char title_label_reserved[4]; char mode; } text;
        struct Label *label;
        initKeyText(&text, state->font_id);
        applyFontStyle(&text, &g_title_menu_record_b);
        label = &text;
        label->mode = 1;
        label->draw = draw;
        label->color = 0x6f6f6f;
        if (!g_game_state.language_id)
            title_draw_texture_glyph_text(draw, (const unsigned char *)state->error_text, 176, 234, 1, 0x747474);
        else
            drawSpacedTextCentered(label, state->error_text, 176, 250, 1);
        break;
    }
    }
    return next;
}

int title_load_select_card_slot(int phase)
{
    TitleLoadState *state = (TitleLoadState *)g_title_load_state_ptr;
    int selection = state->menus[1].selection;
    int next = -1;

    switch (phase) {
    case TITLE_LOAD_PHASE_INIT: {
        TitleLoadToggle *toggle = &state->toggle;
        if (toggle->mask >= 0)
            toggle->mask = ~toggle->cur;
        slot_menu_open(&state->menus[1]);
        switch (state->mode) {
        case TITLE_LOAD_MODE_STANDARD:
            state->header_text = g_titleLoadStandardCardSlotHeaderText;
            state->sub_text = g_arcadeRecordSelectCardPortPromptText;
            break;
        case TITLE_LOAD_MODE_REPLAY:
            state->header_text = g_titleLoadReplayCardSlotHeaderText;
            state->sub_text = g_arcadeRecordSelectCardPortPromptText;
            break;
        case TITLE_LOAD_MODE_SAVE:
            state->header_text = g_titleLoadGT1CardSlotHeaderText;
            state->sub_text = g_arcadeRecordSelectCardPortPromptText;
            break;
        default:
            state->header_text = g_arcadeRecordSelectCardPortPromptText;
            state->sub_text = g_title_menu_default_line_text;
            break;
        }
        apply_paired_screen_transition();
        break;
    }
    case TITLE_LOAD_PHASE_UPDATE:
        switch (selection) {
        case TITLE_LOAD_SELECTION_CANCEL:
            next = 13;
            break;
        case TITLE_LOAD_SELECTION_PRIMARY:
        case TITLE_LOAD_SELECTION_SECONDARY:
            play_menu_sfx(1);
            state->slot = selection;
            next = 3;
            break;
        }
        break;
    case TITLE_LOAD_PHASE_DRAW:
        break;
    }
    return next;
}

static int title_load_find_save_file(void)
{
    return card_find_dir_entry(((TitleLoadState *)g_title_load_state_ptr)->slot, g_title_gt1_save_filename);
}

int title_load_check_card_and_save(int phase)
{
    TitleLoadState *state = (TitleLoadState *)g_title_load_state_ptr;
    int next = -1;

    switch (phase) {
    case TITLE_LOAD_PHASE_INIT:
        state->header_text = g_arcadeRecordCheckingCardPromptText;
        state->toggle.mask = 0;
        state->sub_text = g_title_menu_default_line_text;
        apply_paired_screen_transition();
    case TITLE_LOAD_PHASE_UPDATE: {
        int selected_slot = state->slot;
        short *slot_status = state->status;
        slot_status += selected_slot;
        switch (*slot_status) {
        case TITLE_LOAD_CARD_STATUS_READY:
            break;
        case TITLE_LOAD_CARD_STATUS_MISSING:
            next = 4;
            break;
        case TITLE_LOAD_CARD_STATUS_ERROR:
            state->error_text = (char *)g_arcadeRecordCardStatusErrorText;
            apply_single_screen_transition();
            next = 1;
            break;
        case TITLE_LOAD_CARD_STATUS_EMPTY:
            switch (state->mode) {
            case TITLE_LOAD_MODE_STANDARD:
            case TITLE_LOAD_MODE_REPLAY:
                next = 6;
                if (card_has_save_block((unsigned int)state->block, selected_slot) == 0)
                    next = 5;
                break;
            case TITLE_LOAD_MODE_SAVE:
                next = 10;
                if (title_load_find_save_file() == 0)
                    next = 5;
                break;
            }
            break;
        default:
            next = 5;
            break;
        }
        break;
    }
    case TITLE_LOAD_PHASE_DRAW:
        break;
    }
    return next;
}

int title_load_card_status_retry_prompt(int phase)
{
    TitleLoadState *state = (TitleLoadState *)g_title_load_state_ptr;
    int selection = state->menus[2].selection;
    int next = -1;

    switch (phase) {
    case TITLE_LOAD_PHASE_INIT:
        slot_menu_open(&state->menus[2]);
        state->header_text = g_arcadeRecordUnavailableCardPromptText;
        state->sub_text = g_title_menu_default_line_text;
        apply_paired_screen_transition();
        break;
    case TITLE_LOAD_PHASE_UPDATE: {
        short *slot_status = state->status;
        slot_status += state->slot;
        if (*slot_status != 2) {
            slot_menu_begin_close(&state->menus[2]);
            next = 3;
        } else {
            switch (selection) {
            case TITLE_LOAD_SELECTION_CANCEL:
            case TITLE_LOAD_SELECTION_SECONDARY:
                next = 13;
                break;
            case TITLE_LOAD_SELECTION_PRIMARY:
                play_menu_sfx(1);
                next = 2;
                break;
            }
        }
        break;
    }
    case TITLE_LOAD_PHASE_DRAW:
        break;
    }
    return next;
}

int title_load_save_not_found_prompt(int phase)
{
    TitleLoadState *state = (TitleLoadState *)g_title_load_state_ptr;
    int selection = state->menus[0].selection;
    int next = -1;
    switch (phase) {
    case TITLE_LOAD_PHASE_INIT: {
        TitleMenuBox *menu;
        play_menu_sfx(0);
        menu = &state->menus[0];
        slot_menu_open(menu);
        menu->flag = 0;
        state->header_text = state->mode == TITLE_LOAD_MODE_SAVE ? g_titleLoadGT1MissingSavePromptText : g_arcadeRecordMissingSavePromptText;
        state->sub_text = g_title_menu_default_line_text;
        apply_paired_screen_transition();
        break;
    }
    case TITLE_LOAD_PHASE_UPDATE: {
        short *slot_status = state->status;
        slot_status += state->slot;
        if (*slot_status == 2 || *slot_status == 4) {
            slot_menu_begin_close(&state->menus[0]);
            next = 3;
        } else {
            switch (selection) {
            case TITLE_LOAD_SELECTION_CANCEL:
            case TITLE_LOAD_SELECTION_SECONDARY:
                next = 13;
                break;
            case TITLE_LOAD_SELECTION_PRIMARY:
                play_menu_sfx(1);
                next = 2;
                break;
            }
        }
        break;
    }
    case TITLE_LOAD_PHASE_DRAW:
        break;
    }
    return next;
}
