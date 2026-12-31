#include <memory.h>

#include "car/packed_table.h"
#include "car/stride_table.h"
#include "car/table_hook.h"
#include "car/table_mapping.h"

enum {
    TABLE_HOOK_TYPE_DRIVESHAFT = 16,
    TABLE_HOOK_TYPE_FLYWHEEL = 14,
    TABLE_HOOK_TYPE_NA_TUNING = 11,
    TABLE_HOOK_TYPE_ENGINE_BALANCE = 8,
    TABLE_HOOK_TYPE_TURBO = 12,
    TABLE_HOOK_TYPE_PORT_POLISH = 7,
    TABLE_HOOK_TYPE_DISPLACEMENT = 9,
    TABLE_HOOK_TYPE_COMPUTER = 10,
    TABLE_HOOK_TYPE_INTERCOOLER = 19,
    TABLE_HOOK_TYPE_MUFFLER = 20,
    PACKED_FIELD_SINGLE_BYTE = 0,
    PACKED_FIELD_SINGLE_SHORT = 1,
    PACKED_FIELD_SINGLE_WORD = 2,
    PACKED_FIELD_BYTE_QUAD = 3,
    PACKED_FIELD_BYTE_HEX = 4,
    PACKED_FIELD_BYTE_OCTET = 5,
    PACKED_FIELD_BYTE_HEXAD = 6,
    PACKED_FIELD_SHORT_OCTET = 7,
    PACKED_FIELD_SHORT_HEX = 8,
    PACKED_OP_SCALE_100 = 0,
    PACKED_OP_SCALE_1000 = 1,
    PACKED_OP_ADD_ARRAY = 2,
    PACKED_OP_ADD_SCALAR = 3,
    PACKED_OP_COPY = 4,
    PACKED_ELEMENT_WIDTH_BYTE = 1,
    PACKED_ELEMENT_WIDTH_SHORT = 2,
    PACKED_ELEMENT_WIDTH_WORD = 4
};

/* Copy the derived value, first setting and status flags without touching the rest of the database record. */
void copyCarValuesToDatabaseRecord(CarDatabaseRecord *record, const CarPartRows *rows)
{
    record->derived.selected_value = rows->derived.selected_value;
    record->derived.first_setting = rows->derived.first_setting;
    record->derived.status_flags = rows->derived.status_flags;
}

/* Expand the packed database record, build its 448-byte CarSettingsSpec and write derived values back. */
int buildCarSettingsFromRecord(CarDatabaseRecord *record, CarSettingsSpec *spec)
{
    CarPartRows rows;
    int result;

    PackedTable_BuildCarSettingsInput((unsigned short **)&rows, (unsigned short *)record);
    result = buildCarSettingsTable(&rows, spec);
    record->derived.selected_value = rows.derived.selected_value;
    record->derived.first_setting = rows.derived.first_setting;
    record->derived.status_flags = rows.derived.status_flags;
    return result;
}

static void addPackedTableScalar(int width, const char *src, char *dst);
static void addScalarToPackedTableArray(int width, int count, const char *src, char *dst);
static void scalePackedTableElements(int, int, int, const char *, char *);


struct GroupedSettingsInput;
struct GroupedSettingsOutput;
struct PairedSettingsInput;
struct PairedSettingsOutput;
static void applyGroupedTableSettings(struct GroupedSettingsInput *, struct GroupedSettingsOutput *);
static unsigned int applyCarPartByteMap(CarPartRows *, CarSettingsSpec *);
static void copyCarSettingPair(const CarPartRows *, CarSettingsSpec *);
static void copyTableWordSettings(unsigned int, unsigned int);
static void interpolatePairedTableSettings(struct PairedSettingsInput *, struct PairedSettingsOutput *);

struct FlywheelInertiaRow {
    unsigned char header_fields[8];
    unsigned short factor;
};

struct WeightReductionSelectRow {
    unsigned char header_fields[10];
    unsigned short selected_value;
};

struct CarSpecGearWordsView {
    unsigned char head_bytes[24];
    unsigned short gear_ratios[8];
    unsigned short final_drive;
};

struct CarRowPtrSlot {
    unsigned char *row;
};

/* Apply the part mappings and selector ranges, accumulate the bonus scale and install the fixed settings defaults. Types 14 and 16 apply extra scaling; type 11 adds before sharing type 8's bonus. */
int buildCarSettingsTable(CarPartRows *in, CarSettingsSpec *out)
{
    struct CarSpecTableMapping *entry = car_settings_filter_mappings;
    int scale = 1000;
    unsigned char *base = (unsigned char *)in;
    unsigned char *row;

    memset(out, 0, sizeof(*out));
    for (; ; entry++) {
        int bonus;

        if (!entry->filter_operations)
            break;
        row = ((struct CarRowPtrSlot *)(base + entry->source_offset))->row;

        applyPackedTableOperations(entry->filter_operations, (int)row, (int)out);
        bonus = 0;
        switch (entry->table_type) {
        case TABLE_HOOK_TYPE_DRIVESHAFT:
            applyPackedTableOperations(gTableType16ScaleMap, (int)in->tables[24], (int)out);
            break;
        case TABLE_HOOK_TYPE_FLYWHEEL:
            applyPackedTableOperations(gTableType14ScaleMap, (int)in->tables[22], (int)out);
            break;
        case TABLE_HOOK_TYPE_NA_TUNING:
            applyPackedTableOperations(gTableType11AddMap, (int)in->tables[20], (int)out);
        case TABLE_HOOK_TYPE_ENGINE_BALANCE:
            bonus = row[11];
            break;
        case TABLE_HOOK_TYPE_TURBO:
            bonus = row[18];
            break;
        case TABLE_HOOK_TYPE_PORT_POLISH:
        case TABLE_HOOK_TYPE_DISPLACEMENT:
        case TABLE_HOOK_TYPE_COMPUTER:
        case TABLE_HOOK_TYPE_INTERCOOLER:
        case TABLE_HOOK_TYPE_MUFFLER:
            bonus = row[9];
            break;
        }
        if (bonus == 255)
            bonus = 519;
        else
            bonus += 100;
        scale = scale * bonus / 100;
    }
    {
        int value = out->yaw_inertia;
        int factor = ((struct FlywheelInertiaRow *)in->tables[14])->factor;
        out->yaw_inertia = value * factor / 1000;
        value = out->mass_kg;
        factor = in->tables[15][12];
        out->mass_kg = value * factor / 100;
    }
    row = in->tables[9];
    applyPackedTableOperations(gTableRow10CopyMap, (int)row, (int)out);
    row = in->tables[10];
    applyPackedTableOperations(gTableRow11BlockCopyMap, (int)row, (int)out);
    row = in->tables[11];
    applyPackedTableOperations(packed_table_words, (int)row, (int)out);
    row = in->tables[12];
    applyPackedTableOperations(gTableRow13CopyMap, (int)row, (int)out);
    row = in->tables[13];
    applyPackedTableOperations(gTableRow14BlockCopyMap, (int)row, (int)out);
    applyGroupedTableSettings((void *)in, (void *)out);
    applyCarPartByteMap(in, out);
    copyCarSettingPair(in, out);
    copyTableWordSettings((unsigned int)in, (unsigned int)out);
    interpolatePairedTableSettings((void *)in, (void *)out);
    carSettingsTableNoOpHook(in, out);
    table_hook_apply_mapping((int)in, (int)out);
    write_car_spec_tcs_scale(in, (unsigned int)out);
    write_car_spec_asc_threshold(in, (unsigned char *)out);
    if (in->derived.status_flags & 1)
        out->scaled_override_setting = in->override_setting;
    in->derived.selected_value = ((struct WeightReductionSelectRow *)in->tables[4])->selected_value;
    in->derived.first_setting = in->tables[25][8];
    if (in->tables[21][9]) {
        in->derived.status_flags |= 2;
        in->derived.first_setting += 4;
    }
    out->performance_scale = scale;
    out->scaled_override_setting *= 10;
    if (in->derived.status_flags & 128)
        out->auto_gearing_enabled = 0;
    out->tire_grip[2].axis[0] = 0;
    out->tire_grip[2].axis[1] = 130;
    out->tire_grip[2].axis[2] = 164;
    out->tire_grip[2].axis[3] = 255;
    out->tire_grip[2].grip[0] = 200;
    out->tire_grip[2].grip[1] = 172;
    out->tire_grip[2].grip[2] = 166;
    out->tire_grip[2].grip[3] = 148;
    out->tire_grip[3].axis[0] = 0;
    out->tire_grip[3].axis[1] = 130;
    out->tire_grip[3].axis[2] = 164;
    out->tire_grip[3].axis[3] = 255;
    out->tire_grip[3].grip[0] = 200;
    out->tire_grip[3].grip[1] = 172;
    out->tire_grip[3].grip[2] = 166;
    out->tire_grip[3].grip[3] = 148;
    out->suspension[1][1] = out->suspension[0][1] = 40;
    out->suspension[0][2] = 30;
    out->suspension[0][4] = 70;
    out->suspension[0][6] = 30;
    out->suspension[0][8] = 70;
    out->suspension[1][2] = 30;
    out->suspension[1][4] = 70;
    out->suspension[1][6] = 30;
    out->suspension[1][8] = 70;
    out->steering_point_count = 6;
    out->axle_grip[0].count = 8;
    out->axle_grip[1].count = 8;
    out->slip_grip[0].count = 6;
    out->slip_grip[1].count = 6;
    out->slip_grip[2].count = 6;
    out->slip_grip[3].count = 6;
    out->tire_grip[0].count = 4;
    out->tire_grip[1].count = 4;
    out->tire_grip[2].count = 4;
    out->tire_grip[3].count = 4;
    out->steering_rate_tens = 9;
    return 1;
}

/* Interpret zero-terminated mapping words. Bits 2023 select scalar or array dimensions; opcodes 04 select percent scaling, per-mille scaling, broadcast addition, scalar addition and copying. */
int applyPackedTableOperations(const unsigned int *entry, int source, int dest)
{
    int width = 0;
    int count = 0;

    while (*(unsigned int *)entry) {
        unsigned int word = *(unsigned int *)entry;
        const char *src = (const char *)source + ((word >> 10) & 0x3ff);
        char *dst = (char *)dest + (word & 0x3ff);

        switch ((word >> 20) & 15) {
        case PACKED_FIELD_SINGLE_BYTE: width = 1; count = 1; break;
        case PACKED_FIELD_SINGLE_SHORT: width = 2; count = 1; break;
        case PACKED_FIELD_SINGLE_WORD: width = 4; count = 1; break;
        case PACKED_FIELD_BYTE_QUAD: width = 1; count = 4; break;
        case PACKED_FIELD_BYTE_HEX: width = 1; count = 6; break;
        case PACKED_FIELD_BYTE_OCTET: width = 1; count = 8; break;
        case PACKED_FIELD_BYTE_HEXAD: width = 1; count = 16; break;
        case PACKED_FIELD_SHORT_OCTET: width = 2; count = 8; break;
        case PACKED_FIELD_SHORT_HEX: width = 2; count = 16; break;
        }
        switch (word >> 24) {
        case PACKED_OP_COPY:
            bcopy(src, dst, width * count);
            break;
        case PACKED_OP_SCALE_100:
            scalePackedTableElements(100, width, count, src, dst);
            break;
        case PACKED_OP_SCALE_1000:
            scalePackedTableElements(1000, width, count, src, dst);
            break;
        case PACKED_OP_ADD_ARRAY:
            addScalarToPackedTableArray(width, count, src, dst);
            break;
        case PACKED_OP_ADD_SCALAR:
            addPackedTableScalar(width, src, dst);
            break;
        }
        entry = (unsigned int *)entry + 1;
    }
    return *(unsigned int *)entry;
}

/* Add one unsigned source element to the destination at the selected byte width. */
static void addPackedTableScalar(int width, const char *src, char *dst)
{
    switch (width) {
    case PACKED_ELEMENT_WIDTH_BYTE:
        *(unsigned char *)dst += *(const unsigned char *)src;
        break;
    case PACKED_ELEMENT_WIDTH_SHORT:
        *(unsigned short *)dst += *(const unsigned short *)src;
        break;
    case PACKED_ELEMENT_WIDTH_WORD:
        *(unsigned int *)dst += *(const unsigned int *)src;
        break;
    }
}

/* Add the same source scalar to each consecutive destination element. */
static void addScalarToPackedTableArray(int width, int count, const char *src, char *dst)
{
    while (count != 0) {
        addPackedTableScalar(width, src, dst);
        dst += width;
        count--;
    }
}

/* Multiply corresponding destination and source elements and divide each product by the supplied scale. */
static void scalePackedTableElements(int scale, int width, int count, const char *src, char *dst)
{
    int value;
    while (count != 0) {
        switch (width) {
        case PACKED_ELEMENT_WIDTH_BYTE:
            value = *dst;
            value = value * *src / scale;
            *dst = value;
            break;
        case PACKED_ELEMENT_WIDTH_SHORT:
            value = *(unsigned short *)dst;
            value = value * *(const unsigned short *)src / scale;
            *(unsigned short *)dst = value;
            break;
        case PACKED_ELEMENT_WIDTH_WORD:
            value = *(int *)dst;
            value = value * *(const int *)src / scale;
            *(int *)dst = value;
            break;
        }
        src += width;
        dst += width;
        count--;
    }
}

/* Interpolate a one-based selector between inclusive endpoints, returning the first endpoint for fewer than two steps. */
int interpolateTableSetting(int first, int last, int stepCount, int selector)
{
    if (stepCount < 2)
        return first;
    stepCount--;
    selector--;
    first += (last - first) * selector / stepCount;
    return first;
}

typedef struct PairedSettingsInput {
    unsigned char pad_0x0[8];
    unsigned int rangeRowAddress;
    unsigned char pad_0xc[132];
    unsigned char firstSelector;
    unsigned char secondSelector;
} PairedSettingsInputView;
typedef struct PairedSettingsOutput {
    unsigned char pad_0x0[46];
    unsigned char firstSetting;
    unsigned char secondSetting;
} PairedSettingsOutputView;
typedef struct PairedSettingsRangeRow {
    unsigned char pad_0x0[9];
    unsigned char firstStepCount;
    unsigned char firstRangeStart;
    unsigned char firstRangeEnd;
    unsigned char second_default;
    unsigned char secondStepCount;
    unsigned char secondRangeStart;
    unsigned char secondRangeEnd;
} PairedSettingsRangeRow;

/* Resolve two independent selectors using their respective step counts and endpoint ranges. */
static void interpolatePairedTableSettings(PairedSettingsInputView *inputView, PairedSettingsOutputView *outputView)
{
    PairedSettingsRangeRow *rangeRow;
    unsigned int firstSelector;
    unsigned int firstRangeStart;
    unsigned int firstRangeEnd;
    unsigned int firstStepCount;
    unsigned int secondSelector;
    unsigned int firstSetting;
    unsigned int secondRangeStart;
    unsigned int secondRangeEnd;
    unsigned int secondStepCount;
    unsigned int secondSetting;

    rangeRow = (PairedSettingsRangeRow *)inputView->rangeRowAddress;
    firstSelector = inputView->firstSelector;
    firstRangeStart = rangeRow->firstRangeStart;
    firstRangeEnd = rangeRow->firstRangeEnd;
    firstStepCount = rangeRow->firstStepCount;
    secondSelector = inputView->secondSelector;
    firstSetting = interpolateTableSetting(firstRangeStart, firstRangeEnd, firstStepCount, firstSelector);
    outputView->firstSetting = firstSetting;
    secondRangeStart = rangeRow->secondRangeStart;
    secondRangeEnd = rangeRow->secondRangeEnd;
    secondStepCount = rangeRow->secondStepCount;
    secondSetting = interpolateTableSetting(secondRangeStart, secondRangeEnd, secondStepCount, secondSelector);
    outputView->secondSetting = secondSetting;
}

/* Transfer nine consecutive setting words and the separate trailing setting byte. */
static void copyTableWordSettings(unsigned int inputAddress, unsigned int outputAddress)
{
    unsigned int inputCursor;
    int wordIndex;
    unsigned int outputCursor;
    unsigned short settingWord;
    unsigned short trailingSettingWord;
    unsigned char trailingSettingByte;

    wordIndex = 0;
    inputCursor = inputAddress;
    outputCursor = outputAddress;
    do {
        settingWord = ((CarPartRows *)inputCursor)->gear_ratios[0];
        ((struct CarSpecGearWordsView *)outputCursor)->gear_ratios[0] = settingWord;
        inputCursor += 2;
        wordIndex += 1;
        outputCursor += 2;
    } while (wordIndex < 8);
    trailingSettingWord = ((CarPartRows *)inputAddress)->final_drive;
    ((struct CarSpecGearWordsView *)outputAddress)->final_drive = trailingSettingWord;
    trailingSettingByte = ((CarPartRows *)inputAddress)->target_speed_code;
    ((CarSettingsSpec *)outputAddress)->target_speed_code = trailingSettingByte;
}

/* Copy both setting bytes in their original order. */
static void copyCarSettingPair(const CarPartRows *in, CarSettingsSpec *out)
{
    out->axle_grip_scale[0] = in->setting_pair[0];
    out->axle_grip_scale[1] = in->setting_pair[1];
}

static unsigned int sCarPartByteMap[7];

/* Copy six selected input bytes into the output using the packed byte map. */
static unsigned int applyCarPartByteMap(CarPartRows *in, CarSettingsSpec *out)
{
    return applyPackedTableOperations(sCarPartByteMap, (int)in, (int)out);
}

typedef struct GroupedSettingsInput {
    unsigned char pad_0x0[32];
    unsigned int rangeRowAddress;
    unsigned char pad_0x24[128];
    unsigned char group0FirstSelector;
    unsigned char group0SecondSelector;
    unsigned char group1FirstSelector;
    unsigned char group1SecondSelector;
    unsigned char group2FirstSelector;
    unsigned char group2SecondSelector;
    unsigned char group3FirstSelector;
    unsigned char group3SecondSelector;
    unsigned char firstExtraSelector;
    unsigned char secondExtraSelector;
} GroupedSettingsInputView;
typedef struct GroupedSettingsOutput {
    unsigned char pad_0x0[111];
    unsigned char firstExtraSetting;
    unsigned char pad_0x70[3];
    unsigned char group0FirstSetting;
    unsigned char pad_0x74;
    unsigned char group0SecondSetting;
    unsigned char pad_0x76;
    unsigned char group1FirstSetting;
    unsigned char pad_0x78;
    unsigned char group1SecondSetting;
    unsigned char pad_0x7a;
    unsigned char secondExtraSetting;
    unsigned char pad_0x7c[3];
    unsigned char group2FirstSetting;
    unsigned char pad_0x80;
    unsigned char group2SecondSetting;
    unsigned char pad_0x82;
    unsigned char group3FirstSetting;
    unsigned char pad_0x84;
    unsigned char group3SecondSetting;
} GroupedSettingsOutputView;
typedef struct GroupedSettingsRangeRow {
    unsigned char pad_0x0[39];
    unsigned char group0StepCount;
    unsigned char group0FirstStart;
    unsigned char group0FirstEnd;
    unsigned char group0SecondDefault;
    unsigned char group0SecondStart;
    unsigned char group0SecondEnd;
    unsigned char group1FirstDefault;
    unsigned char group1StepCount;
    unsigned char group1FirstStart;
    unsigned char group1FirstEnd;
    unsigned char group1SecondDefault;
    unsigned char group1SecondStart;
    unsigned char group1SecondEnd;
    unsigned char group2FirstDefault;
    unsigned char group2StepCount;
    unsigned char group2FirstStart;
    unsigned char group2FirstEnd;
    unsigned char group2SecondDefault;
    unsigned char group2SecondStart;
    unsigned char group2SecondEnd;
    unsigned char group3FirstDefault;
    unsigned char group3StepCount;
    unsigned char group3FirstStart;
    unsigned char group3FirstEnd;
    unsigned char group3SecondDefault;
    unsigned char group3SecondStart;
    unsigned char group3SecondEnd;
    unsigned char firstExtraDefault;
    unsigned char firstExtraStepCount;
    unsigned char firstExtraStart;
    unsigned char firstExtraEnd;
    unsigned char secondExtraDefault;
    unsigned char secondExtraStepCount;
    unsigned char secondExtraStart;
    unsigned char secondExtraEnd;
} GroupedSettingsRangeRow;
static unsigned int sGroupedSettingsByteMap[11];

/* Apply the grouped byte map, then interpolate four setting pairs with shared step counts and two independent extra settings. */
static void applyGroupedTableSettings(GroupedSettingsInputView *in, GroupedSettingsOutputView *out)
{
    GroupedSettingsRangeRow *row;
    unsigned char group0FirstSelector, group0SecondSelector, group1FirstSelector, group1SecondSelector, group2FirstSelector, group2SecondSelector, group3FirstSelector, group3SecondSelector;
    int groupStepCount;

    applyPackedTableOperations(sGroupedSettingsByteMap, (int)in, (int)out);
    row = (GroupedSettingsRangeRow *)in->rangeRowAddress;
    group0FirstSelector = in->group0FirstSelector;
    group0SecondSelector = in->group0SecondSelector;
    group1FirstSelector = in->group1FirstSelector;
    group1SecondSelector = in->group1SecondSelector;
    group2FirstSelector = in->group2FirstSelector;
    group2SecondSelector = in->group2SecondSelector;
    group3FirstSelector = in->group3FirstSelector;
    group3SecondSelector = in->group3SecondSelector;
    groupStepCount = row->group0StepCount;
    out->group0FirstSetting = interpolateTableSetting(row->group0FirstStart, row->group0FirstEnd, groupStepCount, group0FirstSelector);
    out->group0SecondSetting = interpolateTableSetting(row->group0SecondStart, row->group0SecondEnd, groupStepCount, group0SecondSelector);
    groupStepCount = row->group1StepCount;
    out->group1FirstSetting = interpolateTableSetting(row->group1FirstStart, row->group1FirstEnd, groupStepCount, group1FirstSelector);
    out->group1SecondSetting = interpolateTableSetting(row->group1SecondStart, row->group1SecondEnd, groupStepCount, group1SecondSelector);
    groupStepCount = row->group2StepCount;
    out->group2FirstSetting = interpolateTableSetting(row->group2FirstStart, row->group2FirstEnd, groupStepCount, group2FirstSelector);
    out->group2SecondSetting = interpolateTableSetting(row->group2SecondStart, row->group2SecondEnd, groupStepCount, group2SecondSelector);
    groupStepCount = row->group3StepCount;
    out->group3FirstSetting = interpolateTableSetting(row->group3FirstStart, row->group3FirstEnd, groupStepCount, group3FirstSelector);
    out->group3SecondSetting = interpolateTableSetting(row->group3SecondStart, row->group3SecondEnd, groupStepCount, group3SecondSelector);
    out->firstExtraSetting = interpolateTableSetting(row->firstExtraStart, row->firstExtraEnd, row->firstExtraStepCount, in->firstExtraSelector);
    out->secondExtraSetting = interpolateTableSetting(row->secondExtraStart, row->secondExtraEnd, row->secondExtraStepCount, in->secondExtraSelector);
}

/* Leave both settings tables unchanged at the post-interpolation hook. */
void carSettingsTableNoOpHook(CarPartRows *in, CarSettingsSpec *out)
{
}
unsigned int gTableRow10CopyMap[4] = { 67108966, 67109992, 67111018, 0 };
unsigned int gTableRow13CopyMap[4] = { 67108967, 67109993, 67111019, 0 };
unsigned int gTableRow11BlockCopyMap[12] = {
    0x04000086, 0x0430111b, 0x0430211f, 0x0450308f, 0x04505097, 0x044070b1, 0x044088b7, 0x0440a0bd,
    0x0440b8c4, 0x0440d0ca, 0x0440e8d0, 0x00000000,
};
unsigned int gTableRow14BlockCopyMap[12] = {
    67108999, 70258980, 70263080, 72364192, 72372392, 71332055, 71338205, 71344355, 71350506,
    71356656, 71362806, 0,
};
unsigned int gTableType11AddMap[2] = { 50341937, 0 };
unsigned int gTableType14ScaleMap[2] = { 11365, 0 };
unsigned int gTableType16ScaleMap[3] = { 10626, 10627, 0 };
static unsigned int sCarPartByteMap[7] = { 67260793, 67261816, 67262842, 67263868, 67264891, 67265917, 0 };
static unsigned int sGroupedSettingsByteMap[11] = {
    67266668, 67267693, 67268886, 67269911, 67271054, 67272079, 67272814, 67273850, 67275148,
    67276173, 0,
};
