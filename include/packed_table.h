#ifndef PACKED_TABLE_H
#define PACKED_TABLE_H
#include "table_mapping.h"

signed char *skip_packed_entries(signed char *p, int count);

void *table_lookup_row(int table, int row);


struct PackedPartSettingsDest;

void PackedTable_ProcessPartEntry(int kind, int source, struct PackedPartSettingsDest *dest);
void PackedTable_ProcessPartReference(int kind, int source, struct PackedPartSettingsDest *dest);
void PackedTable_CopyCarSettingsInputFields(int dest, int source);
void PackedTable_BuildCarSettingsInput(unsigned short **dest, unsigned short *source);
int packed_table_lookup_key_by_name(unsigned short *table, const char *name);

struct PackedPartSettingsDest;

extern unsigned int packed_table_words[19];

typedef struct PackedDirectoryRecord { unsigned int offset; union { unsigned int size; struct { unsigned short stride, count; } info; } data; } PackedDirectoryRecord;

typedef struct PackedDirectoryImage { unsigned int header[2]; struct PackedDirectoryRecord record[1]; } PackedDirectoryImage;

typedef struct PackedTableFileSet { unsigned short field[4]; } PackedTableFileSet;

typedef struct PackedDirectoryLayout { unsigned int header[2]; struct PackedDirectoryRecord record[1]; } PackedDirectoryLayout;

typedef struct PackedFileIndexRow { unsigned short field[4]; } PackedFileIndexRow;

struct TableDirectory;
extern struct TableMapping car_settings_filter_mappings[25];
extern struct TableDirectory *g_car_data_table_directory;

#endif
