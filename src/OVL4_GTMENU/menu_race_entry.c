#include <strings.h>

#include "gtmenu/gtmenu_license_car_table.h"
#include "car/car_prep_entry.h"
#include "car/engine_curve.h"
#include "gtmenu/license_formats.h"
#include "car/packed_table.h"
#include "car/stride_table.h"

enum {
    GTMENU_LICENSE_TABLE_DIRECTORY_OVERRIDE = 2
};

void gtmenu_build_license_car_table(unsigned char *table_out)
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
            struct GTMenuCarSpec *spec;
            unsigned int id;
            int n, col;
            char *(*lookup)(struct PackedTableDirectory *, const char *) = packed_directory_find_row_by_name;
            const char **fmt_entry;

            if (j >= 10)
                break;
            fmt_entry = (const char **)((char *)g_gtmenu_license_format_table + offset);
            crt_sprintf_gtos_alias(key, *fmt_entry, j);
            db = (char *)g_license_test_table_directory;
            spec = (struct GTMenuCarSpec *)lookup((struct PackedTableDirectory *)db, key);
            if (table_directory_mode == GTMENU_LICENSE_TABLE_DIRECTORY_OVERRIDE)
                table = (char *)override_table_directory + 16;
            else
                table = db + 256;
            id = spec->car_id_flags & 0x3ffffff;
            do {
                car = stride_table_get_row((struct StrideTable *)table, id - 1);
                build_packed_car_record(resolve_packed_event_row(id), &g_gtmenu_license_car_record);
                buildCarSettingsFromRecord(&g_gtmenu_license_car_record, work);
            } while (0);
            compute_car_max_power(work, g_gtmenu_license_car_dyno_result);
            col = j * sizeof(struct Entry);
            n = base + col;
            strcpy((char *)table_out + base + col, get_car_variant_trailing_data(*(int *)car));
            ((struct Entry *)((char *)table_out + n))->spec = (unsigned char)work[138];
            ((struct Entry *)((char *)table_out + n))->power = g_gtmenu_license_car_dyno_result[0];
        }
    }
}
