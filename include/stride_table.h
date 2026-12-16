#ifndef STRIDE_TABLE_H
#define STRIDE_TABLE_H

struct StrideTable;
struct TableInput;

typedef struct {
    unsigned char pad_0x0[116];
    unsigned int field_0x74;
    unsigned char pad_0x78[61];
    unsigned char field_0xb5;
} TableByte418Input;

void table_hook_write_selected_byte_422(struct TableInput *input, unsigned char *out);
void table_hook_write_selected_byte_418(TableByte418Input *arg1, unsigned int arg2);
int table_hook_apply_mapping(int a, int b);
char *stride_table_get_entry(struct StrideTable *table, int index);
unsigned int * stride_table_find_entry_by_key(struct StrideTable *table, unsigned int key);
void table_entry_to_paint(int arg1, unsigned int arg2);

struct TableDirectory;
extern signed char *call_skip_packed_entries(struct TableDirectory *group, int table, int row);
extern void *table_directory_get_entry(struct TableDirectory *group, int table, int index);

#endif
