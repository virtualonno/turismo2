#include "boot/resident_boot_common.h"
#include "gt2_config.h"
#include "gt2_volume_ids.h"
#include "cd/volume_directory.h"
#include "car/packed_table.h"
#include "car/packed_table_directory.h"
#include "car/car_parts.h"
#include "car/stride_table.h"
#include "car/table_hook.h"
#include <memory.h>
#include "car/table_mapping.h"
#include "gt2_crt.h"
#include "../resident_internal.h"

enum {
    PACKED_PART_KIND_LICENSE = 13,
    PACKED_PART_KIND_ENGINE = 27,
    PACKED_PART_KIND_BRAKE = 28,
    PACKED_PART_KIND_SUSPENSION = 17,
    PACKED_PART_KIND_TIRE = 5,
    PACKED_PART_KIND_BODY = 12,
    PACKED_PART_KIND_BALANCE = 18,
    PACKED_PART_KIND_GEARBOX = 1,
    PACKED_PART_KIND_AERO = 21,
    PACKED_DIRECTORY_MODE_CAR_DATA = 2,
    PACKED_DIRECTORY_MODE_COMBINED = 1,
    PACKED_DIRECTORY_MODE_MODE3 = 3
};

struct TableDirectory;

/* Row widths in CarPartTable order, followed by paint variants and the final directory entry. */
static unsigned int car_data_table_strides[31] = {
    12, 16, 24, 20, 12, 28, 76, 12, 12, 12, 12, 12, 20, 16, 12, 16,
    12, 36, 76, 12, 12, 32, 16, 12, 4, 64, 8, 16, 16, 8, 72,
};
static unsigned int gtmenu_event_table_strides[3] = { 156, 96, 128 };
static unsigned int mode1_table_strides[34] = {
    12, 16, 24, 20, 12, 28, 76, 12, 12, 12, 12, 12, 20, 16, 12, 16,
    12, 36, 76, 12, 12, 32, 16, 12, 4, 64, 8, 16, 16, 8, 156, 96,
    60, 60,
};
static unsigned int mode3_table_strides[32] = {
    12, 16, 24, 20, 12, 28, 76, 12, 12, 12, 12, 12, 20, 16, 12, 16,
    12, 36, 76, 12, 12, 32, 16, 12, 4, 64, 8, 16, 16, 8, 156, 96,
};
#if GT2_HAS_LOCALIZED_CAR_TABLES
unsigned short packed_table_file_indices[7][5] = GT2_VOL_PACKED_TABLES;
static unsigned int s_packed_table_file_indices_tail_word = 0;
#else
unsigned short packed_table_file_indices[6][5] = GT2_VOL_PACKED_TABLES;
#endif
static unsigned int packed_table_filters[140] = {
    0x04002460U, 0x04002861U, 0x04002c63U, 0x00000000U, 0x0400302eU, 0x00000000U, 0x04402845U, 0x0440404bU,
    0x0400585fU, 0x04005c5eU, 0x00000000U, 0x04001012U, 0x0400197eU, 0x04001d7fU, 0x0410280eU, 0x04103010U,
    0x0410385aU, 0x04004057U, 0x04004458U, 0x04004859U, 0x04004c5cU, 0x00000000U, 0x0110205aU, 0x00002859U,
    0x00000000U, 0x00003057U, 0x00003459U, 0x04003c62U, 0x04004888U, 0x04005489U, 0x04105814U, 0x04106016U,
    0x0410680cU, 0x00000000U, 0x0480313eU, 0x0400d9aeU, 0x0400dc5dU, 0x0400e013U, 0x0400e432U, 0x0400e831U,
    0x0460ec34U, 0x04012c56U, 0x00000000U, 0x00000000U, 0x02602434U, 0x03002832U, 0x00000000U, 0x00000000U,
    0x00000000U, 0x02602434U, 0x03002832U, 0x00000000U, 0x0400242dU, 0x04002979U, 0x04002d78U, 0x0400317aU,
    0x0400357cU, 0x0400397bU, 0x04003d7dU, 0x03004032U, 0x03004431U, 0x04004dacU, 0x00000000U, 0x04001d19U,
    0x0400208aU, 0x04002451U, 0x0400282cU, 0x04002c64U, 0x04003065U, 0x0400342bU, 0x04003982U, 0x04003d83U,
    0x00000000U, 0x0000242cU, 0x0000282bU, 0x00002c64U, 0x00000000U, 0x0000242cU, 0x0000282bU, 0x00002c64U,
    0x00003065U, 0x04003433U, 0x00000000U, 0x0000242cU, 0x00002864U, 0x00002c65U, 0x00000000U, 0x0400242aU,
    0x04702818U, 0x04106828U, 0x040081aaU, 0x040085abU, 0x00000000U, 0x04002c6cU, 0x0400386dU, 0x04005516U,
    0x04006117U, 0x0400659eU, 0x0400699fU, 0x04006da0U, 0x040071a1U, 0x04007c6eU, 0x0400887aU, 0x04008d8cU,
    0x0400918dU, 0x04009470U, 0x0400987cU, 0x0400a873U, 0x0400b475U, 0x0400c477U, 0x0400d079U, 0x0400e07fU,
    0x0400ec81U, 0x0400fc83U, 0x04010885U, 0x0401186fU, 0x0401287bU, 0x00000000U, 0x00000000U, 0x00000000U,
    0x04003184U, 0x04003586U, 0x04004188U, 0x04004d8aU, 0x04005985U, 0x04005d87U, 0x04006989U, 0x0400758bU,
    0x00000000U, 0x04002da4U, 0x040031a2U, 0x04003da3U, 0x00000000U, 0x040029a5U, 0x04002da6U, 0x00000000U,
    0x00000000U, 0x00000000U, 0x00000000U, 0x00000000U,
};

unsigned int packed_table_words[19] = {
    67109266, 67110291, 67111316, 67112341, 67113366, 67114391, 67115416, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0,
    0,
};
struct TableDirectory *g_car_data_table_directory = 0;
struct TableDirectory *override_table_directory = 0;
static struct TableDirectory *g_combined_table_directory = 0;
int table_directory_mode = 0;
static struct TableDirectory *g_active_table_directory = 0;
static int g_packed_lookup_table_base = 0;
static int g_packed_table_file_set_index = 0;
static unsigned int part_entry_ops_kind13[2] = { 0x04001c4f, 0 };
static unsigned int part_entry_ops_kind27[2] = { 0x04002c74, 0 };
static unsigned int part_entry_ops_kind28[2] = { 0x04003075, 0 };
static unsigned int part_entry_ops_kind17[11] = {
    68167740, 68169790, 68171840, 68173890, 68175940, 68177990, 68180040, 68182090, 68184140,
    67142734, 0,
};
static unsigned int part_entry_ops_kind1[3] = { 0x04003050, 0x04003051, 0x00000000 };
static unsigned int part_entry_ops_kind5[3] = { 67127378, 67130451, 0 };
static unsigned int part_entry_ops_kind12[7] = { 67119188, 67120213, 67121238, 67122263, 67123288, 67124313, 0 };
static unsigned int packed_part_entry_ops_18[19] = {
    67120218, 67123291, 67130460, 67133533, 67140704, 67143777, 67144802, 67145827, 67151972,
    67155045, 67159142, 67162215, 67166312, 67169385, 67173482, 67176555, 67180652, 67184749,
    0,
};
static unsigned int packed_part_entry_ops_21[7] = { 67122286, 67132527, 67125360, 67135601, 67128434, 67138675, 0 };
static unsigned int packed_part_reference_ops_13[2] = { 0x04001c8f, 0 };
static unsigned int packed_part_reference_ops_27[2] = { 0x04002cb4, 0 };
static unsigned int packed_part_reference_ops_28[2] = { 0x040030b5, 0 };
static unsigned int packed_part_reference_ops_17[11] = {
    0x0410287c, 0x0410307e, 0x04103880, 0x04104082, 0x04104884, 0x04105086, 0x04105888, 0x0410608a,
    0x0410688c, 0x0400848e, 0x00000000,
};
static unsigned int packed_part_reference_ops_1[3] = { 0x04003090, 0x04003091, 0x00000000 };
static unsigned int packed_part_reference_ops_5[3] = { 67127442, 67130515, 0 };
static unsigned int packed_part_reference_ops_12[7] = { 67119252, 67120277, 67121302, 67122327, 67123352, 67124377, 0 };
static unsigned int packed_part_reference_ops_18[19] = {
    67120282, 67123355, 67130524, 67133597, 67140768, 67143841, 67144866, 67145891, 67152036,
    67155109, 67159206, 67162279, 67166376, 67169449, 67173546, 67176619, 67180716, 67184813,
    0,
};
static unsigned int packed_part_reference_ops_21[7] = { 67122350, 67132591, 67125424, 67135665, 67128498, 67138739, 0 };
static unsigned int packed_car_settings_input_ops[53] = {
    0x0470f07c, 0x0411308c, 0x0401388e, 0x04200000, 0x0410e078, 0x04014090, 0x04014491, 0x04014892,
    0x04014c93, 0x04015094, 0x04015495, 0x04015896, 0x04015c97, 0x04016098, 0x04016499, 0x0401689a,
    0x04016c9b, 0x0401709c, 0x0401749d, 0x0401789e, 0x04017c9f, 0x040180a0, 0x040184a1, 0x040188a2,
    0x04018ca3, 0x040190a4, 0x040194a5, 0x040198a6, 0x04019ca7, 0x0401a0a8, 0x0401a4a9, 0x0401a8aa,
    0x0401acab, 0x0401b0ac, 0x0401b4ad, 0x0401b8ae, 0x0401bcaf, 0x0401c0b0, 0x0401c4b1, 0x0401c8b2,
    0x0401ccb3, 0x0401d0b4, 0x0401d4b5, 0x0411d8b6, 0x0401e0b8, 0x0401e4b9, 0x0401e8ba, 0x0410e87a,
    0x0401ecbb, 0x0411f0bc, 0x0411f8be, 0x041200c0, 0x00000000,
};
static struct { short dest, source, table; } car_settings_row_lookup_map[25] = {
    { 4, 4, 0 }, { 8, 6, 1 }, { 12, 8, 2 }, { 16, 10, 3 }, { 20, 12, 6 },
    { 24, 14, 13 }, { 28, 16, 17 }, { 32, 18, 18 }, { 36, 20, 21 }, { 60, 26, 4 },
    { 64, 28, 5 }, { 68, 30, 7 }, { 72, 32, 8 }, { 76, 34, 9 }, { 80, 36, 10 },
    { 84, 38, 11 }, { 88, 40, 12 }, { 92, 42, 14 }, { 96, 44, 15 }, { 100, 46, 16 },
    { 104, 48, 20 }, { 108, 50, 19 }, { 112, 52, 27 }, { 116, 54, 28 }, { -1, -1, -1 },
};
static unsigned int packed_car_row_index_ops[28] = {
    68161540, 68163590, 68165640, 68167690, 68173836, 68188174, 68198416, 68200466, 68196372,
    68206614, 68208664, 68169754, 68171804, 68175902, 68177952, 68180002, 68182052, 68184102,
    68186152, 68190250, 68192300, 68194350, 68204592, 68202546, 68210740, 68212790, 68214840,
    0,
};
static unsigned int packed_car_settings_override_ops[32] = {
    68216908, 67170382, 67171438, 67172464, 67173490, 67174511, 67175537, 67176563, 67177554,
    67178579, 67179610, 67180635, 67181662, 67182687, 67183708, 67184733, 67185760, 67186785,
    67187812, 67188837, 67189862, 67190887, 67191912, 67192937, 67193962, 67194987, 67196012,
    67197037, 67198068, 67199093, 68251706, 0,
};
struct CarSpecTableMapping car_settings_filter_mappings[25] = {
    { 0x0000, 0x0004, &packed_table_filters[0] },
    { 0x0001, 0x0008, &packed_table_filters[4] },
    { 0x0002, 0x000c, &packed_table_filters[6] },
    { 0x0003, 0x0010, &packed_table_filters[11] },
    { 0x0006, 0x0014, &packed_table_filters[34] },
    { 0x000d, 0x0018, &packed_table_filters[63] },
    { 0x0011, 0x001c, &packed_table_filters[87] },
    { 0x0012, 0x0020, &packed_table_filters[93] },
    { 0x0015, 0x0024, &packed_table_filters[120] },
    { 0x001b, 0x0070, &packed_table_filters[133] },
    { 0x001c, 0x0074, &packed_table_filters[129] },
    { 0x0004, 0x003c, &packed_table_filters[22] },
    { 0x0005, 0x0040, &packed_table_filters[25] },
    { 0x0007, 0x0044, &packed_table_filters[43] },
    { 0x0008, 0x0048, &packed_table_filters[44] },
    { 0x0009, 0x004c, &packed_table_filters[47] },
    { 0x000a, 0x0050, &packed_table_filters[48] },
    { 0x000b, 0x0054, &packed_table_filters[49] },
    { 0x000c, 0x0058, &packed_table_filters[52] },
    { 0x000e, 0x005c, &packed_table_filters[73] },
    { 0x000f, 0x0060, &packed_table_filters[77] },
    { 0x0010, 0x0064, &packed_table_filters[83] },
    { 0x0014, 0x0068, &packed_table_filters[119] },
    { 0x0013, 0x006c, &packed_table_filters[118] },
    { 0x0000, 0x0000, 0 },
};

struct PackedPartSettingsDest {
    unsigned char pad_00[94];
    unsigned char balance_front;
    unsigned char balance_rear;
    unsigned char pad_60[62];
    unsigned char reference_balance_front;
    unsigned char reference_balance_rear;
};

/* Apply entry settings for part tables 1, 5, 12, 13, 17, 18, 21, 27 and 28. Table 18 resets both balance values to 128; other table IDs are ignored. */
void PackedTable_ProcessPartEntry(int kind, int source, struct PackedPartSettingsDest *dest)
{
    unsigned int *table;
    switch (kind) {
    case PACKED_PART_KIND_LICENSE:
        table = part_entry_ops_kind13;
        break;
    case PACKED_PART_KIND_ENGINE:
        table = part_entry_ops_kind27;
        break;
    case PACKED_PART_KIND_BRAKE:
        table = part_entry_ops_kind28;
        break;
    case PACKED_PART_KIND_SUSPENSION:
        table = part_entry_ops_kind17;
        break;
    case PACKED_PART_KIND_TIRE:
        table = part_entry_ops_kind5;
        break;
    case PACKED_PART_KIND_BODY:
        table = part_entry_ops_kind12;
        break;
    case PACKED_PART_KIND_BALANCE:
        table = packed_part_entry_ops_18;
        dest->balance_front = 128;
        dest->balance_rear = 128;
        break;
    case PACKED_PART_KIND_GEARBOX:
        table = part_entry_ops_kind1;
        break;
    case PACKED_PART_KIND_AERO:
        table = packed_part_entry_ops_21;
        break;
    default:
        return;
    }
    applyPackedTableOperations(table, source, (int)dest);
}


/* Apply reference settings for part tables 1, 5, 12, 13, 17, 18, 21, 27 and 28. Table 18 resets the reference balance pair to 128. */
void PackedTable_ProcessPartReference(int kind, int source, struct PackedPartSettingsDest *dest)
{
    unsigned int *table;
    switch (kind) {
    case PACKED_PART_KIND_LICENSE:
        table = packed_part_reference_ops_13;
        break;
    case PACKED_PART_KIND_ENGINE:
        table = packed_part_reference_ops_27;
        break;
    case PACKED_PART_KIND_BRAKE:
        table = packed_part_reference_ops_28;
        break;
    case PACKED_PART_KIND_SUSPENSION:
        table = packed_part_reference_ops_17;
        break;
    case PACKED_PART_KIND_TIRE:
        table = packed_part_reference_ops_5;
        break;
    case PACKED_PART_KIND_BODY:
        table = packed_part_reference_ops_12;
        break;
    case PACKED_PART_KIND_BALANCE:
        table = packed_part_reference_ops_18;
        dest->reference_balance_front = 128;
        dest->reference_balance_rear = 128;
        break;
    case PACKED_PART_KIND_GEARBOX:
        table = packed_part_reference_ops_1;
        break;
    case PACKED_PART_KIND_AERO:
        table = packed_part_reference_ops_21;
        break;
    default:
        return;
    }
    applyPackedTableOperations(table, source, (int)dest);
}

/* Copy packed settings fields into the expanded input without resolving part row references. */
void PackedTable_CopyCarSettingsInputFields(int dest, int source)
{
    applyPackedTableOperations(packed_car_settings_input_ops, source, dest);
}

static void init_expanded_car_record(unsigned int);

/* Expand packed car settings into row pointers, resolving the tire rows in tables 22 and 23 via tables 24 to 26. */
void PackedTable_BuildCarSettingsInput(unsigned short **dest, unsigned short *source)
{
    int i;
    unsigned short *row;

    init_expanded_car_record((unsigned int)dest);
    applyPackedTableOperations(packed_car_settings_input_ops, (int)source, (int)dest);
    for (i = 0; car_settings_row_lookup_map[i].dest != -1; i++) {
        int table = car_settings_row_lookup_map[i].table;
        char *field = (char *)source + car_settings_row_lookup_map[i].source;
        int key = *(unsigned short *)field;
        field = (char *)dest + car_settings_row_lookup_map[i].dest;
        *(unsigned char **)field = table_lookup_row(table, key);
    }
    row = table_lookup_row(CAR_TABLE_FRONT_TIRE, source[11]);
    dest[10] = table_lookup_row(CAR_TABLE_TIRE_PARAMS, row[5]);
    dest[11] = table_lookup_row(CAR_TABLE_TIRE_CURVE, row[6]);
    dest[12] = table_lookup_row(CAR_TABLE_TIRE_PAIR, row[7]);
    row = table_lookup_row(CAR_TABLE_REAR_TIRE, source[12]);
    dest[13] = table_lookup_row(CAR_TABLE_TIRE_PARAMS, row[3]);
    dest[14] = table_lookup_row(CAR_TABLE_TIRE_CURVE, row[4]);
}

static unsigned int find_car_table_row_by_key_and_index(unsigned int, unsigned char, int, unsigned int);

/* Find the car's table 5 variant using the low byte of the variant index. Return all bits set on failure and clear the optional price output. */
unsigned int find_car_table5_row_by_variant(unsigned int carKey, unsigned int variantIndex, unsigned int priceOutAddress)
{
    unsigned int rowIndex;
    unsigned int rowAddress;
    unsigned int partPrice;

    rowIndex = find_car_table_row_by_key_and_index(5, (unsigned char)(variantIndex & 255), 14, carKey);
    if (priceOutAddress != 0) {
        if (rowIndex == 0xffffffff) {
            *(unsigned int *)priceOutAddress = 0;
        } else {
            rowAddress = table_lookup_row(CAR_TABLE_RACING_MOD, rowIndex);
            partPrice = ((RacingModPart *)rowAddress)->price;
            *(unsigned int *)priceOutAddress = partPrice;
        }
    }
    return rowIndex;
}

struct InputSample;
unsigned int encode_five_character_code(const char *code);

/* Maps a part-category ID to its packed table index and entry width, looks up
 * the matching car-key row, and optionally returns the part price word. */
int find_car_part_row_by_kind(int kind, int name, unsigned int *out)
{
    int table;
    int index;
    int width;
    int row;

    table = -1;
    width = -1;
    index = 1;
    switch (kind) {
    case 1:
        table = 0;
        width = 8;
        break;
    case 2:
        table = 1;
        width = 8;
        break;
    case 32:
        table = 7;
        width = 8;
        break;
    case 9:
        table = 8;
        width = 8;
        break;
    case 6:
        table = 10;
        width = 8;
        break;
    case 33:
        table = 16;
        width = 8;
        break;
    case 0:
        table = 27;
        width = 8;
        break;
    case 38:
        table = 28;
        width = 8;
        break;
    case 34:
        table = 5;
        index = 1;
        width = 14;
        break;
    case 35:
    case 36:
    case 37:
        table = 18;
        index = kind - 34;
        width = 8;
        break;
    case 18:
    case 19:
    case 20:
        table = 4;
        index = kind - 17;
        width = 11;
        break;
    case 13:
    case 14:
    case 15:
        table = 17;
        index = kind - 12;
        width = 8;
        break;
    case 29:
    case 30:
    case 31:
        table = 11;
        index = kind - 28;
        width = 8;
        break;
    case 46:
    case 47:
    case 48:
    case 49:
        table = 12;
        index = kind - 45;
        width = 8;
        break;
    case 7:
    case 8:
        table = 9;
        index = kind - 6;
        width = 8;
        break;
    case 26:
    case 27:
    case 28:
        table = 20;
        index = kind - 25;
        width = 8;
        break;
    case 3:
    case 4:
    case 5:
        table = 15;
        index = kind - 2;
        width = 8;
        break;
    case 16:
    case 17:
        table = 19;
        index = kind - 15;
        width = 8;
        break;
    case 21:
    case 22:
    case 23:
    case 24:
    case 25:
        table = 21;
        index = kind - 20;
        width = 8;
        break;
    case 39:
    case 40:
    case 41:
    case 42:
    case 43:
    case 44:
    case 45:
        table = 22;
        index = kind - 38;
        width = 8;
        break;
    case 10:
    case 11:
    case 12:
        table = 14;
        index = kind - 9;
        width = 8;
        break;
    }
    row = find_car_table_row_by_key_and_index(table, (unsigned char)index, width, name);
    if (row == -1) {
        row = find_car_table_row_by_key_and_index(table, (unsigned char)index, width, encode_five_character_code((struct InputSample *)"00000"));
    }
    if (out != 0) {
        if (row == -1) {
            *out = 0;
        } else {
            *out = ((unsigned int *)table_lookup_row(table, row))[1];
        }
    }
    return row;
}

static unsigned int find_first_car_table_row_by_key(unsigned int table, unsigned int key);

static unsigned int find_car_table_row_by_key_and_index(unsigned int table, unsigned char index, int offset, unsigned int key)
{
    struct TableDirectory *directory = (struct TableDirectory *)g_car_data_table_directory;
    unsigned int row = find_first_car_table_row_by_key(table, key);
    int flag = 4;
    unsigned char *entry;

    if (row == -1) return row;
    for (;;) {
        entry = table_directory_get_entry(directory, table, row);
        if (*(unsigned int *)entry != key) break;
        if (entry[offset] == index && entry[flag]) return row;
        row++;
    }
    return -1;
}

/* Find a matching car key and rewind to the first row in its contiguous run. */
static unsigned int find_first_car_table_row_by_key(unsigned int table, unsigned int key)
{
    struct TableDirectory *directory = (struct TableDirectory *)g_car_data_table_directory;
    int row = table_directory_find_index_by_key(directory, table, key);
    if (row == -1) return -1;
    while (row > 0) {
        if (key != *(unsigned int *)table_directory_get_entry(directory, table, row - 1)) break;
        --row;
    }
    return row;
}

/* Resolve the low 26 bits as a one-based event row in override table 1 or combined table 31. */
unsigned int resolve_packed_event_row(unsigned int packedEventReference)
{
    unsigned int row = packedEventReference & 0x3ffffff;
    struct TableDirectory *directory = 0;
    switch ((unsigned int)table_directory_mode) {
    case PACKED_DIRECTORY_MODE_CAR_DATA:
        return (unsigned int)table_directory_get_entry(override_table_directory, 1, row - 1);
    case PACKED_DIRECTORY_MODE_COMBINED:
    case PACKED_DIRECTORY_MODE_MODE3:
        directory = g_combined_table_directory;
        break;
    }
    return (unsigned int)table_directory_get_entry(directory, 31, row - 1);
}

struct StrideTable;

/* Initialize from the matching car entry, falling back to row zero and returning zero if the key is absent. */
unsigned int initialize_car_record_from_id(unsigned int key, CarRecord *dest)
{
    struct StrideTable *table = 0;
    char *directory;
    unsigned int found = 1;
    unsigned int *entry;

    switch ((unsigned int)table_directory_mode) {
    case PACKED_DIRECTORY_MODE_CAR_DATA:
        directory = (char *)g_car_data_table_directory;
        table = (struct StrideTable *)(directory + 248);
        break;
    case PACKED_DIRECTORY_MODE_COMBINED:
    case PACKED_DIRECTORY_MODE_MODE3:
        directory = g_combined_table_directory;
        table = (struct StrideTable *)(directory + 264);
        break;
    }
    entry = stride_table_find_entry_by_key(table, key);
    if (!entry) {
        entry = (unsigned int *)stride_table_get_entry(table, 0);
        found = 0;
    }
    table_entry_to_paint((int)entry, (unsigned int)dest);
    return found;
}


/* Clear the 132-byte packed car record and initialize its color selection to 255. */
static void init_packed_car_record(CarRecord *dest)
{
    memset(dest, 0, 132);
    dest->derived.color = 255;
}


/* Clear the 196-byte expanded car record and initialize its color selection to 255. */
static void init_expanded_car_record(unsigned int recordAddress)
{
    memset(recordAddress, 0, 196);
    ((unsigned char *)recordAddress)[185] = 255;
}


struct PackedTableFileSetRow { unsigned short field[4]; };

/* Read the selected text file into the supplied buffer, retain its base for text lookups and return its first word. */
unsigned int load_packed_text_table(unsigned int textTableBuffer)
{
#if !GT2_HAS_LOCALIZED_CAR_TABLES
    struct PackedTableFileSetRow *rows = (struct PackedTableFileSetRow *)packed_table_file_indices;
    volume_inflate_file(rows[g_packed_table_file_set_index].field[3], (unsigned char *)textTableBuffer);
#else
    int index = g_race_block_base[0];
    g_packed_table_file_set_index = index;
    volume_inflate_file(packed_table_file_indices[index][3], (unsigned char *)textTableBuffer);
#endif
    g_packed_lookup_table_base = textTableBuffer;
    return *(unsigned int *)textTableBuffer;
}

static unsigned int relocate_table_record_pair(unsigned int table, int i, unsigned int stride);

/* Relocate each primary and optional companion record using the supplied row strides. Return the payload total plus eight bytes per pair. */
static unsigned int relocate_table_directory(unsigned int table, unsigned int *entries)
{
    int i = 0;
    int count = ((unsigned short *)table)[3] >> 1;
    unsigned int total = 0;

    for (; i < count; i++)
        total += relocate_table_record_pair(table, i, entries[i]);
    total += count * 8;
    return total;
}

/* Convert a primary record's byte size to stride and count, relocate both offsets when present, and return their combined payload size. */
static unsigned int relocate_table_record_pair(unsigned int table, int i, unsigned int stride)
{
    int index = i;
    PackedDirectoryImage *entry = (PackedDirectoryImage *)(index * 8 + table);
    unsigned int size = entry->record[0].data.size;
    unsigned int count, extra;
    unsigned int *offset;
    count = size / stride;
    index += ((unsigned short *)table)[3] >> 1;
    entry->record[0].data.info.stride = stride;
    entry->record[0].offset += table;
    entry->record[0].data.info.count = count;
    offset = (unsigned int *)((unsigned char *)table + (index * 8 + 8));
    extra = 0;
    if (*offset) {
        *offset += table;
        extra = ((PackedDirectoryImage *)(index * 8 + table))->record[0].data.size;
    }
    return size + extra;
}

/* Skip the two-byte header and the requested number of byte-length entries, then return the next payload. */
signed char *skip_packed_entries(signed char *p, int count)
{
    int i;

    p += 2;
    for (i = 0; i < count; i++) {
        p += p[0] + 2;
    }
    return p + 1;
}

static unsigned int get_packed_text_entry_at_index(unsigned int base, int index);

/* Return the indexed text payload from the most recently loaded packed text table. */
unsigned int get_loaded_packed_text_entry(unsigned int textIndex)
{
    unsigned int textTableBase;
    unsigned int textEntryAddress;

    textTableBase = *(unsigned int *)&g_packed_lookup_table_base;
    textEntryAddress = get_packed_text_entry_at_index(textTableBase, textIndex);
    return textEntryAddress;
}

/* Walk the length-prefixed 16-bit text entries after the five-word header and return the indexed payload. */
static unsigned int get_packed_text_entry_at_index(unsigned int base, int index)
{
    int i;
    short *p = (short *)base + 5;
    for (i = 0; i < index; i++)
        p += *p + 2;
    return (unsigned int)(p + 1);
}

/* Search the counted packed name list and return the zero-based matching index, or -1 if absent. */
int packed_table_lookup_key_by_name(unsigned short *table, const char *name)
{
    unsigned char *p = (unsigned char *)(table + 1);
    unsigned short count = *table;
    int i;
    for (i = 0; i < count; i++) {
        if (!crt_strcmp(name, p + 1))
            return i;
        p += *p + 2;
    }
    return -1;
}

static int last_loaded_directory_header_word2;

/* Read and relocate the separate event directory without replacing the active car lookup directory. */
unsigned int load_gtmenu_event_directory(unsigned int directoryBuffer)
{
#if !GT2_HAS_LOCALIZED_CAR_TABLES
    volume_inflate_file(47, (unsigned char *)directoryBuffer);
#else
    int index = g_race_block_base[0];
    g_packed_table_file_set_index = index;
    volume_inflate_file(packed_table_file_indices[index][4], (unsigned char *)directoryBuffer);
#endif
    override_table_directory = (struct TableDirectory *)directoryBuffer;
    relocate_table_directory(directoryBuffer, gtmenu_event_table_strides);
    last_loaded_directory_header_word2 = ((unsigned short *)directoryBuffer)[2];
    return directoryBuffer;
}

/* Read and relocate the standalone car directory and select it for mode 2 row lookups. */
unsigned int load_car_data_table_directory(unsigned int directoryBuffer)
{
#if !GT2_HAS_LOCALIZED_CAR_TABLES
    struct PackedTableFileSetRow *rows = (struct PackedTableFileSetRow *)packed_table_file_indices;
    table_directory_mode = PACKED_DIRECTORY_MODE_CAR_DATA;
    volume_inflate_file(rows[g_packed_table_file_set_index].field[0], (unsigned char *)directoryBuffer);
#else
    int index;
    table_directory_mode = PACKED_DIRECTORY_MODE_CAR_DATA;
    index = g_race_block_base[0];
    g_packed_table_file_set_index = index;
    volume_inflate_file(packed_table_file_indices[index][0], (unsigned char *)directoryBuffer);
#endif
    g_car_data_table_directory = (struct TableDirectory *)directoryBuffer;
    g_active_table_directory = (struct TableDirectory *)directoryBuffer;
    relocate_table_directory(directoryBuffer, car_data_table_strides);
    last_loaded_directory_header_word2 = ((unsigned short *)directoryBuffer)[2];
    return directoryBuffer;
}

/* Read and relocate the mode 1 combined directory and select it for row lookups. */
struct PackedTableDirectory *load_mode1_combined_table_directory(void *directoryBuffer, int size)
{
#if !GT2_HAS_LOCALIZED_CAR_TABLES
    struct PackedTableFileSetRow *rows = (struct PackedTableFileSetRow *)packed_table_file_indices;
    table_directory_mode = PACKED_DIRECTORY_MODE_COMBINED;
    volume_inflate_file(rows[g_packed_table_file_set_index].field[1], directoryBuffer);
#else
    int index;
    table_directory_mode = PACKED_DIRECTORY_MODE_COMBINED;
    index = g_race_block_base[0];
    g_packed_table_file_set_index = index;
    volume_inflate_file(packed_table_file_indices[index][1], directoryBuffer);
#endif
    g_combined_table_directory = (struct TableDirectory *)directoryBuffer;
    g_active_table_directory = (struct TableDirectory *)directoryBuffer;
    relocate_table_directory((unsigned int)directoryBuffer, mode1_table_strides);
    return (struct PackedTableDirectory *)directoryBuffer;
}

/* Read and relocate the mode 3 combined directory and select it for row lookups. */
unsigned int load_mode3_combined_table_directory(unsigned int directoryBuffer)
{
#if !GT2_HAS_LOCALIZED_CAR_TABLES
    struct PackedTableFileSetRow *rows = (struct PackedTableFileSetRow *)packed_table_file_indices;
    table_directory_mode = PACKED_DIRECTORY_MODE_MODE3;
    volume_inflate_file(rows[g_packed_table_file_set_index].field[2], (unsigned char *)directoryBuffer);
#else
    int index;
    table_directory_mode = PACKED_DIRECTORY_MODE_MODE3;
    index = g_race_block_base[0];
    g_packed_table_file_set_index = index;
    volume_inflate_file(packed_table_file_indices[index][2], (unsigned char *)directoryBuffer);
#endif
    g_combined_table_directory = (struct TableDirectory *)directoryBuffer;
    g_active_table_directory = (struct TableDirectory *)directoryBuffer;
    relocate_table_directory(directoryBuffer, mode3_table_strides);
    return directoryBuffer;
}

int get_car_data_table_directory(void)
{
    return (int)g_car_data_table_directory;
}

struct PackedTableDirectory *get_combined_table_directory(void)
{
    return (struct PackedTableDirectory *)g_combined_table_directory;
}


/* Resolve a table and row index through the currently active directory. */
unsigned char *table_lookup_row(int table, int row)
{
    return (unsigned char *)table_directory_get_entry(g_active_table_directory, table, row);
}

static void init_packed_car_record(CarRecord *);
void build_packed_car_record(unsigned char *, CarRecord *);

void build_packed_car_record_with_overrides(unsigned char *source, CarRecord *dest)
{
    init_packed_car_record(dest);
    build_packed_car_record(source, dest);
    applyPackedTableOperations(packed_car_settings_override_ops, (int)source, (int)dest);
    dest->derived.status_flags |= 1;
}

struct PackedCarRecord {
    int paint;
    unsigned short rows[27];
    unsigned char body_fields[36];
    unsigned char balance[2];
    unsigned char tuning_tail[25];
    unsigned char color;
    unsigned char flags;
};
enum { CAR_TABLE_PAINT_VARIANT = 29 };
struct PackedPaintRow {
    int value;
    unsigned char reserved[3];
    unsigned char variant;
};

void build_packed_car_record(unsigned char *source, CarRecord *paint)
{
    struct PackedPaintRow *row;

    init_packed_car_record(paint);
    if (table_directory_mode == PACKED_DIRECTORY_MODE_CAR_DATA) {
        ((struct PackedCarRecord *)paint)->flags |= 0x40;
        ((struct PackedCarRecord *)paint)->color = ((unsigned char *)source)[58];
    }
    applyPackedTableOperations(packed_car_row_index_ops, (int)source, (int)paint);
    applyPackedTableOperations(part_entry_ops_kind17, (int)table_lookup_row(CAR_TABLE_TRANSMISSION, ((struct PackedCarRecord *)paint)->rows[6]), (int)paint);
    applyPackedTableOperations(part_entry_ops_kind5, (int)table_lookup_row(CAR_TABLE_RACING_MOD, ((struct PackedCarRecord *)paint)->rows[12]), (int)paint);
    applyPackedTableOperations(part_entry_ops_kind12, (int)table_lookup_row(CAR_TABLE_TURBO, ((struct PackedCarRecord *)paint)->rows[18]), (int)paint);
    applyPackedTableOperations(packed_part_entry_ops_18, (int)table_lookup_row(CAR_TABLE_SUSPENSION, ((struct PackedCarRecord *)paint)->rows[7]), (int)paint);
    ((struct PackedCarRecord *)paint)->balance[0] = 128;
    ((struct PackedCarRecord *)paint)->balance[1] = 128;
    applyPackedTableOperations(part_entry_ops_kind1, (int)table_lookup_row(CAR_TABLE_BRAKE_CONTROLLER, ((struct PackedCarRecord *)paint)->rows[1]), (int)paint);
    applyPackedTableOperations(packed_part_entry_ops_21, (int)table_lookup_row(CAR_TABLE_LSD, ((struct PackedCarRecord *)paint)->rows[8]), (int)paint);
    applyPackedTableOperations(part_entry_ops_kind13, (int)table_lookup_row(CAR_TABLE_DRIVETRAIN, ((struct PackedCarRecord *)paint)->rows[5]), (int)paint);
    applyPackedTableOperations(part_entry_ops_kind27, (int)table_lookup_row(CAR_TABLE_ASC, ((struct PackedCarRecord *)paint)->rows[24]), (int)paint);
    applyPackedTableOperations(part_entry_ops_kind28, (int)table_lookup_row(CAR_TABLE_TCS, ((struct PackedCarRecord *)paint)->rows[25]), (int)paint);
    row = table_lookup_row(CAR_TABLE_PAINT_VARIANT, ((struct PackedCarRecord *)paint)->rows[26]);
    *(int *)paint = row->value | ((row->variant & 31) << 8);
}
