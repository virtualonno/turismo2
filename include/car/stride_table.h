#ifndef STRIDE_TABLE_H
#define STRIDE_TABLE_H

struct StrideTable;
struct CarPartRows;

#ifdef __cplusplus
extern "C" {
#endif

void write_car_spec_asc_threshold(struct CarPartRows *input, unsigned char *out);
void write_car_spec_tcs_scale(struct CarPartRows *input, unsigned int output_address);
int table_hook_apply_mapping(int a, int b);
char *stride_table_get_entry(struct StrideTable *table, int index);
char *stride_table_get_row(struct StrideTable *table, int index);
unsigned int * stride_table_find_entry_by_key(struct StrideTable *table, unsigned int key);
void table_entry_to_paint(int arg1, unsigned int arg2);

struct TableDirectory;
extern signed char *call_skip_packed_entries(struct TableDirectory *group, int table, int row);
extern void *table_directory_get_entry(struct TableDirectory *group, int table, int index);

#ifdef __cplusplus
}
#endif

#endif
