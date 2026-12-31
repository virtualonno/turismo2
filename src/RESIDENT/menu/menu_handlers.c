#include "menu/menu_draw.h"
#include "gt2_crt.h"
#include "boot/resident_boot_common.h"
#include "render/display_state.h"
#include "menu/global_text.h"
#include "gt2_config.h"
#include "gt2_text_layout.h"
#include "gt2_timing.h"
#include "gt2_race_config.h"
#include "menu/menu_handlers.h"
#include "compiler.h"
#include "menu/menu_transition_text.h"
#include "runtime/resident_hooks.h"
#include "card/resident_sentinel.h"
#include "menu/screen_transition.h"
#include "menu/transition_texture.h"
#include "menu/event_panel.h"
#include <string.h>
#include "card/card_manager.h"
#include <strings.h>
#include "menu/transition_triple.h"
#include "menu/timed_state.h"
#include "../resident_internal.h"

enum ReplayMenuPhase {
    REPLAY_MENU_PHASE_INIT = 0,
    REPLAY_MENU_PHASE_UPDATE = 1,
    REPLAY_MENU_PHASE_DRAW = 2
};

enum {
    MENU_PHASE_INIT = 0,
    MENU_PHASE_UPDATE = 1,
    MENU_PHASE_DRAW = 2,
    MENU_CHOICE_CANCEL = -1,
    MENU_CHOICE_BACK = -2,
    MENU_CHOICE_RETRY = -3,
    MENU_CHOICE_ABORT = -4,
    MENU_CHOICE_PRIMARY = 0,
    MENU_CHOICE_SECONDARY = 1,
    MENU_CHOICE_CONFIRM = 2,
    MENU_CHOICE_ALTERNATE = 3,
    MENU_CHOICE_EXTRA = 4,
    REPLAY_ROW_PHASE_DRAW = 4,
    REPLAY_ROW_PHASE_IDLE = 6,
    REPLAY_ROW_PHASE_CHECK_ELIGIBILITY = 8
};
int card_start_replay_directory_write(unsigned char *directory_buffer, int port);
int card_poll_operation_status(void);
#define MENU_TEXT_OFFSET GT2_MENU_TEXT_OFFSET
const unsigned char g_empty_menu_text[8] = { 0, 0, 0, 0, 0, 0, 0, 0 };
ScreenTransitionState *g_screen_transition_state __attribute__((section(".bss"))) = 0;
struct TransitionTriple g_screen_transition_second_triple __attribute__((section(".bss"), aligned(8)));
Vec3 g_screen_transition_third_vec __attribute__((section(".bss"), aligned(8)));
struct TransitionTriple g_screen_transition_first_triple __attribute__((section(".bss"), aligned(8)));
char g_single_car_replay_loaded __attribute__((section(".bss")));
struct CursorData g_menu_cursor_data = { {
    0x0010009CU,
    GT2_GAUGE_FRAMES,
    0x02783618U, 0x02000000U, 0x02DEDEDEU, 0x02000000U, 0x00000000U,
} };
struct McDialogDesc g_mc_dialog_desc_0 = {
    0x017c00b0U, g_global_text_table.error, g_global_text_table.change_slot, g_global_text_table.exit_2,
    0x020000c0U, 0x02c8c8c8U, 0x020000c0U, 0x02a08c78U, 0x0001000cU, 0x00000010U, &g_screen_transition_second_triple, 6,
};
struct McDialogDesc g_mc_dialog_desc_1 = {
    0x017c00b0U, g_global_text_table.memory_card_slot, g_global_text_table.slot1, g_global_text_table.slot2,
    0x020c82aaU, 0x02c8c8c8U, 0x0280400cU, 0x02a08c78U, 0x0001000cU, 0x00000010U, &g_screen_transition_second_triple, 6,
};
struct McDialogDesc g_mc_dialog_desc_2 = {
    0x017c00b0U, g_global_text_table.no_memory_card_detected_2, g_global_text_table.change_slot, g_global_text_table.exit_2,
    0x020c82aaU, 0x02c8c8c8U, 0x020c4080U, 0x02a08c78U, 0x0001000cU, 0x00000010U, &g_screen_transition_second_triple, 6,
};
struct McDialogDesc g_mc_dialog_desc_3 = {
    0x017c00b0U, g_global_text_table.do_you_want_to_format_2, g_global_text_table.yes, g_global_text_table.no,
    0x020000c0U, 0x02c8c8c8U, 0x020000c0U, 0x02a08c78U, 0x0001000cU, 0x00000010U, &g_screen_transition_second_triple, 6,
};
struct MenuGridBox g_menu_grid_box = {
    176, 280, 0, 2, 15, { 0 }, 0x0078a0beU, &g_screen_transition_third_vec, 24, 2, -4, 6, 0, { 0 },
};
void InitializeReplayDirectory(unsigned char *directory_buffer, int card_block_count);
struct MenuDrawArgs { short *menu; char *draw; int draw_context_word; short x, y, width; };
/* Phase 4 draws the animated replay row; phase 8 tests eligibility. Delete mode permits only existing entries; phases 2 and 6 do nothing. */
int replay_menu_row_callback(int phase, struct MenuDrawArgs *args, int index)
{
    ScreenTransitionState *state = g_screen_transition_state;
    int result = 0;
    char *item = 0;
    int color = 0x5a4a3e;
    KeyText text;
    char *draw = args->draw + 4;
    short *menu = args->menu;
    int x = args->x, y = args->y, width = args->width;
    int value, offset, slot;
    char mode;
    KeyText *style;
    char enabled;
    char *row;
    ReplayMenuRow *slots;
    initKeyText(&text, state->textStyle);
    enabled = 1;
    style = &text;
    style->mode = enabled;
    switch (phase) {
    case REPLAY_MENU_PHASE_DRAW: break; case REPLAY_ROW_PHASE_DRAW: {
        int active;
        value = menu[19];
        active = value >= 0;
        active |= value < -1;
        if (active) {
            int scaled = (menu[18] * 128 / menu[10] * width) >> 7;
            if (scaled) {
                if (state->replayKeyChordActive) color = 0x324052;
                g_mc_list_panel_draw_style.color = color;
                offset = 128 - menu[18] * 128 / menu[10];
                if (offset < 0) offset = 0;
                offset = (offset * 176) >> 7;
                value = index * 4;
                slots = (ReplayMenuRow *)(value + ((unsigned)state + 2192));
                row = (char *)(value + (unsigned)state);
                mode = slots->mode;
                slot = row[2192];
                if (!mode) {
                    item = (char *)state + slot * 92 + 4800;
                }
                drawEventPanel(&g_mc_list_panel_draw_style, (unsigned long *)draw, style, (struct PanelInfo *)item, x + offset, y, scaled, mode);
            }
        }
        break;
    }
    case REPLAY_ROW_PHASE_IDLE: break;
    case REPLAY_ROW_PHASE_CHECK_ELIGIBILITY:
        if (state->replayKeyChordActive) result = ((char *)state + index * 4)[2193] == 0;
        else result = ((char *)state + index * 4)[2194] == 1;
        break;
    }
    return result;
}

/* Require at least three free card blocks and initialize the replay directory with the selected allocation. */
int handle_replay_block_count_selection(int phase)
{
    ScreenTransitionState *state = g_screen_transition_state;
    short selection;
    int choice, next = -1;
    memcpy(&selection, (char *)state + 2130, sizeof(selection));
    choice = selection;
    switch (phase) {
    case REPLAY_MENU_PHASE_INIT: {
        int count = g_card_manager_state.slots[state->cardSlotIndex].free_block_count;
        if (count < 3) {
            next = 9;
        } else {
            short *menu = (short *)&g_menu_grid_box;
            menu[3] = 3;
            menu[4] = count;
            menu[2] = 3;
            menu[14] = 0;
            state->messageLine1 = (unsigned long)g_global_text_table.select_number_of_blocks;
            state->messageLine2 = (unsigned long)g_empty_menu_text;
            apply_paired_screen_transition();
        }
        break;
    }
    case REPLAY_MENU_PHASE_UPDATE: {
        short *table = (short *)state->cardSlotStatusTable;
        short index;
        memcpy(&index, (char *)state + 16, sizeof(index));
        table += index;
        if (*table) {
            g_menu_grid_box.state = -1;
            next = 3;
        } else {
            switch (choice) {
            case MENU_CHOICE_RETRY:
            case MENU_CHOICE_BACK:
                break;
            case MENU_CHOICE_CANCEL:
                g_menu_grid_box.state = -1;
                play_menu_sfx(2);
                next = 2;
                break;
            default: {
                short flag = GT2_FADE_FRAMES;
                g_menu_grid_box.state = -1;
                InitializeReplayDirectory((char *)state + 2360, choice);
                memcpy((char *)state + 18, &flag, sizeof(flag));
                next = 10;
                break;
            }
            }
        }
        break;
    }
    case REPLAY_MENU_PHASE_DRAW:
        break;
    }
    return next;
}

/* Read and validate the card directory, then dispatch by mode: 0 save, 1 race playback, 2 edit, 3 single-car playback. */
unsigned int handle_replay_directory_read(int phase, unsigned int *ot)
{
    ScreenTransitionState *state = g_screen_transition_state;
    int next = -1, valid;
    switch (phase) {
    case REPLAY_MENU_PHASE_INIT:
        if (card_start_replay_directory_read((unsigned)state + 2360, state->cardSlotIndex)) {
            state->singleMessage = (unsigned)g_global_text_table.loading_data_failed;
            apply_single_screen_transition();
            next = 1;
        } else {
            ScreenProgressMeter *meter = &state->meter;
            meter->total = 5388;
            meter->color_mode = 0x90500c;
            menu_reset_meter_slots((struct ResidentSlots *)meter);
            state->messageLine1 = (unsigned)g_global_text_table.checking_replay_file;
            state->messageLine2 = (unsigned)g_empty_menu_text;
            apply_paired_screen_transition();
        }
        break;
    case REPLAY_MENU_PHASE_UPDATE:
        switch (card_poll_operation_status()) {
        case MENU_CHOICE_SECONDARY:
            level_meter_update((char *)state + 2136, g_card_op_state.count);
            break;
        case MENU_CHOICE_PRIMARY:
            state->meter.state = -1;
            switch (state->mode) {
            case MENU_CHOICE_PRIMARY:
                *(short *)state->replayMenuTimer = 1;
                next = 10;
                break;
            case MENU_CHOICE_CONFIRM:
                *(short *)state->replayMenuTimer = 1;
                state->replayListDirty = 0;
                next = 23;
                if (!state->replayDir.entry_count) {
                    state->messageLine1 = (unsigned)g_global_text_table.no_replay_data_in_file;
                    state->messageLine2 = (unsigned)g_empty_menu_text;
                    apply_paired_screen_transition();
                    next = 24;
                }
                break;
            case MENU_CHOICE_SECONDARY:
                next = 18;
                if (!state->replayDir.entry_count) {
                    state->messageLine1 = (unsigned)g_global_text_table.no_replay_data_in_file;
                    state->messageLine2 = (unsigned)g_empty_menu_text;
                    apply_paired_screen_transition();
                    next = 20;
                }
                break;
            case MENU_CHOICE_ALTERNATE:
                next = 26;
                if (!state->replayDir.entry_count) {
                    state->messageLine1 = (unsigned)g_global_text_table.no_replay_data_in_file;
                    state->messageLine2 = (unsigned)g_empty_menu_text;
                    apply_paired_screen_transition();
                    next = 20;
                }
                break;
            }
            valid = ValidateReplayDirectory((struct ReplayDirectory *)((char *)state + 2360)) == 1;
            if (!valid) {
                state->singleMessage = (unsigned)g_global_text_table.loading_failed_2;
                apply_single_screen_transition();
                next = 1;
            }
            break;
        default:
            state->meter.state = -1;
            state->singleMessage = (unsigned)g_global_text_table.loading_data_failed;
            apply_single_screen_transition();
            next = 1;
        }
        break;
    case REPLAY_MENU_PHASE_DRAW:
        level_meter_draw((char *)state + 2136, ot);
        break;
    }
    return next;
}

/* Return to the replay list on cancel or refusal; confirmation leaves without saving directory changes. */
int handle_replay_discard_changes_prompt(int phase)
{
    enum { text_offset = GT2_MENU_DIALOG_TEXT_OFFSET };
    ScreenTransitionState *state = g_screen_transition_state;
    short selection;
    int choice, next = -1;
    memcpy(&selection, (char *)state + 1748, sizeof(selection));
    choice = selection;
    switch (phase) {
    case REPLAY_MENU_PHASE_INIT: {
        unsigned char *menu = (unsigned char *)state + 1600;
        slot_menu_open(menu);
        menu[125] = 1;
        state->messageLine1 = (unsigned long)g_global_text_table.changes_are_not_saved;
        state->messageLine2 = (unsigned long)g_global_text_table.cancel_2;
        apply_paired_screen_transition();
        break;
    }
    case REPLAY_MENU_PHASE_UPDATE: {
        short index;
        short *table = (short *)state->cardSlotStatusTable;
        memcpy(&index, (char *)state + 16, sizeof(index));
        table += index;
        if (*table) {
            slot_menu_begin_close((struct SlotSet *)((char *)state + 1600));
            next = 3;
        } else {
            switch (choice) {
            case MENU_CHOICE_CANCEL:
            case MENU_CHOICE_SECONDARY: {
                short flag = 1;
                play_menu_sfx(1);
                memcpy((char *)state + 18, &flag, sizeof(flag));
                next = 10;
                break;
            }
            case MENU_CHOICE_PRIMARY:
                play_menu_sfx(1);
                next = 2;
                break;
            }
        }
        break;
    }
    case REPLAY_MENU_PHASE_DRAW:
        break;
    }
    return next;
}

typedef ReplayMenuRow SaveListEntry;
struct SaveDirFileEntry { unsigned char save_file_metadata[82]; short blocks; char rest[8]; };
struct SaveDirectory { unsigned char save_directory_state[512]; char count, reserved; short total; char table[1924]; struct SaveDirFileEntry files[32]; };
struct SaveEditState {
    short mode;
    unsigned char save_mode_context[10];
    short *table;
    short slot, timer;
    unsigned int buttons_pressed;
    unsigned int buttons_held;
    unsigned int buttons_repeat;
    char flag;
    unsigned char key_chord_align[3];
    unsigned int single_message;
    char *line0, *line1;
    short style;
    short delay_timer;
    ScreenCursor cursor;
    ScreenSlot slots[11];
    unsigned char list_buffer[120];
    short list_choice;
    unsigned char choice_list_buffer[256];
    short slider_choice;
    short choice;
    short meter_align;
    ScreenProgressMeter meter;
    SaveListEntry entries[40];
    short index, saved, range[2];
    struct SaveDirectory dir;
    unsigned char replay_selection_scratch[132];
    unsigned char replay_entry_meta[92];
    unsigned short replay_block_map[962];
    unsigned char replay_work_buffer[32768];
    unsigned size;
};
static __inline__ short *save_selected(struct SaveEditState *s) { return s->table + s->slot; }
static __inline__ struct SaveDirectory *save_directory(struct SaveEditState *s) { return &s->dir; }
static __inline__ void save_put(char *field, int value) { *field = value; }
static __inline__ int save_more(int i, int n) { return i < n; }
static __inline__ int save_get(char *field) { return *field; }
static __inline__ int save_get_short(short *field) { return *field; }
static __inline__ int save_enabled(SaveListEntry *entry) { return entry->enabled == 1; }
static __inline__ int save_right(int w) { return 328 - w; }
static __inline__ int save_total(struct SaveDirectory *d) { return d->total; }

/* Drives the resident memory-card replay save/overwrite/delete list workflow
 * across open, pad input, free-sector checks, and confirmation draw phases. */
unsigned int handle_replay_save_and_edit_list(int phase, unsigned long *ot)
{
    enum {
        empty_offset = GT2_REPLAY_EMPTY_OFFSET,
        error_offset = GT2_REPLAY_ERROR_OFFSET,
        disabled_offset = GT2_REPLAY_DISABLED_OFFSET,
        format_shift = GT2_REPLAY_FORMAT_SHIFT
    };
    struct SaveEditState *state = (struct SaveEditState *)g_screen_transition_state;
    int choice = state->choice, count = save_directory(state)->count;
    int next = -1, i, error, index;
    char buf[256]; KeyText text; KeyText *style;
    unsigned char *message; int color, width, blocks;
    switch (phase) {
    case REPLAY_MENU_PHASE_INIT: {
        short *range;
        state->line1 = state->line0 = (unsigned char *)g_empty_menu_text;
        apply_paired_screen_transition();
        transition_cache_replay_menu_text();
        range = state->range;
        range[0] = save_total(save_directory(state));
        range[1] = countUsedSectors((unsigned)state->dir.table);
        switch (state->mode) {
        case MENU_CHOICE_PRIMARY:
            g_mc_menu_list[0] = count + 1;
            g_mc_menu_list[3] = count;
            i = 0;
            while (save_more(i, count)) {
                save_put(&state->entries[i].slot, i);
                save_put(&state->entries[i].mode, 0);
                error = CheckReplayDirectorySpace((unsigned)save_directory(state), i, state->size);
                save_put(&state->entries[i].enabled, !error);
                save_put(&state->entries[i].spaceError, error);
                ++i;
            }
            save_put(&state->entries[i].slot, -1);
            save_put(&state->entries[i].mode, 1);
            error = CheckReplayDirectorySpace((unsigned)save_directory(state), -1, state->size);
            save_put(&state->entries[i].enabled, !error);
            save_put(&state->entries[i].spaceError, error);
            break;
        case MENU_CHOICE_CONFIRM:
            g_mc_menu_list[0] = count + 1;
            g_mc_menu_list[3] = save_get_short(&state->saved);
            i = 0;
            while (save_more(i, count)) {
                save_put(&state->entries[i].slot, i);
                save_put(&state->entries[i].mode, 0);
                save_put(&state->entries[i].enabled, 1);
                ++i;
            }
            save_put(&state->entries[i].slot, -1);
            save_put(&state->entries[i].mode, 2);
            save_put(&state->entries[i].enabled, 1);
            break;
        }
        break;
    }
    case REPLAY_MENU_PHASE_UPDATE:
        if (state->timer > 0 && --state->timer == 0) {
            play_menu_sfx(7);
            startMenuListOpen(g_mc_menu_list);
        }
        if (*save_selected(state)) {
            startMenuListClose(g_mc_menu_list);
            next = 3;
            break;
        }
        switch (choice) {
        case MENU_CHOICE_BACK: break;
        case MENU_CHOICE_CANCEL:
            startMenuListClose(g_mc_menu_list);
            play_menu_sfx(2);
            switch (state->mode) {
            case MENU_CHOICE_PRIMARY: next = 2; break;
            case MENU_CHOICE_CONFIRM: next = 21; break;
            }
            break;
        case MENU_CHOICE_RETRY: play_menu_sfx(6); break;
        case MENU_CHOICE_ABORT: play_menu_sfx(0); break;
        default:
            play_menu_sfx(1);
            index = -1;
            switch (state->mode) {
            case MENU_CHOICE_PRIMARY:
                if (!save_get(&state->entries[choice].mode)) index = choice;
                break;
            case MENU_CHOICE_CONFIRM:
                state->saved = choice;
                switch (save_get(&state->entries[choice].mode)) {
                case MENU_CHOICE_PRIMARY: index = choice; break;
                case MENU_CHOICE_CONFIRM:
                    startMenuListClose(g_mc_menu_list);
                    next = 25;
                    goto done;
                }
                break;
            }
            startMenuListClose(g_mc_menu_list);
            if (state->flag) {
                RemoveReplayDirectoryEntry(&state->dir, index);
                state->timer = 1;
                next = 10;
            } else {
                state->index = index;
                state->timer = RACE_FADE_FRAMES;
                next = 11;
            }
            break;
        }
        break;
    case REPLAY_MENU_PHASE_DRAW: {
        int slot_idx;
        KeyText *initial = &text;
        initKeyText(initial, state->style);
        initial->mode = 1;
        text.flags = (text.flags & ~0x600000) | 0x200000;
        text.orderingTable = ot;
        message = (unsigned char *)g_empty_menu_text;
        color = 0x606060;
        slot_idx = g_mc_menu_list[3];
        switch (state->mode) {
        case MENU_CHOICE_PRIMARY:
            switch (save_get(&state->entries[slot_idx].mode)) {
            case MENU_CHOICE_PRIMARY:
                message = g_global_text_table.overwrite_file_2;
                if (!save_enabled(&state->entries[slot_idx])) {
                    message += empty_offset;
                    color = 0xb2460;
                }
                if (state->flag) message = g_global_text_table.delete_file;
                break;
            case MENU_CHOICE_SECONDARY:
                message = g_global_text_table.create_new_file;
                if (!save_enabled(&state->entries[slot_idx])) {
                    color = 0xb2460;
                    if (save_get(&state->entries[slot_idx].spaceError) == 1) message += error_offset;
                    else message += disabled_offset;
                }
                if (state->flag) message = (unsigned char *)g_empty_menu_text;
                break;
            }
            break;
        case MENU_CHOICE_CONFIRM:
            switch (save_get(&state->entries[slot_idx].mode)) {
            case MENU_CHOICE_PRIMARY:
                message = g_global_text_table.rename_title;
                if (state->flag) message = g_global_text_table.delete_file;
                break;
            case MENU_CHOICE_CONFIRM:
                message = g_global_text_table.save_changes;
                if (state->flag) message = (unsigned char *)g_empty_menu_text;
                break;
            }
            break;
        }
        drawTransitionText(ot, message, 24, 410, 0, color);
        style = &text;
        applyFontStyle(&style->font, (Vec3 *)&g_screen_transition_second_triple);
        style->color = 0x20c3060;
        drawSpacedText(style, g_global_text_table.press_l1_r1_for_delete_mode, 328 - measureSpacedText(style, g_global_text_table.press_l1_r1_for_delete_mode, 0), 124, 0);
        switch (state->mode) {
        case MENU_CHOICE_PRIMARY:
            slot_idx = g_mc_menu_list[3];
            blocks = 0;
            if (!save_get(&state->entries[slot_idx].mode))
                blocks = state->dir.files[save_get(&state->entries[slot_idx].slot)].blocks;
            menu_draw_range_bar((struct BarRange *)state->range, ot, 176, 450, g_mc_menu_list[18] * 128 / g_mc_menu_list[10], blocks, (state->size + 127) >> 7);
            applyFontStyle(&style->font, (Vec3 *)&g_screen_transition_first_triple);
            style->color = 0x24a4136;
            crt_sprintf_gtos_alias(buf, g_global_text_table.total_d_replay, save_directory(state)->count);
            drawSpacedText(style, buf, 328 - measureSpacedText(style, buf, 1), 420, 1);
            crt_sprintf_gtos_alias(buf, g_global_text_table.d_d_sector_free, countFreeSectors((unsigned)state->dir.table), save_directory(state)->total);
            width = measureSpacedText(style, buf, 1);
            drawSpacedText(style, buf, 328 - width, 436, 1);
            crt_sprintf_gtos_alias(buf, g_global_text_table.need_d_sector, (state->size + 127) >> 7);
            drawSpacedText(style, buf, save_right(measureSpacedText(style, buf, 1)) - width - 8, 436, 1);
            break;
        case MENU_CHOICE_CONFIRM:
            slot_idx = g_mc_menu_list[3];
            blocks = 0;
            if (!save_get(&state->entries[slot_idx].mode))
                blocks = state->dir.files[save_get(&state->entries[slot_idx].slot)].blocks;
            menu_draw_range_bar((struct BarRange *)state->range, ot, 176, 450, g_mc_menu_list[18] * 128 / g_mc_menu_list[10], blocks, blocks);
            applyFontStyle(&style->font, (Vec3 *)&g_screen_transition_first_triple);
            style->color = 0x24a4136;
            crt_sprintf_gtos_alias(buf, g_global_text_table.total_d_replay, save_directory(state)->count);
            drawSpacedText(style, buf, 328 - measureSpacedText(style, buf, 1), 420, 1);
            crt_sprintf_gtos_alias(buf, g_global_text_table.d_d_sector_free, countFreeSectors((unsigned)state->dir.table), save_directory(state)->total);
            width = measureSpacedText(style, buf, 1);
            drawSpacedText(style, buf, 328 - width, 436, 1);
            break;
        }
        break;
    }
    }
done:
    return next;
}
/* Edit the selected replay title, either renaming an existing entry or preparing and validating a new directory update. */
unsigned int handle_replay_title_entry(int phase, unsigned int draw)
{
    struct TitleEntryWidget {
        char rowMode[28];
        short length;
        short cursor_pos;
        short max_length;
        short blink_timer;
        char *text;
        char keyboard_rows[80];
        short choice;
        char name[1];
    };
    struct TitleEntryState {
        short mode;
        unsigned char title_mode_context[10];
        short *table;
        short slot, timer;
        unsigned int buttons_pressed;
        unsigned int buttons_held;
        unsigned int buttons_repeat;
        unsigned int key_chord_state;
        char *message;
        char *message_line1;
        char *message_line2;
        short style;
        short delay_timer;
        ScreenCursor cursor;
        ScreenSlot slots[11];
        struct TitleEntryWidget entry;
        unsigned char choice_list_tail[254];
        short slider_choice;
        short replay_list_choice;
        ScreenProgressMeter meter;
        unsigned char card_transfer_slots[160];
        short index;
        short list_dirty;
        int dir_flags;
        char directory[5516];
        char replay_title_name[92];
        unsigned short replay_block_map[962];
        unsigned char replay_data_buffer[32768];
        unsigned int size;
    } *state = (struct TitleEntryState *)g_screen_transition_state;
    int index = state->index;
    int next = -1;
    int success;
    short *table;
    KeyText text;
    KeyText *style;
    switch (phase) {
    case REPLAY_MENU_PHASE_INIT:
        break;
    case REPLAY_MENU_PHASE_UPDATE:
        if (state->timer > 0 && --state->timer == 0) {
            struct TitleEntryWidget *entry;
            state->entry.name[0] = 0;
            if (index >= 0)
                strcpy(state->entry.name, (char *)state + index * 92 + 4800);
            entry = &state->entry;
            openTextEntryKeyboard(entry);
            entry->length = crt_strlen(entry->text);
        }
        table = state->table;
        table += state->slot;
        if (*table) {
            closeTextEntryKeyboard((struct KeyEntry *)&state->entry);
            next = 3;
            break;
        }
        switch (state->entry.choice) {
        case MENU_CHOICE_BACK:
            break;
        case MENU_CHOICE_CANCEL:
            play_menu_sfx(2);
            closeTextEntryKeyboard((struct KeyEntry *)&state->entry);
            state->timer = RACE_FADE_FRAMES;
            next = 10;
            break;
        case MENU_CHOICE_PRIMARY:
            play_menu_sfx(1);
            closeTextEntryKeyboard((struct KeyEntry *)&state->entry);
            switch (state->mode) {
            case MENU_CHOICE_CONFIRM:
                CopyCardEntryName((char *)state + index * 92 + 4800, state->entry.name);
                state->timer = RACE_FADE_FRAMES;
                next = 10;
                break;
            case MENU_CHOICE_PRIMARY:
                CopyCardEntryName(state->replay_title_name, state->entry.name);
                success = WriteReplayDirectoryEntry(state->directory, index, state->replay_title_name, state->replay_data_buffer,
                                    state->size, state->replay_block_map);
                if (success)
                    success = ValidateReplayDirectory(state->directory) == 1;
                if (!success) {
                    state->message = g_global_text_table.loading_failed_2;
                    apply_single_screen_transition();
                    next = 1;
                    goto done;
                }
                next = 13;
                if (!card_has_replay_file(state->directory, state->slot))
                    next = 12;
                break;
            }
            break;
        }
    case REPLAY_MENU_PHASE_DRAW:
        initKeyText(&text, state->style);
        style = &text;
        style->flags = (style->flags & ~0x600000) | 0x200000;
        applyFontStyle(&style->font, (Vec3 *)&g_screen_transition_second_triple);
        style->mode = 1;
        style->orderingTable = (unsigned long *)draw;
        style->color = 0x20c3060;
        drawSpacedText(style, g_global_text_table.edit_replay_data_file, 328 - measureSpacedText(style, g_global_text_table.edit_replay_data_file, 0), 124, 0);
        break;
    }
done:
    return next;
}

/* Create the replay file on the selected card before writing its first replay entry. */
int handle_replay_file_creation(int phase)
{
    ScreenTransitionState *state = g_screen_transition_state;
    int next = -1;
    switch (phase) {
    case REPLAY_MENU_PHASE_INIT: {
        short index;
        memcpy(&index, (char *)state + 16, sizeof(index));
        if (card_start_replay_file_creation((unsigned char *)state + 2360, index))
            goto failed;
        state->messageLine1 = (unsigned long)g_global_text_table.saving;
        state->messageLine2 = (unsigned long)g_global_text_table.please_do_not_remove_memory_card;
        apply_paired_screen_transition();
        break;
    }
    case REPLAY_MENU_PHASE_UPDATE:
        switch (card_poll_operation_status()) {
        case MENU_CHOICE_SECONDARY:
            break;
        case MENU_CHOICE_PRIMARY:
            next = 13;
            break;
        default:
        failed:
            state->singleMessage = (unsigned long)g_global_text_table.failed_to_create_replay_file;
            apply_single_screen_transition();
            next = 1;
        }
        break;
    case REPLAY_MENU_PHASE_DRAW:
        break;
    }
    return next;
}

void UpdateReplayDirectoryChecksum(unsigned int directory_address);
unsigned int card_start_replay_entry_write(int unused, unsigned int port, unsigned int data_address, unsigned int data_size, unsigned int sector_list_address);

/* Write replay data in save mode; directory-only edits update the checksum and skip directly to the directory write. */
int handle_replay_entry_write(int phase, unsigned int *ot)
{
    ScreenTransitionState *state = g_screen_transition_state;
    int next = -1;
    switch (phase) {
    case REPLAY_MENU_PHASE_INIT:
        switch (state->mode) {
        case MENU_CHOICE_PRIMARY:
            if (card_start_replay_entry_write((int)state + 2360, state->cardSlotIndex, (unsigned int)state->work, state->replayDataSize, (unsigned int)state + 7968)) {
                state->singleMessage = (unsigned long)g_global_text_table.saving_data_failed;
                apply_single_screen_transition();
                next = 15;
            }
            {
                ScreenProgressMeter *meter = &state->meter;
                meter->total = state->replayDataSize + 5388;
                meter->color_mode = 0xc5090;
                menu_reset_meter_slots((struct ResidentSlots *)meter);
            }
            state->messageLine1 = (unsigned long)g_global_text_table.saving;
            state->messageLine2 = (unsigned long)g_global_text_table.please_do_not_remove_memory_card;
            apply_paired_screen_transition();
            break;
        case MENU_CHOICE_CONFIRM:
            UpdateReplayDirectoryChecksum((unsigned int)&state->replayDir);
            {
                ScreenProgressMeter *meter = &state->meter;
                meter->total = 5388;
                meter->color_mode = 0xc5090;
                menu_reset_meter_slots((struct ResidentSlots *)meter);
            }
            state->messageLine1 = (unsigned long)g_global_text_table.saving;
            state->messageLine2 = (unsigned long)g_global_text_table.please_do_not_remove_memory_card;
            apply_paired_screen_transition();
            next = 14;
            break;
        }
        break;
    case REPLAY_MENU_PHASE_UPDATE:
        switch (card_poll_operation_status()) {
        case MENU_CHOICE_SECONDARY:
            level_meter_update((char *)state + 2136, g_card_op_state.count + 5388);
            break;
        case MENU_CHOICE_PRIMARY:
            next = 14;
            break;
        default:
            state->meter.state = -1;
            state->singleMessage = (unsigned long)g_global_text_table.saving_data_failed;
            apply_single_screen_transition();
            next = 15;
        }
        break;
    case REPLAY_MENU_PHASE_DRAW:
        level_meter_draw((char *)state + 2136, ot);
        break;
    }
    return next;
}

/* Commit the replay directory and route completion or failure to the corresponding save prompt. */
int handle_replay_directory_write(int phase, unsigned int *ot)
{
    ScreenTransitionState *state = g_screen_transition_state;
    int next = -1;
    short inactive = -1;
    switch (phase) {
    case REPLAY_MENU_PHASE_INIT: {
        short index;
        memcpy(&index, (char *)state + 16, sizeof(index));
        if (card_start_replay_directory_write((char *)state + 2360, index)) {
            state->singleMessage = (unsigned long)g_global_text_table.saving_data_failed;
            apply_single_screen_transition();
            next = 15;
        } else {
            state->messageLine1 = (unsigned long)g_global_text_table.saving;
            state->messageLine2 = (unsigned long)g_global_text_table.please_do_not_remove_memory_card;
            apply_paired_screen_transition();
        }
        break;
    }
    case REPLAY_MENU_PHASE_UPDATE:
        switch (card_poll_operation_status()) {
        case MENU_CHOICE_SECONDARY:
            level_meter_update((char *)state + 2136, g_card_op_state.count);
            break;
        case MENU_CHOICE_PRIMARY:
            memcpy((char *)state + 2188, &inactive, sizeof(inactive));
            next = 16;
            break;
        default:
            memcpy((char *)state + 2188, &inactive, sizeof(inactive));
            state->singleMessage = (unsigned long)g_global_text_table.saving_data_failed;
            apply_single_screen_transition();
            next = 15;
        }
        break;
    case REPLAY_MENU_PHASE_DRAW:
        level_meter_draw((char *)state + 2136, ot);
        break;
    }
    return next;
}

/* Status 0 accepts retry or exit; statuses 2 and 3 redirect to card handling, and 4 reports a card read failure. */
unsigned int handle_replay_save_retry_prompt(int phase)
{
    ScreenTransitionState *state = g_screen_transition_state;
    int choice = state->slots[4].choice;
    int next = -1;
    ScreenSlot *slot;
    short *table;
    switch (phase) {
    case REPLAY_MENU_PHASE_DRAW:
        break;
    case REPLAY_MENU_PHASE_INIT:
        table = (short *)state->cardSlotStatusTable;
        table += state->cardSlotIndex;
        if (*table == 2)
            return 33;
        play_menu_sfx(0);
        slot = &state->slots[4];
        slot_menu_open(slot);
        slot->data[125] = 0;
        state->messageLine1 = (unsigned)g_global_text_table.saving_data_failed;
        state->messageLine2 = state->messageLine1 - 30;
        apply_paired_screen_transition();
        break;
    case REPLAY_MENU_PHASE_UPDATE:
        table = (short *)state->cardSlotStatusTable;
        table += state->cardSlotIndex;
        switch (*table) {
        case MENU_CHOICE_CONFIRM:
            play_menu_sfx(0);
            slot_menu_begin_close((struct SlotSet *)&state->slots[4]);
            next = 4;
            break;
        case MENU_CHOICE_ALTERNATE:
            play_menu_sfx(0);
            slot_menu_begin_close((struct SlotSet *)&state->slots[4]);
            next = 5;
            break;
        case MENU_CHOICE_EXTRA:
            play_menu_sfx(0);
            slot_menu_begin_close((struct SlotSet *)&state->slots[4]);
            state->singleMessage = (unsigned)g_global_text_table.failed_to_read_memory_card;
            apply_single_screen_transition();
            next = 1;
            break;
        case MENU_CHOICE_PRIMARY:
            switch (choice) {
            case MENU_CHOICE_CANCEL:
                play_menu_sfx(0);
                break;
            case MENU_CHOICE_SECONDARY:
                slot_menu_begin_close((struct SlotSet *)&state->slots[4]);
                play_menu_sfx(2);
                next = 2;
                break;
            case MENU_CHOICE_PRIMARY:
                slot_menu_begin_close((struct SlotSet *)&state->slots[4]);
                play_menu_sfx(1);
                next = 13;
                break;
            }
            break;
        }
        break;
    }
    return next;
}

/* Show the save completion message and route the response to the menu or completion state. */
int handle_replay_save_complete_prompt(int phase)
{
    ScreenTransitionState *state = g_screen_transition_state;
    short selection;
    int choice;
    int next = -1;
    memcpy(&selection, (char *)state + 1140, sizeof(selection));
    choice = selection;
    switch (phase) {
    case REPLAY_MENU_PHASE_INIT: {
        unsigned char *menu = (unsigned char *)state + 992;
        slot_menu_open(menu);
        menu[125] = 1;
        state->messageLine1 = (unsigned long)g_global_text_table.saving_complete;
        state->messageLine2 = (unsigned long)g_empty_menu_text;
        apply_paired_screen_transition();
        break;
    }
    case REPLAY_MENU_PHASE_UPDATE:
        switch (choice) {
        case MENU_CHOICE_CANCEL:
        case MENU_CHOICE_SECONDARY:
            next = 39;
            break;
        case MENU_CHOICE_PRIMARY:
            play_menu_sfx(1);
            next = 2;
            break;
        }
        break;
    case REPLAY_MENU_PHASE_DRAW: break;
    }
    return next;
}

static inline void set_entry_byte(char *field, int value)
{
    *field = value;
}

static inline int get_entry_byte(char *field)
{
    return *field;
}

struct ReplayListEntry {
    char index, rowMode, value, enabled;
};

/* Enable non-type-1 replays for playback. Choice -2 waits, -1 cancels, and -3 or -4 produces feedback without selecting a row. */
int handle_race_replay_selection(int phase, unsigned long *ot)
{
    struct RaceReplayMenuState {
        unsigned char replay_menu_state[2192];
        struct ReplayListEntry entries[40];
        short selected;
        unsigned char replay_selection_reserved[6];
        unsigned char data[512];
        char count;
    };
    ScreenTransitionState *state = g_screen_transition_state;
    int choice = state->replayListChoice;
    int count = ((struct RaceReplayMenuState *)state)->count;
    int next = -1;
    short *slots;

    switch (phase) {
    case REPLAY_MENU_PHASE_INIT: {
        int i;
        state->messageLine2 = state->messageLine1 = (unsigned int)g_empty_menu_text;
        apply_paired_screen_transition();
        transition_cache_replay_menu_text();
        i = 0;
        g_mc_menu_list[0] = count;
        g_mc_menu_list[3] = 0;
        startMenuListOpen(g_mc_menu_list);
        play_menu_sfx(7);
        while (1) {
            int value;
            if (i >= count)
                break;
            value = ReplayEntryTypeIsNotOne((unsigned int)((struct RaceReplayMenuState *)state)->data, i);
            set_entry_byte(&((struct RaceReplayMenuState *)state)->entries[i].index, i);
            set_entry_byte(&((struct RaceReplayMenuState *)state)->entries[i].rowMode, 0);
            set_entry_byte(&((struct RaceReplayMenuState *)state)->entries[i].value, value);
            set_entry_byte(&((struct RaceReplayMenuState *)state)->entries[i].enabled, value);
            i++;
        }
        break;
    }
    case REPLAY_MENU_PHASE_UPDATE:
        slots = (short *)state->cardSlotStatusTable;
        slots += state->cardSlotIndex;
        if (*slots) {
            startMenuListClose(g_mc_menu_list);
            next = 3;
            break;
        }
        switch (choice) {
        case MENU_CHOICE_BACK: break;
        case MENU_CHOICE_CANCEL:
            startMenuListClose(g_mc_menu_list);
            play_menu_sfx(2);
            next = 2;
            break;
        case MENU_CHOICE_RETRY: play_menu_sfx(6); break;
        case MENU_CHOICE_ABORT: play_menu_sfx(0); break;
        default:
            play_menu_sfx(1);
            ((struct RaceReplayMenuState *)state)->selected = choice;
            startMenuListClose(g_mc_menu_list);
            next = 19;
            break;
        }
        break;
    case REPLAY_MENU_PHASE_DRAW: {
        unsigned char *text = g_global_text_table.play;
        if (!get_entry_byte(&((struct RaceReplayMenuState *)state)->entries[g_mc_menu_list[3]].enabled))
            text += 13;
        drawTransitionText(ot, text, 176, 420, 1, 0x808080);
        break;
    }
    }
    return next;
}

/* Read the selected replay from the card and unpack it for player zero only after directory entry validation succeeds. */
unsigned int handle_race_replay_load(int phase, unsigned int *ot)
{
    ScreenTransitionState *state = g_screen_transition_state;
    int index = state->selectedReplayIndex;
    int next = -1;
    ScreenReplayDirectory *dir;
    switch (phase) {
    case REPLAY_MENU_PHASE_INIT:
        dir = &state->replayDir;
        if (card_start_replay_entry_read((unsigned char *)dir, state->cardSlotIndex, index, state->work, state->replayBlockMap)) {
            state->singleMessage = (unsigned)g_global_text_table.loading_data_failed;
            apply_single_screen_transition();
            next = 1;
        } else {
            ScreenProgressMeter *meter = &state->meter;
            int size = index[dir->entries].data_size;
            meter->color_mode = 0x50782c;
            meter->total = (size + 127) & -128;
            menu_reset_meter_slots((struct ResidentSlots *)meter);
            state->messageLine1 = (unsigned)g_global_text_table.loading;
            state->messageLine2 = (unsigned)g_global_text_table.please_do_not_remove_memory_card;
            apply_paired_screen_transition();
        }
        break;
    case REPLAY_MENU_PHASE_UPDATE:
        switch (card_poll_operation_status()) {
        case MENU_CHOICE_SECONDARY:
            level_meter_update(&state->meter, g_card_op_state.count);
            break;
        case MENU_CHOICE_PRIMARY: {
            ScreenCursor *cursor = &state->cursor;
            state->meter.state = -1;
            cursor->timer = ~cursor->duration;
            if (ReadReplayDirectoryEntryData((unsigned)&state->replayDir, index, (unsigned)state->work)) {
                unpack_race_replay((unsigned)state->work, 0);
                next = 40;
            } else {
                state->singleMessage = (unsigned)g_global_text_table.loading_failed_2;
                apply_single_screen_transition();
                next = 1;
            }
            break;
        }
        default:
            state->meter.state = -1;
            state->singleMessage = (unsigned)g_global_text_table.loading_data_failed;
            apply_single_screen_transition();
            next = 1;
        }
        break;
    case REPLAY_MENU_PHASE_DRAW:
        level_meter_draw(&state->meter, ot);
        break;
    }
    return next;
}

static inline void set_menu_byte(char *field, int value)
{
    *field = value;
}

static inline int get_menu_byte(char *field)
{
    return *field;
}

/* Filter type-1 replays by current identifier and map confirmed rows back to directory indices. Choice -2 waits, -1 cancels, and -3 or -4 only plays feedback. */
unsigned int handle_single_car_replay_selection(int phase)
{
    struct SingleCarReplayMenuState {
        unsigned char single_car_replay_state[2192];
        struct ReplayListEntry entries[40];
        short selected;
        unsigned char single_car_replay_reserved[6];
        ReplaySelectionDirectory data;
    };
    ScreenTransitionState *state = g_screen_transition_state;
    int choice = state->replayListChoice;
    ReplaySelectionDirectory *data = &((struct SingleCarReplayMenuState *)state)->data;
    int count = data->count;
    unsigned char *base = g_race_block_base;
    int offset = 0xbf7c;
    ReplayCurrentIdentifier *current = (ReplayCurrentIdentifier *)(base + offset);
    int id = current->id;
    int i, n, pos, enabled, selected;
    short *slots;
    ReplaySelectionDirectory *source;
    int next = -1;

    switch (phase) {
    case REPLAY_MENU_PHASE_INIT:
        state->messageLine2 = state->messageLine1 = (unsigned int)g_empty_menu_text;
        apply_paired_screen_transition();
        i = n = 0;
        source = data;
        enabled = 1;
        pos = 2440;
        for (;;) {
            ReplayMatchRecord *r;

            if (i >= count)
                break;
            r = (ReplayMatchRecord *)((char *)source + pos);
            if ((r->type == 1) & (r->id == id)) {
                set_menu_byte(&((struct SingleCarReplayMenuState *)state)->entries[n].index, i);
                set_menu_byte(&((struct SingleCarReplayMenuState *)state)->entries[n].rowMode, 0);
                set_menu_byte(&((struct SingleCarReplayMenuState *)state)->entries[n].value, enabled);
                n++;
            }
            pos += sizeof(*r);
            i++;
        }
        if (n > 0) {
            g_mc_menu_list[0] = n;
            g_mc_menu_list[3] = 0;
            startMenuListOpen(g_mc_menu_list);
            play_menu_sfx(7);
            next = -1;
        } else {
            state->messageLine1 = (unsigned int)g_global_text_table.no_matching_data_found;
            state->messageLine2 = (unsigned int)g_empty_menu_text;
            apply_paired_screen_transition();
            next = 20;
        }
        break;
    case REPLAY_MENU_PHASE_UPDATE:
        slots = (short *)state->cardSlotStatusTable;
        slots += state->cardSlotIndex;
        if (*slots) {
            startMenuListClose(g_mc_menu_list);
            next = 3;
            break;
        }
        switch (choice) {
        case MENU_CHOICE_BACK: break;
        case MENU_CHOICE_CANCEL:
            startMenuListClose(g_mc_menu_list);
            play_menu_sfx(2);
            next = 2;
            break;
        case MENU_CHOICE_RETRY: play_menu_sfx(6); break;
        case MENU_CHOICE_ABORT: play_menu_sfx(0); break;
        default:
            play_menu_sfx(1);
            selected = get_menu_byte(&((struct SingleCarReplayMenuState *)state)->entries[choice].index);
            ((struct SingleCarReplayMenuState *)state)->selected = selected;
            startMenuListClose(g_mc_menu_list);
            next = 27;
            break;
        }
        break;
    case REPLAY_MENU_PHASE_DRAW: break;
    }
    return next;
}

/* Read and validate the selected single-car replay, then unpack it and mark the load successful. */
unsigned int handle_single_car_replay_load(int phase, unsigned int *ot)
{
    ScreenTransitionState *state = g_screen_transition_state;
    int index = state->selectedReplayIndex;
    int next = -1;
    ScreenReplayDirectory *dir;
    switch (phase) {
    case REPLAY_MENU_PHASE_INIT:
        dir = &state->replayDir;
        if (card_start_replay_entry_read((unsigned char *)dir, state->cardSlotIndex, index, state->work, state->replayBlockMap)) {
            state->singleMessage = (unsigned)g_global_text_table.loading_data_failed;
            apply_single_screen_transition();
            next = 15;
        } else {
            ScreenProgressMeter *meter = &state->meter;
            int size = index[dir->entries].data_size;
            meter->color_mode = 0x50782c;
            meter->total = (size + 127) & -128;
            menu_reset_meter_slots((struct ResidentSlots *)meter);
            state->messageLine1 = (unsigned)g_global_text_table.loading;
            state->messageLine2 = (unsigned)g_global_text_table.please_do_not_remove_memory_card;
            apply_paired_screen_transition();
        }
        break;
    case REPLAY_MENU_PHASE_UPDATE:
        switch (card_poll_operation_status()) {
        case MENU_CHOICE_SECONDARY:
            level_meter_update(&state->meter, g_card_op_state.count);
            break;
        case MENU_CHOICE_PRIMARY: {
            ScreenCursor *cursor = &state->cursor;
            state->meter.state = -1;
            cursor->timer = ~cursor->duration;
            if (ReadReplayDirectoryEntryData((unsigned)&state->replayDir, index, (unsigned)state->work)) {
                unpack_single_car_replay((unsigned)state->work);
                g_single_car_replay_loaded = 1;
                next = 28;
            } else {
                state->singleMessage = (unsigned)g_global_text_table.loading_failed_2;
                apply_single_screen_transition();
                next = 1;
            }
            break;
        }
        default:
            state->meter.state = -1;
            state->singleMessage = (unsigned)g_global_text_table.loading_data_failed;
            apply_single_screen_transition();
            next = 1;
        }
        break;
    case REPLAY_MENU_PHASE_DRAW:
        level_meter_draw(&state->meter, ot);
        break;
    }
    return next;
}

/* Start the save workflow only on confirmation while the selected card remains ready. */
int handle_start_saving_prompt(int phase)
{
    ScreenTransitionState *state = g_screen_transition_state;
    short selection;
    int choice;
    int next = -1;
    memcpy(&selection, (char *)state + 1444, sizeof(selection));
    choice = selection;
    switch (phase) {
    case REPLAY_MENU_PHASE_INIT: {
        unsigned char *menu = (unsigned char *)state + 1296;
        slot_menu_open(menu);
        menu[125] = 1;
        state->messageLine1 = (unsigned long)g_global_text_table.start_saving;
        state->messageLine2 = (unsigned long)g_empty_menu_text;
        apply_paired_screen_transition();
        break;
    }
    case REPLAY_MENU_PHASE_UPDATE: {
        short *p = (short *)state->cardSlotStatusTable;
        p += state->cardSlotIndex;
        if (*p) {
            slot_menu_begin_close((struct SlotSet *)(1296 + (char *)state));
            next = 3;
        } else {
            switch (choice) {
            case MENU_CHOICE_CANCEL: play_menu_sfx(2); next = 2; break;
            case MENU_CHOICE_PRIMARY: play_menu_sfx(1); next = 31; break;
            case MENU_CHOICE_SECONDARY: play_menu_sfx(1); next = 2; break;
            }
        }
        break;
    }
    case REPLAY_MENU_PHASE_DRAW: break;
    }
    return next;
}
