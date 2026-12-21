#include <memory.h>

#include "packed_table.h"
#include "stride_table.h"
#include "table_hook.h"
#include "table_mapping.h"

struct TableValues {
    unsigned short value;
    unsigned char first;
    unsigned char reserved;
    unsigned char flags;
};

struct TableInput {
    unsigned char *rows[30];
    unsigned char _unk_0x78[2];
    unsigned short override;
    unsigned char _unk_0x7c[22];
    unsigned char pair[2];
    unsigned char _unk_0x94[34];
    struct TableValues values;
};

struct TableOutput {
    unsigned char reserved[68];
    unsigned char defaultSlotCount;
    unsigned char _unk_0x45[18];
    unsigned char scaledChassisSetting;
    unsigned char _unk_0x58[2];
    short carWeight;
    unsigned char _unk_0x5c[20];
    unsigned char settings[2][12];
    unsigned char pair[2];
    unsigned char _unk_0x8a[4];
    unsigned char blocks17[2][17];
    unsigned char blocks19[4][19];
    unsigned char _unk_0xfc[28];
    unsigned char defaultTireSetting;
    unsigned char _unk_0x119[1];
    unsigned char blocks9[4][9];
    unsigned char _unk_0x13e[108];
    unsigned char overrideClearSetting;
    unsigned char _unk_0x1ab[3];
    unsigned short scaledOverrideSetting;
    unsigned short scale;
    unsigned char _unk_0x1b2[14];
};

struct TableRecord {
    unsigned char reserved[118];
    struct TableValues values;
};

/* Copy the derived value, first byte and flags without replacing the record's reserved byte. */
void copyTableValuesToRecord(struct TableRecord *record, const struct TableInput *in)
{
    record->values.value = in->values.value;
    record->values.first = in->values.first;
    record->values.flags = in->values.flags;
}

/* Expand the packed record, build its car settings and write the derived values back to the record. */
int buildCarSettingsFromRecord(struct TableRecord *record, struct TableOutput *out)
{
    struct TableBuildWork {
        struct TableInput in;
        unsigned char reserved[12];
    } work;
    int result;

    PackedTable_BuildCarSettingsInput((void **)&work.in, (unsigned short *)record);
    result = buildCarSettingsTable(&work.in, out);
    record->values.value = work.in.values.value;
    record->values.first = work.in.values.first;
    record->values.flags = work.in.values.flags;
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
static unsigned int applyTableInputByteMap(struct TableInput *, struct TableOutput *);
static void copyTableSettingPair(const struct TableInput *, struct TableOutput *);
static void copyTableWordSettings(unsigned int, unsigned int);
static void interpolatePairedTableSettings(struct PairedSettingsInput *, struct PairedSettingsOutput *);

/* Apply the part mappings and selector ranges, accumulate the bonus scale and install the fixed settings defaults. Types 14 and 16 apply extra scaling; type 11 adds before sharing type 8's bonus. */
int buildCarSettingsTable(struct TableInput *in, struct TableOutput *out)
{
    struct TableMapping *entry = car_settings_filter_mappings;
    int scale = 1000;
    unsigned char *base = (unsigned char *)in;
    unsigned char *row;

    memset(out, 0, sizeof(*out));
    for (; ; entry++) {
        int bonus;

        if (!entry->table)
            break;
        row = *(unsigned char **)(base + entry->offset);

        applyPackedTableOperations(entry->table, (int)row, (int)out);
        bonus = 0;
        switch (entry->type) {
        case 16:
            applyPackedTableOperations(gTableType16ScaleMap, (int)in->rows[25], (int)out);
            break;
        case 14:
            applyPackedTableOperations(gTableType14ScaleMap, (int)in->rows[23], (int)out);
            break;
        case 11:
            applyPackedTableOperations(gTableType11AddMap, (int)in->rows[21], (int)out);
        case 8:
            bonus = row[11];
            break;
        case 12:
            bonus = row[18];
            break;
        case 7: case 9: case 10: case 19: case 20:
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
        int value = out->scaledChassisSetting;
        int factor = *(unsigned short *)(in->rows[15] + 8);
        out->scaledChassisSetting = value * factor / 1000;
        value = out->carWeight;
        factor = in->rows[16][12];
        out->carWeight = value * factor / 100;
    }
    row = in->rows[10];
    applyPackedTableOperations(gTableRow10CopyMap, (int)row, (int)out);
    row = in->rows[11];
    applyPackedTableOperations(gTableRow11BlockCopyMap, (int)row, (int)out);
    row = in->rows[12];
    applyPackedTableOperations(packed_table_words, (int)row, (int)out);
    row = in->rows[13];
    applyPackedTableOperations(gTableRow13CopyMap, (int)row, (int)out);
    row = in->rows[14];
    applyPackedTableOperations(gTableRow14BlockCopyMap, (int)row, (int)out);
    applyGroupedTableSettings((void *)in, (void *)out);
    applyTableInputByteMap(in, out);
    copyTableSettingPair(in, out);
    copyTableWordSettings((unsigned int)in, (unsigned int)out);
    interpolatePairedTableSettings((void *)in, (void *)out);
    carSettingsTableNoOpHook(in, out);
    table_hook_apply_mapping((int)in, (int)out);
    table_hook_write_selected_byte_418(in, (unsigned int)out);
    table_hook_write_selected_byte_422(in, (unsigned char *)out);
    if (in->values.flags & 1)
        out->scaledOverrideSetting = in->override;
    in->values.value = *(unsigned short *)(in->rows[5] + 10);
    in->values.first = in->rows[26][8];
    if (in->rows[22][9]) {
        in->values.flags |= 2;
        in->values.first += 4;
    }
    out->scale = scale;
    out->scaledOverrideSetting *= 10;
    if (in->values.flags & 128)
        out->overrideClearSetting = 0;
    out->blocks9[2][1] = 0;
    out->blocks9[2][2] = 130;
    out->blocks9[2][3] = 164;
    out->blocks9[2][4] = 255;
    out->blocks9[2][5] = 200;
    out->blocks9[2][6] = 172;
    out->blocks9[2][7] = 166;
    out->blocks9[2][8] = 148;
    out->blocks9[3][1] = 0;
    out->blocks9[3][2] = 130;
    out->blocks9[3][3] = 164;
    out->blocks9[3][4] = 255;
    out->blocks9[3][5] = 200;
    out->blocks9[3][6] = 172;
    out->blocks9[3][7] = 166;
    out->blocks9[3][8] = 148;
    out->settings[1][1] = out->settings[0][1] = 40;
    out->settings[0][2] = 30;
    out->settings[0][4] = 70;
    out->settings[0][6] = 30;
    out->settings[0][8] = 70;
    out->settings[1][2] = 30;
    out->settings[1][4] = 70;
    out->settings[1][6] = 30;
    out->settings[1][8] = 70;
    out->defaultSlotCount = 6;
    out->blocks17[0][0] = 8;
    out->blocks17[1][0] = 8;
    out->blocks19[0][0] = 6;
    out->blocks19[1][0] = 6;
    out->blocks19[2][0] = 6;
    out->blocks19[3][0] = 6;
    out->blocks9[0][0] = 4;
    out->blocks9[1][0] = 4;
    out->blocks9[2][0] = 4;
    out->blocks9[3][0] = 4;
    out->defaultTireSetting = 9;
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
        case 0: width = 1; count = 1; break;
        case 1: width = 2; count = 1; break;
        case 2: width = 4; count = 1; break;
        case 3: width = 1; count = 4; break;
        case 4: width = 1; count = 6; break;
        case 5: width = 1; count = 8; break;
        case 6: width = 1; count = 16; break;
        case 7: width = 2; count = 8; break;
        case 8: width = 2; count = 16; break;
        }
        switch (word >> 24) {
        case 4:
            bcopy(src, dst, width * count);
            break;
        case 0:
            scalePackedTableElements(100, width, count, src, dst);
            break;
        case 1:
            scalePackedTableElements(1000, width, count, src, dst);
            break;
        case 2:
            addScalarToPackedTableArray(width, count, src, dst);
            break;
        case 3:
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
    case 1:
        *(unsigned char *)dst += *(const unsigned char *)src;
        break;
    case 2:
        *(unsigned short *)dst += *(const unsigned short *)src;
        break;
    case 4:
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
        case 1:
            value = *dst;
            value = value * *src / scale;
            *dst = value;
            break;
        case 2:
            value = *(unsigned short *)dst;
            value = value * *(const unsigned short *)src / scale;
            *(unsigned short *)dst = value;
            break;
        case 4:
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
    unsigned char _unk_0x0c[1];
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
        settingWord = *(unsigned short *)(void *)(inputCursor + 124);
        *(unsigned short *)(void *)(outputCursor + 24) = settingWord;
        inputCursor += 2;
        wordIndex += 1;
        outputCursor += 2;
    } while (wordIndex < 8);
    trailingSettingWord = *(unsigned short *)(void *)(inputAddress + 140);
    *(unsigned short *)(void *)(outputAddress + 40) = trailingSettingWord;
    trailingSettingByte = *(unsigned char *)(void *)(inputAddress + 142);
    *(unsigned char *)(void *)(outputAddress + 427) = trailingSettingByte;
}

/* Copy both setting bytes in their original order. */
static void copyTableSettingPair(const struct TableInput *in, struct TableOutput *out)
{
    out->pair[0] = in->pair[0];
    out->pair[1] = in->pair[1];
}

static unsigned int sTableInputByteMap[7];

/* Copy six selected input bytes into the output using the packed byte map. */
static unsigned int applyTableInputByteMap(struct TableInput *in, struct TableOutput *out)
{
    return applyPackedTableOperations(sTableInputByteMap, (int)in, (int)out);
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
    unsigned char _unk_0x2a[1];
    unsigned char group0SecondStart;
    unsigned char group0SecondEnd;
    unsigned char _unk_0x2d[1];
    unsigned char group1StepCount;
    unsigned char group1FirstStart;
    unsigned char group1FirstEnd;
    unsigned char _unk_0x31[1];
    unsigned char group1SecondStart;
    unsigned char group1SecondEnd;
    unsigned char _unk_0x34[1];
    unsigned char group2StepCount;
    unsigned char group2FirstStart;
    unsigned char group2FirstEnd;
    unsigned char _unk_0x38[1];
    unsigned char group2SecondStart;
    unsigned char group2SecondEnd;
    unsigned char _unk_0x3b[1];
    unsigned char group3StepCount;
    unsigned char group3FirstStart;
    unsigned char group3FirstEnd;
    unsigned char _unk_0x3f[1];
    unsigned char group3SecondStart;
    unsigned char group3SecondEnd;
    unsigned char _unk_0x42[1];
    unsigned char firstExtraStepCount;
    unsigned char firstExtraStart;
    unsigned char firstExtraEnd;
    unsigned char _unk_0x46[1];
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
void carSettingsTableNoOpHook(struct TableInput *in, struct TableOutput *out)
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
static unsigned int sTableInputByteMap[7] = { 67260793, 67261816, 67262842, 67263868, 67264891, 67265917, 0 };
static unsigned int sGroupedSettingsByteMap[11] = {
    67266668, 67267693, 67268886, 67269911, 67271054, 67272079, 67272814, 67273850, 67275148,
    67276173, 0,
};
