#include <memory.h>
#include "boot_game_state_defaults.h"
#include "gt2_config.h"
#include "gt2_boot_config.h"
#include "game_state.h"
#include "gt2_volume_ids.h"

/* Keep the indexed byte offset together before adding the state base. */
#define SAVE_OFFSET(member) ((int)&((SaveData *)0)->member)

extern GameState g_game_state;
extern struct { char pad[6]; unsigned short count; } g_course_table;
extern void reset_slot_set(struct SlotSet *set);
extern void reset_rank_table(char *table);
extern void reset_name_slots(struct NameSlots *table);

static inline int is_player_slot(int index)
{
    return index < 2;
}

static inline int is_course_index(int index)
{
    return index < g_course_table.count;
}

static inline int is_record_group(int index)
{
    return index < 6;
}

static inline int is_rank_slot(int index)
{
    return index < 10;
}

/* Reset options, controller defaults, garages, course/license/machine-test records, and career state for a fresh save. */
void boot_init_game_state_defaults(void)
{
    struct Binding { char bytes[11]; };
    struct MenuDialogPartSettings { char bytes[20]; };
    struct Player {
        struct Binding bindings[4];
        char pad[18];
        struct MenuDialogPartSettings settings;
    };
    extern struct Binding g_title_default_bindings_kind0, g_title_default_bindings_kind1, g_title_default_bindings_kind2, g_title_default_bindings_kind3;
    extern struct MenuDialogPartSettings pad_default_level_calibration;
    unsigned char *options = g_game_state.save.options;
    unsigned char *p;
    int i, j, on;
    char *base;

    memset(options, 0, 182);

    for (i = 0; is_player_slot(i); ++i) {
        struct Player *player = (struct Player *)(options + 10 + i * 82);
        player->bindings[0] = g_title_default_bindings_kind0;
        player->bindings[1] = g_title_default_bindings_kind1;
        player->bindings[2] = g_title_default_bindings_kind2;
        player->bindings[3] = g_title_default_bindings_kind3;
        player->settings = pad_default_level_calibration;
    }
    /* When the region itself is 1, the compiler reuses that live value
     * for the options pointer. Keep the other builds' shorter live range. */
#if GT2_DEFAULT_OPTION_REGION == 1
    on = 1;
    options[0] = on;
#else
    options[0] = GT2_DEFAULT_OPTION_REGION;
#endif
    options[174] = 0;
    options[175] = 0;
    options[177] = 1;
    options[178] = 1;
    options[179] = GT2_DEFAULT_OPTION_179;
    options[180] = 192;
    options[181] = 1;
#if GT2_DEFAULT_OPTION_REGION == 1
    p = options + on;
#else
    p = options + 1;
    on = 1;
#endif
    p[1] = 0;
    p[2] = 2;
    p[3] = on;
    p[4] = GT2_DEFAULT_OPTION_5;
    p[5] = 2;
    p[7] = on;
    for (i = 0; is_player_slot(i); ++i) {
        char *base = (char *)&g_game_state;
        boot_init_player_record_defaults((SAVE_OFFSET(garages) + i * (int)sizeof(GarageSlot)) + base);
    }
    for (i = 0; is_course_index(i); ++i) {
        char *base = (char *)&g_game_state;
        reset_slot_set((SAVE_OFFSET(course_records) + i * 36) + base);
    }
    for (i = 0; is_record_group(i); ++i) {
        char *rows = (char *)&g_game_state;
        char *row = (SAVE_OFFSET(license_records) + i * 1640) + rows;
        for (j = 0; is_rank_slot(j); ++j) {
            reset_rank_table(row + j * 164);
        }
    }
    base = (char *)&g_game_state;
    reset_name_slots(base + SAVE_OFFSET(machine_tests[0]));
    reset_name_slots(base + SAVE_OFFSET(machine_tests[1]));
    reset_name_slots(base + SAVE_OFFSET(machine_tests[2]));
    boot_clear_record_and_set_word16(base + SAVE_OFFSET(career));
}

/* Reset a player garage header (10,000 Cr starting balance) without zeroing the 100 car slots. */
void boot_init_player_record_defaults(void *data)
{
    GarageSlot *garage = data;

    garage->selected = -1;
    garage->count = 0;
    garage->credits = 10000;
    garage->player_name[0] = 0;
}

void boot_clear_record_and_set_word16(void *data)
{
    int *words = data;
    memset(data, 0, 352);
    words[16] = 1;
}
