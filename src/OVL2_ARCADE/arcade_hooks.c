struct ArcadeFontTable;
#include "gt2_config.h"
#include "gt2_hud_layout.h"
#include "gt2_units.h"
#include "arcade_record_pair.h"
#include "arcade_car_loader.h"
#include "arcade_car_info.h"
#include "arcade_entry_modes.h"
#include "arcade_entry.h"
#include "arcade_hooks.h"
#include "arcade_menu_data.h"
#include "arcade_list.h"
#include "arcade_pair_state.h"
#include "arcade_record_view.h"
#include "arcade_selection.h"
#include "arcade_sequence.h"
#include "arcade_course_spec.h"
#include "gt2_timing.h"
#include "screen_transition.h"
#include <memory.h>
#include "arcade_record_menu.h"

struct ArcadeStack;
struct ArcadeCountdown { int pad[5]; int timer, mode; };
static int g_arcade_countdown_next_entry[21];

int arcade_update_stack_countdown(struct ArcadeStack *s)
{
    struct ArcadeCountdown *p = *(struct ArcadeCountdown **)(456 + (char *)s);
    int result = 0;
    if (p->timer > 0 && --p->timer == 0) {
        if (p->mode == 1) {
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

typedef struct {
    unsigned char pad_0x0[20];
    unsigned int field_0x14;
    unsigned int field_0x18;
} ArcadeMainMenuState;

extern unsigned char g_race_block_base;
void arcade_init_main_menu(unsigned int arg1, unsigned int arg2)
{
    struct SaveData { char pad[0xbcc4]; char selection[8]; };
    struct SaveData *save = (struct SaveData *)&g_race_block_base;
    char *sel = save->selection;
    int selection;
    ArcadeMainMenuState *state;
    unsigned int value;

    selection = sel[0];
    state = (ArcadeMainMenuState *)*(unsigned int *)(void *)(arg1 + 456);
    if (selection >= 4) {
        selection = 0;
    }
    state->field_0x14 = GT2_MENU_DELAY_FRAMES;
    arcade_init_menu_list(&g_arcade_main_menu_list);
    g_arcade_main_menu_list.selection = selection;
    if (arg2 == 0) {
        return;
    }
    value = state->field_0x18;
    g_arcade_main_menu_list.selection = value;
}

extern short g_arcade_main_menu_race_setting;
extern void set_sound_mode(int);
unsigned int arcade_update_main_menu(unsigned int arg1, unsigned int arg2)
{
    int *state = *(int **)(456 + arg1);
    int result = 0;
    int choice;
    unsigned char *save;
    void *input;
    int offset;
    if (state[5] > 0 && --state[5] == 0)
        arcade_open_menu_list(&g_arcade_main_menu_list);
    input = (void *)(arg1 + 420);
    if (!arg2)
        input = 0;
    choice = (int)arcade_update_menu_list(&g_arcade_main_menu_list, input);
    switch (choice) {
    case -4:
        set_sound_mode(0);
        break;
    case -3:
        set_sound_mode(6);
        break;
    case -2:
        break;
    case -1:
        set_sound_mode(4);
        arcade_close_menu_list(&g_arcade_main_menu_list);
        result = 2;
        break;
    default:
        save = &g_race_block_base;
        offset = 0xbcc4;
        save[offset] = choice;
        if (choice == 1)
            g_arcade_main_menu_race_setting = save[6];
        else
            g_arcade_main_menu_race_setting = save[3];
        set_sound_mode(3);
        arcade_close_menu_list(&g_arcade_main_menu_list);
        state[6] = choice;
        arcade_push_stack_entry((struct ArcadeStack *)arg1, (int)g_arcade_main_menu_stack_entries[choice]);
        result = 1;
        break;
    }
    return result;
}

unsigned int arcade_draw_main_menu(unsigned int arg1, unsigned int arg2)
{
    unsigned int var1;
    unsigned int var2;
    unsigned int var3;

    var1 = *(unsigned int *)(void *)(452 + arg1);
    var2 = *(unsigned int *)(void *)(arg2 + 8);
    var3 = arcade_draw_menu_list(&g_arcade_main_menu_list, var2, var1);
    return var3;
}


void arcade_init_race_menu(unsigned int arg1, unsigned int override)
{
    struct SaveData {
        unsigned char pad[0xbcc4];
        signed char sel[8];
    };
    struct SaveData *save = (struct SaveData *)&g_race_block_base;
    signed char *sel = save->sel;
    int selection = sel[1];
    struct ArcadeCountdown *p = *(struct ArcadeCountdown **)(arg1 + 456);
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

typedef struct {
    unsigned char pad_0x0[2];
    unsigned char field_0x2;
    unsigned char pad_0x3[713];
    unsigned int field_0x2cc;
} ArcadeRaceMenuSnapshot;
extern int g_arcade_level_menu_entry[];
extern int g_arcade_class_menu_entry[];
extern int g_arcade_dirt_menu_entry[];
extern int g_arcade_require_flagged_car;
extern short g_arcade_selected_entry_mode;
extern ArcadeRaceMenuSnapshot g_arcade_race_menu_snapshot;
void set_sound_mode(int);

unsigned int arcade_update_race_menu(struct ArcadeStack *s, int active)
{
    struct SaveData {
        unsigned char pad[0xbcc4];
        signed char sel[8];
    };
    struct ArcadeCountdown *p = *(struct ArcadeCountdown **)(456 + (char *)s);
    int result = 0;
    int choice;
    signed char *sel;
    struct SaveData *save;
    void *input;

    if (p->timer > 0 && --p->timer == 0)
        arcade_open_menu_list(&g_arcade_race_menu_list);
    input = (char *)s + 420;
    if (!active)
        input = 0;
    choice = (int)arcade_update_menu_list(&g_arcade_race_menu_list, input);
    switch (choice) {
    case -4:
        set_sound_mode(0);
        break;
    case -3:
        set_sound_mode(6);
        break;
    case -2:
        break;
    case -1:
        set_sound_mode(4);
        arcade_close_menu_list(&g_arcade_race_menu_list);
        result = 2;
        break;
    default:
        set_sound_mode(3);
        arcade_close_menu_list(&g_arcade_race_menu_list);
        save = (struct SaveData *)&g_race_block_base;
        sel = save->sel;
        p->mode = choice;
        sel[1] = choice;
        g_arcade_race_menu_snapshot.field_0x2 = g_arcade_race_menu_option_values[choice];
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
        g_arcade_race_menu_snapshot.field_0x2cc = g_arcade_require_flagged_car;
        break;
    }
    return result;
}

unsigned int arcade_draw_race_menu(unsigned int arg1, unsigned int arg2)
{
    unsigned int var1;
    unsigned int var2;
    unsigned int var3;

    var1 = *(unsigned int *)(void *)(452 + arg1);
    var2 = *(unsigned int *)(void *)(arg2 + 8);
    var3 = arcade_draw_menu_list(&g_arcade_race_menu_list, var2, var1);
    return var3;
}


void arcade_init_pair_menu(unsigned int arg1)
{
    struct SaveData {
        unsigned char pad[0xbcc4];
        signed char sel[8];
    };
    struct SaveData *save = (struct SaveData *)&g_race_block_base;
    signed char *sel = save->sel;
    int selection = sel[5];
    struct ArcadeCountdown *p = *(struct ArcadeCountdown **)(arg1 + 456);

    if (selection >= 2)
        selection = 0;
    p->timer = GT2_MENU_DELAY_FRAMES;
    arcade_init_menu_list(&g_arcade_pair_menu_list);
    g_arcade_pair_menu_list.selection = selection;
}

extern int g_arcade_pair_car_selection_entry[];

unsigned int arcade_update_pair_menu(unsigned int arg1, unsigned int arg2)
{
    struct SaveData { char pad[0xbcc4]; char selection[8]; };
    struct ArcadeCountdown *p = *(struct ArcadeCountdown **)(456 + arg1);
    int result = 0;
    int choice;
    unsigned int input;

    if (p->timer > 0 && --p->timer == 0)
        arcade_open_menu_list(&g_arcade_pair_menu_list);
    input = arg1 + 420;
    if (!arg2)
        input = 0;
    choice = arcade_update_menu_list(&g_arcade_pair_menu_list, input);
    switch (choice) {
    case -4:
        set_sound_mode(0);
        break;
    case -3:
        set_sound_mode(6);
        break;
    case -2:
        break;
    case -1:
        set_sound_mode(4);
        arcade_close_menu_list(&g_arcade_pair_menu_list);
        result = 2;
        break;
    default: {
        set_sound_mode(3);

        arcade_close_menu_list(&g_arcade_pair_menu_list);
        {
            struct SaveData *save = (struct SaveData *)&g_race_block_base;
            char *sel = save->selection;
            sel[5] = choice;
        }
        if (choice == 1) {
            *(unsigned short *)&g_arcade_selected_entry_mode = 4;
            g_arcade_require_flagged_car = 1;
        } else {
            *(unsigned short *)&g_arcade_selected_entry_mode = 3;
            g_arcade_require_flagged_car = 0;
        }
        g_arcade_race_menu_snapshot.field_0x2 = 0;
        g_arcade_race_menu_snapshot.field_0x2cc = g_arcade_require_flagged_car;
        arcade_push_stack_entry((struct ArcadeStack *)arg1, (int)&g_arcade_pair_car_selection_entry);
        result = 1;
        break;
    }
    }
    return result;
}

unsigned int arcade_draw_pair_menu(unsigned int arg1, unsigned int arg2)
{
    unsigned int var1;
    unsigned int var2;
    unsigned int var3;

    var1 = *(unsigned int *)(void *)(452 + arg1);
    var2 = *(unsigned int *)(void *)(arg2 + 8);
    var3 = arcade_draw_menu_list(&g_arcade_pair_menu_list, var2, var1);
    return var3;
}

static unsigned int arcade_is_fourth_level_available(void);
void arcade_init_level_menu(char *stack, int restore)
{
    struct SaveData { char pad[0xbcc4]; char selection[8]; };
    struct SaveData *save = (struct SaveData *)&g_race_block_base;
    char *sel = save->selection;
    struct ArcadeCountdown *state = *(struct ArcadeCountdown **)(stack + 456);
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
        value = *(char *)&g_arcade_race_menu_snapshot;
        g_arcade_level_menu_list.selection = value;
    }
}

int arcade_update_level_menu(struct ArcadeStack *stack, int active)
{
    struct SaveData { char pad[0xbcc4]; char selection[8]; };
    struct ArcadeCountdown *state = *(struct ArcadeCountdown **)(456 + (char *)stack);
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
    case -4:
        set_sound_mode(0);
        break;
    case -3:
        set_sound_mode(6);
        break;
    case -2:
        break;
    case -1:
        set_sound_mode(4);
        arcade_close_menu_list(&g_arcade_level_menu_list);
        result = 2;
        break;
    default:
        set_sound_mode(3);
        *(char *)&g_arcade_race_menu_snapshot = choice;
        {
            struct SaveData *save = (struct SaveData *)&g_race_block_base;
            char *sel = save->selection;
            sel[2] = choice;
        }
        arcade_close_menu_list(&g_arcade_level_menu_list);
        arcade_push_stack_entry(stack, (int)&g_arcade_class_menu_entry);
        result = 1;
    }
    return result;
}

unsigned int arcade_draw_level_menu(unsigned int arg1, unsigned int arg2)
{
    unsigned int var1;
    unsigned int var2;
    unsigned int var3;

    var1 = *(unsigned int *)(void *)(452 + arg1);
    var2 = *(unsigned int *)(void *)(arg2 + 8);
    var3 = arcade_draw_menu_list(&g_arcade_level_menu_list, var2, var1);
    return var3;
}


void arcade_init_class_menu(unsigned int arg1)
{
    struct SaveData { char pad[0x3c74]; short first; char pad2[0x4026]; short second; char pad3[0x4026]; char selection[8]; };
    struct SaveData *save = (void *)&g_race_block_base;
    char *sel = save->selection;
    int selection = sel[3];
    struct ArcadeCountdown *state = *(struct ArcadeCountdown **)(arg1 + 456);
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
    if (!((struct SaveData *)&g_race_block_base)->first)
        g_arcade_menu_items_11[0].flags |= 128;
    g_arcade_menu_items_11[1].flags &= 127;
    if (!((struct SaveData *)&g_race_block_base)->second)
        g_arcade_menu_items_11[1].flags |= 128;
    arcade_init_menu_list(&g_arcade_class_menu_list);
    g_arcade_class_menu_list.selection = selection;
}

extern int g_arcade_group_car_selection_entry[];
extern int g_arcade_class_car_selection_entry[];
int arcade_update_class_menu(struct ArcadeStack *stack, int choice)
{
    struct SaveData { char pad[0xbcc4]; char selection[8]; };
    struct Options { char pad, choice; short reserved[2], index; };
    struct ArcadeCountdown *state = *(struct ArcadeCountdown **)(456 + (char *)stack);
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
        set_sound_mode(0);
        break;
    case -3:
        set_sound_mode(6);
        break;
    case -2:
        break;
    case -1:
        set_sound_mode(4);
        arcade_close_menu_list(&g_arcade_class_menu_list);
        result = 2;
        break;
    case 4:
    case 5: {
        struct SaveData *save = (struct SaveData *)&g_race_block_base;
        char *sel = save->selection;
        sel[3] = choice;
        set_sound_mode(3);
        ((struct Options *)&g_arcade_race_menu_snapshot)->choice = choice;
        ((struct Options *)&g_arcade_race_menu_snapshot)->index = choice - 4;
        arcade_close_menu_list(&g_arcade_class_menu_list);
        arcade_push_stack_entry(stack, (int)g_arcade_group_car_selection_entry);
        g_arcade_group_car_selection_entry[4] = (int)g_arcade_menu_strings_2[((struct Options *)&g_arcade_race_menu_snapshot)->index];
        result = 1;
        break;
    }
    default: {
        struct SaveData *save = (struct SaveData *)&g_race_block_base;
        char *sel = save->selection;
        sel[3] = choice;
        set_sound_mode(3);
        ((struct Options *)&g_arcade_race_menu_snapshot)->choice = choice;
        ((struct Options *)&g_arcade_race_menu_snapshot)->index = -1;
        arcade_close_menu_list(&g_arcade_class_menu_list);
        g_arcade_class_car_selection_entry[3] = g_arcade_class_caption_labels[choice];
        arcade_push_stack_entry(stack, (int)g_arcade_class_car_selection_entry);
        result = 1;
    }
    }
    return result;
}

unsigned int arcade_draw_class_menu(unsigned int arg1, unsigned int arg2)
{
    unsigned int var1;
    unsigned int var2;
    unsigned int var3;

    var1 = *(unsigned int *)(void *)(452 + arg1);
    var2 = *(unsigned int *)(void *)(arg2 + 8);
    var3 = arcade_draw_menu_list(&g_arcade_class_menu_list, var2, var1);
    return var3;
}


void arcade_init_dirt_menu(unsigned int arg1)
{
    struct SaveGarage {
        short count;
        unsigned char pad[0x4026];
    };
    struct SaveData {
        unsigned char pad[0x3c74];
        struct SaveGarage garages[2];
        signed char sel[8];
    };
    struct SaveData *save = (struct SaveData *)&g_race_block_base;
    signed char *sel = save->sel;
    int selection = sel[4];
    struct ArcadeCountdown *p = *(struct ArcadeCountdown **)(arg1 + 456);

    if (selection >= 3) {
        selection = 0;
    }
    p->timer = GT2_MENU_DELAY_FRAMES;
    g_arcade_menu_items_12[0].flags &= 0x7f;
    if (save->garages[0].count == 0) {
        g_arcade_menu_items_12[0].flags |= 0x80;
    }
    g_arcade_menu_items_12[1].flags &= 0x7f;
    if (save->garages[1].count == 0) {
        g_arcade_menu_items_12[1].flags |= 0x80;
    }
    arcade_init_menu_list(&g_arcade_dirt_menu_list);
    g_arcade_dirt_menu_list.selection = selection;
}

int arcade_update_dirt_menu(struct ArcadeStack *stack, int choice)
{
    struct SaveData { char pad[0xbcc4]; char selection[8]; };
    struct Options { char pad, choice; short reserved[2], index; };
    struct ArcadeCountdown *state = *(struct ArcadeCountdown **)(456 + (char *)stack);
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
        set_sound_mode(0);
        break;
    case -3:
        set_sound_mode(6);
        break;
    case -2:
        break;
    case -1:
        set_sound_mode(4);
        arcade_close_menu_list(&g_arcade_dirt_menu_list);
        result = 2;
        break;
    case 4:
    case 5: {
        struct SaveData *save = (struct SaveData *)&g_race_block_base;
        char *sel = save->selection;
        sel[4] = choice - 3;
        set_sound_mode(3);
        ((struct Options *)&g_arcade_race_menu_snapshot)->choice = choice;
        ((struct Options *)&g_arcade_race_menu_snapshot)->index = choice - 4;
        arcade_close_menu_list(&g_arcade_dirt_menu_list);
        arcade_push_stack_entry(stack, (int)g_arcade_group_car_selection_entry);
        g_arcade_group_car_selection_entry[4] = (int)g_arcade_menu_strings_2[((struct Options *)&g_arcade_race_menu_snapshot)->index];
        result = 1;
        break;
    }
    default: {
        struct SaveData *save = (struct SaveData *)&g_race_block_base;
        char *sel = save->selection;
        sel[4] = choice - 6;
        set_sound_mode(3);
        ((struct Options *)&g_arcade_race_menu_snapshot)->choice = 6;
        ((struct Options *)&g_arcade_race_menu_snapshot)->index = -1;
        arcade_close_menu_list(&g_arcade_dirt_menu_list);
        g_arcade_class_car_selection_entry[3] = 0x2084b6;
        arcade_push_stack_entry(stack, (int)g_arcade_class_car_selection_entry);
        result = 1;
    }
    }
    return result;
}

unsigned int arcade_draw_dirt_menu(unsigned int arg1, unsigned int arg2)
{
    unsigned int var1;
    unsigned int var2;
    unsigned int var3;

    var1 = *(unsigned int *)(void *)(452 + arg1);
    var2 = *(unsigned int *)(void *)(arg2 + 8);
    var3 = arcade_draw_menu_list(&g_arcade_dirt_menu_list, var2, var1);
    return var3;
}

typedef struct {
    unsigned int field_0x0;
    unsigned char pad_0x4[156];
    unsigned int field_0xa0;
    unsigned int field_0xa4;
    unsigned int field_0xa8;
    unsigned short field_0xac;
    unsigned short field_0xae;
    unsigned short field_0xb0;
    unsigned char pad_0xb2[2];
    unsigned int field_0xb4;
    unsigned int field_0xb8;
    unsigned int field_0xbc;
    unsigned short field_0xc0;
    unsigned short field_0xc2;
    unsigned short field_0xc4;
    unsigned short field_0xc6;
    short field_0xc8;
    unsigned short field_0xca;
    unsigned short field_0xcc;
    short field_0xce;
    unsigned short field_0xd0;
    unsigned short field_0xd2;
    unsigned char field_0xd4;
    unsigned char field_0xd5;
    unsigned char pad_0xd6[2];
    unsigned int field_0xd8;
} ArcadeCarPreviewState;

static void arcade_init_car_preview_state(ArcadeCarPreviewState *arg1)
{
    arg1->field_0xd4 = 1;
    arg1->field_0xd5 = 1;
    arg1->field_0xac = 94;
    arg1->field_0xae = 0x1500;
    arg1->field_0xc4 = 256;
    arg1->field_0xc6 = 240;
    arg1->field_0xc8 = -128;
    arg1->field_0xca = 128;
    arg1->field_0xcc = 90;
    arg1->field_0xce = -50;
    arg1->field_0xd0 = 400;
    arg1->field_0xd8 = 0xa2a2a2;
    arg1->field_0xb0 = 0;
    arg1->field_0xb4 = 0;
    arg1->field_0xb8 = 0;
    arg1->field_0xbc = 0;
    arg1->field_0xa4 = 0;
    arg1->field_0xa0 = 0;
    arg1->field_0xa8 = 0x94ccc;
    arg1->field_0xc0 = 0;
    arg1->field_0xc2 = 0;
    arg1->field_0xd2 = 0x7fff;
    arg1->field_0x0 = 0;
}

static void arcade_advance_car_preview(void *arg, int unused, int value)
{
    struct ArcadePhase {
        char pad[168];
        unsigned int position;
        short pad_ac;
        unsigned short phase;
    } *state = arg;

    state->phase = (state->phase + 16) & 0x3fff;
    if (value > 64400)
        state->position += 0x8000;
}

typedef struct {
    unsigned char pad_0x0[4];
    unsigned int field_0x4;
    short field_0x8;
    short field_0xa;
    short field_0xc;
    unsigned char pad_0xe[2];
    short field_0x10;
    unsigned char pad_0x12[2];
    unsigned int field_0x14;
} ArcadeClassCarDrawItem;
typedef struct {
    unsigned int field_0x0;
    unsigned int field_0x4;
    unsigned int field_0x8;
} ArcadeCarIconSpritePayload;
extern const char gArcadeCarCode_bmmgn[];
extern const char gArcadeCarCode_brmcn[];
extern struct PanelImage g_arcade_menu_icon_images[];
extern unsigned char g_arcade_car_info_display[3200];
extern int g_arcade_selected_car_class;
unsigned long * gpu_alloc_draw_mode();
int encode_five_character_code();
extern void *ot_alloc_sprite(void *, unsigned);
int crt_strcmp();

static void arcade_draw_car_selection_item(ArcadeClassCarDrawItem *item, int selected)
{
    struct Sprite {
        unsigned uv;
        union { unsigned size; struct { unsigned short w, h; } dim; } u;
        unsigned short page;
    };
    int mode = *(char *)&g_arcade_selected_car_class;
    int index = item->field_0x10;
    char *base = (char *)item->field_0x14;
    void *font = base + 572;
    int style = *(int *)(base + 452);
    void *ot = (void *)item->field_0x4;
    int x = item->field_0x8;
    int y = item->field_0xa;
    int color = item->field_0xc;
    struct Sprite *sprite = (struct Sprite *)(g_arcade_menu_icon_images + 18) + arcade_get_car_icon_index(mode, index);
    int active = index == selected;

    if (selected < 0)
        active = 1;
    arcade_draw_car_info_element(&g_arcade_car_info_display, ot, x, 420, style, active, 0);
    arcade_draw_car_info_element(&g_arcade_car_info_display, ot, x + 88, 240, style, active, 1);
    arcade_draw_car_info_element(&g_arcade_car_info_display, ot, x - 96, 404, style, active, 2);
    arcade_draw_car_info_element(&g_arcade_car_info_display, ot, x - 132, 372, style, active, 3);
    arcade_draw_car_info_element(&g_arcade_car_info_display, ot, x + 160, 404, style, active, 4);
    if (selected >= 0) {
        int special = !crt_strcmp(gArcadeCarCode_bmmgn, arcade_get_car_code(mode, index));
        if (!crt_strcmp(gArcadeCarCode_brmcn, arcade_get_car_code(mode, index)))
            special = 1;
        if (!special) {
            ArcadeCarIconSpritePayload *prim = (ArcadeCarIconSpritePayload *)ot_alloc_sprite(ot, color | color << 8 | color << 16);
            int w = (short)sprite->u.dim.w >> 1;
            int h;
            int top;
            w = x - w;
            h = (short)sprite->u.dim.h >> 1;
            top = y - h;
            h += 2;
            top -= h;
            prim->field_0x0 = w + (top << 16);
            prim->field_0x4 = sprite->uv;
            prim->field_0x8 = sprite->u.size;
            gpu_alloc_draw_mode(ot, sprite->page);
        }
        arcade_draw_pair_image(font, ot, encode_five_character_code(arcade_get_car_code(mode, index)), x, y, color, special, -1);
    }
}

extern short g_arcade_car_selection_state[24];
extern unsigned char g_arcade_car_preview_state[224];
extern unsigned char g_arcade_primary_choice_menu[152];
extern unsigned char g_arcade_secondary_choice_menu[152];
int menu_draw_centered_transition_rect();
int ot_layer_set_clip();

extern void arcade_set_long_timer_preset();
void arcade_init_car_selection_menu(unsigned int arg1, unsigned int arg2)
{
    char *state = (char *)arg1;
    void *layer = state + 572;
    void *savedLayer = layer;
    int *options = *(int **)(state + 456);
    int *savedOptions = options;
    int kind = *(char *)&g_arcade_selected_car_class;
    int index;
    const int delay = GT2_MENU_DELAY_FRAMES, duration = GT2_MENU_RESUME_FRAMES;

    if (arg2) {
        short *menu;
        options[9] = delay;
        options[10] = duration;
        g_arcade_car_selection_rect_transition_progress = 0;
        options[6] = 2;
        arcade_reset_image_pair(layer);
        menu = (short *)&g_arcade_car_selection_state;
        arcade_request_pair_image(layer, arcade_get_car_image_index(kind, menu[5]), encode_five_character_code(arcade_get_car_code(kind, menu[5])));
    } else {
        short *menu;
        int item;
        int *desc;
        savedOptions[5] = delay;
        savedOptions[9] = delay;
        savedOptions[10] = -1;
        savedOptions[6] = 0;
        index = arcade_get_initial_car_index(kind);
        savedOptions[7] = index;
        arcade_set_long_timer_preset(*(void **)(state + 552));
        menu = (short *)&g_arcade_car_selection_state;
        desc = (int *)&g_arcade_menu_dialog;
        desc[2] = (int)arcade_draw_car_selection_item;
        desc[3] = (int)state;
        arcade_selection_init(menu, desc, (int)g_arcade_car_menu_items_by_kind[kind]);
        item = gArcadeCarCountsByMode[kind];
        menu[8] = 1;
        menu[5] = index;
        g_arcade_car_selection_rect_transition_progress = 0;
        menu[6] = item;
        arcade_init_choice_menu(&g_arcade_primary_choice_menu, &g_arcade_primary_choice_config);
        arcade_init_choice_menu(&g_arcade_secondary_choice_menu, &g_arcade_secondary_choice_config);
        arcade_set_selection_from_name(*(void **)(state + 552), state, (const char *)arcade_get_car_code(kind, index), 0);
        arcade_init_car_preview_state((void *)&g_arcade_car_preview_state);
        arcade_reset_image_pair(savedLayer);
        arcade_request_pair_image(savedLayer, arcade_get_car_image_index(kind, index), encode_five_character_code(arcade_get_car_code(kind, index)));
        arcade_init_car_info_display((unsigned int)&g_arcade_car_info_display);
        arcade_switch_car_info_slot(&g_arcade_car_info_display);
        savedOptions[8] = 1;
    }
}

extern void arcade_hide_car_info(void *);
extern void menu_advance_rect_transition(void *);
extern void arcade_selection_begin_fade_in(void *);
extern char g_arcade_saved_car_info_name[];
extern int g_arcade_course_selection_entry[];
extern int arcade_selection_update(void *, void *);
extern char *g_arcade_car_info_names_by_kind[];
extern short *g_arcade_car_specs_by_kind[];
extern int get_car_variant_values_and_codes(int, int *, int *);

struct ArcadeMenuState {
    int pad[5];
    int delay, mode, current, refresh, timer, wait;
};

struct ArcadeMenuItem {
    int pad[2], id;
    char gap, index, ready, busy;
    char rest[964], data[4];
};

struct ArcadeMenuContext {
    char pad[420];
    int input[4];
    char draw[16];
    void *font;
    struct ArcadeMenuState *state;
    char gap[76];
    void *ot;
    char gap2[12];
    struct ArcadeMenuItem *sel;
    char gap3[16], preview[4];
};

unsigned int arcade_update_car_selection_menu(struct ArcadeMenuContext *ctx, unsigned int inputEnabled)
{
    struct Choice { char pad, type; short gap[5]; int id, value; char level, unused; short index; unsigned char option; };
    struct List { short pad[8], first, current; };
    struct Menu { short pad[5], index; };
    int first, second;
    void *preview = ctx->preview;
    int result = 0;
    int kind = ((struct Choice *)&g_arcade_race_menu_snapshot)->type;
    struct ArcadeMenuState *state = ctx->state;
    void *font = ctx->font;
    char *names = g_arcade_car_info_names_by_kind[kind];
    short *specs = g_arcade_car_specs_by_kind[kind];
    int index;
    int action, busy, value, id, keys;
    int *input;

    if (state->delay > 0 && --state->delay == 0)
        arcade_selection_begin_fade_in(&g_arcade_car_selection_state);
    if (state->wait > 0 && --state->wait == 0) {
        arcade_open_choice_menu(&g_arcade_secondary_choice_menu);
        arcade_selection_begin_fade_in(&g_arcade_car_selection_state);
    }
    if (state->timer > 0)
        state->timer--;
    menu_advance_rect_transition(&g_arcade_car_selection_rect_transition);
    busy = ctx->sel->busy != 0;
    if (state->refresh & busy) {
        int carIndex, colorCount, image;
        colorCount = get_car_variant_values_and_codes(ctx->sel->id, &first, &second);
        image = arcade_get_selection_id(ctx->sel);
        carIndex = ((struct Menu *)&g_arcade_car_selection_state)->index;
        arcade_set_car_info(&g_arcade_car_info_display, image, ctx->sel->data, names + carIndex * 3, specs + carIndex * 5, colorCount, first, font);
        state->refresh = 0;
    }
    if (ctx->sel->ready)
        arcade_advance_car_preview(&g_arcade_car_preview_state, (int)ctx->draw, (int)ctx->ot);
    arcade_update_car_info_display(&g_arcade_car_info_display);
    switch (state->mode) {
    case 0:
        input = ctx->input;
        keys = input[1] | input[3];
        if (!inputEnabled)
            keys = 0;
        if (keys & 1)
            arcade_step_selection(ctx->sel, -1);
        if (keys & 2)
            arcade_step_selection(ctx->sel, 1);
        if (keys & 3)
            set_sound_mode(5);
        arcade_set_car_info_selection(&g_arcade_car_info_display, ctx->sel->index);
        arcade_update_choice_menu(&g_arcade_primary_choice_menu, 0);
        arcade_update_choice_menu(&g_arcade_secondary_choice_menu, 0);
        if (!inputEnabled)
            input = 0;
        action = arcade_selection_update(&g_arcade_car_selection_state, input);
        index = ((struct Menu *)&g_arcade_car_selection_state)->index;
        switch (action) {
        case -3:
            set_sound_mode(7);
            state->current = index;
            arcade_request_pair_image(preview, arcade_get_car_image_index(kind, index), encode_five_character_code(arcade_get_car_code(kind, index)));
            arcade_set_selection_from_name(ctx->sel, ctx, (const char *)arcade_get_car_code(kind, index), index);
            arcade_init_car_preview_state((void *)&g_arcade_car_preview_state);
            arcade_switch_car_info_slot(&g_arcade_car_info_display);
            state->refresh = 1;
            break;
        case -2:
            break;
        case -1:
            set_sound_mode(4);
            arcade_selection_begin_fade_out(&g_arcade_car_selection_state);
            ((struct List *)&g_arcade_car_selection_rect_transition)->current = ~((struct List *)&g_arcade_car_selection_rect_transition)->first;
            arcade_hide_car_info(&g_arcade_car_info_display);
            result = 2;
            arcade_reset_image_pair(preview);
            arcade_cancel_car_load(ctx->sel, ctx);
            break;
        default:
            set_sound_mode(1);
            arcade_init_choice_menu(&g_arcade_primary_choice_menu, &g_arcade_primary_choice_config);
            ((short *)&g_arcade_primary_choice_menu)[0] = 176;
            ((short *)&g_arcade_primary_choice_menu)[1] = 420;
            arcade_open_choice_menu(&g_arcade_primary_choice_menu);
            state->refresh = 0;
            arcade_hide_car_info(&g_arcade_car_info_display);
            state->mode = 1;
            value = encode_five_character_code(arcade_get_car_code(kind, index));
            ((struct Choice *)&g_arcade_race_menu_snapshot)->value = value;
            ((struct Choice *)&g_arcade_race_menu_snapshot)->id = value;
            id = ctx->sel->index;
            ((struct Choice *)&g_arcade_race_menu_snapshot)->index = id;
            break;
        }
        break;
    case 1:
        input = ctx->input;
        if (!inputEnabled)
            input = 0;
        arcade_selection_update(&g_arcade_car_selection_state, 0);
        arcade_update_choice_menu(&g_arcade_secondary_choice_menu, 0);
        action = arcade_update_choice_menu(&g_arcade_primary_choice_menu, input);
        switch (action) {
        case -3:
            set_sound_mode(5);
            break;
        case -2:
            break;
        case -1:
            set_sound_mode(2);
            arcade_switch_car_info_slot(&g_arcade_car_info_display);
            state->refresh = 1;
            arcade_close_choice_menu(&g_arcade_primary_choice_menu);
            state->mode = 0;
            break;
        default:
            set_sound_mode(1);
            arcade_init_choice_menu(&g_arcade_secondary_choice_menu, &g_arcade_secondary_choice_config);
            ((short *)&g_arcade_secondary_choice_menu)[0] = 176;
            ((short *)&g_arcade_secondary_choice_menu)[1] = 420;
            arcade_open_choice_menu(&g_arcade_secondary_choice_menu);
            arcade_close_choice_menu(&g_arcade_primary_choice_menu);
            state->mode = 2;
            ((struct Choice *)&g_arcade_race_menu_snapshot)->option = g_arcade_primary_choice_option_values[action];
            break;
        }
        break;
    case 2:
        input = ctx->input;
        if (!inputEnabled)
            input = 0;
        arcade_selection_update(&g_arcade_car_selection_state, 0);
        arcade_update_choice_menu(&g_arcade_primary_choice_menu, 0);
        action = arcade_update_choice_menu(&g_arcade_secondary_choice_menu, input);
        switch (action) {
        case -3:
            set_sound_mode(5);
            break;
        case -2:
            break;
        case -1:
            set_sound_mode(2);
            arcade_open_choice_menu(&g_arcade_primary_choice_menu);
            arcade_close_choice_menu(&g_arcade_secondary_choice_menu);
            state->mode = 1;
            break;
        default:
            if (ctx->sel->ready) {
                set_sound_mode(3);
                arcade_selection_begin_fade_out(&g_arcade_car_selection_state);
                ((struct List *)&g_arcade_car_selection_rect_transition)->current = ~((struct List *)&g_arcade_car_selection_rect_transition)->first;
                arcade_close_choice_menu(&g_arcade_secondary_choice_menu);
                result = 1;
                arcade_reset_image_pair(preview);
                state->timer = -1;
                arcade_push_stack_entry((struct ArcadeStack *)ctx, (int)g_arcade_course_selection_entry);
                ((struct Choice *)&g_arcade_race_menu_snapshot)->level = action;
            } else {
                set_sound_mode(0);
            }
            break;
        }
        break;
    }
    return result;
}


unsigned int arcade_draw_car_selection_menu(unsigned int arg1, unsigned int arg2)
{
    struct Clip { short x, y, w, h; } clip;
    unsigned int layer = *(unsigned int *)(8 + arg2);
    unsigned int state = *(unsigned int *)(arg1 + 456);
    unsigned int value = *(unsigned int *)(arg1 + 452);

    arcade_selection_draw(&g_arcade_car_selection_state, layer + 8);
    menu_draw_centered_transition_rect(&g_arcade_car_selection_rect_transition, layer + 8);
    arcade_draw_choice_menu(&g_arcade_primary_choice_menu, layer, value);
    arcade_draw_choice_menu(&g_arcade_secondary_choice_menu, layer, value);
    if (!*(unsigned int *)(state + 36))
        arcade_render_car_preview(*(unsigned int *)(arg1 + 552), arg1 + 188, arg1 + 204, &g_arcade_car_preview_state);
    clip.x = 48;
    clip.y = 180;
    clip.w = 256;
    clip.h = 200;
    ot_layer_set_clip(arg1 + 188, &clip);
    return ot_layer_set_clip(arg1 + 204, &clip);
}

extern void applyFontStyle(void *, void *);
extern char *get_car_variant_trailing_data(int);
extern int get_car_variant_value_by_code(int, int);
extern int drawSpacedText(void *, char *, int, int, int);
extern void menu_draw_gradient_box(void *, void *, int);
extern int crt_sprintf_gtos_alias(char *, const char *, ...);
extern int measureTextWithFixedWidthDigits(void *, char *, int, int);
extern void drawTextWithFixedWidthDigits(void *, char *, int, int, int, int, int);
extern void drawSpacedTextCentered(void *, char *, int, int, int);
extern char g_arcade_car_power_format[];
extern struct ArcadeStrip g_arcade_car_list_row_strip;

static void arcade_draw_saved_car_list_row(void *draw, void *list, int index, void *spec, int x, int y, int level, int fade, void *context, int active)
{
    typedef struct { long vx, vy, vz; } Vec3;
    extern struct ArcadeFontTable g_arcade_ui_font_table;
    struct MenuSliderTextContext {
        Vec3 font;
        unsigned int flags;
        void *draw;
        unsigned int color;
    } *text = context;
    struct Entry {
        int field_0, paint;
        char pad[132];
        int car;
        char tail[20];
    } *entry;
    struct { short x, y, w, h; int color; } box;
    char buf[64];
    int brightness, width, power;
    int baseline = y + 8;
    unsigned int *sprite;
    unsigned short *data;

    applyFontStyle(&text->font, &g_arcade_ui_font_table);
    text->flags = (text->flags & ~0x600000) | 0x200000;
    text->draw = draw;
    brightness = level;
    if (fade < 0) {
        int base = brightness + 128;
        brightness = base + fade;
    } else
        brightness = brightness * fade >> 7;
    if (brightness > 255)
        brightness = 255;
    if (!active)
        brightness /= 2;
    text->color = brightness / 2 | brightness / 2 << 8 | brightness / 3 << 16 | 0x2000000;
    entry = &((struct Entry *)((char *)list + 4))[index];
    drawSpacedText(text, get_car_variant_trailing_data(entry->car), x - 100, baseline, 1);
    box.x = x - 116;
    box.y = y - 8;
    box.w = 9;
    box.h = 16;
    box.color = get_car_variant_value_by_code(entry->car, entry->paint);
    menu_draw_gradient_box(draw, &box, brightness);
    power = GT2_PS_TO_DISPLAY_POWER(((short *)spec)[2]);
    crt_sprintf_gtos_alias(buf, g_arcade_car_power_format, power);
    width = measureTextWithFixedWidthDigits(text, buf, 1, 0) - 100;
    drawTextWithFixedWidthDigits(text, buf, x - width, baseline, 1, -3, 0);
    drawSpacedTextCentered(text, (char *)g_arcade_menu_const_strings[((char *)spec)[2]], x + 110, baseline, 1);
    sprite = (unsigned int *)ot_alloc_sprite(draw, brightness | brightness << 8 | brightness << 16);
    data = (unsigned short *)&g_arcade_car_list_row_strip.size;
    sprite[0] = (x - ((short)data[0] >> 1)) + ((y - ((short)data[1] >> 1)) << 16);
    sprite[1] = g_arcade_car_list_row_strip.uv;
    sprite[2] = g_arcade_car_list_row_strip.size;
    gpu_alloc_draw_mode(draw, g_arcade_car_list_row_strip.page);
}

extern int getMenuListFadeLevel(void *);

static int arcade_handle_saved_car_list_row(int action, unsigned int arg2, unsigned int index, unsigned int list, unsigned int entry, unsigned int id)
{
    typedef struct { long vx, vy, vz; } Vec3;
    extern struct ArcadeFontTable g_arcade_ui_font_table;
    struct MenuSliderTextContext {
        Vec3 font;
        unsigned int flags;
        void *draw;
    };
    struct Panel {
        char pad[6];
        short selected;
        char pad2[12];
        short duration;
        char pad3[14];
        short timer, phase;
        char pad4[4];
        char *menu;
    };
    struct Row {
        struct Panel *panel;
        char *state;
        int pad;
        short x, y, level;
        short pad2;
        char active;
    };
    struct Panel *panel = ((struct Row *)arg2)->panel;
    struct MenuSliderTextContext *text = *(struct MenuSliderTextContext **)(452 + panel->menu);
    void *draw = ((struct Row *)arg2)->state + 4;
    int result = 0;

    text->draw = draw;
    applyFontStyle(&text->font, &g_arcade_ui_font_table);
    switch (action) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 5:
    case 6:
    case 7:
        break;
    case 4: {
        int fade = (panel->timer << 7) / panel->duration;
        if (index == panel->selected)
            fade = -getMenuListFadeLevel(panel);
        if (fade != 0) {
            int phase = panel->phase;
            int visible = phase >= 0;
            visible |= phase < -1;
            if (visible)
                arcade_draw_saved_car_list_row(draw, (void *)list, id, (void *)entry, ((struct Row *)arg2)->x, ((struct Row *)arg2)->y,
                              ((struct Row *)arg2)->level, fade, text, ((struct Row *)arg2)->active != 0);
        }
        break;
    }
    case 8:
        result = 1;
        if (g_arcade_require_flagged_car)
            result = ((char *)entry)[1] != 0;
        break;
    }
    return result;
}

extern short g_arcade_saved_car_index_map[];
extern unsigned char g_arcade_slot0_car_summary_table[0x3f0];

static int arcade_handle_slot0_car_list_row(int action, unsigned int arg2, int index)
{
    short *table = g_arcade_saved_car_index_map;
    short *slot = table + index;
    unsigned char *entries = (unsigned char *)&g_arcade_slot0_car_summary_table;
    int id = *slot;
    int offset = id * 10 + 8;
    unsigned char *base = &g_race_block_base;
    unsigned char *entry = entries + offset;

    return arcade_handle_saved_car_list_row(action, arg2, index, (unsigned int)(base + 0x3c74), (unsigned int)entry, id);
}

extern unsigned char g_arcade_slot1_car_summary_table[0x3f0];

static int arcade_handle_slot1_car_list_row(int action, unsigned int arg2, int index)
{
    short *table = g_arcade_saved_car_index_map;
    short *slot = table + index;
    unsigned char *entries = (unsigned char *)&g_arcade_slot1_car_summary_table;
    int id = *slot;
    int offset = id * 10 + 8;
    unsigned char *base = &g_race_block_base;
    unsigned char *entry = entries + offset;

    return arcade_handle_saved_car_list_row(action, arg2, index, (unsigned int)(base + 0x7c9c), (unsigned int)entry, id);
}

typedef struct {
    unsigned char pad_0x0[4];
    unsigned int field_0x4;
    short field_0x8;
    short field_0xa;
    short field_0xc;
    unsigned char pad_0xe[2];
    short field_0x10;
    unsigned char pad_0x12[2];
    unsigned int field_0x14;
} ArcadeGroupCarDrawItem;
extern int g_arcade_selected_car_image_key;

static void arcade_draw_saved_car_selection_item(ArcadeGroupCarDrawItem *arg1, int arg2)
{
    unsigned int panel;
    unsigned int context;
    unsigned int x;
    unsigned int part;
    unsigned int y;
    unsigned int value;
    unsigned int active;
    unsigned int style;

    panel = arg1->field_0x14;
    part = panel + 572;
    style = *(unsigned int *)(void *)(panel + 452);
    context = arg1->field_0x4;
    x = (unsigned int)(int)arg1->field_0x8;
    y = (unsigned int)(int)arg1->field_0xa;
    value = (unsigned int)(int)arg1->field_0xc;
    active = (int)arg1->field_0x10 == arg2;
    if (arg2 < 0) {
        active = 1;
    }
    arcade_draw_car_info_element(&g_arcade_car_info_display, context, x, 420, style, active, 0);
    arcade_draw_car_info_element(&g_arcade_car_info_display, context, x + 88, 240, style, active, 1);
    arcade_draw_car_info_element(&g_arcade_car_info_display, context, x - 96, 404, style, active, 2);
    arcade_draw_car_info_element(&g_arcade_car_info_display, context, x - 132, 372, style, active, 3);
    arcade_draw_car_info_element(&g_arcade_car_info_display, context, x + 160, 404, style, active, 4);
    if (arg2 >= 0) {
        arcade_draw_pair_image(part, context, g_arcade_selected_car_image_key, x, y, value, 0, 0xffffffff);
    }
}

typedef struct {
    unsigned char pad_0x0[20];
    unsigned int field_0x14;
    unsigned int field_0x18;
    unsigned int field_0x1c;
    unsigned int field_0x20;
    unsigned int field_0x24;
} ArcadeGroupCarMenuState;
void arcade_set_long_timer_preset();
void initMenuList();

void arcade_init_saved_car_selection_menu(char *state, int resume)
{
    struct Options { short pad[3], index; int unused[2]; unsigned int value; };
    struct Record { char pad[15476]; short value; char rest[946]; };
    char *layer = state + 572;
    struct Options *options = (void *)&g_arcade_race_menu_snapshot;
    struct Record *records = (void *)&g_race_block_base;
    ArcadeGroupCarMenuState *panel = *(ArcadeGroupCarMenuState **)(state + 456);
    int *fields = (int *)panel;
    int index = options->index;
    int offset = index * sizeof(*records) + 15476;
    short *value = (short *)((char *)records + offset);
    short *menu;
    struct Handler { int pad[2], callback, state; } *handler;
    int i, initial;

    if (resume) {
        panel->field_0x14 = GT2_MENU_DELAY_FRAMES;
        panel->field_0x18 = GT2_MENU_RESUME_FRAMES;
        panel->field_0x24 = GT2_FADE_FRAMES;
        g_arcade_car_selection_rect_transition_progress = 0;
        panel->field_0x1c = 2;
        arcade_reset_image_pair(layer);
        arcade_request_pair_image(layer, -1, options->value);
    } else {
        fields[5] = GT2_MENU_DELAY_FRAMES;
        fields[6] = -1;
        fields[7] = 0;
        fields[8] = 0;
        fields[9] = GT2_FADE_FRAMES;
        arcade_set_long_timer_preset(*(void **)(state + 552));
        initial = *value;
        *(short *)&g_arcade_menu_choice = initial;
        if (index == 0)
            initMenuList(&g_arcade_menu_choice, arcade_handle_slot0_car_list_row, state);
        else
            initMenuList(&g_arcade_menu_choice, arcade_handle_slot1_car_list_row, state);
        menu = (short *)&g_arcade_car_selection_state;
        handler = (void *)&g_arcade_menu_dialog;
        handler->callback = (int)arcade_draw_saved_car_selection_item;
        handler->state = (int)state;
        arcade_selection_init(menu, handler, 0);
        menu[6] = 1;
        menu[8] = 1;
        menu[5] = 0;
        g_arcade_car_selection_rect_transition_progress = -1;
        arcade_init_choice_menu(&g_arcade_primary_choice_menu, &g_arcade_primary_choice_config);
        arcade_init_car_preview_state(&g_arcade_car_preview_state);
        arcade_reset_image_pair(layer);
        arcade_init_car_info_display((unsigned int)&g_arcade_car_info_display);
        for (i = 99; i >= 0; i--)
            g_arcade_saved_car_index_map[i] = i;
    }
}

int draw_ui_list();

extern void startMenuListClose(void *);
extern void startMenuListOpen(void *);
extern int handleMenuListInput(void *, void *);

unsigned int arcade_update_saved_car_selection_menu(unsigned int arg1, unsigned int arg2)
{
    struct State { int pad[5], timer, delay, mode, refresh, wait; };
    struct Selection { signed char pad[13], index, ready, busy; };
    struct Context { char pad[420], input[16], draw[16]; void *font; struct State *state; char gap[76]; void *ot; char gap2[12]; struct Selection *sel; char gap3[16], preview[4]; } *ctx = (void *)arg1;
    struct Record { int id, pad[34], value, tail[5]; };
    struct Group { int pad; struct Record records[100]; int tail[5]; };
    struct Item { signed char pad[2], type, rest[7]; };
    struct Table { int pad[2]; struct Item items[100]; };
    struct Choice { char pad, type; short gap[2], group, entry, reserved; int id, value; short unused, index; unsigned char option; };
    struct List { short pad[8], first, current; };
    short buf[6], *spec;
    int result = 0;
    void *input = ctx->input;
    void *preview = ctx->preview;
    int group = ((struct Choice *)&g_arcade_race_menu_snapshot)->group;
    unsigned char *save = &g_race_block_base;
    int offset = group * sizeof(struct Group) + 15476;
    struct Group *set = (void *)(save + offset);
    struct State *state = ctx->state;
    int action, entry, pos;
    struct Record *record;

    int busy, index, type;
    struct Table *table;
    if (!arg2)
        input = 0;
    busy = ctx->sel->busy != 0;
    if (state->refresh & busy) {
        int id;
        void *font;
        spec = buf;
        arcade_extract_selection_specs(ctx->sel, spec);
        id = arcade_get_selection_id(ctx->sel);
        font = ctx->font;
        arcade_set_car_info(&g_arcade_car_info_display, id, 0, g_arcade_saved_car_info_name, spec, -1, 0, font);
        state->refresh = 0;
    }
    if (state->delay > 0 && --state->delay == 0) {
        arcade_open_choice_menu(&g_arcade_primary_choice_menu);
        arcade_selection_begin_fade_in(&g_arcade_car_selection_state);
    }
    menu_advance_rect_transition(&g_arcade_car_selection_rect_transition);
    if (state->timer > 0)
        state->timer--;
    if (ctx->sel->ready)
        arcade_advance_car_preview(&g_arcade_car_preview_state, (int)ctx->draw, (int)ctx->ot);
    arcade_update_car_info_display(&g_arcade_car_info_display);
    switch (state->mode) {
    case 0:
        if (state->wait > 0 && --state->wait == 0)
            startMenuListOpen(&g_arcade_menu_choice);
        action = handleMenuListInput(&g_arcade_menu_choice, input);
        arcade_selection_update(&g_arcade_car_selection_state, 0);
        arcade_update_choice_menu(&g_arcade_primary_choice_menu, 0);
        switch (action) {
        case -4:
            set_sound_mode(0);
            break;
        case -3:
            set_sound_mode(6);
            break;
        case -2:
            break;
        case -1:
            set_sound_mode(4);
            ((struct Choice *)&g_arcade_race_menu_snapshot)->type = group + 4;
            startMenuListClose(&g_arcade_menu_choice);
            ctx = (void *)ctx->preview;
            arcade_reset_image_pair(ctx);
            result = 2;
            break;
        default:
            entry = g_arcade_saved_car_index_map[action];
            set_sound_mode(1);
            pos = entry * 4;
            startMenuListClose(&g_arcade_menu_choice);
            record = &set->records[entry];
            arcade_request_pair_image(preview, -1, record->value);
            arcade_set_selection_from_group_entry(ctx->sel, ctx, group, entry);
            arcade_init_car_preview_state((void *)&g_arcade_car_preview_state);
            ((struct List *)&g_arcade_car_selection_rect_transition)->current = 0;
            state->mode = 1;
            state->wait = GT2_MENU_DELAY_FRAMES;
            ((struct Choice *)&g_arcade_race_menu_snapshot)->entry = entry;
            ((struct Choice *)&g_arcade_race_menu_snapshot)->value = record->value;
            ((struct Choice *)&g_arcade_race_menu_snapshot)->id = record->id;
            index = ctx->sel->index;
            ((struct Choice *)&g_arcade_race_menu_snapshot)->index = index;
            table = (struct Table *)&g_arcade_slot0_car_summary_table + group;
            type = ((signed char *)table + (pos + entry) * 2)[10];
            ((struct Choice *)&g_arcade_race_menu_snapshot)->type = type;
            break;
        }
        break;
    case 1:
        if (state->wait > 0 && --state->wait == 0) {
            arcade_selection_begin_fade_in(&g_arcade_car_selection_state);
            arcade_switch_car_info_slot(&g_arcade_car_info_display);
            state->refresh = 1;
        }
        handleMenuListInput(&g_arcade_menu_choice, 0);
        action = arcade_selection_update(&g_arcade_car_selection_state, input);
        arcade_update_choice_menu(&g_arcade_primary_choice_menu, 0);
        switch (action) {
        case -3:
        case -1:
            set_sound_mode(2);
            arcade_selection_begin_fade_out(&g_arcade_car_selection_state);
            arcade_cancel_car_load(ctx->sel, ctx);
            state->refresh = 0;
            arcade_hide_car_info(&g_arcade_car_info_display);
            ((struct List *)&g_arcade_car_selection_rect_transition)->current = ~((struct List *)&g_arcade_car_selection_rect_transition)->first;
            state->mode = 0;
            state->wait = GT2_FADE_FRAMES;
            break;
        case -2:
            break;
        default:
            set_sound_mode(1);
            state->refresh = 0;
            arcade_hide_car_info(&g_arcade_car_info_display);
            arcade_init_choice_menu(&g_arcade_primary_choice_menu, &g_arcade_primary_choice_config);
            ((short *)&g_arcade_primary_choice_menu)[0] = 176;
            ((short *)&g_arcade_primary_choice_menu)[1] = 420;
            arcade_open_choice_menu(&g_arcade_primary_choice_menu);
            state->mode = 2;
            break;
        }
        break;
    case 2:
        handleMenuListInput(&g_arcade_menu_choice, 0);
        arcade_selection_update(&g_arcade_car_selection_state, 0);
        action = arcade_update_choice_menu(&g_arcade_primary_choice_menu, input);
        switch (action) {
        case -3:
            set_sound_mode(5);
            break;
        case -2:
            break;
        case -1:
            set_sound_mode(2);
            arcade_close_choice_menu(&g_arcade_primary_choice_menu);
            arcade_switch_car_info_slot(&g_arcade_car_info_display);
            state->refresh = 1;
            state->mode = 1;
            state->wait = 0;
            break;
        default:
            if (ctx->sel->ready) {
                set_sound_mode(3);
                arcade_selection_begin_fade_out(&g_arcade_car_selection_state);
                ((struct List *)&g_arcade_car_selection_rect_transition)->current = ~((struct List *)&g_arcade_car_selection_rect_transition)->first;
                arcade_close_choice_menu(&g_arcade_primary_choice_menu);
                result = 1;
                arcade_push_stack_entry((struct ArcadeStack *)ctx, (int)g_arcade_course_selection_entry);
                arcade_reset_image_pair(ctx->preview);
                state->timer = -1;
                ((struct Choice *)&g_arcade_race_menu_snapshot)->option = g_arcade_primary_choice_option_values[action];
            } else {
                set_sound_mode(0);
            }
            break;
        }
        break;
    }
    return result;
}

void arcade_draw_single_player_car_selection(unsigned int arg1, unsigned int arg2, unsigned int arg3, unsigned int arg4)
{
    struct {
        short x, y, w, h;
    } rect;
    unsigned int var1;
    unsigned int var2;
    unsigned int var3;
    unsigned int var4;

    var1 = *(unsigned int *)(void *)(8 + arg2);
    var2 = *(unsigned int *)(void *)(arg1 + 456);
    var3 = *(unsigned int *)(void *)(arg1 + 452);
    var4 = var1 + 8;
    draw_ui_list(&g_arcade_menu_choice, var4, arg3, arg4);
    arcade_selection_draw(&g_arcade_car_selection_state, var4);
    menu_draw_centered_transition_rect(&g_arcade_car_selection_rect_transition, var4);
    arcade_draw_choice_menu(&g_arcade_primary_choice_menu, var1, var3);
    if (*(void **)(void *)(var2 + 20) == 0) {
        arcade_render_car_preview(*(unsigned int *)(void *)(arg1 + 552), arg1 + 188, arg1 + 204, &g_arcade_car_preview_state);
    }
    rect.x = 48;
    rect.y = 180;
    rect.w = 256;
    rect.h = 200;
    ot_layer_set_clip(arg1 + 188, &rect);
    ot_layer_set_clip(arg1 + 204, &rect);
}

extern int g_arcade_left_player_selection_index;

static void arcade_reset_two_player_car_preview(ArcadeCarPreviewState *arg1)
{
    arg1->field_0xd4 = 1;
    arg1->field_0xac = 94;
    arg1->field_0xae = 0x1500;
    arg1->field_0xa8 = 0xb0000;
    arg1->field_0xc4 = 210;
    arg1->field_0xc6 = 144;
    arg1->field_0xc8 = -105;
    arg1->field_0xca = 105;
    arg1->field_0xcc = 67;
    arg1->field_0xce = -17;
    arg1->field_0xd0 = 400;
    arg1->field_0xd5 = 0;
    arg1->field_0xd8 = 0x404040;
    arg1->field_0xb0 = 0;
    arg1->field_0xb4 = 0;
    arg1->field_0xb8 = 0;
    arg1->field_0xbc = 0;
    arg1->field_0xa4 = 0;
    arg1->field_0xa0 = 0;
    arg1->field_0xc0 = 0;
    arg1->field_0xc2 = 0;
    arg1->field_0xd2 = 0x7fff;
    arg1->field_0x0 = 0;
}

extern char g_arcade_pair_car_info_displays[][3200];
extern unsigned char g_arcade_pair_primary_choice_menus[][152], g_arcade_pair_secondary_choice_menus[][152];
extern void arcade_draw_scaled_image(void *, void *, int, int, int, int);
static void arcade_draw_player_car_selection_item(unsigned int address, int selected, int side, int kind, int *layout)
{
    struct Item { int pad; void *draw; short x, y, shade, pad2, index; char *menu; } *item = (void *)address;
    struct Image { int pad; unsigned short w, h; int data; } *image;
    struct Options { char pad[168]; int text[2]; } *options;
    short *pos = (short *)layout;
    int index = item->index;
    char *menu = item->menu;
    void *part = menu + (572 + side * 44);
    int style = *(int *)(menu + 452);
    void *draw = item->draw;
    int x = item->x, y = item->y, shade = item->shade;
    int active = index == selected;
    short *point, *second;
    int special, px, py;
    if (selected < 0) active = 1;
    point = (short *)g_arcade_pair_primary_choice_menus[side];
    px = pos[8]; py = pos[9];
    point[0] = px;
    point[1] = py;
    arcade_draw_choice_menu(point, draw, style);
    second = (short *)g_arcade_pair_secondary_choice_menus[side];
    px = pos[8]; py = pos[9];
    second[0] = px;
    second[1] = py;
    arcade_draw_choice_menu(second, draw, style);
    arcade_draw_car_info_element(g_arcade_pair_car_info_displays[side], draw, x + pos[0], pos[1], style, active, 0);
    arcade_draw_car_info_element(g_arcade_pair_car_info_displays[side], draw, x + pos[2], pos[3], style, active, 2);
    arcade_draw_car_info_element(g_arcade_pair_car_info_displays[side], draw, x + pos[6], pos[7], style, active, 3);
    if (selected >= 0) {
        if (kind >= 6) goto standard;
        if (kind >= 4) {
            options = (void *)&g_arcade_race_menu_snapshot;
            arcade_draw_pair_image(part, draw, options->text[side], x, y, shade, 0, 64);
        } else {
        standard:
            special = !crt_strcmp(gArcadeCarCode_bmmgn, arcade_get_car_code(kind, index));
            if (!crt_strcmp(gArcadeCarCode_brmcn, arcade_get_car_code(kind, index))) special = 1;
            if (!special) {
                image = (struct Image *)(g_arcade_menu_icon_images + 18) + arcade_get_car_icon_index(kind, index);
                arcade_draw_scaled_image(draw, image, x, y - ((short)image->h >> 2) - 2, shade, 64);
            }
            arcade_draw_pair_image(part, draw, encode_five_character_code(arcade_get_car_code(kind, index)), x, y, shade, special, 64);
        }
    }
}

static void arcade_draw_left_car_selection_item(unsigned int arg1, unsigned int arg2)
{
    unsigned int var1;

    var1 = (unsigned int)(int)*(char *)&g_arcade_left_player_selection_index;
    arcade_draw_player_car_selection_item(arg1, arg2, 0, var1, &g_arcade_player_one_car_selection_layout);
}

extern int g_arcade_right_player_selection_index;

static void arcade_draw_right_car_selection_item(unsigned int arg1, unsigned int arg2)
{
    unsigned int var1;

    var1 = (unsigned int)(int)*(char *)&g_arcade_right_player_selection_index;
    arcade_draw_player_car_selection_item(arg1, arg2, 1, var1, &g_arcade_player_two_car_selection_layout);
}

extern short g_arcade_pair_saved_car_index_maps[];

static int arcade_handle_left_slot0_car_list_item(int action, unsigned int arg2, int index)
{
    short *table = g_arcade_pair_saved_car_index_maps;
    short *slot = table + index;
    unsigned char *entries = (unsigned char *)&g_arcade_slot0_car_summary_table;
    int id = *slot;
    int offset = id * 10 + 8;
    unsigned char *base = &g_race_block_base;
    unsigned char *entry = entries + offset;

    return arcade_handle_saved_car_list_row(action, arg2, index, (unsigned int)(base + 0x3c74), (unsigned int)entry, id);
}

static int arcade_handle_left_slot1_car_list_item(int action, unsigned int arg2, int index)
{
    short *table = g_arcade_pair_saved_car_index_maps;
    short *slot = table + index;
    unsigned char *entries = (unsigned char *)&g_arcade_slot1_car_summary_table;
    int id = *slot;
    int offset = id * 10 + 8;
    unsigned char *base = &g_race_block_base;
    unsigned char *entry = entries + offset;

    return arcade_handle_saved_car_list_row(action, arg2, index, (unsigned int)(base + 0x7c9c), (unsigned int)entry, id);
}

static int arcade_handle_right_slot0_car_list_item(int action, unsigned int arg2, int index)
{
    short *table = g_arcade_pair_saved_car_index_maps;
    short *slot = table + index;
    unsigned char *entries = (unsigned char *)&g_arcade_slot0_car_summary_table;
    int id = slot[100];
    int offset = id * 10 + 8;
    unsigned char *base = &g_race_block_base;
    unsigned char *entry = entries + offset;

    return arcade_handle_saved_car_list_row(action, arg2, index, (unsigned int)(base + 0x3c74), (unsigned int)entry, id);
}

static int arcade_handle_right_slot1_car_list_item(int arg1, unsigned int arg2, int index)
{
    short *table = g_arcade_pair_saved_car_index_maps;
    short *slot = table + index;
    unsigned char *entries = (unsigned char *)&g_arcade_slot1_car_summary_table;
    int id = slot[100];
    int offset = id * 10 + 8;
    unsigned char *base = &g_race_block_base;
    unsigned char *entry = entries + offset;

    return arcade_handle_saved_car_list_row(arg1, arg2, index, (unsigned int)(base + 0x7c9c), (unsigned int)entry, id);
}

extern char g_arcade_pair_player_states[], g_arcade_pair_label_elements[], g_arcade_pair_player_captions[], g_arcade_pair_class_captions[], g_arcade_pair_car_selections[], g_arcade_pair_car_previews[];
extern char g_arcade_player_choice_labels[];
extern short g_arcade_left_car_selection_index, g_arcade_right_car_selection_index;
extern void arcade_start_caption(void *, int);
extern void arcade_start_layer_element(unsigned int);
extern void arcade_set_short_timer_preset();
extern void arcade_init_player_choice_panel(void *, void *);
extern void arcade_init_layer_element(void *, void *);

void arcade_init_two_player_car_selection(char *state, int resume)
{
    struct Callback { int pad[2]; void (*fn)(unsigned int, unsigned int); char *state; };
    struct Selection { char pad[160]; short slot0, slot1, id0, id1; };
    struct Entry { char pad[140]; int value; char rest[20]; };
    struct Widget { char pad[12]; short flags; char gap[18]; char *text; char rest[8]; };
    struct Save { char pad[15476]; struct Slot { short count; short pad; struct Entry entries[100]; char rest[20]; } slots[2]; };
    struct Player { char mode, index, pad, flag; short timer; };
    struct Players { struct Player left, right; };
    enum { playerMenuDelay = GT2_MENU_DELAY_FRAMES, resumeDelay = GT2_MENU_RESUME_FRAMES };
#if GT2_NTSC_ARCADE
    enum { textOffset = 222 };
#else
    enum { textOffset = 211 };
#endif
    short *out;
    int slot, index, id, i;
    int *p, *timer;
    p = *(int **)(state + 456);

    timer = p;
    if (resume) {
        p[6] = playerMenuDelay;
        p[7] = resumeDelay;
        arcade_reset_image_pair(state + 572);
        slot = ((struct Selection *)&g_arcade_race_menu_snapshot)->slot0;
        if (slot < 0) {
            int value;
            index = ((struct Players *)g_arcade_pair_player_states)->left.index;
            id = g_arcade_left_car_selection_index;
            ((struct Players *)g_arcade_pair_player_states)->left.mode = 7;
            value = arcade_get_car_image_index(index, id);
            arcade_request_pair_image(state + 572, value, encode_five_character_code(arcade_get_car_code(index, id)));
        } else {
            struct Save *save = (struct Save *)&g_race_block_base;
            struct Slot *data = &save->slots[slot];
            id = ((struct Selection *)&g_arcade_race_menu_snapshot)->id0;
            ((struct Players *)g_arcade_pair_player_states)->left.mode = 3;
            arcade_request_pair_image(state + 572, -1, ((struct Entry *)(id * 164 + (char *)data + 4))->value);
        }
        arcade_reset_image_pair(state + 616);
        slot = ((struct Selection *)&g_arcade_race_menu_snapshot)->slot1;
        if (slot < 0) {
            int value;
            index = ((struct Players *)g_arcade_pair_player_states)->right.index;
            id = g_arcade_right_car_selection_index;
            ((struct Players *)g_arcade_pair_player_states)->right.mode = 7;
            value = arcade_get_car_image_index(index, id);
            arcade_request_pair_image(state + 616, value, encode_five_character_code(arcade_get_car_code(index, id)));
        } else {
            struct Save *save = (struct Save *)&g_race_block_base;
            struct Slot *data = &save->slots[slot];
            id = ((struct Selection *)&g_arcade_race_menu_snapshot)->id1;
            ((struct Players *)g_arcade_pair_player_states)->right.mode = 3;
            arcade_request_pair_image(state + 616, -1, ((struct Entry *)(id * 164 + (char *)data + 4))->value);
        }
        arcade_start_caption(g_arcade_pair_player_captions, -1);
        arcade_start_caption(g_arcade_pair_player_captions + 44, -1);
        arcade_start_layer_element((unsigned int)g_arcade_pair_label_elements);
        arcade_start_layer_element((unsigned int)(g_arcade_pair_label_elements + 28));
        arcade_start_caption(g_arcade_pair_class_captions, -1);
        arcade_start_caption(g_arcade_pair_class_captions + 44, -1);
        g_arcade_two_player_car_selection_transition_progress = 0;
        return;
    }
    timer[5] = playerMenuDelay;
    timer[6] = playerMenuDelay;
    timer[7] = -1;
    ((struct Players *)g_arcade_pair_player_states)->left.mode = 0;
    ((struct Players *)g_arcade_pair_player_states)->right.mode = 0;
    ((struct Players *)g_arcade_pair_player_states)->left.index = 0;
    ((struct Players *)g_arcade_pair_player_states)->right.index = 0;
    ((struct Players *)g_arcade_pair_player_states)->left.flag = 0;
    ((struct Players *)g_arcade_pair_player_states)->right.flag = 0;
    ((struct Players *)g_arcade_pair_player_states)->left.timer = playerMenuDelay;
    ((struct Players *)g_arcade_pair_player_states)->right.timer = playerMenuDelay;
    arcade_set_short_timer_preset(*(void **)(state + 552));
    g_arcade_two_player_car_selection_transition_progress = 0;
    arcade_init_player_choice_panel(g_arcade_pair_player_captions, &g_arcade_menu_panel_style_1);
    ((struct Widget *)g_arcade_pair_player_captions)[0].text = g_arcade_player_choice_labels;
    arcade_init_player_choice_panel(g_arcade_pair_player_captions + 44, &g_arcade_menu_panel_style_1);
    ((struct Widget *)g_arcade_pair_player_captions)[1].text = g_arcade_player_choice_labels + 12;
    ((struct Widget *)g_arcade_pair_player_captions)[1].flags |= 256;
    arcade_init_layer_element(g_arcade_pair_label_elements, &g_arcade_menu_label_style_1);
    arcade_init_layer_element(g_arcade_pair_label_elements + 28, &g_arcade_menu_label_style_2);
    arcade_init_player_choice_panel(g_arcade_pair_class_captions, &g_arcade_menu_panel_style_2);
    ((struct Widget *)g_arcade_pair_class_captions)[0].text = g_arcade_player_choice_labels - textOffset;
    arcade_init_player_choice_panel(g_arcade_pair_class_captions + 44, &g_arcade_menu_panel_style_2);
    ((struct Widget *)g_arcade_pair_class_captions)[1].text = g_arcade_player_choice_labels - textOffset;
    if (*(short *)&g_arcade_selected_entry_mode == 4) {
        g_arcade_menu_layouts[0].items = g_arcade_menu_items_4;
        g_arcade_menu_layouts[1].items = g_arcade_menu_items_8;
        g_arcade_menu_layouts[0].count = 3;
        g_arcade_menu_layouts[1].count = 3;
        g_arcade_menu_items_4[1].flags &= 127;
        g_arcade_menu_items_8[1].flags &= 127;
        if (!((struct Save *)&g_race_block_base)->slots[0].count) {
            g_arcade_menu_items_4[1].flags |= 128;
            g_arcade_menu_items_8[1].flags |= 128;
        }
        g_arcade_menu_items_4[2].flags &= 127;
        g_arcade_menu_items_8[2].flags &= 127;
        if (!((struct Save *)&g_race_block_base)->slots[1].count) {
            g_arcade_menu_items_4[2].flags |= 128;
            g_arcade_menu_items_8[2].flags |= 128;
        }
    } else {
        if (arcade_has_flagged_primary_entry()) {
            g_arcade_menu_layouts[0].count = 6;
            g_arcade_menu_layouts[0].items = g_arcade_menu_items_1;
            g_arcade_menu_layouts[1].count = 6;
            g_arcade_menu_layouts[1].items = g_arcade_menu_items_5;
        } else {
            g_arcade_menu_layouts[0].count = 5;
            g_arcade_menu_layouts[0].items = g_arcade_menu_items_2;
            g_arcade_menu_layouts[1].count = 5;
            g_arcade_menu_layouts[1].items = g_arcade_menu_items_6;
        }
        g_arcade_menu_items_3[0].flags &= 127;
        g_arcade_menu_items_7[0].flags &= 127;
        if (!((struct Save *)&g_race_block_base)->slots[0].count) {
            g_arcade_menu_items_3[0].flags |= 128;
            g_arcade_menu_items_7[0].flags |= 128;
        }
        g_arcade_menu_items_3[1].flags &= 127;
        g_arcade_menu_items_7[1].flags &= 127;
        if (!((struct Save *)&g_race_block_base)->slots[1].count) {
            g_arcade_menu_items_3[1].flags |= 128;
            g_arcade_menu_items_7[1].flags |= 128;
        }
    }
    arcade_init_menu_list(g_arcade_menu_layouts);
    arcade_init_menu_list(g_arcade_menu_layouts + 1);
    ((struct Callback *)&g_arcade_menu_dialog_1)->fn = arcade_draw_left_car_selection_item;
    ((struct Callback *)&g_arcade_menu_dialog_1)->state = state;
    arcade_selection_init(g_arcade_pair_car_selections, &g_arcade_menu_dialog_1, 0);
    ((struct Callback *)&g_arcade_menu_dialog_2)->fn = arcade_draw_right_car_selection_item;
    ((struct Callback *)&g_arcade_menu_dialog_2)->state = state;
    arcade_selection_init(g_arcade_pair_car_selections + 44, &g_arcade_menu_dialog_2, 0);
    arcade_cancel_car_load(*(void **)(state + 552), state);
    arcade_cancel_car_load(*(void **)(state + 556), state);
    arcade_reset_two_player_car_preview((void *)g_arcade_pair_car_previews);
    arcade_reset_two_player_car_preview((void *)(g_arcade_pair_car_previews + 220));
    arcade_reset_image_pair(state + 572);
    arcade_reset_image_pair(state + 616);
    arcade_init_car_info_display((unsigned int)g_arcade_pair_car_info_displays[0]);
    arcade_init_car_info_display((unsigned int)g_arcade_pair_car_info_displays[1]);
    arcade_init_choice_menu(g_arcade_pair_primary_choice_menus[0], &g_arcade_primary_choice_config);
    arcade_init_choice_menu(g_arcade_pair_primary_choice_menus[1], &g_arcade_alt_primary_choice_config);
    arcade_init_choice_menu(g_arcade_pair_secondary_choice_menus[0], &g_arcade_secondary_choice_config);
    arcade_init_choice_menu(g_arcade_pair_secondary_choice_menus[1], &g_arcade_alt_secondary_choice_config);
    {
        int count = ((struct Save *)&g_race_block_base)->slots[0].count;
        g_arcade_menu_choices[0].selection = count;
    }
    initMenuList(g_arcade_menu_choices, arcade_handle_left_slot0_car_list_item, state);
    {
        int count = ((struct Save *)&g_race_block_base)->slots[1].count;
        g_arcade_menu_choices[1].selection = count;
    }
    initMenuList(g_arcade_menu_choices + 1, arcade_handle_left_slot1_car_list_item, state);
    {
        int count = ((struct Save *)&g_race_block_base)->slots[0].count;
        g_arcade_menu_choices[2].selection = count;
    }
    initMenuList(g_arcade_menu_choices + 2, arcade_handle_right_slot0_car_list_item, state);
    {
        int count = ((struct Save *)&g_race_block_base)->slots[1].count;
        g_arcade_menu_choices[3].selection = count;
    }
    initMenuList(g_arcade_menu_choices + 3, arcade_handle_right_slot1_car_list_item, state);
    i = 0;
    out = g_arcade_pair_saved_car_index_maps;
    for (; i < 100; i++, out++) {
        out[0] = i;
        out[100] = i;
    }
}

extern char g_arcade_pair_label_elements[];
extern char g_arcade_pair_player_captions[];
extern char g_arcade_pair_class_captions[];
extern char g_arcade_pair_car_selections[];
extern char g_arcade_pair_car_previews[];
void arcade_draw_layer_element();


static unsigned int arcade_update_player_car_selection(unsigned int arg1, unsigned int inputEnabled, int i, unsigned int arg4)
{
    struct Context {
        char pad[420];
        int input[2][4];
        void *font;
        char gap[80];
        int ot;
        char gap2[12];
        struct ArcadeMenuItem *sel[2];
        char gap3[12], preview[2][44];
    };
    struct Player { char mode, kind, current, refresh; short timer; };
    struct Choice {
        char pad[160];
        short slot[2], entry[2];
        int value[2];
        unsigned char level[2];
        short index[2];
        unsigned char option[2];
    };
    struct Widget { int pad[5], label, gap[2], text, rest[2]; };
    struct Menu { short pad[5], index, count, gap, active, rest[11]; char *items; };
    struct Entry { char pad[140]; int value; char rest[20]; };
    struct Save { char pad[15476]; struct Slot { int count; struct Entry entries[100]; char rest[20]; } slots[2]; };
    struct Item { char pad[2], type, rest[7]; };
    struct Table { int pad[2]; struct Item items[100]; };
    enum { slotDelay = GT2_HUD_ROW_HEIGHT, menuDelay = GT2_FADE_FRAMES, previewDelay = GT2_THIRD_SECOND_FRAMES };
    short buf[8];
    int first, second;
    int result = 1;
    int *input = ((struct Context *)arg1)->input[i];
    int *kindInput, *menuInput, *optionInput, *levelInput, *slot0Input, *slot1Input;
    void *preview = ((struct Context *)arg1)->preview[i];
    int kind, action, option, level, slot0, slot1;
    int keys, index, busy;

    busy = ((struct Context *)arg1)->sel[i]->busy != 0;
    if (((struct Player *)arg4)->refresh & busy) {
        int id;
        void *font;
        switch (((struct Player *)arg4)->kind) {
        case 4:
        case 5:
        {
            short *spec = buf;
            arcade_extract_selection_specs(((struct Context *)arg1)->sel[i], spec);
            id = arcade_get_selection_id(((struct Context *)arg1)->sel[i]);
            font = ((struct Context *)arg1)->font;
            arcade_set_car_info(g_arcade_pair_car_info_displays[i], id, 0,
                          g_arcade_saved_car_info_name, spec, -1, 0, font);
            break;
        }
        default:
        {
            char *names = g_arcade_car_info_names_by_kind[(int)((struct Player *)arg4)->kind];
            short *specs = g_arcade_car_specs_by_kind[(int)((struct Player *)arg4)->kind];
            int value = get_car_variant_values_and_codes(((struct Context *)arg1)->sel[i]->id, &first, &second);
            struct Menu *menu = (struct Menu *)(i * 44 + g_arcade_pair_car_selections);
            index = menu->index;
            id = arcade_get_selection_id(((struct Context *)arg1)->sel[i]);
            font = ((struct Context *)arg1)->font;
            arcade_set_car_info(g_arcade_pair_car_info_displays[i], id, ((struct Context *)arg1)->sel[i]->data,
                          names + index * 3, specs + index * 5, value, first, font);
            break;
        }
        }
        ((struct Player *)arg4)->refresh = 0;
    }
    if (((struct Context *)arg1)->sel[i]->ready)
        arcade_advance_car_preview(g_arcade_pair_car_previews + i * 220, (int)((struct Context *)arg1)->input[i], ((struct Context *)arg1)->ot);
    arcade_update_car_info_display(g_arcade_pair_car_info_displays[i]);

    kindInput = menuInput = optionInput = levelInput = slot0Input = slot1Input = 0;
    keys = input[1];
    if (!inputEnabled) {
        input = 0;
        keys = 0;
    }
    switch (((struct Player *)arg4)->mode) {
    case 0:
        kindInput = input;
        break;
    case 2:
    case 5:
        menuInput = input;
        break;
    case 3:
    case 6:
        optionInput = input;
        break;
    case 7:
        levelInput = input;
        break;
    case 1:
        switch (((struct Choice *)&g_arcade_race_menu_snapshot)->slot[i]) {
        case 0:
            slot0Input = input;
            break;
        case 1:
            slot1Input = input;
            break;
        }
        break;
    }
    kind = (int)arcade_update_menu_list(g_arcade_menu_layouts + i, kindInput);
    action = arcade_selection_update(i * 44 + g_arcade_pair_car_selections, menuInput);
    option = arcade_update_choice_menu(g_arcade_pair_primary_choice_menus[i], optionInput);
    level = arcade_update_choice_menu(g_arcade_pair_secondary_choice_menus[i], levelInput);
    slot0 = handleMenuListInput(((char (*)[2][52])g_arcade_menu_choices)[i][0], slot0Input);
    slot1 = handleMenuListInput(((char (*)[2][52])g_arcade_menu_choices)[i][1], slot1Input);
    switch (((struct Player *)arg4)->mode) {
    case 0:
        if (((struct Player *)arg4)->timer > 0 && --((struct Player *)arg4)->timer == 0)
            arcade_open_menu_list(g_arcade_menu_layouts + i);
        switch (kind) {
        case -4:
            set_sound_mode(0);
            break;
        case -3:
            set_sound_mode(6);
            break;
        case -2:
            break;
        case -1:
            arcade_close_menu_list(g_arcade_menu_layouts + i);
            result = 0;
            break;
        case 4:
        case 5:
            set_sound_mode(1);
            ((struct Player *)arg4)->kind = kind;
            arcade_close_menu_list(g_arcade_menu_layouts + i);
            ((struct Player *)arg4)->timer = slotDelay;
            ((struct Player *)arg4)->mode = 1;
            ((struct Choice *)&g_arcade_race_menu_snapshot)->slot[i] = kind - 4;
            break;
        default:
            set_sound_mode(1);
            ((struct Player *)arg4)->kind = kind;
            index = arcade_get_initial_car_index(kind);
            arcade_close_menu_list(g_arcade_menu_layouts + i);
            {
                int label = g_arcade_class_caption_labels[kind];
                struct Widget *widget = (struct Widget *)(i * 44 + g_arcade_pair_class_captions);
                widget->label = label;
            }
            ((struct Widget *)(i * 44 + g_arcade_pair_class_captions))->text = (int)g_arcade_menu_strings_1[kind];
            arcade_start_caption(i * 44 + g_arcade_pair_class_captions, -1);
            {
                int count = gArcadeCarCountsByMode[kind];
                ((struct Menu *)(i * 44 + g_arcade_pair_car_selections))->active = 1;
                ((struct Menu *)(i * 44 + g_arcade_pair_car_selections))->index = index;
                ((struct Menu *)(i * 44 + g_arcade_pair_car_selections))->count = count;
            }
            ((struct Menu *)(i * 44 + g_arcade_pair_car_selections))->items = g_arcade_car_menu_items_by_kind[kind];
            arcade_reset_image_pair(preview);
            arcade_request_pair_image(preview, arcade_get_car_image_index(((struct Player *)arg4)->kind, index), encode_five_character_code(arcade_get_car_code(((struct Player *)arg4)->kind, index)));
            arcade_set_selection_from_name(((struct Context *)arg1)->sel[i], (void *)arg1, (const char *)arcade_get_car_code(((struct Player *)arg4)->kind, index), 0);
            arcade_reset_two_player_car_preview((void *)(g_arcade_pair_car_previews + i * 220));
            ((struct Player *)arg4)->mode = 5;
            ((struct Player *)arg4)->timer = menuDelay;
            ((struct Choice *)&g_arcade_race_menu_snapshot)->slot[i] = -1;
            break;
        }
        break;
    case 1:
    {
        int slot = ((struct Choice *)&g_arcade_race_menu_snapshot)->slot[i];
        int selection;
        if (((struct Player *)arg4)->timer > 0 && --((struct Player *)arg4)->timer == 0)
            startMenuListOpen(((char (*)[2][52])g_arcade_menu_choices)[i][slot]);
        selection = slot ? slot1 : slot0;
        switch (selection) {
        case -4:
            set_sound_mode(0);
            break;
        case -3:
            set_sound_mode(6);
            break;
        case -2:
            break;
        case -1:
            set_sound_mode(2);
            startMenuListClose(((char (*)[2][52])g_arcade_menu_choices)[i][slot]);
            ((struct Player *)arg4)->mode = 0;
            ((struct Player *)arg4)->timer = menuDelay;
            break;
        default:
        {
            int entry = (g_arcade_pair_saved_car_index_maps + selection)[i * 100];
            struct Entry *record;
            struct Slot *data;
            struct Table *table;
            int offset;
            struct Widget *widget;
            unsigned char *save;
            set_sound_mode(1);
            startMenuListClose(((char (*)[2][52])g_arcade_menu_choices)[i][slot]);
            table = (struct Table *)&g_arcade_slot0_car_summary_table + slot;
            index = ((char *)table + entry * 10)[10];
            widget = (struct Widget *)(i * 44 + g_arcade_pair_class_captions);
            widget->label = g_arcade_class_caption_labels[index];
            widget->text = (int)g_arcade_menu_strings_1[index];
            arcade_start_caption(i * 44 + g_arcade_pair_class_captions, -1);
            ((struct Menu *)(i * 44 + g_arcade_pair_car_selections))->count = 1;
            ((struct Menu *)(i * 44 + g_arcade_pair_car_selections))->active = 1;
            save = &g_race_block_base;
            ((struct Menu *)(i * 44 + g_arcade_pair_car_selections))->index = 0;
            ((struct Menu *)(i * 44 + g_arcade_pair_car_selections))->items = 0;
            offset = slot * sizeof(struct Slot) + 15476;
            data = (struct Slot *)(save + offset);
            record = (struct Entry *)((entry * 164 + 4) + (char *)data);
            arcade_request_pair_image(preview, -1, record->value);
            arcade_set_selection_from_group_entry(((struct Context *)arg1)->sel[i], (void *)arg1, slot, entry);
            arcade_reset_two_player_car_preview((void *)(g_arcade_pair_car_previews + i * 220));
            ((struct Player *)arg4)->mode = 2;
            ((struct Player *)arg4)->timer = previewDelay;
            ((struct Choice *)&g_arcade_race_menu_snapshot)->entry[i] = entry;
            ((struct Choice *)&g_arcade_race_menu_snapshot)->value[i] = record->value;
            {
                int color = ((struct Context *)arg1)->sel[i]->index;
                ((struct Choice *)&g_arcade_race_menu_snapshot)->index[i] = color;
            }
            break;
        }
        }
        break;
    }
    case 2:
        if (((struct Player *)arg4)->timer > 0 && --((struct Player *)arg4)->timer == 0) {
            arcade_selection_begin_fade_in(i * 44 + g_arcade_pair_car_selections);
            arcade_switch_car_info_slot(g_arcade_pair_car_info_displays[i]);
            ((struct Player *)arg4)->refresh = 1;
        }
        {
            struct Menu *menu = (struct Menu *)(i * 44 + g_arcade_pair_car_selections);
            index = menu->index;
        }
        switch (action) {
        case -3:
            set_sound_mode(7);
            break;
        case -2:
            break;
        case -1:
            set_sound_mode(2);
            arcade_hide_caption(i * 44 + g_arcade_pair_class_captions);
            arcade_selection_begin_fade_out(i * 44 + g_arcade_pair_car_selections);
            arcade_hide_car_info(g_arcade_pair_car_info_displays[i]);
            arcade_cancel_car_load(((struct Context *)arg1)->sel[i], (void *)arg1);
            ((struct Player *)arg4)->mode = 1;
            ((struct Player *)arg4)->timer = menuDelay;
            break;
        default:
            set_sound_mode(1);
            arcade_init_choice_menu(g_arcade_pair_primary_choice_menus[i], g_arcade_primary_choice_configs[i]);
            arcade_open_choice_menu(g_arcade_pair_primary_choice_menus[i]);
            ((struct Player *)arg4)->refresh = 0;
            arcade_hide_car_info(g_arcade_pair_car_info_displays[i]);
            ((struct Player *)arg4)->mode = 3;
            break;
        }
        break;
    case 3:
        switch (option) {
        case -3:
            set_sound_mode(5);
            break;
        case -2:
            break;
        case -1:
            set_sound_mode(2);
            arcade_switch_car_info_slot(g_arcade_pair_car_info_displays[i]);
            ((struct Player *)arg4)->refresh = 1;
            arcade_close_choice_menu(g_arcade_pair_primary_choice_menus[i]);
            ((struct Player *)arg4)->mode = 2;
            ((struct Player *)arg4)->timer = 0;
            break;
        default:
            if (((struct Context *)arg1)->sel[i]->ready) {
                set_sound_mode(1);
                arcade_close_choice_menu(g_arcade_pair_primary_choice_menus[i]);
                ((struct Choice *)&g_arcade_race_menu_snapshot)->option[i] = g_arcade_primary_choice_option_values[option];
                ((struct Player *)arg4)->mode = 4;
            } else {
                set_sound_mode(0);
            }
            break;
        }
        break;
    case 4:
        if (keys & 0x500) {
            set_sound_mode(2);
            arcade_open_choice_menu(g_arcade_pair_primary_choice_menus[i]);
            ((struct Player *)arg4)->mode = 3;
        }
        break;
    case 5:
        if (((struct Player *)arg4)->timer > 0) {
            --((struct Player *)arg4)->timer;
            if (((struct Player *)arg4)->timer == 0) {
                arcade_selection_begin_fade_in(i * 44 + g_arcade_pair_car_selections);
                arcade_switch_car_info_slot(g_arcade_pair_car_info_displays[i]);
                ((struct Player *)arg4)->refresh = 1;
            }
        }
        if (!((struct Player *)arg4)->timer) {
            int *pad = ((struct Context *)arg1)->input[i];
            keys = pad[1] | pad[3];
            if (!inputEnabled)
                keys = 0;
            if (keys & 1)
                arcade_step_selection(((struct Context *)arg1)->sel[i], -1);
            if (keys & 2)
                arcade_step_selection(((struct Context *)arg1)->sel[i], 1);
            if (keys & 3)
                set_sound_mode(5);
            arcade_set_car_info_selection(g_arcade_pair_car_info_displays[i], ((struct Context *)arg1)->sel[i]->index);
        }
        {
            struct Menu *menu = (struct Menu *)(i * 44 + g_arcade_pair_car_selections);
            index = menu->index;
        }
        switch (action) {
        case -3:
            set_sound_mode(7);
            ((struct Player *)arg4)->current = index;
            arcade_request_pair_image(preview, arcade_get_car_image_index(((struct Player *)arg4)->kind, index), encode_five_character_code(arcade_get_car_code(((struct Player *)arg4)->kind, index)));
            arcade_set_selection_from_name(((struct Context *)arg1)->sel[i], (void *)arg1, (const char *)arcade_get_car_code(((struct Player *)arg4)->kind, index), index);
            arcade_reset_two_player_car_preview((void *)(g_arcade_pair_car_previews + i * 220));
            arcade_switch_car_info_slot(g_arcade_pair_car_info_displays[i]);
            ((struct Player *)arg4)->refresh = 1;
            break;
        case -2:
            break;
        case -1:
            set_sound_mode(2);
            arcade_hide_caption(i * 44 + g_arcade_pair_class_captions);
            arcade_selection_begin_fade_out(i * 44 + g_arcade_pair_car_selections);
            arcade_hide_car_info(g_arcade_pair_car_info_displays[i]);
            arcade_cancel_car_load(((struct Context *)arg1)->sel[i], (void *)arg1);
            ((struct Player *)arg4)->mode = 0;
            ((struct Player *)arg4)->timer = menuDelay;
            break;
        default:
            set_sound_mode(1);
            arcade_init_choice_menu(g_arcade_pair_primary_choice_menus[i], g_arcade_primary_choice_configs[i]);
            arcade_open_choice_menu(g_arcade_pair_primary_choice_menus[i]);
            ((struct Player *)arg4)->refresh = 0;
            arcade_hide_car_info(g_arcade_pair_car_info_displays[i]);
            ((struct Choice *)&g_arcade_race_menu_snapshot)->value[i] = encode_five_character_code(arcade_get_car_code(((struct Player *)arg4)->kind, index));
            {
                int color = ((struct Context *)arg1)->sel[i]->index;
                ((struct Choice *)&g_arcade_race_menu_snapshot)->index[i] = color;
            }
            ((struct Player *)arg4)->mode = 6;
            break;
        }
        break;
    case 6:
        switch (option) {
        case -3:
            set_sound_mode(5);
            break;
        case -2:
            break;
        case -1:
            set_sound_mode(2);
            arcade_switch_car_info_slot(g_arcade_pair_car_info_displays[i]);
            ((struct Player *)arg4)->refresh = 1;
            arcade_close_choice_menu(g_arcade_pair_primary_choice_menus[i]);
            ((struct Player *)arg4)->mode = 5;
            ((struct Player *)arg4)->timer = 0;
            break;
        default:
            set_sound_mode(1);
            arcade_close_choice_menu(g_arcade_pair_primary_choice_menus[i]);
            arcade_init_choice_menu(g_arcade_pair_secondary_choice_menus[i], g_arcade_secondary_choice_configs[i]);
            arcade_open_choice_menu(g_arcade_pair_secondary_choice_menus[i]);
            ((struct Choice *)&g_arcade_race_menu_snapshot)->option[i] = g_arcade_primary_choice_option_values[option];
            ((struct Player *)arg4)->mode = 7;
            break;
        }
        break;
    case 7:
        switch (level) {
        case -3:
            set_sound_mode(6);
            break;
        case -2:
            break;
        case -1:
            set_sound_mode(2);
            arcade_open_choice_menu(g_arcade_pair_primary_choice_menus[i]);
            arcade_close_choice_menu(g_arcade_pair_secondary_choice_menus[i]);
            ((struct Player *)arg4)->mode = 6;
            break;
        default:
            if (((struct Context *)arg1)->sel[i]->ready) {
                set_sound_mode(1);
                arcade_close_choice_menu(g_arcade_pair_secondary_choice_menus[i]);
                ((struct Choice *)&g_arcade_race_menu_snapshot)->level[i] = g_arcade_primary_choice_option_values[level];
                ((struct Player *)arg4)->mode = 8;
            } else {
                set_sound_mode(0);
            }
            break;
        }
        break;
    case 8:
        if (keys & 0x500) {
            set_sound_mode(2);
            arcade_open_choice_menu(g_arcade_pair_secondary_choice_menus[i]);
            ((struct Player *)arg4)->mode = 7;
        }
        break;
    }
    return result;
}


static void arcade_close_player_car_selection(int i, char *state)
{
    struct Selection { char pad[160]; short index[2]; };

    switch (*state) {
    case 0:
        if (!*(short *)(state + 4))
            arcade_close_menu_list(g_arcade_menu_layouts + i);
        break;
    case 1:
        if (!*(short *)(state + 4))
            startMenuListClose(((char (*)[2][52])g_arcade_menu_choices)[i][((struct Selection *)&g_arcade_race_menu_snapshot)->index[i]]);
        break;
    case 2:
    case 5:
        arcade_hide_caption(g_arcade_pair_class_captions + i * 44);
        if (!*(short *)(state + 4)) {
            arcade_selection_begin_fade_out(g_arcade_pair_car_selections + i * 44);
            arcade_hide_car_info(g_arcade_pair_car_info_displays[i]);
        }
        break;
    case 3:
    case 6:
        arcade_hide_caption(g_arcade_pair_class_captions + i * 44);
        arcade_selection_begin_fade_out(g_arcade_pair_car_selections + i * 44);
        arcade_close_choice_menu(g_arcade_pair_primary_choice_menus[i]);
        break;
    case 7:
        arcade_hide_caption(g_arcade_pair_class_captions + i * 44);
        arcade_selection_begin_fade_out(g_arcade_pair_car_selections + i * 44);
        arcade_close_choice_menu(g_arcade_pair_secondary_choice_menus[i]);
        break;
    case 4:
    case 8:
        arcade_hide_caption(g_arcade_pair_class_captions + i * 44);
        arcade_selection_begin_fade_out(g_arcade_pair_car_selections + i * 44);
        break;
    }
}

extern char g_arcade_pair_player_states[];
extern int g_arcade_course_selection_entry[];
extern void arcade_update_caption(void *);
extern void arcade_update_layer_element(unsigned int);
extern void arcade_begin_layer_element_exit(void *);
unsigned int arcade_update_two_player_car_selection(unsigned int arg1, unsigned int arg2)
{
    struct Timers { int pad[5]; int start, delay, prompt; };
    struct Timers *p = *(struct Timers **)(arg1 + 456);
    int a, b, result;
    char *left, *right;
    struct Flags { short pad[8]; unsigned short mask, inverse; };

    menu_advance_rect_transition(&g_arcade_two_player_car_selection_transition);
    result = 0;
    if (p->delay > 0)
        --p->delay;
    if (p->start > 0 && --p->start == 0) {
        arcade_start_caption(g_arcade_pair_player_captions, -1);
        arcade_start_caption(g_arcade_pair_player_captions + 44, -1);
        arcade_start_layer_element((unsigned int)g_arcade_pair_label_elements);
        arcade_start_layer_element((unsigned int)(g_arcade_pair_label_elements + 28));
    }
    if (p->prompt > 0 && --p->prompt == 0) {
        if (g_arcade_pair_player_states[0] == 7)
            arcade_open_choice_menu(g_arcade_pair_secondary_choice_menus[0]);
        else
            arcade_open_choice_menu(g_arcade_pair_primary_choice_menus[0]);
        if (g_arcade_pair_player_states[6] == 7)
            arcade_open_choice_menu(g_arcade_pair_secondary_choice_menus[1]);
        else
            arcade_open_choice_menu(g_arcade_pair_primary_choice_menus[1]);
        arcade_selection_begin_fade_in(g_arcade_pair_car_selections);
        arcade_selection_begin_fade_in(g_arcade_pair_car_selections + 44);
    }
    arcade_update_caption(g_arcade_pair_player_captions);
    arcade_update_caption(g_arcade_pair_player_captions + 44);
    arcade_update_layer_element((unsigned int)g_arcade_pair_label_elements);
    arcade_update_layer_element((unsigned int)(g_arcade_pair_label_elements + 28));
    arcade_update_caption(g_arcade_pair_class_captions);
    arcade_update_caption(g_arcade_pair_class_captions + 44);
    left = g_arcade_pair_player_states;
    right = left + 6;
    a = arcade_update_player_car_selection(arg1, arg2, 0, (unsigned int)left);
    b = arcade_update_player_car_selection(arg1, arg2, 1, (unsigned int)right);
    if (a & (b ^ 1))
        arcade_close_player_car_selection(0, left);
    if (b & (a ^ 1))
        arcade_close_player_car_selection(1, right);
    if ((a ^ 1) | (b ^ 1)) {
        set_sound_mode(4);
        result = 2;
        arcade_hide_caption(g_arcade_pair_player_captions);
        arcade_hide_caption(g_arcade_pair_player_captions + 44);
        arcade_begin_layer_element_exit(g_arcade_pair_label_elements);
        arcade_begin_layer_element_exit(g_arcade_pair_label_elements + 28);
        {
            struct Flags *flags = (struct Flags *)&g_arcade_two_player_car_selection_transition;
            flags->inverse = ~flags->mask;
        }
        arcade_reset_image_pair((void *)(arg1 + 572));
        arcade_reset_image_pair((void *)(arg1 + 616));
        arcade_cancel_car_load(*(void **)(arg1 + 552), (void *)arg1);
        arcade_cancel_car_load(*(void **)(arg1 + 556), (void *)arg1);
        *left = 9;
        *right = 9;
    }
    a = (*left == 8) | (*left == 4);
    b = (*right == 8) | (*right == 4);
    if (a & b) {
        *left = 9;
        *right = 9;
        arcade_hide_caption(g_arcade_pair_player_captions);
        arcade_hide_caption(g_arcade_pair_player_captions + 44);
        arcade_begin_layer_element_exit(g_arcade_pair_label_elements);
        arcade_begin_layer_element_exit(g_arcade_pair_label_elements + 28);
        arcade_hide_caption(g_arcade_pair_class_captions);
        arcade_hide_caption(g_arcade_pair_class_captions + 44);
        {
            struct Flags *flags = (struct Flags *)&g_arcade_two_player_car_selection_transition;
            flags->inverse = ~flags->mask;
        }
        arcade_selection_begin_fade_out(g_arcade_pair_car_selections);
        result = 1;
        arcade_selection_begin_fade_out(g_arcade_pair_car_selections + 44);
        arcade_reset_image_pair((void *)(arg1 + 572));
        arcade_reset_image_pair((void *)(arg1 + 616));
        p->delay = -1;
        set_sound_mode(3);
        arcade_push_stack_entry((struct ArcadeStack *)arg1, (int)g_arcade_course_selection_entry);
    }
    return result;
}

unsigned int arcade_draw_two_player_car_selection(char *state, char *ctx, unsigned int arg3, unsigned int arg4)
{
    struct Item { char pad[16]; short x, y; char rest[24]; };
    struct { short x, y, w, h; } clip;
    char *frame = *(char **)(ctx + 8);
    void *arg = *(void **)(state + 452);
    struct ArcadeCountdown *count = *(struct ArcadeCountdown **)(state + 456);
    char *layer = frame + 8;
    void *font;

    menu_draw_centered_transition_rect(&g_arcade_two_player_car_selection_transition, layer, arg3, arg4);
    arcade_draw_menu_list(g_arcade_menu_layouts, layer, arg);
    arcade_draw_menu_list(g_arcade_menu_layouts + 1, layer, arg);
    draw_ui_list(g_arcade_menu_choices, layer);
    draw_ui_list(g_arcade_menu_choices + 1, layer);
    draw_ui_list(g_arcade_menu_choices + 2, layer);
    draw_ui_list(g_arcade_menu_choices + 3, layer);
    arcade_selection_draw(g_arcade_pair_car_selections, layer);
    arcade_selection_draw(g_arcade_pair_car_selections + 44, layer);
    font = arg;
    if (!count->mode) {
        arg = 0;
        arcade_render_car_preview(*(int *)(state + 552), state + 188, arg, g_arcade_pair_car_previews);
        arcade_render_car_preview(*(int *)(state + 556), state + 204, arg, g_arcade_pair_car_previews + 220);
    }
    {
        struct Item *item = (struct Item *)g_arcade_pair_player_captions;
        item->x = 20;
        item->y = 108;
        arcade_draw_player_choice_panel(item, frame, font);
        ++item;
        item->x = 332;
        item->y = 456;
        arcade_draw_player_choice_panel(item, frame, font);
    }
    arcade_draw_layer_element(g_arcade_pair_label_elements, layer, 0, 88);
    arcade_draw_layer_element(g_arcade_pair_label_elements + 28, layer, 352, 436);
    gpu_alloc_draw_mode(layer, 544);
    {
        struct Item *item = (struct Item *)g_arcade_pair_class_captions;
        item->x = 156;
        item->y = 108;
        arcade_draw_player_choice_panel(item, frame, font);
        ++item;
        item->x = 196;
        item->y = 456;
        arcade_draw_player_choice_panel(item, frame, font);
    }
    clip.x = 138;
    clip.y = 94;
    clip.w = 210;
    clip.h = 144;
    ot_layer_set_clip(state + 188, &clip);
    clip.x = 4;
    clip.y = 302;
    clip.w = 210;
    clip.h = 144;
    return ot_layer_set_clip(state + 204, &clip);
}

extern short g_arcade_course_movie_delay_timer;
extern short g_arcade_course_pending_movie_command;

static void arcade_schedule_record_menu_selection_action(short arg1)
{
    *(unsigned short *)&g_arcade_course_pending_movie_command = arg1;
    *(unsigned short *)&g_arcade_course_movie_delay_timer = GT2_FADE_FRAMES;
}

extern short g_arcade_entry_table_0_count;
extern short g_arcade_entry_table_1_count;
extern short g_arcade_entry_table_2_count;
extern short g_arcade_entry_table_3_count;
extern short g_arcade_entry_table_4_count;
extern short g_arcade_entry_table_5_count;
extern short g_arcade_entry_table_6_count;

static void arcade_get_course_entry_tables(unsigned int *first, unsigned int *second, int *firstCount, int *secondCount)
{
    struct ArcadeEntry *a, *b;

    switch (*(short *)&g_arcade_selected_entry_mode) {
    case 0:
        a = gArcadeEntryTable0;
        b = gArcadeEntryTable1;
        *firstCount = g_arcade_entry_table_0_count;
        *secondCount = g_arcade_entry_table_1_count;
        break;
    case 1:
        a = gArcadeEntryTable2;
        b = gArcadeEntryTable3;
        *firstCount = g_arcade_entry_table_2_count;
        *secondCount = g_arcade_entry_table_3_count;
        break;
    case 2:
        a = b = gArcadeEntryTable4;
        *firstCount = g_arcade_entry_table_4_count;
        *secondCount = g_arcade_entry_table_4_count;
        break;
    case 3:
        a = b = gArcadeEntryTable5;
        *firstCount = g_arcade_entry_table_5_count;
        *secondCount = g_arcade_entry_table_5_count;
        break;
    case 4:
        a = b = gArcadeEntryTable6;
        *firstCount = g_arcade_entry_table_6_count;
        *secondCount = g_arcade_entry_table_6_count;
        break;
    }
    *first = (unsigned int)a;
    *second = (unsigned int)b;
}

static void *arcade_resolve_course_entry(void *base, void *alternate, int useAlternate, int index)
{
    struct Entry { char pad[28], flag, tail[3]; };
    struct Entry *entry = base;

    if (useAlternate)
        entry = alternate;
    entry += index;
    if (!entry->flag)
        entry = &((struct Entry *)base)[index];
    return entry;
}

extern int crt_strcat(char *, char *);
extern unsigned char g_arcade_course_text_fade_start_color[];
extern unsigned char g_arcade_course_name_color[];
extern unsigned char g_arcade_marked_course_name_color[];
extern int menu_interpolate_color(unsigned char *, unsigned char *, int, int);

static void arcade_draw_course_selection_item(void *arg1, int selected)
{
    typedef struct { long vx, vy, vz; } Vec3;
    extern struct ArcadeFontTable g_arcade_caption_font_table;
    struct MenuSliderTextContext {
        Vec3 font;
        unsigned int flags;
        void *draw;
        unsigned int color;
    } *text;
    struct Item {
        int pad;
        void *draw;
        short x, y, level, alternate, index;
        char *owner;
    } *item = arg1;
    struct Entry { int pad; char *name; int pad2; unsigned int flags; } *entry;
    char buf[128];
    char mark[8];
    unsigned int first, second;
    int firstCount, secondCount;
    char *list;
    struct { struct MenuSliderTextContext *text; } context[1];
    void *draw;
    int x, y, level, alternate, index;

    list = item->owner + 660;
    text = *(struct MenuSliderTextContext **)(item->owner + 452);
    draw = item->draw;
    x = item->x;
    y = item->y;
    level = item->level;
    bzero(buf, 128);
    mark[0] = 127;
    mark[1] = 0;
    context->text = text;
    index = item->index;
    alternate = item->alternate;
    if (selected < 0)
        return;
    applyFontStyle(&text->font, &g_arcade_caption_font_table);
    text->draw = draw;
    text->flags = (text->flags & ~0x600000) | 0x200000;
    menu_interpolate_color(g_arcade_course_text_fade_start_color, g_arcade_course_name_color, level, 128);
    arcade_get_course_entry_tables(&first, &second, &firstCount, &secondCount);
    entry = arcade_resolve_course_entry((void *)first, (void *)second, alternate, index);
    crt_sprintf_gtos_alias(buf, "%d. ", index + 1);
    if ((entry->flags >> 4) & 1) {
        crt_strcat(buf, mark);
        menu_interpolate_color(g_arcade_course_text_fade_start_color, g_arcade_marked_course_name_color, level, 128);
        text->flags = (text->flags & ~0x600000) | 0x400000;
    }
    crt_strcat(buf, entry->name);
    text = context->text;
    text->color = level | level << 8 | level << 16 | 0x2000000;
    drawSpacedTextCentered(text, buf, x, y + 12, 1);
    if (selected == index)
        arcade_draw_list_image((void *)list, draw, x, y + 130, level);
}

extern unsigned char g_arcade_course_record_pair_view[8];
extern unsigned char g_arcade_course_lap_record_view[8];
int find_course_index();

static void arcade_show_course_record_views(unsigned int arg1, unsigned int arg2, unsigned int arg3, unsigned int arg4)
{
    unsigned int var1;
    unsigned char *base;

    var1 = find_course_index(arg1, arg2, arg3, arg4);
    base = &g_race_block_base;
    arcade_lap_record_view_show(&g_arcade_course_lap_record_view, base + (var1 * 36 + 536));
    arcade_record_pair_view_show(&g_arcade_course_record_pair_view, (void *)arg2);
}

extern unsigned char g_arcade_course_selection_state[48];
extern unsigned char g_arcade_course_label_element_1[32];
extern unsigned char g_arcade_course_label_element_2[28];

void arcade_course_selection_init(unsigned int arg1)
{
    int arr[2];
    unsigned int a;
    unsigned int b;
    int count = 1;
    unsigned int sub = arg1 + 660;
    struct ArcadeCountdown *p = *(struct ArcadeCountdown **)((char *)arg1 + 456);

    arcade_get_course_entry_tables(&a, &b, &arr[0], &arr[1]);
    p->timer = GT2_MENU_DELAY_FRAMES;
    p->mode = 0;
    switch (*(short *)&g_arcade_selected_entry_mode) {
    case 2:
    case 3:
    case 4:
        break;
    default:
        if (arr[1] > 0) {
            count = 2;
        }
        break;
    }
    g_arcade_menu_dialog_3.callback = (void *)arcade_draw_course_selection_item;
    g_arcade_menu_dialog_3.arg = (void *)arg1;
    arr[1] = arr[0];
    arcade_selection_set_option_counts(&g_arcade_course_selection_state, count, arr);
    arcade_selection_init(&g_arcade_course_selection_state, &g_arcade_menu_dialog_3, 0);
    arcade_cancel_list_image_load((void *)sub, (void *)arg1);
    arcade_request_list_image(sub, arg1, *(unsigned int *)(a + 16));
    g_arcade_record_style_1_extra = -1;
    g_arcade_record_style_2_extra = -1;
    g_arcade_record_style_3_extra = -1;
    arcade_lap_record_view_reset(&g_arcade_course_lap_record_view);
    arcade_record_pair_view_reset(&g_arcade_course_record_pair_view);
    arcade_init_layer_element(&g_arcade_course_label_element_1, &g_arcade_label_style_1);
    arcade_init_layer_element(&g_arcade_course_label_element_2, &g_arcade_label_style_2);
    *(short *)&g_arcade_course_movie_delay_timer = -1;
}

unsigned int arcade_course_selection_update(char *menu)
{
    extern int g_arcade_post_course_selection_entry[];
    extern void arcade_selection_begin_fade_in(void *), arcade_start_layer_element(unsigned int), arcade_record_pair_view_update(void *);
    extern void menu_advance_gauge_transition(void *), arcade_lap_record_view_update(void *), arcade_update_layer_element(unsigned int);
    extern void arcade_menu_forward_movie_command(unsigned int, int), arcade_menu_request_movie_stop(int);
    extern int arcade_selection_update(void *, void *);
    extern void arcade_record_pair_view_fade_out(unsigned int), arcade_lap_record_view_fade_out(unsigned int), arcade_begin_layer_element_exit(void *);
    extern void arcade_stop_default_sequence(void), strcpy(char *, char *);
    short *selection;
    struct Panel { short pad[2], level, rest[9], state; };
    struct Entry {
        int pad;
        char *name;
        short *data;
        int pad2;
        unsigned int id;
        int pad3, value;
    };
    int count1, count2;
    unsigned int first, second;
    struct ArcadeCountdown *p = *(struct ArcadeCountdown **)(menu + 456);
    char *sub = menu + 660;
    int result = 0;
    int action, index;
    struct Entry *entry;

    arcade_get_course_entry_tables(&first, &second, &count1, &count2);
    if (p->timer > 0 && --p->timer == 0) {
        arcade_selection_begin_fade_in(&g_arcade_course_selection_state);
        ((void (*)())arcade_show_course_record_views)(((struct Entry *)first)->id, ((struct Entry *)first)->data);
        arcade_schedule_record_menu_selection_action(((struct Entry *)first)->data[3]);
        g_arcade_record_style_1_extra = 0;
        g_arcade_record_style_2_extra = 0;
        g_arcade_record_style_3_extra = 0;
        arcade_start_layer_element((unsigned int)&g_arcade_course_label_element_1);
        arcade_start_layer_element((unsigned int)&g_arcade_course_label_element_2);
    }
    arcade_record_pair_view_update(&g_arcade_course_record_pair_view);
    menu_advance_gauge_transition(&g_arcade_record_style_1);
    menu_advance_gauge_transition(&g_arcade_record_style_2);
    menu_advance_gauge_transition(&g_arcade_record_style_3);
    arcade_lap_record_view_update(&g_arcade_course_lap_record_view);
    arcade_update_layer_element((unsigned int)&g_arcade_course_label_element_1);
    arcade_update_layer_element((unsigned int)&g_arcade_course_label_element_2);
    if (!p->mode && *(short *)&g_arcade_course_movie_delay_timer >= 0 && --*(short *)&g_arcade_course_movie_delay_timer == 0)
        arcade_menu_forward_movie_command((unsigned int)menu, *(short *)&g_arcade_course_pending_movie_command);
    selection = (short *)&g_arcade_course_selection_state;
    action = arcade_selection_update(&g_arcade_course_selection_state, menu + 420);
    index = selection[5];
    switch (action) {
    case -3:
        set_sound_mode(7);
        arcade_menu_request_movie_stop((int)menu);
        entry = arcade_resolve_course_entry((void *)first, (void *)second, selection[4], index);
        arcade_request_list_image((unsigned int)sub, (unsigned int)menu, entry->id);
        arcade_schedule_record_menu_selection_action(entry->data[3]);
        ((void (*)())arcade_show_course_record_views)(entry->id, entry->data);
        break;
    case -2:
        break;
    case -1:
        set_sound_mode(4);
        p->mode = 1;
        arcade_menu_request_movie_stop((int)menu);
        *(short *)&g_arcade_course_movie_delay_timer = -1;
        arcade_cancel_list_image_load(sub, menu);
        arcade_selection_begin_fade_out(&g_arcade_course_selection_state);
        arcade_record_pair_view_fade_out((unsigned int)&g_arcade_course_record_pair_view);
        {
            struct Panel *panel = (struct Panel *)&g_arcade_record_style_1;
            panel->state = ~panel->level;
        }
        {
            struct Panel *panel = (struct Panel *)&g_arcade_record_style_2;
            panel->state = ~panel->level;
        }
        {
            struct Panel *panel = (struct Panel *)&g_arcade_record_style_3;
            panel->state = ~panel->level;
        }
        arcade_lap_record_view_fade_out((unsigned int)&g_arcade_course_lap_record_view);
        arcade_begin_layer_element_exit(&g_arcade_course_label_element_1);
        arcade_begin_layer_element_exit(&g_arcade_course_label_element_2);
        result = 2;
        break;
    default:
        if (sub[24]) {
            int id, value;
            short *current;
            char *dest;
            arcade_stop_default_sequence();
            p->mode = 1;
            arcade_menu_request_movie_stop((int)menu);
            arcade_cancel_list_image_load(sub, menu);
            set_sound_mode(3);
            current = (short *)&g_arcade_course_selection_state;
            arcade_selection_begin_fade_out(&g_arcade_course_selection_state);
            arcade_record_pair_view_fade_out((unsigned int)&g_arcade_course_record_pair_view);
            {
                struct Panel *panel = (struct Panel *)&g_arcade_record_style_1;
                panel->state = ~panel->level;
            }
            {
                struct Panel *panel = (struct Panel *)&g_arcade_record_style_2;
                panel->state = ~panel->level;
            }
            {
                struct Panel *panel = (struct Panel *)&g_arcade_record_style_3;
                panel->state = ~panel->level;
            }
            arcade_lap_record_view_fade_out((unsigned int)&g_arcade_course_lap_record_view);
            arcade_begin_layer_element_exit(&g_arcade_course_label_element_1);
            arcade_begin_layer_element_exit(&g_arcade_course_label_element_2);
            arcade_push_stack_entry((struct ArcadeStack *)menu, (int)g_arcade_post_course_selection_entry);
            entry = arcade_resolve_course_entry((void *)first, (void *)second, current[4], index);
            id = entry->id;
            value = entry->value;
            strcpy((char *)&g_arcade_race_menu_snapshot + 184, entry->name);
            dest = (char *)&g_arcade_race_menu_snapshot;
            *(int *)(dest + 440) = id;
            *(short *)(dest + 444) = value;
            *(int *)(dest + 720) = *(int *)(sub + 12);
            result = 1;
        } else {
            set_sound_mode(0);
        }
        break;
    }
    return result;
}

extern void arcade_menu_draw_movie_sprite(int, int, int, int, int);
extern int menu_get_gauge_transition_level(void *);
extern void menu_draw_transition_gauge(void *, unsigned long *, int, int);
extern void arcade_record_pair_view_draw(void *, unsigned long *, void *, int, int, int);
extern void arcade_lap_record_view_draw(void *, unsigned long *, void *, int, int);
extern unsigned char g_arcade_course_record_label_color[];
extern char g_arcade_record_pair_labels[], g_arcade_lap_record_label[];
extern int g_arcade_early_jp_lap_record_label;
extern char g_arcade_early_jp_record_pair_labels[];
void arcade_course_selection_draw(char *stack, char *page)
{
    typedef struct { long vx, vy, vz; } Vec3;
    extern struct ArcadeFontTable g_arcade_ui_font_table;
    struct MenuSliderTextContext {
        Vec3 font;
        unsigned int flags;
        unsigned long *draw;
        unsigned int color;
    };
    unsigned long *ot = *(unsigned long **)(8 + page);
    struct MenuSliderTextContext *text = *(struct MenuSliderTextContext **)(stack + 452);
    struct MenuSliderTextContext *context;
    int level;

    context = text;
    arcade_selection_draw(&g_arcade_course_selection_state, ot + 2);
    arcade_menu_draw_movie_sprite((int)stack, (int)ot, 24, 250, 128);
    level = menu_get_gauge_transition_level(&g_arcade_record_style_1);
    if (level > 0) {
        applyFontStyle(&text->font, &g_arcade_ui_font_table);
        text->draw = ot;
        text->flags = (text->flags & ~0x600000) | 0x200000;
        text->color = menu_interpolate_color(g_arcade_course_text_fade_start_color, g_arcade_course_record_label_color, level, 128);
#if GT2_EARLY_JP_ARCADE_LAYOUT
        drawSpacedText(text, g_arcade_early_jp_record_pair_labels, 28, 170, 1);
        drawSpacedText(text, g_arcade_early_jp_record_pair_labels + 20, 28, 218, 1);
#else
        drawSpacedText(text, g_arcade_record_pair_labels, 28, 170, 1);
        drawSpacedText(text, g_arcade_record_pair_labels + 27, 28, 218, 1);
#endif
    }
    menu_draw_transition_gauge(&g_arcade_record_style_1, ot, 24, 150);
    menu_draw_transition_gauge(&g_arcade_record_style_2, ot, 24, 198);
    arcade_record_pair_view_draw(&g_arcade_course_record_pair_view, ot, text, 130, 190, 48);
    level = menu_get_gauge_transition_level(&g_arcade_record_style_3);
    if (level > 0) {
        applyFontStyle(&text->font, &g_arcade_ui_font_table);
        text->draw = ot;
        text->flags = (text->flags & ~0x600000) | 0x200000;
        text->color = menu_interpolate_color(g_arcade_course_text_fade_start_color, g_arcade_course_record_label_color, level, 128);
#if GT2_EARLY_JP_ARCADE_LAYOUT
        drawSpacedText(text, &g_arcade_early_jp_lap_record_label, 42, 390, 1);
#else
        drawSpacedText(text, g_arcade_lap_record_label, 42, 390, 1);
#endif
    }
    menu_draw_transition_gauge(&g_arcade_record_style_3, ot, 38, 370);
    arcade_lap_record_view_draw(&g_arcade_course_lap_record_view, ot, context, 80, 380);
    arcade_draw_layer_element(&g_arcade_course_label_element_1, ot + 1, 352, 372);
    gpu_alloc_draw_mode(ot + 1, 512);
    arcade_draw_layer_element(&g_arcade_course_label_element_2, ot + 4, 0, 106);
    gpu_alloc_draw_mode(ot + 4, 512);
}

int arcade_course_confirm_delay_init(struct ArcadeStack *s)
{
    struct ArcadeCountdown *p = *(struct ArcadeCountdown **)((char *)s + 456);
    p->timer = GT2_MENU_DELAY_FRAMES;
    return p->timer;
}

int arcade_course_confirm_delay_update(struct ArcadeStack *s)
{
    struct ArcadeCountdown *p = *(struct ArcadeCountdown **)(456 + (char *)s);
    int result = 0;

    if (p->timer > 0 && --p->timer == 0) {
        result = 3;
    }
    return result;
}

void arcade_course_confirm_delay_draw_noop(void)
{
}

extern unsigned int g_arcade_record_menu_config[];
extern int g_arcade_title_ctx_ptr;
extern int g_title_ctx_ptr;
unsigned int arcade_get_work_buffer();

void arcade_record_menu_init_hook(void)
{
    struct {
        unsigned int a;
        int b;
        void *c;
    } *p = (void *)g_arcade_record_menu_config;

    p->a = arcade_get_work_buffer();
    p->b = g_arcade_title_ctx_ptr;
    p->c = &g_title_ctx_ptr;
    arcade_record_menu_configure(p);
    arcade_record_menu_init();
}

unsigned int arcade_record_menu_update_hook(unsigned int arg1, unsigned int arg2, unsigned int arg3, unsigned int arg4)
{
    int ret = 0;
    unsigned int p = arg1 + 420;

    if (arg2 == 0)
        p = 0;
    switch (arcade_record_menu_update(p, arg2, arg3, arg4)) {
    case 0:
        break;
    case 3:
    {
        unsigned char *base = &g_race_block_base;
        arcade_build_car_summary_table(&g_arcade_slot1_car_summary_table, base + 0x7c9c);
        break;
    }
    case 1:
        set_sound_mode(4);
        ret = 2;
        break;
    }
    return ret;
}

void arcade_record_menu_draw_hook(unsigned int arg1, unsigned int *arg2)
{
    arcade_record_menu_draw(arg2[2] + 16);
}

static unsigned int arcade_is_fourth_level_available(void)
{
    return 0;
}

int arcade_is_course_group_available(int kind)
{
    struct entry {
        signed char data[164];
    };
    struct {
        unsigned char pad[5144];
        struct entry groups[1][10];
    } *save;
    struct entry *p;
    int ret = 1;
    int i;

    if (kind < 0)
        return ret;
    i = 0;
    save = (void *)&g_race_block_base;
    p = save->groups[kind];
    for (;;) {
        if (i < 10) {
            if (p->data[1] == 0)
            ret = 0;
        p++;
        i++;
        } else { return ret; }
    }

    return ret;
}

extern int g_arcade_course_rank_flags;

static unsigned int arcade_all_courses_meet_rank_requirement(void)
{
    struct FlagBits {
        unsigned char b0 : 1;
        unsigned char b1 : 1;
        unsigned char b2 : 1;
    };
    struct {
        void *ptr;
        int pad[2];
        int idx;
    } *p = (void *)gArcadeCourseRecords;
    struct {
        unsigned char pad[184];
        struct FlagBits flags[1];
    } *save = (void *)&g_race_block_base;
    struct FlagBits *flags = save->flags;

next:
    if (p->ptr != 0) {
        if (p->idx >= 0) {
            struct FlagBits f = flags[p->idx];
            if ((f.b2 | f.b1) == 0)
                return 0;
        }
        p++;
        goto next;
    }
    return 1;
}

extern int g_arcade_second_record_option_enabled;

static unsigned int arcade_is_second_record_option_enabled(void)
{
    unsigned int var1;

    var1 = *(unsigned char *)&g_arcade_second_record_option_enabled != 0;
    return var1;
}

extern int gArcadeCourseRecordList[];
extern int g_arcade_course_record_dialog_config[];
extern unsigned char g_arcade_course_record_dialog[60];
extern short g_arcade_course_record_list_count;
int initMenuDialog();

extern void drawOpaqueGradientRect(void *, void *);
extern unsigned int g_arcade_record_indexed_row_sprite[];
extern unsigned int g_arcade_record_indexed_row_alternate_sprite[];
extern unsigned int gArcadeRecordUnindexedRowSprite[];
extern unsigned int gArcadeRecordUnindexedAlternateRowSprite[];
extern unsigned int gArcadeRecordRankSprites[];
extern unsigned int gArcadeRecordAlternateBadgeSprite[];
extern unsigned int gArcadeRecordRowMarkerSprite[];
extern unsigned char gArcadeRecordTextAndBoxFadeBase[];
extern unsigned char gArcadeRecordSpriteFadeBase[];
extern unsigned char gArcadeRecordRowLabelColor[];
extern unsigned char gArcadeRecordRowBackgroundColor[];
extern unsigned char gArcadeRecordRowHighlightColor[];
extern unsigned char gArcadeRecordMarkerDefaultColor[];
extern unsigned char gArcadeRecordMarkerUpperRankColor[];
extern unsigned int gArcadeRecordRowBoxColors[];

static void arcade_draw_course_record_row(const unsigned int entry, unsigned int menu, unsigned int draw, int px, int py, int brightness)
{
    typedef struct { long vx, vy, vz; } Vec3;
    extern struct ArcadeFontTable g_arcade_ui_font_table;
    struct MenuSliderTextContext {
        Vec3 font;
        unsigned int flags;
        void *draw;
        unsigned int color;
    };
    struct Row {
        char *label;
        char alternate, highlight, marker;
        int color;
        int index;
    };
    struct FlagBits {
        unsigned char b0 : 1;
        unsigned char b1 : 1;
        unsigned char b2 : 1;
    };
    struct { short x, y, w, h; int dark, light; } box;
    unsigned int color;
    struct Row *row = (struct Row *)entry;
    int rank = -1;
    int x = px;
    int alternate, raw;
    int level;
    struct MenuSliderTextContext *text;
    int y;
    int index;
    char *label;
    int marker, left, show;
    struct FlagBits *flags;
    unsigned int *sprite, *icon;

    do { raw = row->alternate; } while (0);
    level = brightness;
    text = *(struct MenuSliderTextContext **)(menu + 452);
    y = py;
    index = row->index;
    do { alternate = raw != 0; } while (0);
    alternate &= 1;
    applyFontStyle(&text->font, &g_arcade_ui_font_table);
    flags = (struct FlagBits *)&g_arcade_course_rank_flags;
    text->flags = (text->flags & ~0x600000) | 0x200000;
    text->draw = (void *)draw;
    text->color = menu_interpolate_color(gArcadeRecordTextAndBoxFadeBase, gArcadeRecordRowLabelColor, level, 128);
    label = ((struct Row *)entry)->label;
    drawSpacedText(text, label, x - 72, y + 8, 1);
    color = gArcadeRecordRowBoxColors[6];
    if (((struct Row *)entry)->color >= 0)
        color = gArcadeRecordRowBoxColors[((struct Row *)entry)->color];
    box.x = x - 154;
    box.y = y - 12;
    box.w = 26;
    box.h = 24;
    box.dark = menu_interpolate_color(gArcadeRecordTextAndBoxFadeBase, (unsigned char *)&color, level, 512);
    box.light = menu_interpolate_color(gArcadeRecordTextAndBoxFadeBase, (unsigned char *)&color, level, 128);
    drawOpaqueGradientRect((void *)draw, &box);
    gpu_alloc_draw_mode(draw, 544);

    marker = ((struct Row *)entry)->marker != 0;
    show = 0;
    if (index >= 0)
        show = marker & 1;
    if (show) {
        struct FlagBits f;
        color = menu_interpolate_color(gArcadeRecordSpriteFadeBase, gArcadeRecordMarkerDefaultColor, level, 128);
        f = flags[index];
        if (f.b1 | f.b2)
            color = menu_interpolate_color(gArcadeRecordSpriteFadeBase, gArcadeRecordMarkerUpperRankColor, level, 128);
        icon = gArcadeRecordRowMarkerSprite;
        sprite = (unsigned int *)ot_alloc_sprite(draw, color);
        left = ((short)((unsigned short *)icon)[2] >> 1) - 144;
        sprite[0] = (x - left) + ((y - ((short)((unsigned short *)icon)[3] >> 1)) << 16);
        sprite[1] = gArcadeRecordRowMarkerSprite[0];
        sprite[2] = icon[1];
        gpu_alloc_draw_mode(draw, ((unsigned short *)icon)[4]);
    }
    if (index >= 0) {
        struct FlagBits f = flags[index];
        if (f.b2 & 1)
            rank = 2;
        else if (f.b1 & 1)
            rank = 1;
        else if (f.b0)
            rank = 0;
        if (rank >= 0) {
            icon = gArcadeRecordRankSprites + rank * 3;
            sprite = (unsigned int *)ot_alloc_sprite(draw, level | level << 8 | level << 16);
            left = ((short)((unsigned short *)icon)[2] >> 1) + 108;
            sprite[0] = (x - left) + ((y - ((short)((unsigned short *)icon)[3] >> 1)) << 16);
            sprite[1] = icon[0];
            sprite[2] = icon[1];
            gpu_alloc_draw_mode(draw, ((unsigned short *)icon)[4]);
        }
        icon = g_arcade_record_indexed_row_sprite;
        if (alternate) {
            if (rank == 2) {
                icon = gArcadeRecordAlternateBadgeSprite;
                sprite = (unsigned int *)ot_alloc_sprite(draw, level | level << 8 | level << 16);
                left = ((short)((unsigned short *)icon)[2] >> 1) + 93;
                sprite[0] = (x - left) + ((y - ((short)((unsigned short *)icon)[3] >> 1)) << 16);
                sprite[1] = gArcadeRecordAlternateBadgeSprite[0];
                sprite[2] = icon[1];
                gpu_alloc_draw_mode(draw, ((unsigned short *)icon)[4]);
            }
            icon = g_arcade_record_indexed_row_alternate_sprite;
        }
    } else {
        icon = gArcadeRecordUnindexedRowSprite;
        if (alternate) {
            icon = gArcadeRecordAlternateBadgeSprite;
            sprite = (unsigned int *)ot_alloc_sprite(draw, level | level << 8 | level << 16);
            left = ((short)((unsigned short *)icon)[2] >> 1) + 93;
            sprite[0] = (x - left) + ((y - ((short)((unsigned short *)icon)[3] >> 1)) << 16);
            sprite[1] = gArcadeRecordAlternateBadgeSprite[0];
            sprite[2] = icon[1];
            gpu_alloc_draw_mode(draw, ((unsigned short *)icon)[4]);
            icon = gArcadeRecordUnindexedAlternateRowSprite;
        }
    }
#if GT2_EARLY_JP_ARCADE_LAYOUT
    color = menu_interpolate_color(gArcadeRecordSpriteFadeBase, gArcadeRecordRowLabelColor, level, 128);
#else
    color = menu_interpolate_color(gArcadeRecordSpriteFadeBase, gArcadeRecordRowBackgroundColor, level, 128);
#endif
    if (((struct Row *)entry)->highlight)
        color = menu_interpolate_color(gArcadeRecordSpriteFadeBase, gArcadeRecordRowHighlightColor, level, 128);
    sprite = (unsigned int *)ot_alloc_sprite(draw, color);
    left = ((short)((unsigned short *)icon)[2] >> 1);
    sprite[0] = (x - left) + ((y - ((short)((unsigned short *)icon)[3] >> 1)) << 16);
    sprite[1] = icon[0];
    sprite[2] = icon[1];
    gpu_alloc_draw_mode(draw, ((unsigned short *)icon)[4]);
#if GT2_STANDARD_LAYOUT
    gpu_alloc_draw_mode(draw, 32);
#endif
}

static int arcade_course_record_list_callback(int arg1, unsigned int arg2, unsigned int arg3)
{
    struct Inner {
        char pad0[20];
        short f14;
        char pad1[14];
        short f24;
        short f26;
        char pad2[4];
        unsigned int f2c;
    };
    struct Outer {
        struct Inner *f0;
        unsigned int f4;
        int pad;
        short f0c;
        short f0e;
        short f10;
    };
    int action = arg1;
    struct Outer *o = (struct Outer *)arg2;
    struct Inner *in = o->f0;
    unsigned int p4 = o->f4 + 4;
    int x = o->f0c;
    int y = o->f0e;
    unsigned int f2c = in->f2c;

    arg1 = 0;
    switch (action) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 5:
    case 6:
    case 7:
        break;
    case 4: {
        int v = (((in->f24 << 7) / in->f14) * o->f10) >> 7;
        if (v > 0) {
            int f26 = in->f26;
            int normal = f26 >= 0;
            int special = f26 < -1;
            if (normal | special) {
                arcade_draw_course_record_row((unsigned int)(gArcadeCourseRecords + arg3), f2c, p4, x, y, v);
            }
        }
        break;
    }
    case 8:
        arg1 = 1;
        break;
    }
    return arg1;
}

void arcade_init_course_record_menu(void *menu)
{
    struct {
        void *ptr;
        int pad;
        int kind, idx;
    } *p = (void *)gArcadeCourseRecords;
    int count;

    (*(int **)((char *)menu + 456))[5] = GT2_MENU_DELAY_FRAMES;
    initMenuDialog(&g_arcade_course_record_dialog, &g_arcade_course_record_dialog_config);
    count = 0;
    for (;;) {
        int ok;
        if (!p->ptr)
            break;
        ok = arcade_is_course_group_available(p->kind) == 1;
        if (!ok)
            break;
        p++;
        count++;
    }
    *(short *)&gArcadeCourseRecordList = count;
    initMenuList(&gArcadeCourseRecordList, arcade_course_record_list_callback, menu);
    g_arcade_course_record_list_count = count;
}

struct RecordChoice {
    unsigned char flags, mode;
    short value;
    void *state;
    unsigned int *style, *image;
    int index;
};
extern struct RecordChoice g_arcade_record_option_choices[];
extern int g_arcade_record_options_list[];

extern int g_arcade_record_options_menu_entry[];
extern void openMenuDialog(void *);
extern void menu_clamp_selection(void *, int, int);
extern int updateMenuDialog(void *, void *);
extern void startMenuDialogClose(void *);

int arcade_update_course_record_menu(struct ArcadeStack *menu, int active)
{
    struct ArcadeCountdown *p = *(struct ArcadeCountdown **)((char *)menu + 456);
    void *input = (char *)menu + 420;
    int result = 0;
    int action;

    if (p->timer > 0 && --p->timer == 0) {
        startMenuListOpen(&gArcadeCourseRecordList);
        openMenuDialog(&g_arcade_course_record_dialog);
    }
    if (!active)
        input = 0;
    action = handleMenuListInput(&gArcadeCourseRecordList, input);
    menu_clamp_selection(&gArcadeCourseRecordList, 5, g_arcade_course_record_list_count - 5);
    if (action == -3)
        set_sound_mode(6);
    action = updateMenuDialog(&g_arcade_course_record_dialog, input);
    switch (action) {
    case -2:
        break;
    case -1:
        set_sound_mode(4);
        startMenuListClose(&gArcadeCourseRecordList);
        startMenuDialogClose(&g_arcade_course_record_dialog);
        result = 2;
        break;
    case 0: {
        int enabled = 1;
#if GT2_EARLY_JP_ARCADE_LAYOUT
        enabled = arcade_all_courses_meet_rank_requirement();
        enabled |= arcade_is_second_record_option_enabled();
#endif
        if (enabled) {
            set_sound_mode(3);
            startMenuListClose(&gArcadeCourseRecordList);
            startMenuDialogClose(&g_arcade_course_record_dialog);
            arcade_push_stack_entry(menu, (int)&g_arcade_record_options_menu_entry);
            result = 1;
        } else {
            set_sound_mode(0);
        }
        break;
    }
    }
    return result;
}

extern void initKeyText(void *, int);
extern void slot_button_draw(void *, void *, void *);
extern unsigned int gArcadeRecordListPanelSprites[];
extern unsigned char gArcadeRecordListCaptionColor[];
extern char g_arcade_course_record_list_caption[];

void arcade_draw_course_record_menu(unsigned char *menu, unsigned char *context)
{
    typedef struct { long vx, vy, vz; } Vec3;
    extern struct ArcadeFontTable g_arcade_ui_font_table;
    struct KeyText {
        Vec3 font;
        unsigned int flags;
        void *orderingTable;
        unsigned int color;
    };
    unsigned char *state = *(unsigned char **)(8 + context);
    struct KeyText *text = *(struct KeyText **)(menu + 452);
    short *panel;
    unsigned short *data;
    unsigned int *sprite;
    int level, color, phase, visible;

#if !GT2_EARLY_JP_ARCADE_LAYOUT
    initKeyText(text, 30);
    text->orderingTable = state;
    applyFontStyle(&text->font, &g_arcade_ui_font_table);
    text->flags = (text->flags & ~0x600000) | 0x200000;
#endif
    slot_button_draw(&g_arcade_course_record_dialog, state, text);
    panel = (short *)&gArcadeCourseRecordList;
    draw_ui_list(panel, state + 8);
    phase = panel[19];
    visible = phase >= 0;
    visible |= phase < -1;
    if (visible) {
        level = (panel[18] << 7) / panel[10];
        data = (unsigned short *)gArcadeRecordListPanelSprites;
        color = level | level << 8 | level << 16;
        sprite = (unsigned int *)ot_alloc_sprite(state, color);
        sprite[0] = ((102 - ((short)data[3] >> 1)) << 16) + (96 - ((short)data[2] >> 1));
        sprite[1] = gArcadeRecordListPanelSprites[0];
        sprite[2] = gArcadeRecordListPanelSprites[1];
        gpu_alloc_draw_mode(state, data[4]);
        data += 6;
        sprite = (unsigned int *)ot_alloc_sprite(state, color);
        sprite[0] = ((102 - ((short)data[3] >> 1)) << 16) + (250 - ((short)data[2] >> 1));
        sprite[1] = ((unsigned int *)data)[0];
        sprite[2] = ((unsigned int *)data)[1];
        gpu_alloc_draw_mode(state, data[4]);
#if !GT2_EARLY_JP_ARCADE_LAYOUT
        text->color = menu_interpolate_color(gArcadeRecordTextAndBoxFadeBase, gArcadeRecordListCaptionColor, level, 128);
        drawSpacedTextCentered(text, g_arcade_course_record_list_caption, 176, 138, 1);
#endif
    }
}

void arcade_init_record_options_menu(unsigned int arg1)
{
    struct ArcadeCountdown *q = *(struct ArcadeCountdown **)((char *)arg1 + 456);
    struct ArcadeCountdown *p = q;

    q->timer = GT2_MENU_DELAY_FRAMES;
    g_arcade_record_option_choices[0].flags |= 0x80;
    if (arcade_all_courses_meet_rank_requirement() != 0) {
        g_arcade_record_option_choices[0].flags &= 0x7f;
    }
    g_arcade_record_option_choices[1].flags |= 0x80;
    if (arcade_is_second_record_option_enabled() != 0) {
        g_arcade_record_option_choices[1].flags &= 0x7f;
    }
    arcade_init_menu_list(g_arcade_record_options_list);
    ((char *)g_arcade_record_options_list)[20] = 0;
    p->mode = 1;
}

extern int g_arcade_record_option_countdown_entry[];
extern short g_arcade_selected_record_option;

int arcade_update_record_options_menu(struct ArcadeStack *menu, int active)
{
    struct ArcadeCountdown *p = *(struct ArcadeCountdown **)(456 + (char *)menu);
    void *input = (char *)menu + 420;
    int result = 0;
    int mode;
    int action;
    enum { transitionFrames = GT2_FADE_FRAMES };

    if (p->timer > 0 && --p->timer == 0) {
        arcade_open_menu_list(g_arcade_record_options_list);
    }
    mode = p->mode;
    if (mode > 0) {
        mode++;
        if (mode > transitionFrames)
            mode = transitionFrames;
    }
    if (mode < 0)
        mode++;
    p->mode = mode;
    if (!active)
        input = 0;
    action = arcade_update_menu_list(g_arcade_record_options_list, input);
    switch (action) {
    case -4:
        set_sound_mode(0);
        break;
    case -3:
        set_sound_mode(6);
        break;
    case -2:
        break;
    case -1:
        set_sound_mode(4);
        p->mode = -transitionFrames;
        arcade_close_menu_list(g_arcade_record_options_list);
        result = 2;
        break;
    default:
        set_sound_mode(3);
        arcade_close_menu_list(g_arcade_record_options_list);
        arcade_stop_default_sequence();
        *(unsigned short *)&g_arcade_selected_record_option = 0;
        if (action != 0)
            *(unsigned short *)&g_arcade_selected_record_option = 1;
        arcade_push_stack_entry(menu, (int)&g_arcade_record_option_countdown_entry);
        result = 1;
        break;
    }
    return result;
}

extern unsigned int g_arcade_record_menu_center_sprite[];

void arcade_draw_record_options_menu(unsigned char *menu, unsigned char *context)
{
    void *state = *(void **)(context + 8);
    int index = *(int *)(menu + 452);
    struct ArcadeCountdown *p = *(struct ArcadeCountdown **)(menu + 456);
    unsigned int *sprite;
    unsigned short *data;
    int level, xy;
    unsigned int color;

    arcade_draw_menu_list(g_arcade_record_options_list, state, index);
    level = p->mode;
    if (level < 0)
        level = -level;
    color = (level << 7) / GT2_FADE_FRAMES;
    sprite = (unsigned int *)ot_alloc_sprite(state, color | color << 8 | color << 16);
    data = (unsigned short *)g_arcade_record_menu_center_sprite;
    xy = (150 - ((short)data[3] >> 1)) << 16;
    xy += 176;
    sprite[0] = xy - ((short)data[2] >> 1);
    sprite[1] = g_arcade_record_menu_center_sprite[0];
    sprite[2] = g_arcade_record_menu_center_sprite[1];
    gpu_alloc_draw_mode(state, data[4]);
}

unsigned int arcade_init_record_option_countdown(unsigned int arg1)
{
    struct ArcadeCountdown *p = *(struct ArcadeCountdown **)(arg1 + 456);
#if GT2_EARLY_JP_ARCADE_LAYOUT
    return p->timer = 12;
#elif GT2_LOCALE_EU
    return p->timer = 20;
#else
    return p->timer = 24;
#endif
}

int arcade_update_record_option_countdown(struct ArcadeStack *s)
{
    struct ArcadeCountdown *p = *(struct ArcadeCountdown **)(456 + (char *)s);
    int result = 0;

    if (p->timer > 0 && --p->timer == 0) {
        result = 5;
        if (*(short *)&g_arcade_selected_record_option)
            result = 6;
    }
    return result;
}

void arcade_draw_record_option_countdown_noop(void)
{
}

extern struct RecordView *g_record_view;
extern void texture_loader_rasterize_glyph_codes(void *, const unsigned char *);

extern char g_arcade_record_gauge_label_0[];
void resetTextureGlyphCache();

void transition_reset_glyph_cache(void)
{
    void *state = *(void **)(8 + (unsigned char *)g_record_view);

    if (!g_race_block_base) {
        const unsigned char *entries;
        resetTextureGlyphCache(state);
        entries = (const unsigned char *)g_arcade_record_gauge_label_0;
        texture_loader_rasterize_glyph_codes(state, entries);
        texture_loader_rasterize_glyph_codes(state, entries + 17);
    }
}

void transition_cache_glyph_codes(unsigned int arg)
{
    const unsigned char *entries = (const unsigned char *)arg;
    void *state = *(void **)(8 + (unsigned char *)g_record_view);
    if (!g_race_block_base)
        texture_loader_rasterize_glyph_codes(state, entries);
}

struct TextureState;
struct GlyphQuad {
    unsigned int color;
    short x0, y0;
    unsigned char u0, v0;
    unsigned short clut;
    short x1, y1;
    unsigned char u1, v1;
    unsigned short tpage;
    short x2, y2;
    unsigned char u2, v2;
    unsigned short pad2;
    short x3, y3;
    unsigned char u3, v3;
    unsigned short pad3;
};

struct SpriteTile;
struct SpriteTile *findOrAllocateTextureGlyph(struct TextureState *state, int code);
unsigned long *enqueueTextureGlyphQuad(struct SpriteTile *glyph, unsigned long *ot, unsigned long color);

void ArcadeDrawAlignedText(unsigned long *ot, const unsigned char *text, int x, int y,
                   int centered, unsigned long color)
{
    struct TextureState *state = *(struct TextureState **)(8 + (unsigned char *)g_record_view);
    const unsigned char *p;
    int width = 0;

    if (g_race_block_base)
        return;
    if (centered) {
        const unsigned char *scan;
        for (scan = text; *scan; scan += 2)
            width += 12;
        x -= width >> 1;
    }
    for (p = text; ; p += 2) {
        struct SpriteTile *glyph;
        if (!p[0])
            break;
        glyph = findOrAllocateTextureGlyph(state, (p[0] << 8) | p[1]);
        if (glyph) {
            struct GlyphQuad *quad = (struct GlyphQuad *)enqueueTextureGlyphQuad(glyph, ot, color | 0x02000000);
            quad->x0 = x;
            quad->y0 = y;
            quad->x1 = x + 15;
            quad->y1 = y;
            quad->x2 = x;
            quad->y2 = y + 31;
            quad->x3 = x + 15;
            quad->y3 = y + 31;
            quad->tpage = (quad->tpage & ~0x60) | 0x20;
        }
        x += 12;
    }
}

extern char g_arcade_text_record_buffer[];
extern char g_arcade_page_heading_2[];
extern char g_arcade_page_heading_3[];
extern char g_arcade_page_heading_4[];
extern char g_arcade_page_heading_5[];
extern char g_arcade_page_heading_6[];
extern char g_arcade_pair_car_selection_heading[];
extern char g_arcade_record_view_heading[];
extern char g_arcade_page_heading_9[];
extern char g_arcade_course_record_dialog_label[];
extern char g_arcade_record_choice_0_icon[];
extern char g_arcade_record_choice_1_icon[];
extern char g_arcade_course_record_heading[];

/* Each page supplies enter, update and draw callbacks, then its heading
 * colour and label. The remaining fields hold the live page state. */
struct ArcadeEntryModeContext;
extern void arcade_init_entry_mode(struct ArcadeEntryModeContext *, int);
typedef struct { long vx, vy, vz; } Vec3;
extern struct ArcadeFontTable g_arcade_caption_font_table, g_arcade_ui_font_table;
extern struct ArcadeFontTable g_arcade_small_font_table;

char g_arcade_saved_car_info_name[] = { -1, -1, -1, 0 };
unsigned char g_arcade_course_text_fade_start_color[] = { 0, 0, 0, 2 };
unsigned char g_arcade_course_name_color[] = { 96, 96, 96, 0 };
unsigned char g_arcade_marked_course_name_color[] = { 96, 96, 96, 0 };
unsigned char g_arcade_course_record_label_color[] = { 96, 96, 96, 2 };
unsigned int g_arcade_record_menu_config[] = {
    0, 0, 0, (unsigned int)&g_arcade_small_font_table, (unsigned int)&g_arcade_ui_font_table, (unsigned int)&g_arcade_caption_font_table, 30
};
int g_arcade_entry_mode_stack_entry[21] = {
    (int)arcade_init_entry_mode, (int)arcade_update_stack_countdown, (int)arcade_noop_hook,
};
static int g_arcade_countdown_next_entry[21] = {
    (int)arcade_init_main_menu, (int)arcade_update_main_menu, (int)arcade_draw_main_menu,
    0x0010a0ff, (int)g_arcade_text_record_buffer
};
int g_arcade_race_menu_entry[21] = {
    (int)arcade_init_race_menu, (int)arcade_update_race_menu, (int)arcade_draw_race_menu,
    0x0010a0ff, (int)g_arcade_page_heading_2
};
int g_arcade_pair_menu_entry[21] = {
    (int)arcade_init_pair_menu, (int)arcade_update_pair_menu, (int)arcade_draw_pair_menu,
    0x0010a0ff, (int)g_arcade_page_heading_2
};
int g_arcade_level_menu_entry[21] = {
    (int)arcade_init_level_menu, (int)arcade_update_level_menu, (int)arcade_draw_level_menu,
    0x0010a0ff, (int)g_arcade_page_heading_3
};
int g_arcade_class_menu_entry[21] = {
    (int)arcade_init_class_menu, (int)arcade_update_class_menu, (int)arcade_draw_class_menu,
    0x0010a0ff, (int)g_arcade_page_heading_4
};
int g_arcade_dirt_menu_entry[21] = {
    (int)arcade_init_dirt_menu, (int)arcade_update_dirt_menu, (int)arcade_draw_dirt_menu,
    0x0010a0ff, (int)g_arcade_page_heading_4
};
int g_arcade_class_car_selection_entry[21] = {
    (int)arcade_init_car_selection_menu, (int)arcade_update_car_selection_menu, (int)arcade_draw_car_selection_menu,
    0x0010a0ff, (int)g_arcade_page_heading_5
};
int g_arcade_group_car_selection_entry[21] = {

    (int)arcade_init_saved_car_selection_menu,
    (int)arcade_update_saved_car_selection_menu, (int)arcade_draw_single_player_car_selection,
    0x00e8ac5c, (int)g_arcade_page_heading_6
};
int g_arcade_pair_car_selection_entry[21] = {
    (int)arcade_init_two_player_car_selection, (int)arcade_update_two_player_car_selection, (int)arcade_draw_two_player_car_selection,
    0x0010a0ff, (int)g_arcade_pair_car_selection_heading
};
int g_arcade_course_selection_entry[21] = {
    (int)arcade_course_selection_init,
    (int)arcade_course_selection_update,

    (int)arcade_course_selection_draw,
    0x0010a0ff, (int)g_arcade_record_view_heading
};
int g_arcade_post_course_selection_entry[21] = {
    (int)arcade_course_confirm_delay_init, (int)arcade_course_confirm_delay_update, (int)arcade_course_confirm_delay_draw_noop,
};
int g_arcade_record_menu_entry[21] = {
    (int)arcade_record_menu_init_hook, (int)arcade_record_menu_update_hook, (int)arcade_record_menu_draw_hook,
    0x000ab4dc, (int)g_arcade_page_heading_9
};

/* Texture, dimensions and page for the record selection sprites. */
unsigned int g_arcade_record_menu_center_sprite[] = { 0x7db00000, 0x003400d4, 28 };
unsigned int g_arcade_record_choice_0_sprite[] = { 0x7db13400, 0x00550100, 28 };
unsigned int g_arcade_record_choice_1_sprite[] = { 0x7db28900, 0x00550100, 28 };
unsigned int g_arcade_record_indexed_row_sprite[] = { 0x7db3de00, 0x001800fc, 28 };
unsigned int g_arcade_record_indexed_row_alternate_sprite[] = { 0x7db40000, 0x001800fc, 29 };
unsigned int gArcadeRecordUnindexedRowSprite[] = { 0x7db51800, 0x001800fc, 29 };
unsigned int gArcadeRecordUnindexedAlternateRowSprite[] = { 0x7db63000, 0x001800fc, 29 };
unsigned int gArcadeRecordListPanelSprites[] = {
    0x7db74800, 0x0016008c, 29,
    0x7df05e00, 0x00140090, 29,
    0x7df14890, 0x0021004c, 29
};
unsigned int gArcadeRecordRankSprites[] = {
    0x7df200d4, 0x0010000c, 28,
    0x7df300e0, 0x0010000c, 28,
    0x7df400ec, 0x0010000c, 28
};
unsigned int gArcadeRecordAlternateBadgeSprite[] = { 0x7df510d4, 0x0010000c, 28 };
unsigned int gArcadeRecordRowMarkerSprite[] = { 0x7df620d4, 0x00140024, 28 };
unsigned char gArcadeRecordTextAndBoxFadeBase[] = { 0, 0, 0, 2 };
unsigned char gArcadeRecordSpriteFadeBase[] = { 0, 0, 0, 0 };
unsigned char gArcadeRecordRowLabelColor[] = { 64, 64, 64, 2 };
#if GT2_EARLY_JP_ARCADE_LAYOUT
unsigned char gArcadeRecordRowHighlightColor[] = { 64, 64, 12, 2 };
#else
static unsigned char record_highlight[] = { 64, 64, 12, 2 };
unsigned char gArcadeRecordRowBackgroundColor[] = { 32, 32, 32, 2 };
unsigned char gArcadeRecordRowHighlightColor[] = { 32, 32, 6, 2 };
unsigned char gArcadeRecordListCaptionColor[] = { 0, 48, 96, 0 };
#endif
unsigned char gArcadeRecordMarkerDefaultColor[] = { 32, 32, 32, 0 };
unsigned char gArcadeRecordMarkerUpperRankColor[] = { 120, 75, 0, 0 };
unsigned int gArcadeRecordRowBoxColors[] = {
    0x0078dc, 0x0000d4, 0x502878, 0x8c1450, 0xb40000, 0x8c640a, 0x0a9000
};
int gArcadeCourseRecordList[13] = {
    0, 10, 0x00180100, 0x0a060002, GT2_LOCALE_JP ? 0x008800b0 : 0x009a00b0,
    GT2_VIDEO_PAL ? 0x0009000a : 0x0009000c
};
int g_arcade_course_record_dialog_config[] = {
    GT2_LOCALE_JP ? 0x01a400b0 : 0x01a4010e, (int)g_arcade_course_record_dialog_label,
    0x020c82aa, 0x0280400c, 0x02785028, 0x00100104, (int)&g_arcade_ui_font_table
};
static unsigned int record_choice_style[] = {
    GT2_VIDEO_PAL ? 0x0035000c : 0x0040000c, GT2_VIDEO_PAL ? 0x8080000a : 0x8080000c, 0x00800040
};
struct RecordChoice g_arcade_record_option_choices[] = {
    { 1, 0, -1, g_arcade_record_choice_0_icon, record_choice_style, g_arcade_record_choice_0_sprite, 0 },
    { 1, 0, -1, g_arcade_record_choice_1_icon, record_choice_style, g_arcade_record_choice_1_sprite, 1 }
};
int g_arcade_record_options_list[8] = {
    GT2_VIDEO_PAL ? 0x00010001 : 0x00020002, 0x00550100, 8, (int)(g_arcade_record_option_choices + GT2_VIDEO_PAL), 0x00c800b0
};
int g_arcade_course_record_menu_entry[21] = {
    (int)arcade_init_course_record_menu, (int)arcade_update_course_record_menu,
    (int)arcade_draw_course_record_menu,
    0x000a16c0, (int)g_arcade_course_record_heading
};
int g_arcade_record_options_menu_entry[21] = {
    (int)arcade_init_record_options_menu, (int)arcade_update_record_options_menu, (int)arcade_draw_record_options_menu,
};
int g_arcade_record_option_countdown_entry[21] = {
    (int)arcade_init_record_option_countdown, (int)arcade_update_record_option_countdown, (int)arcade_draw_record_option_countdown_noop,
};

/* Round the section after deferred jump tables and type information. */
