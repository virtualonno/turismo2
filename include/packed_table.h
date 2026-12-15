#ifndef PACKED_TABLE_H
#define PACKED_TABLE_H

signed char *skip_packed_entries(signed char *p, int count);

void *table_lookup_row(int table, int row);


struct PackedPartSettingsDest;

void PackedTable_ProcessPartEntry(int kind, int source, struct PackedPartSettingsDest *dest);
void PackedTable_ProcessPartReference(int kind, int source, struct PackedPartSettingsDest *dest);
void PackedTable_CopyCarSettingsInputFields(int dest, int source);
void PackedTable_BuildCarSettingsInput(void **dest, unsigned short *source);
int packed_table_lookup_key_by_name(unsigned short *table, const char *name);

struct PackedPartSettingsDest;

extern unsigned int packed_table_words[19];
#endif
