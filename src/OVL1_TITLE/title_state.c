#include "race_game_state.h"
#include "gt2_config.h"
#include "gt2_text_layout.h"
#include "title_text_draw.h"
#include "title_state.h"
#include "title_vec.h"
#include "title_fade.h"

extern char g_titleCardOperationSecondaryText;
extern char g_titleCardFormatProgressText, g_titleCardFormatErrorText;
int card_poll_operation_status(void);
int card_begin_format(int port);
int title_replay_format_card(int phase, int unused_ot)
{
    int result = -1;
    TitleState *state = g_title_state;
    int status;
    switch (phase) {
    case 0:
        if (card_begin_format(1)) {
            result = 1;
        } else {
            state->message_line1 = &g_titleCardFormatProgressText;
            state->message_line2 = &g_titleCardOperationSecondaryText;
            title_prepare_message_pair_glyphs();
        }
        break;
    case 1:
        status = card_poll_operation_status();
        switch (status) {
        case 1:
            break;
        case 0:
            result = 5;
            break;
        default:
            state->error_text = &g_titleCardFormatErrorText;
            title_prepare_error_glyphs();
            result = 1;
        }
        break;
    case 2:
        break;
    }
    return result;
}

extern struct TitleFade g_title_menu_slider;
extern unsigned char g_titleReplayAvailableBlockCount;
extern char g_titleReplayBlockCountPrompt;
void InitializeReplayDirectory(void *arg1, int arg2);
int title_select_replay_file_block_count(int phase, int unused_ot)
{
    TitleState *state = g_title_state;
    int selection = state->selection_list;
    int next = -1;
    int count;
    switch (phase) {
    case 0:
        count = g_titleReplayAvailableBlockCount;
        if (count < 3) {
            next = 6;
            break;
        }
        g_title_menu_slider.minimum_value = 3;
        g_title_menu_slider.maximum_value = count;
        g_title_menu_slider.current_value = 3;
        g_title_menu_slider.field_1c = 0;
        state->message_line1 = &g_titleReplayBlockCountPrompt;
        state->message_line2 = &g_title_empty_message;
        title_prepare_message_pair_glyphs();
        state->toggle_a.mask = 0;
        state->toggle_b.mask = 0;
        break;
    case 1:
        if (state->status[1]) {
            g_title_menu_slider.field_1c = -1;
            next = 2;
            break;
        }
        switch (selection) {
        case -3:
        case -2:
            break;
        case -1:
            g_title_menu_slider.field_1c = -1;
            next = 22;
            break;
        default:
            g_title_menu_slider.field_1c = -1;
            InitializeReplayDirectory(state->card_slot_a, selection);
            next = 7;
        }
        break;
    case 2:
        break;
    }
    return next;
}

extern char g_titleReplayMenu0PromptText;
void play_menu_sfx(int index);
void slot_menu_open(void *arg);
void slot_menu_begin_close(void *);
int title_replay_handle_insufficient_space(int phase, int unused_ot)
{
    TitleState *state = g_title_state;
    int selection = state->selection0;
    int next = -1;
    switch (phase) {
    case 0: {
        unsigned char *menu = state->menu0;
        play_menu_sfx(0);
        slot_menu_open(menu);
        menu[125] = 0;
        state->message_line1 = &g_titleReplayMenu0PromptText;
        state->message_line2 = &g_title_empty_message;
        title_prepare_message_pair_glyphs();
        break;
    }
    case 1:
        if (state->status[1]) {
            slot_menu_begin_close(state->menu0);
            next = 2;
            break;
        }
        switch (selection) {
        case -1:
        case 1:
            next = 22;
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
    return next;
}

extern char g_titleReplayFileCreationProgressText, g_titleReplayFileCreationErrorText;
int card_start_replay_file_creation(void *, int);
int title_create_replay_file(int phase, int unused_ot)
{
    int result = -1;
    TitleState *state = g_title_state;
    int status;
    switch (phase) {
    case 0:
        if (card_start_replay_file_creation(state->card_slot_a, 1))
            result = 1;
        state->message_line1 = &g_titleReplayFileCreationProgressText;
        state->message_line2 = &g_titleCardOperationSecondaryText;
        title_prepare_message_pair_glyphs();
        break;
    case 1:
        status = card_poll_operation_status();
        switch (status) {
        case 1:
            break;
        case 0:
            result = 8;
            break;
        default:
            state->error_text = &g_titleReplayFileCreationErrorText;
            title_prepare_error_glyphs();
            result = 1;
        }
        break;
    case 2:
        break;
    }
    return result;
}

struct ResidentSlots;
void menu_reset_meter_slots(struct ResidentSlots *);
void level_meter_update(struct ResidentSlots *, int);
void level_meter_draw(struct ResidentSlots *, int);
void UpdateReplayDirectoryChecksum(void *);
int card_start_replay_directory_write(unsigned char *directory_buffer, int port);
extern char g_titleReplayWriteErrorText[];
extern int g_cardTransferProgress;
extern char g_titleReplayWriteProgressText;
int title_write_initial_replay_directory(int phase, int arg)
{
    int result = -1;
    TitleState *state = g_title_state;
    int status;
    switch (phase) {
    case 0: {
        unsigned char *slot = state->card_slot_a;
        UpdateReplayDirectoryChecksum(slot);
        if (card_start_replay_directory_write(slot, 1)) {
            state->error_text = g_titleReplayWriteErrorText;
            title_prepare_error_glyphs();
            result = 1;
        } else {
            TitleProgressMeter *slots = &state->meter;
            slots->total = 5388;
            slots->mode = 0xc5090;
            menu_reset_meter_slots((struct ResidentSlots *)slots);
            state->message_line1 = &g_titleReplayWriteProgressText;
            state->message_line2 = &g_titleCardOperationSecondaryText;
            title_prepare_message_pair_glyphs();
        }
        break;
    }
    case 1:
        status = card_poll_operation_status();
        switch (status) {
        case 1:
            level_meter_update((struct ResidentSlots *)&state->meter, g_cardTransferProgress);
            break;
        case 0:
            state->meter.state = -1;
            result = 2;
            break;
        default:
            state->meter.state = -1;
            state->error_text = g_titleReplayWriteErrorText;
            title_prepare_error_glyphs();
            result = 1;
        }
        break;
    case 2:
        level_meter_draw((struct ResidentSlots *)&state->meter, arg);
        break;
    }
    return result;
}

extern char g_title_card2_status1_message, g_titleReplayDestinationReadErrorText, g_titleReplayDestinationDataErrorText;
int card_start_replay_directory_read(void *, int);
int ValidateReplayDirectory(void *);
int title_copy_read_destination_replay_directory(int phase, int arg)
{
    int result = -1;
    TitleState *state = g_title_state;
    int status;
    unsigned char failed;
    switch (phase) {
    case 0:
        if (card_start_replay_directory_read(state->card_slot_a, 1)) {
            state->error_text = &g_titleReplayDestinationReadErrorText;
            title_prepare_error_glyphs();
            result = 1;
        } else {
            TitleProgressMeter *slots = &state->meter;
            state->toggle_a.mask = 0;
            state->toggle_b.mask = 0;
            slots->total = 5388;
            slots->mode = 0x90500c;
            menu_reset_meter_slots((struct ResidentSlots *)slots);
            state->message_line1 = &g_title_card2_status1_message;
            state->message_line2 = &g_title_empty_message;
            title_prepare_message_pair_glyphs();
            state->card_present = 1;
            failed = title_are_replay_transfer_cards_ready(1) != 1;
            if (failed)
                state->card_present = 0;
        }
        break;
    case 1:
        failed = title_are_replay_transfer_cards_ready(1) != 1;
        if (failed)
            state->card_present = 0;
        status = card_poll_operation_status();
        switch (status) {
        case 1:
            level_meter_update((struct ResidentSlots *)&state->meter, g_cardTransferProgress);
            break;
        case 0:
            state->meter.state = -1;
            failed = ValidateReplayDirectory(state->card_slot_a) != 1;
            if (failed) {
                state->error_text = &g_titleReplayDestinationDataErrorText;
                title_prepare_error_glyphs();
                result = 1;
            } else if (!state->card_present) {
                result = 2;
            } else {
                result = 10;
            }
            break;
        default:
            state->meter.state = -1;
            state->error_text = &g_titleReplayDestinationReadErrorText;
            title_prepare_error_glyphs();
            result = 1;
        }
        break;
    case 2:
        level_meter_draw((struct ResidentSlots *)&state->meter, arg);
        break;
    }
    return result;
}

extern char g_title_card1_status1_message, g_titleReplaySourceReadErrorText, g_titleReplaySourceDataErrorText;
int title_copy_read_source_replay_directory(int phase, int arg)
{
    int result = -1;
    TitleState *state = g_title_state;
    int status;
    unsigned char failed;
    switch (phase) {
    case 0:
        if (!state->card_present) {
            result = 2;
            break;
        }
        if (card_start_replay_directory_read(&state->card_slot_b, 0)) {
            state->error_text = &g_titleReplaySourceReadErrorText;
            title_prepare_error_glyphs();
            result = 1;
            break;
        }
        title_snapshot_save_capacity_and_usage();
        {
            TitleProgressMeter *slots = &state->meter;
            slots->total = 5388;
            slots->mode = 0x90500c;
            menu_reset_meter_slots((struct ResidentSlots *)slots);
        }
        state->message_line1 = &g_title_card1_status1_message;
        state->message_line2 = &g_title_empty_message;
        title_prepare_message_pair_glyphs();
        failed = title_are_replay_transfer_cards_ready(1) != 1;
        if (failed)
            state->card_present = 0;
    case 1:
        failed = title_are_replay_transfer_cards_ready(1) != 1;
        if (failed)
            state->card_present = 0;
        status = card_poll_operation_status();
        switch (status) {
        case 1:
            level_meter_update((struct ResidentSlots *)&state->meter, g_cardTransferProgress);
            break;
        case 0: {
            TitleCardSlot *slot = &state->card_slot_b;
            state->meter.state = -1;
            failed = ValidateReplayDirectory(slot) != 1;
            if (failed) {
                state->error_text = &g_titleReplaySourceDataErrorText;
                title_prepare_error_glyphs();
                result = 1;
            } else {
                state->countdown = 1;
                if (!slot->count)
                    result = 20;
                else
                    result = 11;
                state->selected_slot = 0;
                if (!state->card_present)
                    result = 2;
            }
            break;
        }
        default:
            state->meter.state = -1;
            state->error_text = &g_titleReplaySourceReadErrorText;
            title_prepare_error_glyphs();
            result = 1;
        }
        break;
    case 2:
        title_draw_save_capacity_summary(arg, 0);
        level_meter_draw((struct ResidentSlots *)&state->meter, arg);
        break;
    }
    return result;
}

extern short g_title_save_entry_list[26];
extern char g_titleSaveSelectionActionLabels[], g_titleSaveSelectionStatusLabels[];
extern TitleVec3 g_title_small_font_style;
void startMenuListOpen(short *);
void startMenuListClose(short *);
void initKeyText(TitleLabelText *, int);
void applyFontStyle(TitleVec3 *, TitleVec3 *);
void drawSpacedTextCentered(TitleLabelText *, char *, int, int, int);
static inline void title_set_entry(short *e, int r, int v)
{
    e[0] = r;
    e[1] = v;
}
extern TitleVec3 g_title_large_font_style;
/* Drives the memory-card replay multi-select copy screen across init, pad
 * input, sector-capacity checks, and draw phases for up to 32 replay slots. */
int title_copy_select_replay_entries(int phase, int arg)
{
    TitleState *state = g_title_state;
    int selection = state->selection_slot;
    int count = state->card_slot_b.count;
    int result = -1;
    unsigned char failed;
    switch (phase) {
    case 0: {
        int i;
        int value, selected, r;
        state->message_line1 = &g_title_empty_message;
        state->message_line2 = &g_title_empty_message;
        title_prepare_message_pair_glyphs();
        i = 0;
        g_title_save_entry_list[0] = count + 1;
        selected = state->selected_slot;
        g_title_save_entry_list[3] = selected;
        for (;;) {
            int snapshot;
            char *item;
            char *fields, *last;
            if (i >= count)
                break;
            item = (char *)(i * 6 + (int)state);
            item += 920;
            *(short *)item = 0;
            r = title_can_toggle_save_selection(i, &value);
            fields = (char *)(i * 6 + (int)state);
            fields += 922;
            last = (char *)(i * 6 + (int)state);
            last += 924;
            snapshot = value;
            *(short *)fields = r;
            *(short *)last = snapshot;
            i++;
        }
        {
            char *item = (char *)(i * 6 + (int)state);
            char *fields, *last;
            item += 920;
            *(short *)item = 2;
            r = title_count_selected_saves() > 0;
            fields = (char *)(i * 6 + (int)state);
            fields += 922;
            last = (char *)(i * 6 + (int)state);
            last += 924;
            *(short *)fields = r;
            *(short *)last = 3;
        }
        failed = title_are_replay_transfer_cards_ready(1) != 1;
        if (failed)
            state->card_present = 0;
        break;
    }
    case 1: {
        int pick;
        failed = title_are_replay_transfer_cards_ready(1) != 1;
        if (failed)
            state->card_present = 0;
        if (!state->card_present) {
            startMenuListClose(g_title_save_entry_list);
            result = 2;
            break;
        }
        if (state->countdown > 0) {
            if (!--state->countdown) {
                play_menu_sfx(7);
                startMenuListOpen(g_title_save_entry_list);
            }
        }
        switch (selection) {
        case -1:
            startMenuListClose(g_title_save_entry_list);
            play_menu_sfx(2);
            result = 2;
            break;
        case -2:
            return result;
        case -3:
            play_menu_sfx(5);
            break;
        case -4:
            play_menu_sfx(0);
            break;
        default:
            play_menu_sfx(1);
            pick = -1;
            if (!*(short *)((char *)state + selection * 6 + 920))
                pick = selection;
            if (pick >= 0) {
                play_menu_sfx(1);
                title_toggle_save_selection(selection);
                result = 11;
                state->countdown = 0;
                state->selected_slot = selection;
            } else {
                play_menu_sfx(1);
                startMenuListClose(g_title_save_entry_list);
                result = 12;
            }
        }
        break;
    }
    case 2: {
        char *label;
        int color;
        title_draw_save_capacity_summary(arg, 0);
        title_draw_selected_save_count(arg);
        label = &g_title_empty_message;
        color = 0x646464;
        selection = g_title_save_entry_list[3];
        switch (*(short *)((char *)state + selection * 6 + 924)) {
        case 3:
            label = g_titleSaveSelectionActionLabels + 0x24;
            if (title_count_selected_saves() > 0)
                label = g_titleSaveSelectionActionLabels + 0xf;
            break;
        case 0:
            label = g_titleSaveSelectionActionLabels;
            break;
        case 2:
            label = g_titleSaveSelectionStatusLabels;
            break;
        case 1:
            label = g_titleSaveSelectionStatusLabels + GT2_TITLE_SAVE_STATUS_OFFSET;
            break;
        }
        if (!g_game_state.language_id) {
            title_draw_centered_wtext(arg, label, 176, 424, color);
        } else {
            TitleLabelText text;
            TitleLabelText *p;
#if !GT2_SMALL_SAVE_STATUS_FONT
            applyFontStyle(&text.font, &g_title_large_font_style);
#else
            initKeyText(&text, state->key_text_init_value);
            applyFontStyle(&text.font, &g_title_small_font_style);
#endif
            p = &text;
            p->shadow = 1;
            p->draw = (void *)arg;
            p->color = color;
            p->flags = (p->flags & ~0x600000) | 0x200000;
            drawSpacedTextCentered(p, label, 176, 440, 1);
        }
        break;
    }
    }
    return result;
}

extern char g_titleReplayReadProgressText;
static inline TitleSaveEntry *directory_record(char *dir, int index)
{
    return (TitleSaveEntry *)(dir + (2440 + index * sizeof(TitleSaveEntry)));
}

int title_prepare_replay_copy_plan(int unused_phase, int unused_ot)
{
    TitleState *state = g_title_state;
    int total = 0;
    int sum = 0;
    int count = 0;
    int i = 0;
    char *dir = (char *)&state->card_slot_b;
    state->copy_index = 0;
    for (;;) {
        char flag;
        if (i >= 32)
            break;
        flag = state->save_selection_flags[i];
        if (flag) {
            int size;
            state->copy_src[count] = i;
            state->copy_records[count] = *directory_record(dir, i);
            state->copy_offsets[count] = total;
            state->copy_sizes[count] = directory_record(dir, i)->data_size;
            size = (directory_record(dir, i)->data_size + 127) & -128;
            state->copy_aligned[count] = size;
            total += size;
            count++;
        }
        i++;
    }
    state->copy_count = count;
    state->copy_total = total;
    if (!count)
        return 2;
    for (i = 0; i < count; i++) {
        sum += state->copy_aligned[i];
        state->copy_remaining[i] = total - sum;
    }
    {
        TitleProgressMeter *slots = &state->meter;
        slots->total = total;
        slots->mode = 0x50782c;
        menu_reset_meter_slots((struct ResidentSlots *)slots);
    }
    state->message_line1 = &g_titleReplayReadProgressText;
    state->message_line2 = &g_titleCardOperationSecondaryText;
    title_prepare_message_pair_glyphs();
    return 13;
}

unsigned int card_start_replay_entry_read(unsigned char *directory_buffer, int port, int index, unsigned char *buffer, unsigned short *blocks);
int ReadReplayDirectoryEntryData(void *, int, void *);
int title_copy_read_replay_entry(int phase, int arg)
{
    TitleState *state = g_title_state;
    int index = state->copy_index;
    int size = state->copy_src[index];
    unsigned char *data = state->copy_buf + state->copy_offsets[index];
    int result = -1;
    int status;
    unsigned char failed;
    switch (phase) {
    case 0:
        if (!state->card_present) {
            state->meter.state = -1;
            result = 2;
            break;
        }
        if (card_start_replay_entry_read(&state->card_slot_b, 0, size, data, state->copy_work)) {
            state->meter.state = -1;
            state->error_text = &g_titleReplaySourceReadErrorText;
            title_prepare_error_glyphs();
            result = 1;
            break;
        }
        failed = title_are_replay_transfer_cards_ready(1) != 1;
        if (failed)
            state->card_present = 0;
        break;
    case 1:
        failed = title_are_replay_transfer_cards_ready(1) != 1;
        if (failed)
            state->card_present = 0;
        status = card_poll_operation_status();
        switch (status) {
        case 1:
            level_meter_update((struct ResidentSlots *)&state->meter, g_cardTransferProgress + state->copy_remaining[index]);
            break;
        case 0:
            if (ReadReplayDirectoryEntryData(&state->card_slot_b, size, data)) {
                result = 14;
                break;
            }
            state->error_text = &g_titleReplaySourceDataErrorText;
            title_prepare_error_glyphs();
            result = 1;
            break;
        default:
            state->meter.state = -1;
            state->error_text = &g_titleReplaySourceReadErrorText;
            title_prepare_error_glyphs();
            result = 1;
        }
        break;
    case 2:
        title_draw_save_capacity_summary(arg, 0);
        level_meter_draw((struct ResidentSlots *)&state->meter, arg);
        break;
    }
    return result;
}

int title_copy_advance_replay_read(int unused_phase, int unused_ot)
{
    TitleState *p = g_title_state;
    int result = 15;
    if (!p->card_present) {
        p->meter.state = -1;
        result = 2;
    } else if (++p->copy_index < p->copy_count) {
        result = 13;
    }
    return result;
}

int title_copy_prepare_replay_writes(int unused_phase, int unused_ot)
{
    TitleState *state = g_title_state;
    TitleProgressMeter *slots = &state->meter;
    state->write_index = 0;
    slots->total = state->copy_total + 5388;
    slots->mode = 0xc5090;
    menu_reset_meter_slots((struct ResidentSlots *)slots);
    state->message_line1 = &g_titleReplayWriteProgressText;
    state->message_line2 = &g_titleCardOperationSecondaryText;
    title_prepare_message_pair_glyphs();
    return 16;
}

int WriteReplayDirectoryEntry(void *, int, void *, void *, int, void *);
int card_start_replay_entry_write(void *, int, void *, int, void *);
int title_copy_write_replay_entry(int phase, int arg)
{
    TitleState *state = g_title_state;
    int index = state->write_index;
    int size = state->copy_sizes[index];
    unsigned char *data = state->copy_buf + state->copy_offsets[index];
    int result = -1;
    int status;
    unsigned char failed;
    switch (phase) {
    case 0: {
        unsigned char *slot = state->card_slot_a;
        if (!WriteReplayDirectoryEntry(slot, -1, &state->copy_records[index], data, size, state->copy_work)) {
            state->error_text = &g_titleReplayDestinationDataErrorText;
        } else {
            failed = ValidateReplayDirectory(slot) != 1;
            if (failed) {
                state->error_text = &g_titleReplayDestinationDataErrorText;
            } else if (card_start_replay_entry_write(slot, 1, data, size, state->copy_work)) {
                state->error_text = g_titleReplayWriteErrorText;
            } else {
                break;
            }
        }
        title_prepare_error_glyphs();
        result = 1;
        break;
    }
    case 1:
        status = card_poll_operation_status();
        switch (status) {
        case 1:
            level_meter_update((struct ResidentSlots *)&state->meter, g_cardTransferProgress + state->copy_remaining[index] + 5388);
            break;
        case 0:
            result = 17;
            break;
        default:
            state->meter.state = -1;
            state->error_text = g_titleReplayWriteErrorText;
            title_prepare_error_glyphs();
            result = 1;
        }
        break;
    case 2:
        title_draw_save_capacity_summary(arg, 1);
        level_meter_draw((struct ResidentSlots *)&state->meter, arg);
        break;
    }
    return result;
}

int title_copy_advance_replay_write(int unused_phase, int unused_ot)
{
    TitleState *p = g_title_state;
    int result = 18;
    if (p->status[1]) {
        p->error_text = g_titleReplayWriteErrorText;
        title_prepare_error_glyphs();
        result = 1;
    } else if (++p->write_index < p->copy_count) {
        result = 16;
    }
    return result;
}

extern unsigned char g_titleReplayMenu1PromptTexts[];
extern char g_titleReplayMenu4PromptText;
int title_copy_write_replay_directory(int phase, int arg)
{
    int result = -1;
    TitleState *state = g_title_state;
    int status;
    switch (phase) {
    case 0:
        if (card_start_replay_directory_write(state->card_slot_a, 1)) {
            state->error_text = g_titleReplayWriteErrorText;
            title_prepare_error_glyphs();
            result = 1;
        }
        state->message_line1 = &g_titleReplayWriteProgressText;
        state->message_line2 = &g_titleCardOperationSecondaryText;
        title_prepare_message_pair_glyphs();
        break;
    case 1:
        status = card_poll_operation_status();
        switch (status) {
        case 1:
            level_meter_update((struct ResidentSlots *)&state->meter, g_cardTransferProgress);
            break;
        case 0:
            state->meter.state = -1;
            result = 19;
            break;
        default:
            state->meter.state = -1;
            state->error_text = g_titleReplayWriteErrorText;
            title_prepare_error_glyphs();
            result = 1;
        }
        break;
    case 2:
        title_draw_save_capacity_summary(arg, 1);
        level_meter_draw((struct ResidentSlots *)&state->meter, arg);
        break;
    }
    return result;
}

int title_copy_handle_replay_completion_prompt(int phase, int unused_ot)
{
    TitleState *state = g_title_state;
    int selection = state->selection4;
    int next = -1;
    switch (phase) {
    case 0: {
        unsigned char *menu;
        TitleFourColorToggle *ta = &state->toggle_a;
        TitleTwoColorToggle *tb = &state->toggle_b;
        ta->mask = ~ta->cur;
        tb->mask = ~tb->cur;
        play_menu_sfx(7);
        menu = state->menu4;
        slot_menu_open(menu);
        menu[125] = 0;
        state->message_line1 = &g_titleReplayMenu4PromptText;
        state->message_line2 = &g_title_empty_message;
        title_prepare_message_pair_glyphs();
        break;
    }
    case 1:
        switch (selection) {
        case -1:
        case 1:
            next = 22;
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
    return next;
}

int title_copy_handle_empty_replay_directory_prompt(int phase, int unused_ot)
{
    TitleState *state = g_title_state;
    int selection = state->selection1;
    int next = -1;
    switch (phase) {
    case 0: {
        unsigned char *menu = state->menu1;
        play_menu_sfx(0);
        slot_menu_open(menu);
        menu[125] = 0;
        state->message_line1 = (char *)(g_titleReplayMenu1PromptTexts + GT2_TITLE_REPLAY_PROMPT_OFFSET);
        state->message_line2 = (char *)g_titleReplayMenu1PromptTexts;
        title_prepare_message_pair_glyphs();
        break;
    }
    case 1:
        switch (selection) {
        case -1:
        case 1:
            next = 22;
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
    return next;
}

const char g_titleTextResource[] = {
#if GT2_HAS_COMPACT_MENU_TEXT
#include "content/title_title_text_jp_arcade.inc"
#elif GT2_HAS_WIDE_MENU_TEXT
#include "content/title_title_text_us_arcade.inc"
#else
#include "content/title_title_text.inc"
#endif
};
