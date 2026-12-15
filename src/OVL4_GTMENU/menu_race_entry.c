#include <strings.h>

#include "gtmenu_license_car_table.h"
#include "car_prep_entry.h"
#include "engine_curve.h"

extern const char *g_gtmenu_license_format_table[6];
extern struct TableDirectory * override_table_directory;
extern int table_directory_mode;
extern struct PackedTableDirectory *g_license_test_table_directory;
extern CarRecord g_gtmenu_license_car_record;
extern char g_gtmenu_race_entry_state[];
extern unsigned short g_gtmenu_license_car_dyno_result[54];
char *get_car_variant_trailing_data(unsigned int);
void * resolve_packed_event_row(unsigned int);
void build_packed_car_record(void *source, int *paint);
void buildCarSettingsFromRecord(void *, void *);
char *stride_table_get_row(struct StrideTable *table, int index);
struct CarSpec * packed_directory_find_row_by_name(void *, const char *);
struct CarSpec {
    unsigned char pad_00[4];
    unsigned int field_04;
};
extern int crt_sprintf_gtos_alias(char *, const char *, ...);

void gtmenu_build_license_car_table(void *arg0)
{
    struct Entry { char name[64]; unsigned short power, spec; };
    typedef struct Entry Row[10];
    int i, j;
    char buf[32];
    char *work = g_gtmenu_race_entry_state;

    for (i = 0;; i++) {
        char *key;
        int base, offset;

        j = 0;
        if (i >= 6)
            break;
        base = i * sizeof(Row);
        key = buf;
        offset = i * sizeof(*g_gtmenu_license_format_table);
        for (;; j++) {
            char *db, *table, *car;
            struct CarSpec *spec;
            unsigned int id;
            int n, col;
            struct CarSpec *(*lookup)() = packed_directory_find_row_by_name;

            if (j >= 10)
                break;
            crt_sprintf_gtos_alias(key, *(char **)((char *)g_gtmenu_license_format_table + offset), j);
            db = (char *)g_license_test_table_directory;
            spec = lookup(db, key);
            if (table_directory_mode == 2)
                table = (char *)override_table_directory + 16;
            else
                table = db + 256;
            id = spec->field_04 & 0x3ffffff;
            do {
                car = stride_table_get_row(table, id - 1);
                build_packed_car_record(resolve_packed_event_row(id), &g_gtmenu_license_car_record);
                buildCarSettingsFromRecord(&g_gtmenu_license_car_record, work);
            } while (0);
            compute_car_max_power(work, g_gtmenu_license_car_dyno_result);
            col = j * sizeof(struct Entry);
            n = base + col;
            strcpy((char *)arg0 + base + col, get_car_variant_trailing_data(*(int *)car));
            ((struct Entry *)((char *)arg0 + n))->spec = (unsigned char)work[138];
            ((struct Entry *)((char *)arg0 + n))->power = g_gtmenu_license_car_dyno_result[0];
        }
    }
}
