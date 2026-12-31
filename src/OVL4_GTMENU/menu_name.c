#include "gt2_config.h"
#include "race/race_game_state.h"
#include "car/packed_table.h"
#include <memory.h>
#include <strings.h>
#include "menu/menu_name.h"
#include "routine_api.h"
#include "car/packed_table_directory.h"
#include "car/car.h"

enum {
    GTMENU_LICENSE_DRIVER_MODE_SINGLE = 3
};


static const char s_license_test_prefix_lis[] = "LIS";
static const char s_license_test_prefix_lia[] = "LIA";
static const char s_license_test_prefix_lib[] = "LIB";
static const char s_license_test_prefix_lic[] = "LIC";
static const char s_license_test_prefix_lja[] = "LJA";
static const char s_license_test_prefix_ljb[] = "LJB";
static const char *s_license_test_prefixes[6] = {
    s_license_test_prefix_lis, s_license_test_prefix_lia, s_license_test_prefix_lib, s_license_test_prefix_lic, s_license_test_prefix_lja,
    s_license_test_prefix_ljb,
};

static int gtmenu_prefix_index(const char *name)
{
    char prefix[16];
    int i, result = 0;

    strcpy(prefix, name);
    prefix[3] = 0;
    for (i = 0; i < 6; i++) {
        if (crt_strcmp(s_license_test_prefixes[i], prefix) == 0)
            result = i;
    }
    return result;
}



struct RaceSessionConfig *GTMenuBuildLicenseTestSessionConfig(const char *name)
{
    struct RaceGameState *state = &g_game_state;
    struct PackedTableDirectory *group = g_license_test_table_directory;
    struct RaceSessionConfig *config = &state->config;
    struct CarSpec *spec = packed_directory_find_row_by_name(group, name);
    struct RaceSessionCar *car;
    struct StrideTable *table;
    unsigned int model;
    int interval, dispatch;
    int number, color, wheel;
    char *row;

    memset(config, 0, sizeof(*config));
    config->seed = state->seed;
    config->frame_interval = interval = 2;
    config->mode_dispatch = dispatch = 1;
    config->race_type = 3;
    config->has_countdown = spec->setup.no_countdown == 0;
    config->race_submode = 0;
    copy_string_to_second_16byte_field(config, packed_directory_get_name_entry(group, spec->name_row));
    set_session_course_by_name(config, packed_directory_get_name_entry(group, spec->maker_row));
    strcpy(config->car_name, (char *)packed_directory_get_name_entry(group, spec->label_row));
    config->car_maker = gtmenu_prefix_index(name);
    number = (name[3] - '0') * 10 - '0';
    number += name[4];
    config->car_number = number;
    config->lap_count = spec->setup.lap_count;
    config->event_index = -1;
    config->garage_slot_a = -1;
    config->garage_slot_b = -1;
    config->car_count = dispatch;
    config->power_limit = 0;
    config->flags = (config->flags | dispatch) & ~6;
    config->is_gtw_event = 0;
    table = table_directory_mode == interval ? &override_table_directory->tables[1] : &group->tables[1];
    model = spec->model;
    color = model >> 26;
    model &= 0x3ffffff;
    row = stride_table_get_row(table, model - 1);
    car = &config->car;
    memset(car, 0, sizeof(*car));
    car->body = *(int *)row;
    car->color = g_five_character_decode_table[color];
    car->active = 1;
    car->grid_slot = 0;
    build_packed_car_record(resolve_packed_event_row(model), car->paint);
    car->driver_mode = GTMENU_LICENSE_DRIVER_MODE_SINGLE;
    car->init_option = 0;
    wheel = car->wheel;
    if (wheel > 0)
        car->body = ((int *)table_lookup_row(5, wheel))[2];
    g_race_options = *(RaceOpts *)&spec->setup;
    {
        struct RaceGameState *game = &g_game_state;
        buildCarSettingsFromRecord(config->car.paint, &game->carSettings);
    }
    return config;
}
