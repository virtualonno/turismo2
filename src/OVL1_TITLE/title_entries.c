#include "title_storage.h"
#include "title_context.h"
#include "gt2_timing.h"
#include "race_game_state.h"
#include "gt2_hud_layout.h"
#include "title_bar_style.h"
#include "title_entry_access.h"
#include "title_pair_list.h"
#include "title_choice.h"
#include "title_entries.h"
#include "title_slot.h"
#include "title_texture.h"


const unsigned char *g_title_choice_prompt TITLE_BSS;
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

struct TitleEntry { unsigned short pad[2], value, gap[9], inverse, tail; };
static inline void title_invert_entry(struct TitleEntry *entry)
{
    entry->inverse = ~entry->value;
}
extern char g_title_apply_choice_text[], g_title_range_choice_texts[], g_title_first_pair_choice_texts[], g_title_second_pair_choice_texts[];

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
#if GT2_EARLY_JP_ARCADE_LAYOUT
        title_set_choice(n, 0, 1, g_title_range_choice_texts + 27);
#else
        title_set_choice(n, 0, 1, g_title_range_choice_texts + 33);
#endif
        n++;
#if GT2_EARLY_JP_ARCADE_LAYOUT
        title_set_choice(n, 0, 2, g_title_range_choice_texts + 61);
#else
        title_set_choice(n, 0, 2, g_title_range_choice_texts + 80);
#endif
        n++;
    }
    if (title_entry_is_first_slot_enabled(slot)) {
        g_title_first_pair_choice_enabled = 1;
        title_set_choice(n, 1, 0, g_title_first_pair_choice_texts);
        n++;
#if GT2_EARLY_JP_ARCADE_LAYOUT
        title_set_choice(n, 1, 1, g_title_first_pair_choice_texts + 38);
#else
        title_set_choice(n, 1, 1, g_title_first_pair_choice_texts + 49);
#endif
        n++;
    }
    if (title_entry_is_second_slot_enabled(slot)) {
        g_title_second_pair_choice_enabled = 1;
        title_set_choice(n, 2, 0, g_title_second_pair_choice_texts);
        n++;
#if GT2_EARLY_JP_ARCADE_LAYOUT
        title_set_choice(n, 2, 1, g_title_second_pair_choice_texts + 35);
#else
        title_set_choice(n, 2, 1, g_title_second_pair_choice_texts + 43);
#endif
        n++;
    }
    entry = &g_title_slot_choices[n++];
    entry->group = 3;
    entry->text = g_title_apply_choice_text;
    g_title_slot_choice_count = n;
    return n >= 2;
}

struct TitlePairList;
struct TitleGauge { int words[6]; short inverse, tail; };
static struct TitleGauge s_title_gauge, s_title_first_pair_gauge, s_title_second_pair_gauge;

void title_choice_menu_init(void *menuStorage, int arg1)
{
    struct TitleGaugeMenu {
        short choice, slot, mode, reserved;
        int range[5], first[2], second[2];
        struct TitleGauge gauge[3];
    } *menu = menuStorage;
    struct TitlePairList *list;
    unsigned char *base = (unsigned char *)&g_game_state;

    menu->mode = 3;
    menu->slot = arg1;
    list = (struct TitlePairList *)(base + arg1 * 82 + 72);
    title_read_range(list, menu->range, title_entry_get_slot(arg1));
    title_read_pair(list, menu->first, title_entry_get_first_slot(arg1));
    title_read_pair(list, menu->second, title_entry_get_second_slot(arg1));
    menu->gauge[0] = s_title_gauge;
    menu->gauge[0].inverse = 0;
    menu->gauge[1] = s_title_first_pair_gauge;
    menu->gauge[1].inverse = 0;
    menu->gauge[2] = s_title_second_pair_gauge;
    menu->gauge[2].inverse = 0;
}

void title_choice_menu_reset(TitleEntryGroup *arg1)
{
    unsigned int var1;

    var1 = (unsigned int)(int)arg1->slot;
    title_choice_menu_init(arg1, var1);
    arg1->rangeGaugeInverse = 0;
    arg1->firstPairGaugeInverse = 0;
    arg1->secondPairGaugeInverse = 0;
}

void title_choice_menu_invert_gauges(char *p)
{
    title_invert_entry((struct TitleEntry *)(p + 44));
    title_invert_entry((struct TitleEntry *)(p + 72));
    title_invert_entry((struct TitleEntry *)(p + 100));
}

struct TitleChoiceMenu {
    short choice, slot, mode, reserved;
    int range[5], first[2], second[2];
};
extern unsigned char g_title_range_first_limit_prompt[];
struct TitlePairList;
inline void title_set_choice(int n, int group, int index, char *text);
static int title_build_slot_choices(int slot);
void title_choice_menu_close(unsigned int arg1)
{
    *(unsigned short *)(void *)(4 + arg1) = 3;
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
        menu->mode = 0;
        g_title_choice_prompt = g_title_range_first_limit_prompt;
    } else {
        menu->mode = 2;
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

struct PadVibSource;
struct PadPortEntry {
    unsigned char align_pending;
    unsigned char act_count;
    unsigned char act[6];
};
#include "pad_ports.h"
extern struct PadPorts g_pad_ports_state;
struct TitlePadState { unsigned int held, pressed, released, repeat; };
struct TitlePlayer {
    unsigned char pad[2];
#if GT2_EARLY_JP_ARCADE_LAYOUT
    short state;
    unsigned char rest[96];
#else
    unsigned char state;
    unsigned char rest[97];
#endif
};
struct TitleChoiceContext {
    char pad[220];
    struct TitlePlayer players[2];
    struct TitlePadState pads[2];
};
extern unsigned char g_title_second_range_limit_prompt[];
void menu_advance_gauge_transition(void *);
void set_sound_mode(int index);

int title_choice_menu_handle_input(struct TitleChoiceMenu *menu, void *inputState)
{
    struct TitleChoiceContext *ctx = (struct TitleChoiceContext *)g_title_menu_ptr;
    int slot = menu->slot;
    struct TitlePlayer *player = &ctx->players[slot];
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
    if (menu->mode == 3)
        return -1;
    if (player->state != 2) {
        set_sound_mode(0);
        menu->mode = 3;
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
    case 0:
        buttons = pad->pressed | other->pressed;
        if (buttons & 0x11000) {
            g_title_choice_prompt = g_title_second_range_limit_prompt;
            g_title_range_first_limit = (unsigned short)g_title_range_raw_input;
            menu->mode = 1;
            TitlePrepareChoicePromptGlyphs();
            set_sound_mode(1);
            return -1;
        }
        if (buttons & 0x500) {
            set_sound_mode(2);
            menu->mode = 3;
            return -2;
        }
        break;
    case 1:
        buttons = pad->pressed | peer->pressed;
        if (buttons & 0x11000) {
            g_title_range_second_limit = (unsigned short)g_title_range_raw_input;
            title_set_range_limits(menu->range, g_title_range_first_limit, g_title_range_second_limit);
            menu->mode = 2;
            set_sound_mode(1);
            g_title_choice_prompt = (const unsigned char *)g_title_slot_choices[menu->choice].text;
            TitlePrepareChoicePromptGlyphs();
            return -1;
        }
        if (buttons & 0x500) {
            set_sound_mode(2);
            menu->mode = 3;
            return -2;
        }
        break;
    case 2:
        choice = menu->choice;
        group = g_title_slot_choices[choice].group;
        input = pad->pressed;
        delta = 0;
        if (group == 3 && (input & 0xa00)) {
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
            case 0: {
                int *range = menu->range;
                int width;
                int value;
                width = range[0];
                value = (unsigned short)g_title_range_raw_input;
                width = value - width;
                if (width < 0)
                    width = -width;
                switch (g_title_slot_choices[menu->choice].index) {
                case 0: title_set_range_center(range, value); break;
                case 1: title_set_range_outer_radius(range, width); break;
                case 2: title_set_range_inner_radius(range, width); break;
                }
                set_sound_mode(1);
                break;
            }
            case 1:
                switch (g_title_slot_choices[menu->choice].index) {
                case 0: title_set_pair_endpoint(menu->first, (unsigned short)g_title_first_pair_raw_input); break;
                case 1: title_set_pair_split(menu->first, (unsigned short)g_title_first_pair_raw_input); break;
                }
                set_sound_mode(1);
                break;
            case 2:
                switch (g_title_slot_choices[menu->choice].index) {
                case 0: title_set_pair_endpoint(menu->second, (unsigned short)g_title_second_pair_raw_input); break;
                case 1: title_set_pair_split(menu->second, (unsigned short)g_title_second_pair_raw_input); break;
                }
                set_sound_mode(1);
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
            case 0:
                switch (g_title_slot_choices[menu->choice].index) {
                case 0:
                    values = menu->range;
                    title_set_range_center(values, values[0] + delta);
                    break;
                case 1:
                    values = menu->range;
                    title_set_range_outer_radius(values, values[1] + delta);
                    break;
                case 2:
                    values = menu->range;
                    title_set_range_inner_radius(values, values[2] + delta);
                    break;
                }
                set_sound_mode(5);
                break;
            case 1:
                switch (g_title_slot_choices[menu->choice].index) {
                case 0:
                    values = menu->first;
                    title_set_pair_endpoint(values, values[0] + delta);
                    break;
                case 1:
                    values = menu->first;
                    title_set_pair_split(values, values[1] + delta);
                    break;
                }
                set_sound_mode(5);
                break;
            case 2:
                switch (g_title_slot_choices[menu->choice].index) {
                case 0:
                    values = menu->second;
                    title_set_pair_endpoint(values, values[0] + delta);
                    break;
                case 1:
                    values = menu->second;
                    title_set_pair_split(values, values[1] + delta);
                    break;
                }
                set_sound_mode(5);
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
            set_sound_mode(6);
            g_title_choice_prompt = (const unsigned char *)g_title_slot_choices[menu->choice].text;
            TitlePrepareChoicePromptGlyphs();
        }
        break;
    }
    return -1;
}
static struct TitleGauge s_title_gauge = {
    { 1835136, GT2_REFRESH_HZ * 2 / 15, 36197540, 2580, 9737364, 0 },
    0,
    0,
};
static struct TitleGauge s_title_first_pair_gauge = {
    { 1835136, GT2_REFRESH_HZ * 2 / 15, 33625814, 20, 9737364, 0 },
    0,
    0,
};
static struct TitleGauge s_title_second_pair_gauge = {
    { 1835136, GT2_REFRESH_HZ * 2 / 15, 47456270, 1310720, 9737364, 0 },
    0,
    0,
};
