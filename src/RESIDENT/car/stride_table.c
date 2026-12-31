#include "car/packed_table.h"
#include "car/packed_table_directory.h"
#include "car/stride_table.h"
#include "car/table_hook.h"
#include "../resident_internal.h"

enum {
    STRIDE_TABLE_DIRECTORY_OVERRIDE = 2
};

static char table_hook_mapping[36] = {
    134, 185, 2, 4, 135, 189, 2, 4, 136, 193, 2, 4, 137, 197, 2, 4, 138, 201, 2,
    4, 139, 205, 2, 4, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
};

struct AscSelectorRange {
    int car_id, price;
    unsigned char grade;
    unsigned char step_count;
    unsigned char wheel_limit_rate, default_selector;
    unsigned char first_setting;
    unsigned char last_setting;
};

void write_car_spec_asc_threshold(CarPartRows *input, unsigned char *out)
{
    struct AscSelectorRange *range = (struct AscSelectorRange *)input->tables[27];

    out[422] = interpolateTableSetting(range->first_setting, range->last_setting,
                                       range->step_count, input->asc_selector);
}

typedef struct TcsSelectorRange {
    int car_id, price;
    unsigned char grade;
    unsigned char reserved;
    unsigned char step_count;
    unsigned char traction_gain, default_selector;
    unsigned char first_setting;
    unsigned char last_setting;
} TcsSelectorRange;

struct StrideTableWithCount {
    char *base;
    unsigned short stride;
    unsigned short count;
};

struct TableDirectoryWithCounts {
    char header[6];
    unsigned short selector;
    struct StrideTableWithCount tables[1];
};

void write_car_spec_tcs_scale(CarPartRows *input, unsigned int outputAddress)
{
    TcsSelectorRange *entry;
    unsigned int selector;
    unsigned int selectorInput1;
    unsigned int selectorInput2;
    unsigned int selectorInput3;
    unsigned int selectedByte;

    entry = (TcsSelectorRange *)input->tables[28];
    selector = input->tcs_selector;
    selectorInput1 = entry->first_setting;
    selectorInput2 = entry->last_setting;
    selectorInput3 = entry->step_count;
    selectedByte = interpolateTableSetting(selectorInput1, selectorInput2, selectorInput3, selector);
    ((CarSettingsSpec *)outputAddress)->physics_tail[100] = selectedByte;
}

int table_hook_apply_mapping(int inputAddress, int outputAddress)
{
    return applyPackedTableOperations(table_hook_mapping, inputAddress, outputAddress);
}

void *table_directory_get_entry(struct TableDirectory *group, int table, int index)
{
    return stride_table_get_entry(&group->tables[table], index);
}

signed char *call_skip_packed_entries(struct TableDirectory *group, int table, int row)
{
    return skip_packed_entries((signed char *)group->tables[table + (group->selector >> 1)].base, row);
}

unsigned int * table_directory_find_entry_by_key(struct TableDirectory *group, int table, unsigned int key)
{
    int low = -1;
    int high = ((struct TableDirectoryWithCounts *)group)->tables[table].count;
    int mid;
    unsigned int *entry;

    do {
        mid = (low + high) >> 1;
        entry = (unsigned int *)table_directory_get_entry(group, table, mid);
        if (*entry == key) {
            return entry;
        }
        if (*entry < key) {
            low = mid;
        } else {
            high = mid;
        }
    } while (low + 1 != high);
    return 0;
}

int table_directory_find_index_by_key(struct TableDirectory *group, int table, unsigned int key)
{
    int low = -1;
    int high = ((struct TableDirectoryWithCounts *)group)->tables[table].count;
    int mid;
    unsigned int *entry;

    do {
        mid = (low + high) >> 1;
        entry = (unsigned int *)table_directory_get_entry(group, table, mid);
        if (*entry == key) {
            return mid;
        }
        if (*entry < key) {
            low = mid;
        } else {
            high = mid;
        }
    } while (low + 1 != high);
    return -1;
}

char *stride_table_get_entry(struct StrideTable *table, int index)
{
    return table->base + table->stride * index;
}

unsigned int * stride_table_find_entry_by_key(struct StrideTable *table, unsigned int key)
{
    int low = -1;
    int high = ((unsigned short *)table)[3];
    int mid;
    unsigned int *entry;

    do {
        mid = (low + high) >> 1;
        entry = (unsigned int *)stride_table_get_entry(table, mid);
        if (*entry == key) {
            return entry;
        }
        if (*entry < key) {
            low = mid;
        } else {
            high = mid;
        }
    } while (low + 1 != high);
    return 0;
}

void table_entry_to_paint(int entryAddress, unsigned int paintAddress)
{
    build_packed_car_record(entryAddress, paintAddress);
}

void table_entry_convert(int sourceAddress, unsigned int destinationAddress)
{
    build_packed_car_record_with_overrides(sourceAddress, destinationAddress);
}

char *stride_table_get_row(struct StrideTable *table, int index)
{
    return table->base + table->stride * index;
}

static int stride_table_find_row_index(struct StrideTable *table, unsigned int key)
{
    int low = 0;
    int high = ((unsigned short *)table)[3];
    int mid;
    unsigned int *entry;

    for (;;) {
        mid = (low + high) >> 1;
        entry = (unsigned int *)stride_table_get_row(table, mid);
        if (key == *entry) {
            return mid;
        }
        if (low == high) {
            return -1;
        }
        if (*entry < key) {
            low = mid;
        } else {
            high = mid;
        }
    }
}

unsigned int stride_table_find_row_by_key(unsigned int tableAddress, unsigned int searchKey)
{
    int rowIndex;
    unsigned int rowAddress;

    rowIndex = stride_table_find_row_index(tableAddress, searchKey);
    if (rowIndex < 0) {
        return 0;
    }
    rowAddress = stride_table_get_row(tableAddress, rowIndex);
    return rowAddress;
}

int count_nonzero_entries_after_header_16(const int *table)
{
    int count = 0;

    ++table;
    for (;;) {
        if (count >= 16 || !*table++)
            break;
        ++count;
    }
    return count;
}

signed char *packed_directory_get_name_entry(struct PackedTableDirectory *group, int row)
{
    char *base;
    if (table_directory_mode == STRIDE_TABLE_DIRECTORY_OVERRIDE) {
        struct TableDirectory *directory = override_table_directory;
        base = directory->tables[directory->selector >> 1].base;
    } else {
        int nameTableIndex = group->selector >> 1;
        base = (nameTableIndex + group->tables)->base;
    }
    return skip_packed_entries((signed char *)base, row);
}

static int packed_directory_find_row_index_by_name(struct PackedTableDirectory *group, const char *name)
{
    char *base;
    struct StrideTable *table;
    int key;

    if (table_directory_mode == STRIDE_TABLE_DIRECTORY_OVERRIDE) {
        struct TableDirectory *directory = override_table_directory;
        base = directory->tables[directory->selector >> 1].base;
    } else {
        int nameTableIndex = group->selector >> 1;
        base = (nameTableIndex + group->tables)->base;
    }
    key = packed_table_lookup_key_by_name((unsigned short *)base, name);
    if (key < 0)
        return -1;
    table = group->tables;
    if (table_directory_mode == STRIDE_TABLE_DIRECTORY_OVERRIDE)
        table = override_table_directory->tables;
    {
        struct StrideTable *rows = table;
        int low = 0;
        int high = ((unsigned short *)rows)[3];
        int mid;
        unsigned short *entry;

        for (;;) {
            mid = (low + high) >> 1;
            entry = (unsigned short *)stride_table_get_row(rows, mid);
            if (key == *entry) {
                return mid;
            }
            while (low == high) {
                return -1;
            }
            if (*entry < key) {
                low = mid;
            } else {
                high = mid;
            }
        }
    }
}

char *packed_directory_find_row_by_name(struct PackedTableDirectory *group, const char *name)
{
    struct StrideTable *table;
    int index = packed_directory_find_row_index_by_name(group, name);
    if (index >= 0) {
        if (table_directory_mode == STRIDE_TABLE_DIRECTORY_OVERRIDE)
            table = override_table_directory->tables;
        else
            table = group->tables;
        return stride_table_get_row(table, index);
    }
    return 0;
}
