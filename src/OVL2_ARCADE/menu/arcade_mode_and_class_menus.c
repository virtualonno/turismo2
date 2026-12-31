/*
 * Arcade top-level mode selection, difficulty level menu (with dormant 4th row),
 * vehicle class menu, and stack transition countdowns.
 */
#include "../arcade_hooks_internal.h"
#include "race/race_block_base.h"

struct ArcadeModeDrawContextView {
    unsigned char header[8];
    unsigned int ordering_table;
};

enum {
    ARCADE_MENU_INPUT_IDLE = -4,
    ARCADE_MENU_INPUT_PREVIOUS = -3,
    ARCADE_MENU_INPUT_NEXT = -2,
    ARCADE_MENU_INPUT_CANCEL = -1,
    ARCADE_MENU_SELECTION_FIRST = 0,
    ARCADE_MENU_SELECTION_SECOND = 1,
    ARCADE_MENU_RESULT_IDLE = 0,
    ARCADE_MENU_RESULT_OPEN = 1,
    ARCADE_MENU_RESULT_CLOSE = 2,
    ARCADE_PAIR_ENTRY_MODE_REVERSE = 4,
    ARCADE_PAIR_ENTRY_MODE_STANDARD = 3
};

int arcade_update_stack_countdown(struct ArcadeStack *s)
{
    enum { ARCADE_COUNTDOWN_MODE_FINISHED = 1 };
    struct ArcadeCountdown *p = s->countdown;
    int result = 0;
    if (p->timer > 0 && --p->timer == 0) {
        if (p->mode == ARCADE_COUNTDOWN_MODE_FINISHED) {
            result = 4;
        } else {
            arcade_push_stack_entry(s, (int)g_arcade_countdown_next_entry);
            result = 1;
        }
    }
    return result;
}

void arcade_noop_hook(void)
{
}

void arcade_init_main_menu(unsigned int menu_addr, unsigned int restore)
{
    struct RaceBlockBase *save = (struct RaceBlockBase *)g_race_block_base;
    char *sel = save->selection;
    int selection;
    struct ArcadeCountdown *state;
    unsigned int value;

    selection = sel[0];
    state = ((struct ArcadeStack *)menu_addr)->countdown;
    if (selection >= 4) {
        selection = 0;
    }
    state->timer = GT2_MENU_DELAY_FRAMES;
    arcade_init_menu_list(&g_arcade_main_menu_list);
    g_arcade_main_menu_list.selection = selection;
    if (restore == 0) {
        return;
    }
    value = state->mode;
    g_arcade_main_menu_list.selection = value;
}

unsigned int arcade_update_main_menu(unsigned int menu_addr, unsigned int active)
{
    int *state = (int *)((struct ArcadeStack *)menu_addr)->countdown;
    int result = 0;
    int choice;
    unsigned char *save;
    unsigned int *input;
    int offset;
    if (state[5] > 0 && --state[5] == 0)
        arcade_open_menu_list(&g_arcade_main_menu_list);
    input = (unsigned int *)(menu_addr + 420);
    if (!active)
        input = 0;
    choice = (int)arcade_update_menu_list(&g_arcade_main_menu_list, input);
    switch (choice) {
    case -4:
        play_menu_sfx(0);
        break;
    case -3:
        play_menu_sfx(6);
        break;
    case -2:
        break;
    case -1:
        play_menu_sfx(4);
        arcade_close_menu_list(&g_arcade_main_menu_list);
        result = 2;
        break;
    default:
        save = g_race_block_base;
        offset = 0xbcc4;
        save[offset] = choice;
        if (choice == 1)
            g_arcade_main_menu_race_setting = save[6];
        else
            g_arcade_main_menu_race_setting = save[3];
        play_menu_sfx(3);
        arcade_close_menu_list(&g_arcade_main_menu_list);
        state[6] = choice;
        arcade_push_stack_entry((struct ArcadeStack *)menu_addr, (int)g_arcade_main_menu_stack_entries[choice]);
        result = 1;
        break;
    }
    return result;
}

unsigned int arcade_draw_main_menu(unsigned int menu_addr, unsigned int draw_ctx_addr)
{
    unsigned int text_state;
    unsigned int ot_addr;
    unsigned int result;

    text_state = (unsigned int)((struct ArcadeStack *)menu_addr)->text;
    ot_addr = ((struct ArcadeModeDrawContextView *)draw_ctx_addr)->ordering_table;
    result = arcade_draw_menu_list(&g_arcade_main_menu_list, ot_addr, text_state);
    return result;
}


void arcade_init_race_menu(unsigned int menu_addr, unsigned int override)
{
    struct RaceBlockBase *save = (struct RaceBlockBase *)g_race_block_base;
    struct ArcadeGroupSaveEntry *sel = (struct ArcadeGroupSaveEntry *)((signed char *)save->selection);
    int selection = sel->data[1];
    struct ArcadeCountdown *p = ((struct ArcadeStack *)menu_addr)->countdown;
    unsigned int result;

    if (selection >= 3)
        selection = 0;
    p->timer = GT2_MENU_DELAY_FRAMES;
    arcade_init_menu_list(&g_arcade_race_menu_list);
    g_arcade_race_menu_list.selection = selection;
    if (override) {
        result = p->mode;
        g_arcade_race_menu_list.selection = result;
    }
}


unsigned int arcade_update_race_menu(struct ArcadeStack *s, int active)
{
    struct ArcadeCountdown *p = s->countdown;
    int result = 0;
    int choice;
    signed char *sel;
    struct RaceBlockBase *save;
    unsigned int *input;

    if (p->timer > 0 && --p->timer == 0)
        arcade_open_menu_list(&g_arcade_race_menu_list);
    input = (unsigned int *)((char *)s + 420);
    if (!active)
        input = 0;
    choice = (int)arcade_update_menu_list(&g_arcade_race_menu_list, input);
    switch (choice) {
    case -4:
        play_menu_sfx(0);
        break;
    case -3:
        play_menu_sfx(6);
        break;
    case -2:
        break;
    case -1:
        play_menu_sfx(4);
        arcade_close_menu_list(&g_arcade_race_menu_list);
        result = 2;
        break;
    default:
        play_menu_sfx(3);
        arcade_close_menu_list(&g_arcade_race_menu_list);
        save = (struct RaceBlockBase *)g_race_block_base;
        sel = (signed char *)save->selection;
        p->mode = choice;
        sel[1] = choice;
        g_arcade_race_menu_snapshot.mode = g_arcade_race_menu_option_values[choice];
        switch (choice) {
        case 0:
            *(short *)&g_arcade_selected_entry_mode = 0;
            g_arcade_require_flagged_car = 0;
            arcade_push_stack_entry(s, (int)&g_arcade_level_menu_entry);
            break;
        case 1:
            *(short *)&g_arcade_selected_entry_mode = 2;
            g_arcade_require_flagged_car = 1;
            arcade_push_stack_entry(s, (int)&g_arcade_dirt_menu_entry);
            break;
        case 2:
            *(short *)&g_arcade_selected_entry_mode = 1;
            g_arcade_require_flagged_car = 0;
            arcade_push_stack_entry(s, (int)&g_arcade_class_menu_entry);
            break;
        }
        result = 1;
        g_arcade_race_menu_snapshot.setting = g_arcade_require_flagged_car;
        break;
    }
    return result;
}

unsigned int arcade_draw_race_menu(unsigned int menu_addr, unsigned int draw_ctx_addr)
{
    unsigned int text_state;
    unsigned int ot_addr;
    unsigned int result;

    text_state = (unsigned int)((struct ArcadeStack *)menu_addr)->text;
    ot_addr = ((struct ArcadeModeDrawContextView *)draw_ctx_addr)->ordering_table;
    result = arcade_draw_menu_list(&g_arcade_race_menu_list, ot_addr, text_state);
    return result;
}


void arcade_init_pair_menu(unsigned int menu_addr)
{
    struct RaceBlockBase *save = (struct RaceBlockBase *)g_race_block_base;
    struct ArcadeGroupSaveEntry *sel = (struct ArcadeGroupSaveEntry *)((signed char *)save->selection);
    int selection = sel->data[5];
    struct ArcadeCountdown *p = ((struct ArcadeStack *)menu_addr)->countdown;

    if (selection >= 2)
        selection = 0;
    p->timer = GT2_MENU_DELAY_FRAMES;
    arcade_init_menu_list(&g_arcade_pair_menu_list);
    g_arcade_pair_menu_list.selection = selection;
}


unsigned int arcade_update_pair_menu(unsigned int menu_addr, unsigned int active)
{
    struct ArcadeCountdown *p = ((struct ArcadeStack *)menu_addr)->countdown;
    int result = ARCADE_MENU_RESULT_IDLE;
    int choice;
    unsigned int input;

    if (p->timer > 0 && --p->timer == 0)
        arcade_open_menu_list(&g_arcade_pair_menu_list);
    input = menu_addr + 420;
    if (!active)
        input = 0;
    choice = arcade_update_menu_list(&g_arcade_pair_menu_list, (unsigned int *)input);
    switch (choice) {
    case ARCADE_MENU_INPUT_IDLE:
        play_menu_sfx(0);
        break;
    case ARCADE_MENU_INPUT_PREVIOUS:
        play_menu_sfx(6);
        break;
    case ARCADE_MENU_INPUT_NEXT:
        break;
    case ARCADE_MENU_INPUT_CANCEL:
        play_menu_sfx(4);
        arcade_close_menu_list(&g_arcade_pair_menu_list);
        result = ARCADE_MENU_RESULT_CLOSE;
        break;
    default: {
        play_menu_sfx(3);

        arcade_close_menu_list(&g_arcade_pair_menu_list);
        {
            struct RaceBlockBase *save = (struct RaceBlockBase *)g_race_block_base;
            char *sel = save->selection;
            sel[5] = choice;
        }
        if (choice == ARCADE_MENU_SELECTION_SECOND) {
            *(unsigned short *)&g_arcade_selected_entry_mode = ARCADE_PAIR_ENTRY_MODE_REVERSE;
            g_arcade_require_flagged_car = 1;
        } else {
            *(unsigned short *)&g_arcade_selected_entry_mode = ARCADE_PAIR_ENTRY_MODE_STANDARD;
            g_arcade_require_flagged_car = 0;
        }
        g_arcade_race_menu_snapshot.mode = ARCADE_MENU_SELECTION_FIRST;
        g_arcade_race_menu_snapshot.setting = g_arcade_require_flagged_car;
        arcade_push_stack_entry((struct ArcadeStack *)menu_addr, (int)&g_arcade_pair_car_selection_entry);
        result = ARCADE_MENU_RESULT_OPEN;
        break;
    }
    }
    return result;
}

unsigned int arcade_draw_pair_menu(unsigned int menu_addr, unsigned int draw_ctx_addr)
{
    unsigned int text_state;
    unsigned int ot_addr;
    unsigned int result;

    text_state = (unsigned int)((struct ArcadeStack *)menu_addr)->text;
    ot_addr = ((struct ArcadeModeDrawContextView *)draw_ctx_addr)->ordering_table;
    result = arcade_draw_menu_list(&g_arcade_pair_menu_list, ot_addr, text_state);
    return result;
}

void arcade_init_level_menu(char *stack, int restore)
{
    struct RaceBlockBase *save = (struct RaceBlockBase *)g_race_block_base;
    char *sel = save->selection;
    struct ArcadeCountdown *state = ((struct ArcadeStack *)stack)->countdown;
    int value;
    int index = sel[2];
    if (index >= 4)
        index = 0;
    state->timer = GT2_MENU_DELAY_FRAMES;
    if (arcade_is_fourth_level_available()) {
        if (index >= 4)
            index = 0;
        g_arcade_level_menu_list.count = 4;
        g_arcade_level_menu_list.rows = 4;
        g_arcade_level_menu_list.x = 10;
        g_arcade_level_menu_list.y = 123;
    } else {
        if (index >= 3)
            index = 0;
        g_arcade_level_menu_list.count = 3;
        g_arcade_level_menu_list.rows = 3;
        g_arcade_level_menu_list.x = 20;
        g_arcade_level_menu_list.y = 150;
    }
    arcade_init_menu_list(&g_arcade_level_menu_list);
    g_arcade_level_menu_list.selection = index;
    if (restore) {
        value = g_arcade_race_menu_snapshot.row;
        g_arcade_level_menu_list.selection = value;
    }
}

int arcade_update_level_menu(struct ArcadeStack *stack, int active)
{
    struct ArcadeCountdown *state = stack->countdown;
    int result = 0;
    int choice;
    char *input;
    if (state->timer > 0 && --state->timer == 0)
        arcade_open_menu_list(&g_arcade_level_menu_list);
    input = (char *)stack + 420;
    if (!active)
        input = 0;
    choice = (int)arcade_update_menu_list(&g_arcade_level_menu_list, input);
    switch (choice) {
    case ARCADE_MENU_INPUT_IDLE:
        play_menu_sfx(0);
        break;
    case ARCADE_MENU_INPUT_PREVIOUS:
        play_menu_sfx(6);
        break;
    case ARCADE_MENU_INPUT_NEXT:
        break;
    case ARCADE_MENU_INPUT_CANCEL:
        play_menu_sfx(4);
        arcade_close_menu_list(&g_arcade_level_menu_list);
        result = 2;
        break;
    default:
        play_menu_sfx(3);
        g_arcade_race_menu_snapshot.row = choice;
        {
            struct RaceBlockBase *save = (struct RaceBlockBase *)g_race_block_base;
            char *sel = save->selection;
            sel[2] = choice;
        }
        arcade_close_menu_list(&g_arcade_level_menu_list);
        arcade_push_stack_entry(stack, (int)&g_arcade_class_menu_entry);
        result = 1;
    }
    return result;
}

unsigned int arcade_draw_level_menu(unsigned int menu_addr, unsigned int draw_ctx_addr)
{
    unsigned int text_state;
    unsigned int ot_addr;
    unsigned int result;

    text_state = (unsigned int)((struct ArcadeStack *)menu_addr)->text;
    ot_addr = ((struct ArcadeModeDrawContextView *)draw_ctx_addr)->ordering_table;
    result = arcade_draw_menu_list(&g_arcade_level_menu_list, ot_addr, text_state);
    return result;
}


void arcade_init_class_menu(unsigned int menu_addr)
{
    struct RaceBlockBase *save = g_race_block_base;
    char *sel = save->selection;
    int selection = sel[3];
    struct ArcadeCountdown *state = ((struct ArcadeStack *)menu_addr)->countdown;
    int count;

    if (selection >= 5)
        selection = 0;
    state->timer = GT2_MENU_DELAY_FRAMES;
    if (arcade_has_flagged_primary_entry()) {
        g_arcade_class_menu_list.count = count = 6;
        g_arcade_class_menu_list.items = g_arcade_menu_items_9;
    } else {
        if (--selection < 0)
            selection = 0;
        g_arcade_class_menu_list.count = count = 5;
        g_arcade_class_menu_list.items = g_arcade_menu_items_10;
    }
    if (selection >= count)
        selection = count - 1;
    g_arcade_menu_items_11[0].flags &= 127;
    if (!((struct RaceBlockBase *)g_race_block_base)->first)
        g_arcade_menu_items_11[0].flags |= 128;
    g_arcade_menu_items_11[1].flags &= 127;
    if (!((struct RaceBlockBase *)g_race_block_base)->second)
        g_arcade_menu_items_11[1].flags |= 128;
    arcade_init_menu_list(&g_arcade_class_menu_list);
    g_arcade_class_menu_list.selection = selection;
}

int arcade_update_class_menu(struct ArcadeStack *stack, int choice)
{
    struct ArcadeCountdown *state = stack->countdown;
    int result = 0;

    char *input;
    if (state->timer > 0 && --state->timer == 0)
        arcade_open_menu_list(&g_arcade_class_menu_list);
    input = (char *)stack + 420;
    if (!choice)
        input = 0;
    choice = (int)arcade_update_menu_list(&g_arcade_class_menu_list, input);
    switch (choice) {
    case -4:
        play_menu_sfx(0);
        break;
    case -3:
        play_menu_sfx(6);
        break;
    case -2:
        break;
    case -1:
        play_menu_sfx(4);
        arcade_close_menu_list(&g_arcade_class_menu_list);
        result = 2;
        break;
    case 4:
    case 5: {
        struct RaceBlockBase *save = (struct RaceBlockBase *)g_race_block_base;
        char *sel = save->selection;
        sel[3] = choice;
        play_menu_sfx(3);
        g_arcade_race_menu_snapshot.column = choice;
        g_arcade_race_menu_snapshot.page = choice - 4;
        arcade_close_menu_list(&g_arcade_class_menu_list);
        arcade_push_stack_entry(stack, (int)g_arcade_group_car_selection_entry);
        g_arcade_group_car_selection_entry[4] = (int)g_arcade_menu_strings_2[g_arcade_race_menu_snapshot.page];
        result = 1;
        break;
    }
    default: {
        struct RaceBlockBase *save = (struct RaceBlockBase *)g_race_block_base;
        char *sel = save->selection;
        sel[3] = choice;
        play_menu_sfx(3);
        g_arcade_race_menu_snapshot.column = choice;
        g_arcade_race_menu_snapshot.page = -1;
        arcade_close_menu_list(&g_arcade_class_menu_list);
        g_arcade_class_car_selection_entry[3] = g_arcade_class_caption_labels[choice];
        arcade_push_stack_entry(stack, (int)g_arcade_class_car_selection_entry);
        result = 1;
    }
    }
    return result;
}

unsigned int arcade_draw_class_menu(unsigned int menu_addr, unsigned int draw_ctx_addr)
{
    unsigned int text_state;
    unsigned int ot_addr;
    unsigned int result;

    text_state = (unsigned int)((struct ArcadeStack *)menu_addr)->text;
    ot_addr = ((struct ArcadeModeDrawContextView *)draw_ctx_addr)->ordering_table;
    result = arcade_draw_menu_list(&g_arcade_class_menu_list, ot_addr, text_state);
    return result;
}


void arcade_init_dirt_menu(unsigned int menu_addr)
{
    struct RaceBlockBase *save = (struct RaceBlockBase *)g_race_block_base;
    struct ArcadeGroupSaveEntry *sel = (struct ArcadeGroupSaveEntry *)((signed char *)save->selection);
    int selection = sel->data[4];
    struct ArcadeCountdown *p = ((struct ArcadeStack *)menu_addr)->countdown;

    if (selection >= 3) {
        selection = 0;
    }
    p->timer = GT2_MENU_DELAY_FRAMES;
    g_arcade_menu_items_12[0].flags &= 0x7f;
    if (save->first == 0) {
        g_arcade_menu_items_12[0].flags |= 0x80;
    }
    g_arcade_menu_items_12[1].flags &= 0x7f;
    if (save->second == 0) {
        g_arcade_menu_items_12[1].flags |= 0x80;
    }
    arcade_init_menu_list(&g_arcade_dirt_menu_list);
    g_arcade_dirt_menu_list.selection = selection;
}

int arcade_update_dirt_menu(struct ArcadeStack *stack, int choice)
{
    struct ArcadeCountdown *state = stack->countdown;
    int result = 0;

    char *input;
    if (state->timer > 0 && --state->timer == 0)
        arcade_open_menu_list(&g_arcade_dirt_menu_list);
    input = (char *)stack + 420;
    if (!choice)
        input = 0;
    choice = (int)arcade_update_menu_list(&g_arcade_dirt_menu_list, input);
    switch (choice) {
    case -4:
        play_menu_sfx(0);
        break;
    case -3:
        play_menu_sfx(6);
        break;
    case -2:
        break;
    case -1:
        play_menu_sfx(4);
        arcade_close_menu_list(&g_arcade_dirt_menu_list);
        result = 2;
        break;
    case 4:
    case 5: {
        struct RaceBlockBase *save = (struct RaceBlockBase *)g_race_block_base;
        char *sel = save->selection;
        sel[4] = choice - 3;
        play_menu_sfx(3);
        g_arcade_race_menu_snapshot.column = choice;
        g_arcade_race_menu_snapshot.page = choice - 4;
        arcade_close_menu_list(&g_arcade_dirt_menu_list);
        arcade_push_stack_entry(stack, (int)g_arcade_group_car_selection_entry);
        g_arcade_group_car_selection_entry[4] = (int)g_arcade_menu_strings_2[g_arcade_race_menu_snapshot.page];
        result = 1;
        break;
    }
    default: {
        struct RaceBlockBase *save = (struct RaceBlockBase *)g_race_block_base;
        char *sel = save->selection;
        sel[4] = choice - 6;
        play_menu_sfx(3);
        g_arcade_race_menu_snapshot.column = 6;
        g_arcade_race_menu_snapshot.page = -1;
        arcade_close_menu_list(&g_arcade_dirt_menu_list);
        g_arcade_class_car_selection_entry[3] = 0x2084b6;
        arcade_push_stack_entry(stack, (int)g_arcade_class_car_selection_entry);
        result = 1;
    }
    }
    return result;
}

unsigned int arcade_draw_dirt_menu(unsigned int menu_addr, unsigned int draw_ctx_addr)
{
    unsigned int text_state;
    unsigned int ot_addr;
    unsigned int result;

    text_state = (unsigned int)((struct ArcadeStack *)menu_addr)->text;
    ot_addr = ((struct ArcadeModeDrawContextView *)draw_ctx_addr)->ordering_table;
    result = arcade_draw_menu_list(&g_arcade_dirt_menu_list, ot_addr, text_state);
    return result;
}
