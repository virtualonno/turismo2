#include "gt2_text_layout.h"
#include "../title_storage.h"
#include "title_ui/title_selection_types.h"
#include "../title_context.h"
#include "gt2_timing.h"
#include "race/race_game_state.h"
#include "gt2_hud_layout.h"
#include "title_ui/title_bar_style.h"
#include "title/title_entry_access.h"
#include "title/title_pair_list.h"
#include "title_ui/title_choice.h"
#include "title/title_entries.h"
#include "title/title_slot.h"
#include "title_ui/title_texture.h"
#include "pad/pad_ports.h"
#include "../title_internal.h"

enum {
    TITLE_CHOICE_GROUP_NONE = 0,
    TITLE_CHOICE_GROUP_MAIN = 1,
    TITLE_CHOICE_GROUP_SECONDARY = 2,
    TITLE_CHOICE_GROUP_CARS = 3,
    TITLE_CHOICE_MENU_MODE_RANGE = 0,
    TITLE_CHOICE_MENU_MODE_ACTIVE = 1,
    TITLE_CHOICE_MENU_MODE_SLOT = 2,
    TITLE_CHOICE_MENU_MODE_COMPLETE = 3,
    TITLE_CHOICE_SELECTION_CANCEL = -1,
    TITLE_CHOICE_SELECTION_BACK = -2,
    TITLE_ENTRIES_INDEX_FIRST = 0,
    TITLE_ENTRIES_INDEX_SECOND = 1,
    TITLE_ENTRIES_INDEX_THIRD = 2
};


struct TitleSelection g_title_player1_selection TITLE_BSS8;
struct TitleSelection g_title_player2_selection TITLE_BSS8;
const unsigned char *g_title_choice_prompt TITLE_BSS8;
struct TitleChoice g_title_slot_choices[16] TITLE_BSS8;
int g_title_slot_choice_count TITLE_BSS;
int g_title_range_choice_enabled TITLE_BSS;
int g_title_first_pair_choice_enabled TITLE_BSS;
int g_title_second_pair_choice_enabled TITLE_BSS;
short g_title_range_raw_input TITLE_BSS;
short g_title_first_pair_raw_input TITLE_BSS;
short g_title_second_pair_raw_input TITLE_BSS;
int g_title_range_first_limit TITLE_BSS;
int g_title_range_second_limit TITLE_BSS;

static inline void title_invert_entry(TitleFourColorToggle *entry)
{
    entry->mask = ~entry->cur;
}

static inline void title_set_choice(int n, int group, int index, char *text)
{
    struct TitleChoice *entry = &g_title_slot_choices[n];
    entry->group = group;
    entry->index = index;
    entry->text = text;
}

static int title_build_slot_choices(int slot)
{
    int n = 0;
    int state;
    struct TitleChoice *entry;
    g_title_range_choice_enabled = 0;
    g_title_first_pair_choice_enabled = 0;
    g_title_second_pair_choice_enabled = 0;
    state = *GT2_TITLE_SLOT_INDEX_PTR(g_title_menu_ptr, slot);
    if (state != 2) { g_title_slot_choice_count = 0; return 0; }
    if (title_entry_is_slot_code_enabled(slot)) {
        g_title_range_choice_enabled = 1;
        title_set_choice(n, 0, 0, g_title_range_choice_texts);
        n++;
        title_set_choice(n, 0, 1, g_title_range_choice_texts + GT2_TITLE_RANGE_SECOND_OFFSET);
        n++;
        title_set_choice(n, 0, 2, g_title_range_choice_texts + GT2_TITLE_RANGE_THIRD_OFFSET);
        n++;
    }
    if (title_entry_is_first_slot_enabled(slot)) {
        g_title_first_pair_choice_enabled = 1;
        title_set_choice(n, 1, 0, g_title_first_pair_choice_texts);
        n++;
        title_set_choice(n, 1, 1, g_title_first_pair_choice_texts + GT2_TITLE_FIRST_PAIR_OFFSET);
        n++;
    }
    if (title_entry_is_second_slot_enabled(slot)) {
        g_title_second_pair_choice_enabled = 1;
        title_set_choice(n, 2, 0, g_title_second_pair_choice_texts);
        n++;
        title_set_choice(n, 2, 1, g_title_second_pair_choice_texts + GT2_TITLE_SECOND_PAIR_OFFSET);
        n++;
    }
    entry = &g_title_slot_choices[n++];
    entry->group = TITLE_CHOICE_GROUP_CARS;
    entry->text = g_title_apply_choice_text;
    g_title_slot_choice_count = n;
    return n >= 2;
}

struct TitlePairList;
static TitleFourColorToggle s_title_gauge, s_title_first_pair_gauge, s_title_second_pair_gauge;

void title_choice_menu_init(TitleEntryGroup *menuStorage, int slot)
{
    struct TitleGaugeMenu *menu = (struct TitleGaugeMenu *)menuStorage;
    struct TitlePairList *list;
    unsigned char *base = (unsigned char *)&g_game_state;

    menu->mode = TITLE_CHOICE_MENU_MODE_COMPLETE;
    menu->slot = slot;
    list = (struct TitlePairList *)(base + slot * 82 + 72);
    title_read_range(list, menu->range, title_entry_get_slot(slot));
    title_read_pair(list, menu->first, title_entry_get_first_slot(slot));
    title_read_pair(list, menu->second, title_entry_get_second_slot(slot));
    menu->gauge[0] = s_title_gauge;
    menu->gauge[0].mask = 0;
    menu->gauge[1] = s_title_first_pair_gauge;
    menu->gauge[1].mask = 0;
    menu->gauge[2] = s_title_second_pair_gauge;
    menu->gauge[2].mask = 0;
}

void title_choice_menu_reset(TitleEntryGroup *entryGroup)
{
    unsigned int slot;

    slot = (unsigned int)(int)entryGroup->slot;
    title_choice_menu_init(entryGroup, slot);
    entryGroup->rangeGaugeInverse = 0;
    entryGroup->firstPairGaugeInverse = 0;
    entryGroup->secondPairGaugeInverse = 0;
}

void title_choice_menu_invert_gauges(char *p)
{
    title_invert_entry((TitleFourColorToggle *)(p + 44));
    title_invert_entry((TitleFourColorToggle *)(p + 72));
    title_invert_entry((TitleFourColorToggle *)(p + 100));
}

struct TitlePairList;
inline void title_set_choice(int n, int group, int index, char *text);
static int title_build_slot_choices(int slot);
void title_choice_menu_close(unsigned int menu_addr)
{
    ((struct TitleChoiceMenu *)menu_addr)->mode = 3;
}

int title_choice_menu_open(struct TitleChoiceMenu *menu)
{
    unsigned char *slot;
    struct TitlePairList *list;
    int result = title_build_slot_choices(menu->slot);
    if ((result ^= 1) != 0)
        return 0;
    g_title_range_raw_input = 0;
    g_title_first_pair_raw_input = 0;
    menu->choice = 0;
    g_title_second_pair_raw_input = 0;
    if (g_title_range_choice_enabled) {
        menu->mode = TITLE_CHOICE_MENU_MODE_RANGE;
        g_title_choice_prompt = g_title_range_first_limit_prompt;
    } else {
        menu->mode = TITLE_CHOICE_MENU_MODE_SLOT;
        g_title_choice_prompt = (unsigned char *)g_title_slot_choices[menu->choice].text;
    }
    TitlePrepareChoicePromptGlyphs();
    slot = (unsigned char *)&g_game_state + menu->slot * 82;
    list = (struct TitlePairList *)(72 + slot);
    title_read_range(list, menu->range, title_entry_get_slot(menu->slot));
    title_read_pair(list, menu->first, title_entry_get_first_slot(menu->slot));
    title_read_pair(list, menu->second, title_entry_get_second_slot(menu->slot));
    return 1;
}


/* Polls dual-analog deadzone and sensitivity calibration sliders on the title
 * controller setup page, updating live axis ranges and bar transitions. */
int title_choice_menu_handle_input(struct TitleChoiceMenu *menu, unsigned int *inputState)
{
    struct TitleChoiceContext *ctx = (struct TitleChoiceContext *)g_title_menu_ptr;
    int slot = menu->slot;
    struct TitlePlayerPad *player = &ctx->players[slot];
    struct TitlePadState *pad = &ctx->pads[slot];
    struct TitlePadState *other = &ctx->pads[1 - slot];
    struct TitlePadState *peer = other;
    struct PadPorts *ports = &g_pad_ports_state;
    unsigned char *raw = ports->raw[slot];
    int i;
    int delta;
    int choice;
    int group;
    unsigned int buttons;
    int *values;
    unsigned int input;
    struct TitlePairList *list;
    unsigned char *record;

    menu_advance_gauge_transition((char *)menu + 44);
    menu_advance_gauge_transition((char *)menu + 72);
    menu_advance_gauge_transition((char *)menu + 100);
    if (menu->mode == TITLE_CHOICE_MENU_MODE_COMPLETE)
        return -1;
    if (player->state != 2) {
        play_menu_sfx(0);
        menu->mode = TITLE_CHOICE_MENU_MODE_COMPLETE;
        return -2;
    }
    i = title_entry_get_slot(menu->slot);
    if (i >= 0)
        g_title_range_raw_input = raw[i + 4];
    i = title_entry_get_first_slot(menu->slot);
    if (i >= 0)
        g_title_first_pair_raw_input = raw[i + 4];
    i = title_entry_get_second_slot(menu->slot);
    if (i >= 0)
        g_title_second_pair_raw_input = raw[i + 4];
    switch (menu->mode) {
    case TITLE_ENTRIES_INDEX_FIRST:
        buttons = pad->pressed | other->pressed;
        if (buttons & 0x11000) {
            g_title_choice_prompt = g_title_second_range_limit_prompt;
            g_title_range_first_limit = (unsigned short)g_title_range_raw_input;
            menu->mode = TITLE_CHOICE_MENU_MODE_ACTIVE;
            TitlePrepareChoicePromptGlyphs();
            play_menu_sfx(1);
            return -1;
        }
        if (buttons & 0x500) {
            play_menu_sfx(2);
            menu->mode = TITLE_CHOICE_MENU_MODE_COMPLETE;
            return -2;
        }
        break;
    case TITLE_ENTRIES_INDEX_SECOND:
        buttons = pad->pressed | peer->pressed;
        if (buttons & 0x11000) {
            g_title_range_second_limit = (unsigned short)g_title_range_raw_input;
            title_set_range_limits(menu->range, g_title_range_first_limit, g_title_range_second_limit);
            menu->mode = TITLE_CHOICE_MENU_MODE_SLOT;
            play_menu_sfx(1);
            g_title_choice_prompt = (const unsigned char *)g_title_slot_choices[menu->choice].text;
            TitlePrepareChoicePromptGlyphs();
            return -1;
        }
        if (buttons & 0x500) {
            play_menu_sfx(2);
            menu->mode = TITLE_CHOICE_MENU_MODE_COMPLETE;
            return -2;
        }
        break;
    case TITLE_ENTRIES_INDEX_THIRD:
        choice = menu->choice;
        group = g_title_slot_choices[choice].group;
        input = pad->pressed;
        delta = 0;
        if (group == TITLE_CHOICE_GROUP_CARS && (input & 0xa00)) {
            record = (unsigned char *)&g_game_state + menu->slot * 82;
            list = (struct TitlePairList *)(72 + record);
            title_write_range(list, menu->range, title_entry_get_slot(menu->slot));
            title_write_pair(list, menu->first, title_entry_get_first_slot(menu->slot));
            title_write_pair(list, menu->second, title_entry_get_second_slot(menu->slot));
            menu->mode = group;
            return 0;
        }
        if (input & 0x11000) {
            switch (g_title_slot_choices[menu->choice].group) {
            case TITLE_ENTRIES_INDEX_FIRST: {
                int *range = menu->range;
                int width;
                int value;
                width = range[0];
                value = (unsigned short)g_title_range_raw_input;
                width = value - width;
                if (width < 0)
                    width = -width;
                switch (g_title_slot_choices[menu->choice].index) {
                case TITLE_ENTRIES_INDEX_FIRST: title_set_range_center(range, value); break;
                case TITLE_ENTRIES_INDEX_SECOND: title_set_range_outer_radius(range, width); break;
                case TITLE_ENTRIES_INDEX_THIRD: title_set_range_inner_radius(range, width); break;
                }
                play_menu_sfx(1);
                break;
            }
            case TITLE_ENTRIES_INDEX_SECOND:
                switch (g_title_slot_choices[menu->choice].index) {
                case TITLE_ENTRIES_INDEX_FIRST: title_set_pair_endpoint(menu->first, (unsigned short)g_title_first_pair_raw_input); break;
                case TITLE_ENTRIES_INDEX_SECOND: title_set_pair_split(menu->first, (unsigned short)g_title_first_pair_raw_input); break;
                }
                play_menu_sfx(1);
                break;
            case TITLE_ENTRIES_INDEX_THIRD:
                switch (g_title_slot_choices[menu->choice].index) {
                case TITLE_ENTRIES_INDEX_FIRST: title_set_pair_endpoint(menu->second, (unsigned short)g_title_second_pair_raw_input); break;
                case TITLE_ENTRIES_INDEX_SECOND: title_set_pair_split(menu->second, (unsigned short)g_title_second_pair_raw_input); break;
                }
                play_menu_sfx(1);
                break;
            }
        }
        input = pad->pressed | pad->repeat;
        if (input & 4)
            delta--;
        if (input & 8)
            delta++;
        if (delta != 0) {
            switch (g_title_slot_choices[menu->choice].group) {
            case TITLE_ENTRIES_INDEX_FIRST:
                switch (g_title_slot_choices[menu->choice].index) {
                case TITLE_ENTRIES_INDEX_FIRST:
                    values = menu->range;
                    title_set_range_center(values, values[0] + delta);
                    break;
                case TITLE_ENTRIES_INDEX_SECOND:
                    values = menu->range;
                    title_set_range_outer_radius(values, values[1] + delta);
                    break;
                case TITLE_ENTRIES_INDEX_THIRD:
                    values = menu->range;
                    title_set_range_inner_radius(values, values[2] + delta);
                    break;
                }
                play_menu_sfx(5);
                break;
            case TITLE_ENTRIES_INDEX_SECOND:
                switch (g_title_slot_choices[menu->choice].index) {
                case TITLE_ENTRIES_INDEX_FIRST:
                    values = menu->first;
                    title_set_pair_endpoint(values, values[0] + delta);
                    break;
                case TITLE_ENTRIES_INDEX_SECOND:
                    values = menu->first;
                    title_set_pair_split(values, values[1] + delta);
                    break;
                }
                play_menu_sfx(5);
                break;
            case TITLE_ENTRIES_INDEX_THIRD:
                switch (g_title_slot_choices[menu->choice].index) {
                case TITLE_ENTRIES_INDEX_FIRST:
                    values = menu->second;
                    title_set_pair_endpoint(values, values[0] + delta);
                    break;
                case TITLE_ENTRIES_INDEX_SECOND:
                    values = menu->second;
                    title_set_pair_split(values, values[1] + delta);
                    break;
                }
                play_menu_sfx(5);
                break;
            }
        }
        input = pad->pressed | pad->repeat;
        if (input & 1) {
            choice--;
            if (choice < 0)
                choice = g_title_slot_choice_count - 1;
        }
        if (input & 2) {
            choice++;
            if (choice >= g_title_slot_choice_count)
                choice = 0;
        }
        if (menu->choice != choice) {
            menu->choice = choice;
            play_menu_sfx(6);
            g_title_choice_prompt = (const unsigned char *)g_title_slot_choices[menu->choice].text;
            TitlePrepareChoicePromptGlyphs();
        }
        break;
    }
    return -1;
}
static TitleFourColorToggle s_title_gauge = {
    128, 28, GT2_REFRESH_HZ * 2 / 15, 0, { 0x022854a4, 0x00000a14, 0x00949494, 0 }, 0, 0,
};
static TitleFourColorToggle s_title_first_pair_gauge = {
    128, 28, GT2_REFRESH_HZ * 2 / 15, 0, { 0x020116d6, 0x00000014, 0x00949494, 0 }, 0, 0,
};
static TitleFourColorToggle s_title_second_pair_gauge = {
    128, 28, GT2_REFRESH_HZ * 2 / 15, 0, { 0x02d4200e, 0x00140000, 0x00949494, 0 }, 0, 0,
};
