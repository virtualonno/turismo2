#ifndef TABLE_HOOK_H
#define TABLE_HOOK_H

struct TableInput;
struct TableOutput;

int applyPackedTableOperations(const unsigned int *entry, int source, int dest);
int interpolateTableSetting(int first, int last, int count, int index);
void carSettingsTableNoOpHook(struct TableInput *in, struct TableOutput *out);


struct TableInput;
struct TableOutput;

extern unsigned int gTableRow10CopyMap[4];
extern unsigned int gTableRow13CopyMap[4];
extern unsigned int gTableRow11BlockCopyMap[12];
extern unsigned int gTableRow14BlockCopyMap[12];
extern unsigned int gTableType11AddMap[2];
extern unsigned int gTableType14ScaleMap[2];
extern unsigned int gTableType16ScaleMap[3];

struct TableRecord;
extern int buildCarSettingsTable(struct TableInput *in, struct TableOutput *out);
extern void copyTableValuesToRecord(struct TableRecord *record, const struct TableInput *in);

#endif
