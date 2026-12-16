#include "resident_boot_common.h"
#include "gt2_config.h"
#include "gt2_volume_ids.h"
#include <memory.h>
#include <sys/types.h>
#include <libgte.h>
#include <libcd.h>
#include "input_stream.h"
#include "volume_directory.h"
#include "key_box.h"
#include <strings.h>
#include "car_gear_ratios.h"
#include "panel_label.h"
#include "clip_gouraud_polygon.h"
#include "spu_dma_transfer.h"
#include "vsync_list.h"
#include "checksum.h"
#include "display_state.h"
#include "matrix.h"
#include "resident_hooks.h"
#include "psx_scratchpad.h"

void car_settings_noop(void)
{
}

unsigned int has_suspension_upgrade_entries(unsigned char *car_state)
{
    unsigned int has_upgrade = 0;
    int i;

    for (i = 1; i < 4; i++) {
        if (*(int *)(car_state + i * 4 + 0x13f8) >= 0) {
            has_upgrade = 1;
        }
    }
    return has_upgrade;
}

unsigned int has_turbo_upgrade_entries(unsigned char *car_state)
{
    unsigned int has_upgrade = 0;
    int i;

    for (i = 1; i < 5; i++) {
        if (*(int *)(car_state + i * 4 + 0x148c) >= 0) {
            has_upgrade = 1;
        }
    }
    return has_upgrade;
}

unsigned int has_fully_adjustable_suspension(unsigned int car_state)
{
    unsigned int fully_adjustable;

    fully_adjustable = *(short *)(void *)(car_state + 0x17b0) == 3;
    return fully_adjustable;
}

unsigned int has_brake_balance_controller(unsigned int car_state)
{
    unsigned int controller_installed;

    controller_installed = (int)*(short *)(void *)(car_state + 0x17b4) > 0;
    return controller_installed;
}

unsigned int has_fully_adjustable_transmission(unsigned int car_state)
{
    unsigned int fully_adjustable;

    fully_adjustable = *(short *)(void *)(car_state + 0x17bc) == 3;
    return fully_adjustable;
}

unsigned int get_installed_gear_count(unsigned char *base)
{
    base += *(short *)(base + 0x17bc) * 36;
    return base[0x1221];
}

unsigned int count_available_setting_16_upgrades(unsigned char *car_state)
{
    unsigned int available_count = 0;
    int i;

    for (i = 1; i < 5; i++) {
        if (*(int *)(car_state + i * 4 + 0x15dc) < 0) {
            break;
        }
        available_count++;
    }
    return available_count;
}

typedef struct {
    short value;
    short min;
    short max;
    short index;
} SettingValue;

int get_car_setting_values_and_bounds(unsigned char *state, unsigned int setting, SettingValue *values);

/* Returns whether any of the three differential tuning categories exposes an adjustable value. */
int has_adjustable_differential_settings(unsigned char *state)
{
    SettingValue values[8];

    if (get_car_setting_values_and_bounds(state, 10, values) > 0) {
        return 1;
    }
    if (get_car_setting_values_and_bounds(state, 11, values) > 0) {
        return 1;
    }
    return get_car_setting_values_and_bounds(state, 12, values) > 0;
}

unsigned int has_type_five_differential(unsigned int car_state)
{
    unsigned int is_type_five;

    is_type_five = *(short *)(void *)(car_state + 0x17dc) == 5;
    return is_type_five;
}

unsigned int has_setting_14_controller(unsigned int car_state)
{
    unsigned int controller_installed;

    controller_installed = *(short *)(void *)(car_state + 0x17d8) == 1;
    return controller_installed;
}

unsigned int has_setting_15_controller(unsigned int car_state)
{
    unsigned int controller_installed;

    controller_installed = *(short *)(void *)(car_state + 0x17da) == 1;
    return controller_installed;
}

int is_suspension_last_byte_zero(unsigned char *base)
{
    int suspension_index = *(short *)(base + 0x17b0);

    base += suspension_index * 76;
    return base[0x9d3] == 0;
}

extern void build_selected_car_part_refs(void *, void *);
extern int buildCarSettingsTable(void *, void *);
extern unsigned short compute_car_max_power(void *spec, unsigned short *dyno);

void compute_car_performance_summary(void *car_state, unsigned char *summary)
{
    unsigned char car_config[200];
    unsigned char *spec = PSX_SCRATCH(unsigned char);
    unsigned short *dyno = PSX_SCRATCH_AT(unsigned short, 0x1c0);

    build_selected_car_part_refs(car_state, car_config);
    buildCarSettingsTable(car_config, spec);
    compute_car_max_power(spec, (unsigned short *)(spec + 0x1c0));
    *(unsigned short *)(summary + 2) = dyno[0];
    *(unsigned short *)(summary + 4) = dyno[2];
    *(unsigned short *)summary = *(unsigned short *)(spec + 0x5a);
    summary[6] = spec[0x8a];
}

struct State;
static int g_differential_setting_offsets[6] = { 110, 111, 112, 113, 114, 115 };

/* Applies one tuning category to the selected car, linking damper values when necessary and recalculating ratios for an automatic gear setting. */
void apply_car_setting_values(unsigned char *state, unsigned int setting, SettingValue *values, int count)
{
    struct GearSettings {
        unsigned char pad[60];
        unsigned short ratio[8];
        unsigned short final;
    };
    int i, j, k;
    unsigned short ratios[8];

    switch (setting) {
    case 0:
        state[96] = values[0].value;
        state[97] = values[1].value;
        break;
    case 1:
        state[92] = values[0].value;
        state[93] = values[1].value;
        break;
    case 2: {
        int link_damper_settings = has_fully_adjustable_suspension(state) != 1;
        if (link_damper_settings) {
            state[102] = values[0].value;
            state[106] = values[1].value;
            state[103] = values[0].value;
            state[107] = values[1].value;
        }
        state[100] = values[0].value;
        state[104] = values[1].value;
        state[101] = values[0].value;
        state[105] = values[1].value;
        break;
    }
    case 3:
        state[102] = values[0].value;
        state[106] = values[1].value;
        state[103] = values[0].value;
        state[107] = values[1].value;
        break;
    case 4:
        state[90] = values[0].value;
        state[91] = values[1].value;
        break;
    case 5:
        state[94] = values[0].value - 128;
        state[95] = values[1].value - 128;
        break;
    case 6:
        state[108] = values[0].value;
        state[109] = values[1].value;
        break;
    case 7:
        state[80] = values[0].value;
        state[81] = values[1].value;
        break;
    case 8:
        for (i = 0; i < (int)get_installed_gear_count(state); i++) {
            ((struct GearSettings *)state)->ratio[i + 1] = values->value;
            values++;
        }
        ((struct GearSettings *)state)->final = values->value;
        break;
    case 9:
        state[78] = values->value;
        if (check_gear_ratio_settings((struct State *)state, *(short *)(state + 0x17bc))) {
            calculate_selected_car_gear_ratios(state, ratios);
            for (j = 0; j < 8; j++) {
                ((struct GearSettings *)state)->ratio[j] = ratios[j];
            }
            state[123] = state[78];
            *(unsigned short *)(state + 124) = ((struct GearSettings *)state)->final;
            *(unsigned short *)(state + 126) = *(unsigned short *)(state + 0x17b6);
            *(unsigned short *)(state + 128) = *(unsigned short *)(state + 0x17b8);
        }
        break;
    case 16:
        state[82] = values[0].value;
        state[83] = values[1].value;
        break;
    case 10:
    case 11:
    case 12:
    case 13:
        for (k = 0; k < count; k++) {
            state[g_differential_setting_offsets[values->index]] = values->value;
            values++;
        }
        break;
    case 14:
        state[116] = values->value;
        break;
    case 15:
        state[117] = values->value;
        break;
    }
}

static int g_differential_part_value_offsets[6][3] = {
    { 13, 14, 15 },
    { 23, 24, 25 },
    { 16, 17, 18 },
    { 26, 27, 28 },
    { 19, 20, 21 },
    { 29, 30, 31 },
};
static short g_differential_setting_indices[6] = { 0, 1, 2, 3, 4, 5 };

/* Reads current values and hardware min/max bounds for a tuning category
 * (springs, ride height, dampers, camber, stabilizers, brakes, LSD, gears, aero). */
int get_car_setting_values_and_bounds(unsigned char *state, unsigned int setting, SettingValue *values)
{
    extern void process_gear_ratio_bounds(void *, unsigned short *, unsigned short *, unsigned short *);
    struct GearSettings {
        unsigned char pad[60];
        unsigned short ratio[8];
        unsigned short final;
    };
    int count = -1;
    int i, j;
    unsigned short ratios[8];
    unsigned short min_ratios[8];
    unsigned short max_ratios[8];

    switch (setting) {
    case 0:
        if (*(short *)(state + 0x17b0) >= 3) {
            unsigned char *part = state + (*(short *)(state + 0x17b0) * 76 + 2440);
            values[0].value = state[96];
            values[0].max = part[30];
            values[0].min = part[29];
            values[1].value = state[97];
            values[1].max = part[33];
            values[1].min = part[32];
            count = 2;
        }
        break;
    case 1:
        if (*(short *)(state + 0x17b0) >= 2) {
            unsigned char *part = state + (*(short *)(state + 0x17b0) * 76 + 2440);
            values[0].value = state[92];
            values[0].max = part[20];
            values[0].min = part[19];
            values[1].value = state[93];
            values[1].max = part[23];
            values[1].min = part[22];
            count = 2;
        }
        break;
    case 2:
        if (*(short *)(state + 0x17b0) >= 1) {
            unsigned char *part = state + (*(short *)(state + 0x17b0) * 76 + 2440);
            values[0].value = state[100];
            values[0].max = part[39];
            values[0].min = 1;
            values[1].value = state[104];
            values[1].max = part[53];
            values[1].min = 1;
            count = 2;
        }
        break;
    case 3:
        if (has_fully_adjustable_suspension((unsigned int)state)) {
            unsigned char *part = state + (*(short *)(state + 0x17b0) * 76 + 2440);
            values[0].value = state[102];
            values[0].max = part[46];
            values[0].min = 1;
            values[1].value = state[106];
            values[1].max = part[60];
            values[1].min = 1;
            count = 2;
        }
        break;
    case 4:
        if (*(short *)(state + 0x17b0) >= 1) {
            unsigned char *part = state + (*(short *)(state + 0x17b0) * 76 + 2440);
            values[0].value = state[90];
            values[0].max = part[10];
            values[0].min = part[9];
            values[1].value = state[91];
            values[1].max = part[13];
            values[1].min = part[12];
            count = 2;
        }
        break;
    case 5:
        if (*(short *)(state + 0x17b0) >= 3) {
            unsigned char *part = state + (*(short *)(state + 0x17b0) * 76 + 2440);
            values[0].value = state[94] - 128;
            values[0].max = part[16] - 128;
            values[0].min = part[15] - 128;
            values[1].value = state[95] - 128;
            values[1].max = part[18] - 128;
            values[1].min = part[17] - 128;
            count = 2;
        }
        break;
    case 6:
        if (*(short *)(state + 0x17b0) >= 3) {
            unsigned char *part = state + (*(short *)(state + 0x17b0) * 76 + 2440);
            values[0].value = state[108];
            values[0].max = part[67];
            values[0].min = 1;
            values[1].value = state[109];
            values[1].max = part[71];
            values[1].min = 1;
            count = 2;
        }
        break;
    case 7:
        if (*(short *)(state + 0x17b4) >= 1) {
            unsigned char *part = state + (*(short *)(state + 0x17b4) * 16 + 2792);
            values[0].value = state[80];
            values[0].max = part[9];
            values[0].min = 1;
            values[1].value = state[81];
            values[1].max = part[13];
            values[1].min = 1;
            count = 2;
        }
        break;
    case 8:
        if (*(short *)(state + 0x17bc) >= 3) {
            unsigned char *part = state + (*(short *)(state + 0x17bc) * 36 + 4632);
            process_gear_ratio_bounds(state, ratios, min_ratios, max_ratios);
            for (i = 0; i < (int)get_installed_gear_count(state); i++) {
                values->value = ((struct GearSettings *)state)->ratio[i + 1];
                values->max = max_ratios[i + 1];
                values->min = min_ratios[i + 1];
#if GT2_EXPAND_GEAR_SLIDER_LIMITS
                if (values->max < values->value)
                    values->max = values->value;
                if (values->value < values->min)
                    values->min = values->value;
#endif
                values++;
            }
            values->value = ((struct GearSettings *)state)->final;
            values->max = *(unsigned short *)(part + 28);
            values->min = *(unsigned short *)(part + 30);
            count = get_installed_gear_count(state) + 1;
        }
        break;
    case 9:
        if (*(short *)(state + 0x17bc) >= 3) {
            unsigned char *part = state + (*(short *)(state + 0x17bc) * 36 + 4632);
            values[0].value = state[78];
            values[0].max = part[35];
            values[0].min = part[34];
            count = 1;
        }
        break;
    case 16:
        if (*(short *)(state + 0x17d6) >= 1) {
            unsigned char *part = state + (*(short *)(state + 0x17d6) * 28 + 5456);
            values[0].value = state[82];
            values[0].max = part[17];
            values[0].min = part[16];
            values[1].value = state[83];
            values[1].max = part[20];
            values[1].min = part[19];
            if (values[0].max > values[0].min)
                count = 2;
        }
        break;
    case 14:
        if (*(short *)(state + 0x17d8) >= 1) {
            unsigned char *part = state + (*(short *)(state + 0x17d8) * 16 + 5616);
            values[0].value = state[116];
            values[0].max = part[13];
            values[0].min = part[12];
            count = 1;
        }
        break;
    case 15:
        if (*(short *)(state + 0x17da) >= 1) {
            unsigned char *part = state + (*(short *)(state + 0x17da) * 16 + 5656);
            values[0].value = state[117];
            values[0].max = part[14];
            values[0].min = part[13];
            count = 1;
        }
        break;
    case 10:
    case 11:
    case 12: {
        unsigned char *part = state + (*(short *)(state + 0x17dc) * 32 + 5696);
        int start = (setting - 10) * 2;

        count = 0;
        for (j = 0; j < 2; j++) {
            int index = j + start;
            values->value = state[g_differential_setting_offsets[index]];
            values->max = part[g_differential_part_value_offsets[index][2]];
            values->min = part[g_differential_part_value_offsets[index][1]];
            values->index = g_differential_setting_indices[index];
            if (values->max > values->min) {
                values++;
                count++;
            }
        }
        if (count <= 0)
            count = -1;
        break;
    }
    case 13:
        if (*(short *)(state + 0x17dc) >= 5) {
            unsigned char *part = state + (*(short *)(state + 0x17dc) * 32 + 5696);
            values[0].value = state[111];
            values[0].max = part[25];
            values[0].min = part[24];
            values[0].index = 1;
            count = 1;
        }
        break;
    }
    return count;
}

extern void process_gear_ratio_bounds(void *, unsigned short *, unsigned short *, unsigned short *);

/* Restores stock part-table defaults for one tuning category and recalculates
 * gear-ratio bounds when resetting adjustable transmissions. */
void reset_car_setting_to_defaults(unsigned char *state, unsigned int setting)
{
    struct GearSettings {
        unsigned char pad[60];
        unsigned short ratio[8];
        unsigned short final;
    };
    int i, j;
    unsigned short ratios[8];
    unsigned short min_ratios[8];
    unsigned short max_ratios[8];

    switch (setting) {
    case 0: {
        unsigned char *part = state + (*(short *)(state + 0x17b0) * 76 + 2440);
        state[96] = part[31];
        state[97] = part[34];
        break;
    }
    case 1: {
        unsigned char *part = state + (*(short *)(state + 0x17b0) * 76 + 2440);
        state[92] = part[21];
        state[93] = part[24];
        break;
    }
    case 2: {
        unsigned char *part = state + (*(short *)(state + 0x17b0) * 76 + 2440);
        int link_damper_settings;
        state[100] = part[42];
        state[101] = part[45];
        state[104] = part[56];
        state[105] = part[59];
        link_damper_settings = has_fully_adjustable_suspension((unsigned int)state) != 1;
        if (link_damper_settings) {
            state[102] = part[49];
            state[103] = part[52];
            state[106] = part[63];
            state[107] = part[66];
        }
        break;
    }
    case 3: {
        unsigned char *part = state + (*(short *)(state + 0x17b0) * 76 + 2440);
        state[102] = part[49];
        state[103] = part[52];
        state[106] = part[63];
        state[107] = part[66];
        break;
    }
    case 4: {
        unsigned char *part = state + (*(short *)(state + 0x17b0) * 76 + 2440);
        state[90] = part[11];
        state[91] = part[14];
        break;
    }
    case 5:
        state[94] = 128;
        state[95] = 128;
        break;
    case 6: {
        unsigned char *part = state + (*(short *)(state + 0x17b0) * 76 + 2440);
        state[108] = part[70];
        state[109] = part[74];
        break;
    }
    case 7: {
        unsigned char *part = state + (*(short *)(state + 0x17b4) * 16 + 2792);
        state[80] = part[12];
        state[81] = part[12];
        break;
    }
    case 8: {
        unsigned char *part = state + (*(short *)(state + 0x17bc) * 36 + 4632);
        ((struct GearSettings *)state)->final = *(unsigned short *)(part + 26);
        for (i = 0; i < (int)get_installed_gear_count(state); i++) {
            ((struct GearSettings *)state)->ratio[i + 1] = *(unsigned short *)(part + 12 + i * 2);
        }
        if (check_gear_ratio_settings((struct State *)state, *(short *)(state + 0x17bc))) {
            process_gear_ratio_bounds(state, ratios, min_ratios, max_ratios);
            for (j = 0; j < 8; j++) {
                ((struct GearSettings *)state)->ratio[j] = ratios[j];
            }
        }
        break;
    }
    case 9:
        state[78] = state[*(short *)(state + 0x17bc) * 36 + 4665];
        break;
    case 16: {
        unsigned char *part = state + (*(short *)(state + 0x17d6) * 28 + 5456);
        state[82] = part[18];
        state[83] = part[21];
        break;
    }
    case 14:
        state[116] = state[*(short *)(state + 0x17d8) * 16 + 5627];
        break;
    case 15:
        state[117] = state[*(short *)(state + 0x17da) * 16 + 5668];
        break;
    case 10:
    case 13: {
        unsigned char *part = state + (*(short *)(state + 0x17dc) * 32 + 5696);
        state[110] = part[13];
        state[111] = part[23];
        break;
    }
    case 11: {
        unsigned char *part = state + (*(short *)(state + 0x17dc) * 32 + 5696);
        state[112] = part[16];
        state[113] = part[26];
        break;
    }
    case 12: {
        unsigned char *part = state + (*(short *)(state + 0x17dc) * 32 + 5696);
        state[114] = part[19];
        state[115] = part[29];
        break;
    }
    }
}

static unsigned char s_menu_sfx_sample_pairs[10][2] = {
    { 2, 2 },
    { 5, 5 },
    { 6, 6 },
    { 3, 4 },
    { 8, 9 },
    { 7, 7 },
    { 1, 1 },
    { 0, 0 },
    { 10, 10 },
    { 0, 0 },
};
extern void sound_play_panned(unsigned int arg1, unsigned int arg2, unsigned int arg3, unsigned int arg4, unsigned int arg5);

void play_menu_sfx(int index)
{
    unsigned char left = s_menu_sfx_sample_pairs[index][0];
    unsigned char right = s_menu_sfx_sample_pairs[index][1];

    if (left == right) {
        sound_play_panned((unsigned int)g_panned_sound_data, right, 64, 0x4000, (unsigned int)-1);
    } else {
        sound_play_panned((unsigned int)g_panned_sound_data, left, 0, 0x4000, (unsigned int)-1);
        sound_play_panned((unsigned int)g_panned_sound_data, right, 127, 0x4000, (unsigned int)-1);
    }
}

int g_five_character_decode_table[16] = {
    842084397, 909456435, 1631139895, 1701077858, 1768449894, 1835821930, 1903193966, 1970566002,
    2037938038, 122, 327680, 983040, 19660800, 327680, 983040, 19660800,
};

static char *decode_five_character_code_into(unsigned int code, char *out)
{
    int i;

    for (i = 4; i != -1; i--) {
        out[i] = ((unsigned char *)&g_five_character_decode_table[0])[code & 0x3f];
        code >>= 6;
    }
    out[5] = 0;
    return out;
}

unsigned char g_car_code_ascii_lookup[96];

/* Packs five characters into six-bit lookup values, with the first character in the highest group. */
unsigned int encode_five_character_code(InputSample *characters)
{
    const char *s = (const char *)characters;
    unsigned char *ascii_lookup = (unsigned char *)((unsigned long)g_car_code_ascii_lookup - 32);
    unsigned char *p0 = &ascii_lookup[(int)s[0]];
    unsigned char *p1 = &ascii_lookup[(int)s[1]];
    unsigned char *p2 = &ascii_lookup[(int)s[2]];
    unsigned char *p3 = &ascii_lookup[(int)s[3]];
    unsigned char *p4 = &ascii_lookup[(int)s[4]];

    return *p4 | (*p3 << 6) | (*p2 << 12) | (*p1 << 18) | (*p0 << 24);
}

unsigned int find_code_by_range_index(unsigned int range_index)
{
    int i;

    for (i = 0; i < 1120; i++) {
        if ((g_volume_range_table[i][1] & 0xffff) <= range_index && range_index < (g_volume_range_table[i + 1][1] & 0xffff)) {
            return g_volume_range_table[i][0];
        }
    }
    return g_volume_range_table[0][0];
}

int g_regional_car_table_ptr;
extern void volume_read_file(unsigned int arg1, unsigned int arg2);

/* Records the regional car table base and loads the volume entry into that buffer. */
void initialize_regional_car_table(unsigned int table_base)
{
    *(unsigned int *)&g_regional_car_table_ptr = table_base;
    volume_read_file(GT2_VOL_REGIONAL_CAR_TABLE, table_base);
}

/* Binary-searches the regional car table by packed car code, returning index zero when no match is found. */
unsigned int find_car_table_entry_index(unsigned int car_code)
{
    unsigned int table_base;
    int high;
    int low;

    table_base = *(unsigned int *)&g_regional_car_table_ptr;
    high = *(unsigned short *)(void *)(table_base + 4);
    low = 0;
    for (;;) {
        int mid = (low + high) >> 1;
        unsigned int entry_code = *(unsigned int *)(void *)(table_base + (mid << 3) + 8);
        if (car_code == entry_code) {
            return mid;
        }
        if (low >= high) {
            return 0;
        }
        if (entry_code < car_code) {
            low = mid + 1;
        } else {
            high = mid;
        }
    }
}

/* Writes the variant block address and returns the stored five-bit variant count plus one. */
static unsigned int get_car_variant_block(unsigned int car_code, unsigned int *block_out)
{
    unsigned int table_base;
    unsigned int entry_index;
    unsigned int packed_offset;
    unsigned int count_bits;

    table_base = *(unsigned int *)&g_regional_car_table_ptr;
    entry_index = find_car_table_entry_index(car_code);
    packed_offset = *(unsigned int *)(void *)(table_base + (entry_index << 3) + 12);
    count_bits = packed_offset >> 18;
    packed_offset &= 0x3ffff;
    *(unsigned int *)block_out = table_base + packed_offset;
    return (count_bits & 31) + 1;
}

unsigned int get_car_variant_trailing_data(unsigned int car_code)
{
    unsigned int variant_count;
    unsigned int block_base;
    unsigned int variant_block;

    variant_count = get_car_variant_block(car_code, &variant_block);
    block_base = variant_block;
    return block_base == 0 ? 0 : block_base + variant_count * 3 + 1;
}

/* Extracts the four region exclusion bits from the car entry's packed variant descriptor. */
static unsigned int get_car_region_exclusion_mask(unsigned int car_code)
{
    unsigned int table_base;
    unsigned int entry_index;
    unsigned int exclusion_mask;

    table_base = *(unsigned int *)&g_regional_car_table_ptr;
    entry_index = find_car_table_entry_index(car_code);
    exclusion_mask = *(unsigned int *)(void *)(table_base + (entry_index << 3) + 12) >> 23 & 15;
    return exclusion_mask;
}

unsigned int is_car_available_in_current_region(unsigned int car_code)
{
    unsigned int exclusion_mask;

    exclusion_mask = get_car_region_exclusion_mask(car_code);
    switch (g_race_block_base[0]) {
    case 0:
        return !(exclusion_mask & 1);
    case 1:
        return !(exclusion_mask & 2);
    case 2:
        return !(exclusion_mask & 8);
    default:
        return !(exclusion_mask & 4);
    }
}

unsigned int get_car_variant_values_and_codes(unsigned int car_code, void *values_out, void *codes_out)
{
    unsigned int variant_count;
    unsigned int values_base;
    unsigned int variant_block;

    variant_count = get_car_variant_block(car_code, &variant_block);
    values_base = variant_block;
    *(unsigned int *)values_out = values_base;
    *(unsigned int *)codes_out = values_base + (variant_count << 1);
    return variant_count;
}

unsigned int get_car_variant_arrays(unsigned int car_code, unsigned int values_out, unsigned int codes_out, unsigned int trailing_data_out)
{
    unsigned int variant_count;
    unsigned int values_base;
    unsigned int codes_base;
    unsigned int variant_block;

    variant_count = get_car_variant_block(car_code, &variant_block);
    values_base = variant_block;
    *(unsigned int *)(void *)values_out = values_base;
    codes_base = values_base + (variant_count << 1);
    *(unsigned int *)(void *)codes_out = codes_base;
    *(unsigned int *)(void *)trailing_data_out = codes_base + variant_count;
    return variant_count;
}

static unsigned int find_character_index_ignore_case(unsigned int target_char, unsigned int characters, int char_count)
{
    int char_index;
    

    if (target_char - 65 > 25) {
        char_index = 0;
    } else {
        char_index = 0;
        target_char = target_char + 32;
    }
    for (;;) {
        unsigned int candidate_char;
        if (char_index >= char_count) {
            break;
        }
        candidate_char = (unsigned int)(int)*(char *)(void *)(characters + char_index);
        if (candidate_char - 65 <= 25) {
            candidate_char = candidate_char + 32;
        }
        if (target_char == candidate_char) {
            return char_index;
        }
        char_index += 1;
    }
    return 0;
}

unsigned int find_car_variant_index(unsigned int car_code, unsigned int ch)
{
    unsigned int values, chars;
    int count = get_car_variant_values_and_codes(car_code, &values, &chars);

    return find_character_index_ignore_case(ch, chars, count);
}

unsigned int get_car_variant_value_by_code(unsigned int car_code, unsigned int variant_code)
{
    unsigned int variant_count;
    unsigned int codes_base;
    unsigned int variant_index;
    unsigned int variant_value;
    unsigned int variant_values;
    unsigned int variant_codes;

    variant_count = get_car_variant_values_and_codes(car_code, &variant_values, &variant_codes);
    codes_base = variant_codes;
    variant_index = find_character_index_ignore_case(variant_code, codes_base, variant_count);
    variant_value = *(unsigned short *)(void *)((variant_index << 1) + variant_values);
    return variant_value;
}

extern short g_wheel_key_table_count __attribute__((section(".sbss")));
unsigned int find_wheel_volume_file_index(unsigned int wheel_code)
{
    int high;
    unsigned int wheel_file_base;
    int low;

    high = g_wheel_key_table_count;
    wheel_file_base = g_volume_file_indices[GT2_VOL_CARWHEEL];
    low = 0;
    for (;;) {
        int mid = (low + high) >> 1;
        unsigned int entry_code = *(unsigned int *)(void *)((mid << 2) + (unsigned int)g_sorted_entry_codes);
        if (wheel_code == entry_code) {
            return wheel_file_base + mid;
        }
        if (low >= high) {
            return wheel_file_base;
        }
        if (entry_code < wheel_code) {
            low = mid + 1;
        } else {
            high = mid;
        }
    }
}

extern short g_engine_id_table_count __attribute__((section(".sbss")));
unsigned int find_sorted_asset_code_index(unsigned int asset_code)
{
    int low = 0;
    int high = g_engine_id_table_count;
    for (;;) {
        int mid = (low + high) >> 1;
        unsigned int value = g_sorted_lookup_values[mid];
        if (asset_code == value) return mid;
        if (low >= high) return 0;
        if (value < asset_code) low = mid + 1;
        else high = mid;
    }
}

extern int g_car_info_entry_count __attribute__((section(".sbss")));
extern void volume_read_entry(int index, void *arg);

void load_car_info_by_index(int car_info_index)
{
    unsigned char *state = g_race_block_base;
    volume_read_entry(g_volume_file_indices[GT2_VOL_CAR_INFO_START] + car_info_index % g_car_info_entry_count + 1, state + 0xbf7c);
}

unsigned short *get_course_entry(int course_index)
{
    struct {
        char pad[6];
        unsigned short count;
        struct {
            const char *name;
            int id;
            unsigned short flags;
            char pad[14];
        } entries[1];
    } *table = (void *)g_course_table;

    return (unsigned short *)&table->entries[course_index];
}

int find_course_index(int course_id)
{
    unsigned int i;
    unsigned char *base = g_course_table;

    for (i = 0; ; i++) {
        unsigned char *entry;
        if (i >= *(unsigned short *)(base + 6)) {
            break;
        }
        entry = base + (i * 24 + 8);
        if (*(int *)(entry + 4) == course_id) {
            return i;
        }
    }
    return 0;
}

unsigned int crt_strcmp(const char *a, const char *b);

unsigned int find_course_id_by_name_and_flags(const char *name, unsigned int flags)
{
    unsigned int i;
    unsigned char *base = g_course_table;

    for (i = 0; ; i++) {
        unsigned char *entry;
        int match;
        if (i >= *(unsigned short *)(base + 6)) {
            break;
        }
        entry = base + (i * 24 + 8);
        match = ((*(unsigned short *)(entry + 8) & 0x18) == flags &&
                 crt_strcmp(name, *(const char **)entry) == 0);
        if (match) {
            return *(unsigned int *)(entry + 4);
        }
    }
    return 0;
}

extern unsigned short g_course_map_base_file_index;
extern unsigned short g_course_map_entry_count;

unsigned int find_asset_file_index_by_code(unsigned int asset_code)
{
    unsigned int *base = g_asset_file_codes;
    unsigned int *end = base + g_course_map_entry_count;
    unsigned int *p;

    for (p = base; p != end; p++) {
        if (*p == asset_code) {
            return g_course_map_base_file_index + (p - base);
        }
    }
    return g_course_map_base_file_index;
}

void car_model_post_relocation_noop(void *data, int mode)
{
    char buffer[16];
}

static unsigned char s_model_primitive_sizes[8] = { 0x10, 0x10, 0x18, 0x1c, 0x1c, 0x1c, 0x24, 0x28 };
static unsigned char s_model_primitive_texture_offsets[8] = { 0x00, 0x00, 0x00, 0x00, 0x10, 0x10, 0x18, 0x1c };
extern void model_lod_square_distance_thresholds(void *data);

/* Relocates each LOD's geometry streams in place, adjusts textured primitives for the selected VRAM page and squares the LOD distance thresholds. */
void relocate_car_model_and_set_texture_page(unsigned int model_address, unsigned int page)
{
    struct Model {
        unsigned short vector_count;
        unsigned short word_count;
        unsigned short counts[8];
        unsigned char *vectors;
        unsigned char *words;
        unsigned char *prims[8];
        char pad[20];
    };
    struct ModelList {
        int count;
        struct {
            int pad;
            struct Model *model;
        } entries[1];
    };
    struct Primitive {
        unsigned short uv, clut;
        unsigned int uv1:16, page:5, rest:11;
    };
    struct CarModelResource {
        int pad;
        unsigned char *end;
        char pad8[56];
        unsigned int texture;
        char pad44[2084];
        struct ModelList list;
    } *data = (struct CarModelResource *)model_address;
    struct ModelList *list = &data->list;
    int count = list->count;
    unsigned int x = (page & 15) << 2;
    unsigned int y = (((page & 16) << 4) + 224) << 6;
    unsigned char *p = (unsigned char *)&list->entries[count];
    int i;

    data->texture = ((x + y) << 16) | page;
    for (i = 0; ; i++) {
        struct Model *model;
        unsigned char *next;
        unsigned int clut;
        int j, k;

        if (i >= count)
            break;
        model = (struct Model *)p;
        next = (unsigned char *)(model + 1);
        list->entries[i].model = model;
        model->vectors = next;
        next += model->vector_count * 8;
        model->words = next;
        next += model->word_count * 4;
        j = 0;
        do {
            model->prims[j] = next;
            next += s_model_primitive_sizes[j] * model->counts[j];
            j++;
        } while (j < 8);

        clut = ((page & 15) << 2) + ((((page & 16) << 4) + 224) << 6);
        for (k = 4; ; k++) {
            unsigned char *texture_fields;
            int primitives_left;

            if (k >= 8)
                break;
            texture_fields = model->prims[k] + s_model_primitive_texture_offsets[k];
            primitives_left = model->counts[k];
            for (; ; texture_fields += s_model_primitive_sizes[k]) {
                struct Primitive *prim;
                if (!primitives_left--)
                    break;
                prim = (struct Primitive *)texture_fields;
                prim->clut += clut;
                prim->page = page;
            }
        }
        p = next;
    }
    data->end = p;
    model_lod_square_distance_thresholds(list);
    car_model_post_relocation_noop(data, 0);
}

static void scale_wheel_geometry_stream(unsigned int destination_address, unsigned int template_address, void *wheel_params)
{
    short *params = (short *)wheel_params;
    int scale_inner = params[2];
    int scale_outer = params[0];
    int scale_width = params[1];
    short *dst = (short *)destination_address;
    short *src = (short *)template_address;
    int count;

    scale_inner = (scale_outer * scale_inner) >> 12;

    for (;;) {
        count = *(int *)src;
        src += 2;
        *(int *)dst = count;
        dst += 2;
        if (count == 0) {
            break;
        }
        do {
            dst[0] = (src[0] * scale_outer) >> 12;
            dst[1] = (src[1] * scale_outer) >> 12;
            dst[2] = (src[2] * scale_width) >> 12;
            src += 3;
            dst += 3;
            dst[1] = (src[1] * scale_inner) >> 12;
            dst[2] = (src[2] * scale_inner) >> 12;
            dst[0] = (src[0] * scale_width) >> 12;
            src += 3;
            dst += 3;
        } while (--count != 0);
        scale_inner = scale_outer;
    }
}

typedef struct {
    short outer_radius;
    unsigned short width;
    short inner_radius_scale;
    unsigned short width_offset;
} FrontWheelGeometryParams;
typedef struct {
    short outer_radius;
    unsigned short width;
    short inner_radius_scale;
    unsigned short width_offset;
} RearWheelGeometryParams;
static int g_wheel_geometry_16_segments[130] = {
    17, 53350400, 134219776, 53350400, -53342209, 134219776, -53342209, -152040048,
    134219776, -152040048, -227538672, 134219776, -227538672, -268434642, 134219776, -268434642,
    -268305198, 134219776, -268305198, -227477776, 134219776, -227477776, -151981456, 134219776,
    -151981456, -53284864, 134219776, -53284864, 53407744, 134219776, 53407744, 152105584,
    134219776, 152105584, 227604208, 134219776, 227604208, 268500178, 134219776, 268500178,
    268436270, 134219776, 268436270, 227543312, 134219776, 227543312, 152046992, 134219776,
    152046992, 53350400, 134219776, 53350400, 17, 53350400, -134215680, 53350400,
    152046992, -134215680, 152046992, 227543312, -134215680, 227543312, 268436270, -134215680,
    268436270, 268500178, -134215680, 268500178, 227604208, -134215680, 227604208, 152105584,
    -134215680, 152105584, 53407744, -134215680, 53407744, -53284864, -134215680, -53284864,
    -151981456, -134215680, -151981456, -227477776, -134215680, -227477776, -268305198, -134215680,
    -268305198, -268434642, -134215680, -268434642, -227538672, -134215680, -227538672, -152040048,
    -134215680, -152040048, -53342209, -134215680, -53342209, 53350400, -134215680, 53350400,
    8, 53350400, -134154240, -53342209, 152046992, -134154240, -152040048, 227543312,
    -134154240, -227538672, 268436270, -134154240, -268434642, 268500178, -134154240, -268305198,
    227604208, -134154240, -227477776, 152105584, -134154240, -151981456, 53407744, -134154240,
    -53284864, 0,
};
static int g_wheel_geometry_8_segments[70] = {
    9, 111153152, 134219776, 111153152, -111144961, 134219776, -111144961, -268368224,
    134219776, -268368224, -268306080, 134219776, -268306080, -111087616, 134219776, -111087616,
    111210496, 134219776, 111210496, 268499296, 134219776, 268499296, 268437152, 134219776,
    268437152, 111153152, 134219776, 111153152, 9, 111153152, -134215680, 111153152,
    268437152, -134215680, 268437152, 268499296, -134215680, 268499296, 111210496, -134215680,
    111210496, -111087616, -134215680, -111087616, -268306080, -134215680, -268306080, -268368224,
    -134215680, -268368224, -111144961, -134215680, -111144961, 111153152, -134215680, 111153152,
    4, 111153152, -134154240, -111144961, 268437152, -134154240, -268368224, 268499296,
    -134154240, -268306080, 111210496, -134154240, -111087616, 0,
};
static int s_wheel_geometry_6_segments[58] = {
    7, 154931200, 134219776, 154931200, -154923009, 134219776, -154923009, -309919744,
    134219776, -309919744, -154865664, 134219776, -154865664, 154988545, 134219776, 154988545,
    309919744, 134219776, 309919744, 154931200, 134219776, 154931200, 7, 154931200,
    -134215680, 154931200, 309919744, -134215680, 309919744, 154988545, -134215680, 154988545,
    -154865664, -134215680, -154865664, -309919744, -134215680, -309919744, -154923009, -134215680,
    -154923009, 154931200, -134215680, 154931200, 3, 154931200, -134154240, -154923009,
    309919744, -134154240, -309919744, 154988545, -134154240, -154865664, 0, 0,
    5308416, 16056483,
};

void build_front_and_rear_wheel_geometry(unsigned int geometry_base, FrontWheelGeometryParams *front_params, RearWheelGeometryParams *rear_params)
{
    int front_radius;
    int front_inner_scale;
    int rear_radius;
    int rear_inner_scale;
    int front_radius_product;
    int rear_radius_product;
    unsigned int front_inner_radius;
    unsigned int front_positive_extent;
    unsigned int front_negative_extent;
    unsigned int rear_inner_radius;
    unsigned int rear_positive_extent;
    unsigned int rear_negative_extent;

    front_radius = front_params->outer_radius;
    front_inner_scale = front_params->inner_radius_scale;
    rear_radius = rear_params->outer_radius;
    rear_inner_scale = rear_params->inner_radius_scale;
    front_radius_product = front_radius * front_inner_scale;
    *(unsigned short *)(void *)(geometry_base + 4) = ((short)front_params->width >> 1) - front_params->width_offset;
    *(unsigned short *)(void *)(geometry_base + 6) = ((short)rear_params->width >> 1) - rear_params->width_offset;
    front_inner_radius = (unsigned int)(front_radius_product >> 12);
    front_positive_extent = front_inner_radius & 0xffff;
    front_negative_extent = -front_inner_radius & 0xffff;
    *(unsigned int *)(void *)(geometry_base + 8) = front_negative_extent | (front_positive_extent << 16);
    *(unsigned int *)(void *)(geometry_base + 12) = front_positive_extent | (front_positive_extent << 16);
    *(unsigned int *)(void *)(geometry_base + 16) = front_positive_extent | (front_negative_extent << 16);
    *(unsigned int *)(void *)(geometry_base + 20) = front_negative_extent | (front_negative_extent << 16);
    rear_radius_product = rear_radius * rear_inner_scale;
    rear_inner_radius = (unsigned int)(rear_radius_product >> 12);
    rear_positive_extent = rear_inner_radius & 0xffff;
    rear_negative_extent = -rear_inner_radius & 0xffff;
    *(unsigned int *)(void *)(geometry_base + 28) = rear_negative_extent | (rear_positive_extent << 16);
    *(unsigned int *)(void *)(geometry_base + 32) = rear_positive_extent | (rear_positive_extent << 16);
    *(unsigned int *)(void *)(geometry_base + 36) = rear_positive_extent | (rear_negative_extent << 16);
    *(unsigned int *)(void *)(geometry_base + 40) = rear_negative_extent | (rear_negative_extent << 16);
    scale_wheel_geometry_stream(geometry_base + 48, &g_wheel_geometry_16_segments[0], front_params);
    scale_wheel_geometry_stream(geometry_base + 1088, &g_wheel_geometry_8_segments[0], front_params);
    scale_wheel_geometry_stream(geometry_base + 1648, &s_wheel_geometry_6_segments[0], front_params);
    scale_wheel_geometry_stream(geometry_base + 568, &g_wheel_geometry_16_segments[0], rear_params);
    scale_wheel_geometry_stream(geometry_base + 1368, &g_wheel_geometry_8_segments[0], rear_params);
    scale_wheel_geometry_stream(geometry_base + 1868, &s_wheel_geometry_6_segments[0], rear_params);
}

void initialize_four_wheel_transforms(void *wheel_object)
{
    struct src_item {
        unsigned short f0;
        unsigned short wheel_y;
        unsigned short wheel_z;
        unsigned short transform_x;
    };
    struct WheelTransformSourceTable {
        unsigned char pad[32];
        struct src_item items[4];
    };
    struct dst_item {
        unsigned short wheel_x;
        unsigned short wheel_y;
        unsigned short wheel_z;
        unsigned short f6;
        short side_angle;
        short fa;
        short fc;
        short fe;
    };
    struct WheelTransformObject {
        unsigned char pad0[12];
        struct WheelTransformSourceTable *src;
        unsigned char pad1[32];
        struct dst_item items[4];
    };

    struct WheelTransformObject *dst = (struct WheelTransformObject *)wheel_object;
    struct WheelTransformSourceTable *src = dst->src;
    int i;

    for (i = 0; i < 4; i++) {
        dst->items[i].wheel_x = src->items[i].transform_x;
        dst->items[i].wheel_y = src->items[i].wheel_y;
        dst->items[i].wheel_z = src->items[i].wheel_z;
        if ((i & 1) == 0) {
            dst->items[i].side_angle = -1024;
        } else {
            dst->items[i].side_angle = 1024;
        }
        dst->items[i].fa = 0;
        dst->items[i].fc = 0;
    }
}

typedef struct {
    unsigned char pad_0x0[24];
    unsigned short front_radius;
    unsigned short front_width;
    unsigned short rear_radius;
    unsigned short rear_width;
} WheelDimensionRecord;
typedef struct {
    unsigned short outer_radius;
    unsigned short width;
    unsigned short inner_radius_scale;
    unsigned short width_offset;
} FrontWheelParameterRecord;
typedef struct {
    unsigned short outer_radius;
    unsigned short width;
    unsigned short inner_radius_scale;
    unsigned short width_offset;
} RearWheelParameterRecord;

typedef struct {
    unsigned char pad_0x0[24];
    unsigned short front_radius;
    unsigned short front_width;
    unsigned short rear_radius;
    unsigned short rear_width;
} CarModelWheelDimensions;
typedef struct {
    unsigned short outer_radius;
    unsigned short width;
    unsigned short inner_radius_scale;
    unsigned short width_offset;
} DefaultFrontWheelParams;
typedef struct {
    unsigned short outer_radius;
    unsigned short width;
    unsigned short inner_radius_scale;
    unsigned short width_offset;
} DefaultRearWheelParams;

/* Builds front and rear wheel parameters from model dimensions using a common inner-radius scale and width offset. */
void get_default_wheel_geometry_params(CarModelWheelDimensions *dimensions, DefaultFrontWheelParams *front_params, DefaultRearWheelParams *rear_params)
{
    unsigned short front_radius;
    unsigned short front_width;
    unsigned short rear_radius;
    unsigned short rear_width;

    front_radius = dimensions->front_radius;
    front_params->outer_radius = front_radius;
    front_width = dimensions->front_width;
    front_params->inner_radius_scale = 3072;
    front_params->width_offset = 122;
    front_params->width = front_width;
    rear_radius = dimensions->rear_radius;
    rear_params->outer_radius = rear_radius;
    rear_width = dimensions->rear_width;
    rear_params->inner_radius_scale = 3072;
    rear_params->width_offset = 122;
    rear_params->width = rear_width;
}

typedef struct {
    unsigned char pad_0x0[24];
    short front_radius;
    unsigned char pad_0x1a[8];
    short front_wheel_y;
} FrontWheelHeightRecord;

/* Returns sixteen times the difference between the front wheel radius and its model-space Y coordinate. */
int compute_scaled_front_wheel_height_delta(FrontWheelHeightRecord *wheel_dimensions)
{
    return (wheel_dimensions->front_radius - wheel_dimensions->front_wheel_y) * 16;
}

unsigned int set_palette_entry_from_rgb555(unsigned int *palette, int index, unsigned int color)
{
    unsigned int red = (color & 0x1f) << 3;
    unsigned int green = color & 0x3e0;
    unsigned int blue = color & 0x7c00;

    palette += index;
    return palette[2] = red | (green << 6) | (blue << 9);
}

extern void volume_read_entry_alt(int index, void *arg);

void load_and_relocate_car_model(unsigned int model_file_index, unsigned int model_buffer, unsigned int texture_page)
{
    volume_read_entry_alt(model_file_index, model_buffer);
    relocate_car_model_and_set_texture_page(model_buffer, texture_page);
}

void load_car_model_companion_file(unsigned int model_file_index, unsigned int destination)
{
    volume_read_entry_alt(model_file_index + 1, destination);
}


unsigned int load_wheel_file_by_code(unsigned int packed_wheel_code, unsigned int destination)
{
    unsigned int wheel_code;
    unsigned int wheel_file_index;

    wheel_code = packed_wheel_code & 0xffffe0ff;
    if (wheel_code == 0) {
        return 0;
    } else {
        wheel_file_index = find_wheel_volume_file_index(wheel_code);
        volume_read_entry(wheel_file_index, destination);
        return 1;
    }
}

unsigned int find_character_index_with_modulo_fallback(void *character_table, unsigned int target_char)
{
    struct char_table {
        unsigned short count;
        char chars[1];
    };
    struct char_table *table = (struct char_table *)character_table;
    int i = 0;
    int ch;

    if (target_char >= 'A' && target_char <= 'Z') {
        target_char += 32;
    }
    while (1) {
        if (i >= table->count) {
            break;
        }
        ch = table->chars[i];
        if (ch >= 'A' && ch <= 'Z') {
            ch += 32;
        }
        if (ch == (int)target_char) {
            return i;
        }
        i++;
    }
    return target_char % table->count;
}

static char s_decoded_five_character_code[8];

/* Decodes a packed code into a shared buffer overwritten by subsequent calls. */
char *decode_five_character_code(unsigned int packed_code)
{
    return decode_five_character_code_into(packed_code, s_decoded_five_character_code);
}

typedef struct {
    unsigned char pad_0x0[2];
    unsigned short packed_vector_count;
    unsigned char pad_0x4[20];
    unsigned int packed_vectors;
} PackedModelVectorSource;

void transform_packed_model_vectors_to_xy(PackedModelVectorSource *model, const volatile int matrix[5], void *dst)
{
    volatile unsigned int *sp = PSX_SCRATCH(volatile unsigned int);
    int xy_translation = 64;
    const volatile int *word_cursor = matrix;
    unsigned int m0, m1;
    int *vectors, *end;
    unsigned char *out = dst;

    __asm__ volatile ("ctc2 %0, $5\n\tctc2 %0, $6" : : "r"(xy_translation));
    m0 = word_cursor[0];
    m1 = word_cursor[1];
    __asm__ volatile ("ctc2 %0, $0" : : "r"(m0));
    m0 = word_cursor[2];
    __asm__ volatile ("ctc2 %0, $1" : : "r"(m1));
    m1 = word_cursor[3];
    __asm__ volatile ("ctc2 %0, $2" : : "r"(m0));
    m0 = word_cursor[4];
    __asm__ volatile ("ctc2 %0, $3" : : "r"(m1));
    __asm__ volatile ("ctc2 %0, $4" : : "r"(m0));

    vectors = (int *)model->packed_vectors;
    word_cursor = vectors;
    sp[0x74 / 4] = (unsigned int)(out + 2);
    end = vectors + model->packed_vector_count;
    if (word_cursor != end) {
        int transformed_y;
        int x, y, z;
        m0 = word_cursor[0];
        m1 = word_cursor[1];
        x = (int)m0 << 20;
        y = (int)m0 << 10;
        x >>= 22;
        y >>= 22;
        z = (int)m0 >> 22;
        do { m0 = transformed_y = 0; } while (0);
        do {
            __asm__ volatile (
                ".set noreorder\n\t"
                "mtc2 %0, $9\n\t"
                "mtc2 %1, $10\n\t"
                "mtc2 %2, $11\n\t"
                ".set reorder"
                : : "r"(x), "r"(y), "r"(z)
            );
            x = (int)m1 << 20;
            y = (int)m1 << 10;
            __asm__ volatile ("c2 0x498012");
            z = (int)m1 >> 22;
            word_cursor++;
            m1 = word_cursor[1];
            out[0] = m0;
            out[1] = transformed_y;
            do { x >>= 22; y >>= 22; } while (0);
            __asm__ volatile ("mfc2 %0, $9" : "=r"(m0));
            __asm__ volatile ("mfc2 %0, $10" : "=r"(transformed_y));
            out += 2;
        } while (word_cursor != end);
        out[0] = m0;
        out[1] = transformed_y;
    }
}
