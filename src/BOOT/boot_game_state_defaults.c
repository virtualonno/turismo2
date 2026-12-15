#include <memory.h>
#include "boot_game_state_defaults.h"
#include "gt2_config.h"
#include "gt2_volume_ids.h"

extern char g_game_state[];
extern struct { char pad[6]; unsigned short count; } g_course_table;
extern void reset_slot_set(void *);
extern void reset_rank_table(char *table);
extern void reset_name_slots(void *);

/* Clear the 182-byte options block, install four default bindings and settings for each of two players, apply build-specific option defaults, and initialize the player records. */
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
    unsigned char *options = (unsigned char *)g_game_state;
    unsigned char *p;
    int i, j, on;
    char *base;

    memset(options, 0, 182);

    i = 0;
    for (;;) {
        if (i < 2) {
            struct Player *player = (struct Player *)(options + 10 + i * 82);
            player->bindings[0] = g_title_default_bindings_kind0;
            player->bindings[1] = g_title_default_bindings_kind1;
            player->bindings[2] = g_title_default_bindings_kind2;
            player->bindings[3] = g_title_default_bindings_kind3;
            player->settings = pad_default_level_calibration;
            ++i;
        } else {
            break;
        }
    }
#if GT2_LOCALE_US
    on = 1;
    options[0] = on;
    options[174] = 0;
    options[175] = 0;
    options[177] = 1;
    options[178] = 1;
    options[179] = GT2_DEFAULT_OPTION_179;
    options[180] = 192;
    options[181] = 1;
    p = options + on;
#else
    options[0] = GT2_DEFAULT_OPTION_REGION;
    options[174] = 0;
    options[175] = 0;
    options[177] = 1;
    options[178] = 1;
    options[179] = GT2_DEFAULT_OPTION_179;
    options[180] = 192;
    options[181] = 1;
    p = options + 1;
    on = 1;
#endif
    p[1] = 0;
    p[2] = 2;
    p[3] = on;
#if GT2_EARLY_JP_ARCADE_LAYOUT
    p[4] = on;
#else
    p[4] = 0;
#endif
    p[5] = 2;
    p[7] = on;
    i = 0;
    for (;;) {
        if (i < 2) {
            char *base = g_game_state;
            boot_init_player_record_defaults((15476 + i * 16424) + base);
            ++i;
        } else {
            break;
        }
    }
    i = 0;
    for (;;) {
        if (i < g_course_table.count) {
            char *base = g_game_state;
            reset_slot_set((536 + i * 36) + base);
            ++i;
        } else {
            break;
        }
    }
    i = 0;
    for (;;) {
        if (i < 6) {
            char *rows = g_game_state;
            char *row = (5144 + i * 1640) + rows;
            j = 0;
            for (;;) {
                if (j < 10) {
                    reset_rank_table(row + j * 164);
                    ++j;
                } else {
                    break;
                }
            }
            ++i;
        } else {
            break;
        }
    }
    base = g_game_state;
    reset_name_slots(base + 14984);
    reset_name_slots(base + 15148);
    reset_name_slots(base + 15312);
    boot_clear_record_and_set_word16(base + 184);
}

/* Initialize selected fields of a game state record without clearing its intervening storage. The caller applies these defaults to two records with a 16424-byte stride. */
void boot_init_player_record_defaults(void *data)
{
    struct BootRecord {
        short field_0;
        char pad[16402];
        int field_4014;
        short field_4018;
        char field_401a, field_401b;
    } *record = data;

    record->field_4018 = -1;
    record->field_0 = 0;
    record->field_4014 = 10000;
    record->field_401b = 0;
}

void boot_clear_record_and_set_word16(void *data)
{
    int *words = data;
    memset(data, 0, 352);
    words[16] = 1;
}
