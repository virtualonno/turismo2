#include "packed_table.h"
#include "stride_table.h"
#include "table_hook.h"

struct StrideTable {
    char *base;
    unsigned short stride;
};

struct TableDirectory {
    char header[6];
    unsigned short selector;
    struct StrideTable tables[1];
};

static char table_hook_mapping[36] = {
    134, 185, 2, 4, 135, 189, 2, 4, 136, 193, 2, 4, 137, 197, 2, 4, 138, 201, 2,
    4, 139, 205, 2, 4, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
};

struct TableInput {
    unsigned char pad[112];
    unsigned char *entry;
    unsigned char pad2[64];
    unsigned char selector;
};

struct TableHookEntry422 {
    unsigned char pad_00[9];
    unsigned char selectorInput3;
    unsigned char pad_0a[2];
    unsigned char selectorInput1;
    unsigned char selectorInput2;
};

void table_hook_write_selected_byte_422(struct TableInput *input, unsigned char *out)
{
    struct TableHookEntry422 *entry = (struct TableHookEntry422 *)(input->entry);

    out[422] = interpolateTableSetting(entry->selectorInput1, entry->selectorInput2, entry->selectorInput3, input->selector);
}

typedef struct {
    unsigned char pad_0x0[10];
    unsigned char selectorInput3;
    unsigned char pad_0xb[2];
    unsigned char selectorInput1;
    unsigned char selectorInput2;
} TableHookEntry418;

void table_hook_write_selected_byte_418(TableByte418Input *input, unsigned int outputAddress)
{
    TableHookEntry418 *entry;
    unsigned int selector;
    unsigned int selectorInput1;
    unsigned int selectorInput2;
    unsigned int selectorInput3;
    unsigned int selectedByte;

    entry = (TableHookEntry418 *)input->field_0x74;
    selector = input->field_0xb5;
    selectorInput1 = entry->selectorInput1;
    selectorInput2 = entry->selectorInput2;
    selectorInput3 = entry->selectorInput3;
    selectedByte = interpolateTableSetting(selectorInput1, selectorInput2, selectorInput3, selector);
    *(unsigned char *)(void *)(outputAddress + 418) = selectedByte;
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
    int high = *(unsigned short *)((unsigned int)group + (table << 3) + 14);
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
    int high = *(unsigned short *)((unsigned int)group + (table << 3) + 14);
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

extern void build_packed_car_record(void *source, int *paint);
void table_entry_to_paint(int entryAddress, unsigned int paintAddress)
{
    build_packed_car_record(entryAddress, paintAddress);
}

extern void build_packed_car_record_with_overrides(void *source, int *dest);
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

extern struct TableDirectory *override_table_directory;
extern int table_directory_mode;

#include "packed_table_directory.h"

signed char *packed_directory_get_name_entry(struct PackedTableDirectory *group, int row)
{
    char *base;
    if (table_directory_mode == 2) {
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

    if (table_directory_mode == 2) {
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
    if (table_directory_mode == 2)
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
        if (table_directory_mode == 2)
            table = override_table_directory->tables;
        else
            table = group->tables;
        return stride_table_get_row(table, index);
    }
    return 0;
}
