#include "gt2_config.h"
#include "gt2_units.h"
#include "gt2_race_config.h"
#include <memory.h>
#include <string.h>
#include "car_prep_entry.h"
#include "menu_display.h"
#include "event_panel.h"
#include <strings.h>
#include "gtmenu_credit_format.h"
#include "garage_list.h"
#include "gtmenu_panel_cursor.h"
#include "gtmenu_music.h"
#include "gtmenu_entries.h"
#include "gtmenu_hooks.h"
#include "gtmenu_lookup.h"
#include "gtmenu_state_accessor.h"

#include "gtmenu_actions.h"
#include "gtmenu_storage.h"

extern int g_gtmenu_car_parts_workspace[0x17e8 / sizeof(int)];
extern unsigned char g_race_block_base;

static void GTMenuResetCarWork(void *dst)
{
    memset(dst, -1, 0x17e8);
}

void * table_lookup_row();

extern int find_car_table5_row_by_variant(int id, unsigned char n, int *out);
extern int find_car_part_row_by_kind();
extern int initialize_car_record_from_id();

typedef struct { int w[2]; unsigned char grade; unsigned char b[3]; } Part12;
typedef struct { int w[2]; unsigned char b[3]; unsigned char grade; } Part12g;
typedef struct { int w[2]; unsigned char grade; unsigned char b[3]; int x; } Part16;
typedef struct { int w[2]; unsigned char grade; unsigned char b[3]; int x[2]; } Part20;
typedef struct { int w[3]; unsigned short s; unsigned char grade; unsigned char b; int x[3]; } Part28;
typedef struct { int w[2]; unsigned char grade; unsigned char b[3]; int x[5]; } Part32;
typedef struct { int w[2]; unsigned char grade; unsigned char b[3]; int x[6]; } Part36;
typedef struct { int w[2]; unsigned char grade; unsigned char b[3]; int x[16]; } Part76;
typedef struct { int w[6]; } Part24;
typedef struct { int w[5]; } Part20n;
typedef struct { int w[19]; } Part76n;
typedef struct { int w[4]; } Part16n;
typedef struct { int w[2]; unsigned short s; unsigned short a; unsigned short b; unsigned short c; } Body;
typedef struct { int w; unsigned short s; unsigned short a; unsigned short b; unsigned short c; } Frame;
typedef struct { unsigned char b[4]; } Bytes4;
typedef struct { unsigned char b[8]; } Bytes8;
typedef struct { unsigned char b[64]; } Bytes64;

typedef struct {
    CarRecord rec;
    unsigned char pad_84[2308];
    Part76 engine[4]; int engine_id[4];
    Part12 t0[2]; int t0_id[2];
    Part16 t1[2]; int t1_id[2];
    Body body[10]; int body_id[10];
    Bytes4 body_a[10];
    Bytes64 body_b[10];
    Bytes8 body_c[10];
    Frame frame[10]; int frame_id[10];
    Bytes4 frame_a[10];
    Bytes64 frame_b[10];
    Part36 t17[4]; int t17_id[4];
    Part16 t15[4]; int t15_id[4];
    Part12 t14[4]; int t14_id[4];
    Part12 t16[2]; int t16_id[2];
    Part12 t10[2]; int t10_id[2];
    Part12 t7[2]; int t7_id[2];
    Part12 t8[2]; int t8_id[2];
    Part12 t11[4]; int t11_id[4];
    Part12 t9[2]; int t9_id[2];
    Part20 t12[5]; int t12_id[5];
    Part12 t19[3]; int t19_id[3];
    Part12 t20[4]; int t20_id[4];
    Part12g t4[4]; int t4_id[4];
    Part28 t5[5]; int t5_id[5];
    Part16 t27[2]; int t27_id[2];
    Part16 t28[2]; int t28_id[2];
    Part32 t21[6]; int t21_id[6];
    Part24 t2; int t2_id;
    Part20n t3; int t3_id;
    Part76n t6; int t6_id;
    Part16n t13; int t13_id;
    short first_parts[3];
    short part_3;
    short part_4;
    short middle_parts[14];
    short tuned;
    short last_parts[7];
} CarSource;

static void GTMenuLoadCarPartsByGrade(CarSource *p, int id)
{
    CarRecord rec;
    Part76 *part76;
    Part12 *part12;
    Part16 *part16;
    Part36 *part36;
    Part20 *part20;
    Part12g *part12g;
    Part28 *part28;
    Part32 *part32;
    Body *body;
    Frame *frame;
    Bytes4 *b4;
    Bytes8 *b8;
    Bytes64 *b64;
    Bytes64 *bb;
    int n;
    int grade;
    int i;

    initialize_car_record_from_id(id, &rec);

    n = rec.fields[7];
    part76 = table_lookup_row(18, n);
    grade = part76->grade;
    p->engine[grade] = *part76;
    p->engine_id[grade] = n;
    for (i = 0; i < 3; i++) {
        n = find_car_part_row_by_kind(35 + i, id, 0);
        if (n >= 0) {
            part76 = table_lookup_row(18, n);
            p->engine[i + 1] = *part76;
            p->engine_id[i + 1] = n;
        }
    }

    n = rec.fields[0];
    part12 = table_lookup_row(0, n);
    grade = part12->grade;
    p->t0[grade] = *part12;
    p->t0_id[grade] = n;
    i = 0;
    while (i < 1) {
        n = find_car_part_row_by_kind(1 + i, id, 0);
        if (n >= 0) {
            part12 = table_lookup_row(0, n);
            p->t0[i + 1] = *part12;
            p->t0_id[i + 1] = n;
        }
        i++;
    }

    n = rec.fields[1];
    part16 = table_lookup_row(1, n);
    grade = part16->grade;
    p->t1[grade] = *part16;
    p->t1_id[grade] = n;
    for (i = 0; i < 1; i++) {
        n = find_car_part_row_by_kind(2 + i, id, 0);
        if (n >= 0) {
            part16 = table_lookup_row(1, n);
            p->t1[i + 1] = *part16;
            p->t1_id[i + 1] = n;
        }
    }

    n = rec.fields[9];
    body = table_lookup_row(22, n);
    p->body[0] = *body;
    p->body_id[0] = n;
    p->body[8] = *body;
    p->body_id[8] = n;
    p->body[9] = *body;
    p->body_id[9] = n;
    b4 = table_lookup_row(24, body->a);
    p->body_a[0] = *b4;
    p->body_a[8] = *b4;
    p->body_a[9] = *b4;
    bb = table_lookup_row(25, body->b);
    p->body_b[0] = *bb;
    b8 = table_lookup_row(26, body->c);
    p->body_c[0] = *b8;
    p->body_c[8] = *b8;
    p->body_c[9] = *b8;
    for (i = 0; i < 7; i++) {
        n = find_car_part_row_by_kind(39 + i, id, 0);
        if (n >= 0) {
            body = table_lookup_row(22, n);
            p->body[i + 1] = *body;
            p->body_id[i + 1] = n;
            p->body_a[i + 1] = *(Bytes4 *)table_lookup_row(24, body->a);
            bb = table_lookup_row(25, body->b);
            p->body_b[i + 1] = *bb;
            p->body_c[i + 1] = *(Bytes8 *)table_lookup_row(26, body->c);
        }
    }

    n = rec.fields[10];
    frame = table_lookup_row(23, n);
    p->frame[0] = *frame;
    p->frame_id[0] = n;
    p->frame[8] = *frame;
    p->frame_id[8] = n;
    p->frame[9] = *frame;
    p->frame_id[9] = n;
    b4 = table_lookup_row(24, frame->a);
    p->frame_a[0] = *b4;
    p->frame_a[8] = *b4;
    p->frame_a[9] = *b4;
    b64 = table_lookup_row(25, frame->b);
    p->frame_b[0] = *b64;
    p->frame_b[8] = *b64;
    p->frame_b[9] = *b64;
    for (i = 0; i < 7; i++) {
        n = find_car_part_row_by_kind(39 + i, id, 0);
        if (n >= 0) {
            frame = table_lookup_row(23, n);
            p->frame[i + 1] = *frame;
            p->frame_id[i + 1] = n;
            p->frame_a[i + 1] = *(Bytes4 *)table_lookup_row(24, frame->a);
            b64 = table_lookup_row(25, frame->b);
            p->frame_b[i + 1] = *b64;
        }
    }

    n = rec.fields[6];
    part36 = table_lookup_row(17, n);
    grade = part36->grade;
    p->t17[grade] = *part36;
    p->t17_id[grade] = n;
    for (i = 0; i < 3; i++) {
        n = find_car_part_row_by_kind(13 + i, id, 0);
        if (n >= 0) {
            part36 = table_lookup_row(17, n);
            p->t17[i + 1] = *part36;
            p->t17_id[i + 1] = n;
        }
    }

    n = rec.fields[20];
    part16 = table_lookup_row(15, n);
    grade = part16->grade;
    p->t15[grade] = *part16;
    p->t15_id[grade] = n;
    for (i = 0; i < 3; i++) {
        n = find_car_part_row_by_kind(3 + i, id, 0);
        if (n >= 0) {
            part16 = table_lookup_row(15, n);
            p->t15[i + 1] = *part16;
            p->t15_id[i + 1] = n;
        }
    }

    n = rec.fields[19];
    part12 = table_lookup_row(14, n);
    grade = part12->grade;
    p->t14[grade] = *part12;
    p->t14_id[grade] = n;
    for (i = 0; i < 3; i++) {
        n = find_car_part_row_by_kind(10 + i, id, 0);
        if (n >= 0) {
            part12 = table_lookup_row(14, n);
            p->t14[i + 1] = *part12;
            p->t14_id[i + 1] = n;
        }
    }

    n = rec.fields[21];
    part12 = table_lookup_row(16, n);
    grade = part12->grade;
    p->t16[grade] = *part12;
    p->t16_id[grade] = n;
    for (i = 0; i < 1; i++) {
        n = find_car_part_row_by_kind(33 + i, id, 0);
        if (n >= 0) {
            part12 = table_lookup_row(16, n);
            p->t16[i + 1] = *part12;
            p->t16_id[i + 1] = n;
        }
    }

    n = rec.fields[16];
    part12 = table_lookup_row(10, n);
    grade = part12->grade;
    p->t10[grade] = *part12;
    p->t10_id[grade] = n;
    for (i = 0; i < 1; i++) {
        n = find_car_part_row_by_kind(6 + i, id, 0);
        if (n >= 0) {
            part12 = table_lookup_row(10, n);
            p->t10[i + 1] = *part12;
            p->t10_id[i + 1] = n;
        }
    }

    n = rec.fields[13];
    part12 = table_lookup_row(7, n);
    grade = part12->grade;
    p->t7[grade] = *part12;
    p->t7_id[grade] = n;
    for (i = 0; i < 1; i++) {
        n = find_car_part_row_by_kind(32 + i, id, 0);
        if (n >= 0) {
            part12 = table_lookup_row(7, n);
            p->t7[i + 1] = *part12;
            p->t7_id[i + 1] = n;
        }
    }

    n = rec.fields[14];
    part12 = table_lookup_row(8, n);
    grade = part12->grade;
    p->t8[grade] = *part12;
    p->t8_id[grade] = n;
    for (i = 0; i < 1; i++) {
        n = find_car_part_row_by_kind(9 + i, id, 0);
        if (n >= 0) {
            part12 = table_lookup_row(8, n);
            p->t8[i + 1] = *part12;
            p->t8_id[i + 1] = n;
        }
    }

    n = rec.fields[17];
    part12 = table_lookup_row(11, n);
    grade = part12->grade;
    p->t11[grade] = *part12;
    p->t11_id[grade] = n;
    for (i = 0; i < 3; i++) {
        n = find_car_part_row_by_kind(29 + i, id, 0);
        if (n >= 0) {
            part12 = table_lookup_row(11, n);
            p->t11[i + 1] = *part12;
            p->t11_id[i + 1] = n;
        }
    }

    n = rec.fields[15];
    part12 = table_lookup_row(9, n);
    grade = part12->grade;
    p->t9[grade] = *part12;
    p->t9_id[grade] = n;
    for (i = 0; i < 1; i++) {
        n = find_car_part_row_by_kind(7 + i, id, 0);
        if (n >= 0) {
            part12 = table_lookup_row(9, n);
            p->t9[i + 1] = *part12;
            p->t9_id[i + 1] = n;
        }
    }

    n = rec.fields[18];
    part20 = table_lookup_row(12, n);
    grade = part20->grade;
    p->t12[grade] = *part20;
    p->t12_id[grade] = n;
    for (i = 0; i < 4; i++) {
        n = find_car_part_row_by_kind(46 + i, id, 0);
        if (n >= 0) {
            part20 = table_lookup_row(12, n);
            p->t12[i + 1] = *part20;
            p->t12_id[i + 1] = n;
        }
    }

    n = rec.fields[23];
    part12 = table_lookup_row(19, n);
    grade = part12->grade;
    p->t19[grade] = *part12;
    p->t19_id[grade] = n;
    for (i = 0; i < 2; i++) {
        n = find_car_part_row_by_kind(16 + i, id, 0);
        if (n >= 0) {
            part12 = table_lookup_row(19, n);
            p->t19[i + 1] = *part12;
            p->t19_id[i + 1] = n;
        }
    }

    n = rec.fields[22];
    part12 = table_lookup_row(20, n);
    grade = part12->grade;
    p->t20[grade] = *part12;
    p->t20_id[grade] = n;
    for (i = 0; i < 3; i++) {
        n = find_car_part_row_by_kind(26 + i, id, 0);
        if (n >= 0) {
            part12 = table_lookup_row(20, n);
            p->t20[i + 1] = *part12;
            p->t20_id[i + 1] = n;
        }
    }

    n = rec.fields[11];
    part12g = table_lookup_row(4, n);
    grade = part12g->grade;
    p->t4[grade] = *part12g;
    p->t4_id[grade] = n;
    for (i = 0; i < 3; i++) {
        n = find_car_part_row_by_kind(18 + i, id, 0);
        if (n >= 0) {
            part12g = table_lookup_row(4, n);
            p->t4[i + 1] = *part12g;
            p->t4_id[i + 1] = n;
        }
    }

    n = rec.fields[12];
    part28 = table_lookup_row(5, n);
    grade = part28->grade;
    p->t5[grade] = *part28;
    p->t5_id[grade] = n;
    for (i = 1; ; i++) {
        int sel;

        if (i >= 5)
            break;
        n = find_car_table5_row_by_variant(id, i, &sel);
        if (n >= 0) {
            part28 = table_lookup_row(5, n);
            p->t5[i] = *part28;
            p->t5_id[i] = n;
        }
    }

    n = rec.fields[24];
    part16 = table_lookup_row(27, n);
    grade = part16->grade;
    p->t27[grade] = *part16;
    p->t27_id[grade] = n;
    for (i = 0; i < 1; i++) {
        n = find_car_part_row_by_kind(i, id, 0);
        if (n >= 0) {
            part16 = table_lookup_row(27, n);
            p->t27[i + 1] = *part16;
            p->t27_id[i + 1] = n;
        }
    }

    n = rec.fields[25];
    part16 = table_lookup_row(28, n);
    grade = part16->grade;
    p->t28[grade] = *part16;
    p->t28_id[grade] = n;
    for (i = 0; i < 1; i++) {
        n = find_car_part_row_by_kind(38 + i, id, 0);
        if (n >= 0) {
            part16 = table_lookup_row(28, n);
            p->t28[i + 1] = *part16;
            p->t28_id[i + 1] = n;
        }
    }

    n = rec.fields[8];
    part32 = table_lookup_row(21, n);
    grade = part32->grade;
    p->t21[grade] = *part32;
    p->t21_id[grade] = n;
    for (i = 0; i < 5; i++) {
        n = find_car_part_row_by_kind(21 + i, id, 0);
        if (n >= 0) {
            part32 = table_lookup_row(21, n);
            p->t21[i + 1] = *part32;
            p->t21_id[i + 1] = n;
        }
    }

    n = rec.fields[2];
    p->t2 = *(Part24 *)table_lookup_row(2, n);
    p->t2_id = n;
    n = rec.fields[3];
    p->t3 = *(Part20n *)table_lookup_row(3, n);
    p->t3_id = n;
    n = rec.fields[4];
    p->t6 = *(Part76n *)table_lookup_row(6, n);
    p->t6_id = n;
    n = rec.fields[5];
    p->t13 = *(Part16n *)table_lookup_row(13, n);
    p->t13_id = n;
}

static void GTMenuLoadSetupAndPartGrades(unsigned int work, unsigned int settings)
{
    struct Setup {
        unsigned int id;
        unsigned short parts[26];
        unsigned char rest[76];
    };
    struct Car {
        struct Setup setup;
        unsigned char pad[5932];
        unsigned short values[27];
    };

    ((struct Car *)work)->setup = *(struct Setup *)settings;
    ((struct Car *)work)->values[0] = ((unsigned char *)table_lookup_row(18, ((struct Setup *)settings)->parts[7]))[8];
    ((struct Car *)work)->values[1] = ((unsigned char *)table_lookup_row(0, ((struct Setup *)settings)->parts[0]))[8];
    ((struct Car *)work)->values[2] = ((unsigned char *)table_lookup_row(1, ((struct Setup *)settings)->parts[1]))[8];
    ((struct Car *)work)->values[3] = ((unsigned char *)table_lookup_row(22, ((struct Setup *)settings)->parts[9]))[8];
    ((struct Car *)work)->values[4] = ((unsigned char *)table_lookup_row(23, ((struct Setup *)settings)->parts[10]))[4];
    ((struct Car *)work)->values[6] = ((unsigned char *)table_lookup_row(17, ((struct Setup *)settings)->parts[6]))[8];
    ((struct Car *)work)->values[7] = ((unsigned char *)table_lookup_row(15, ((struct Setup *)settings)->parts[20]))[8];
    ((struct Car *)work)->values[8] = ((unsigned char *)table_lookup_row(14, ((struct Setup *)settings)->parts[19]))[8];
    ((struct Car *)work)->values[9] = ((unsigned char *)table_lookup_row(16, ((struct Setup *)settings)->parts[21]))[8];
    ((struct Car *)work)->values[10] = ((unsigned char *)table_lookup_row(10, ((struct Setup *)settings)->parts[16]))[8];
    ((struct Car *)work)->values[11] = ((unsigned char *)table_lookup_row(7, ((struct Setup *)settings)->parts[13]))[8];
    ((struct Car *)work)->values[12] = ((unsigned char *)table_lookup_row(8, ((struct Setup *)settings)->parts[14]))[8];
    ((struct Car *)work)->values[13] = ((unsigned char *)table_lookup_row(11, ((struct Setup *)settings)->parts[17]))[8];
    ((struct Car *)work)->values[14] = ((unsigned char *)table_lookup_row(9, ((struct Setup *)settings)->parts[15]))[8];
    ((struct Car *)work)->values[15] = ((unsigned char *)table_lookup_row(12, ((struct Setup *)settings)->parts[18]))[8];
    ((struct Car *)work)->values[16] = ((unsigned char *)table_lookup_row(19, ((struct Setup *)settings)->parts[23]))[8];
    ((struct Car *)work)->values[17] = ((unsigned char *)table_lookup_row(20, ((struct Setup *)settings)->parts[22]))[8];
    ((struct Car *)work)->values[18] = ((unsigned char *)table_lookup_row(4, ((struct Setup *)settings)->parts[11]))[11];
    ((struct Car *)work)->values[19] = ((unsigned char *)table_lookup_row(5, ((struct Setup *)settings)->parts[12]))[14];
    ((struct Car *)work)->values[20] = ((unsigned char *)table_lookup_row(27, ((struct Setup *)settings)->parts[24]))[8];
    ((struct Car *)work)->values[21] = ((unsigned char *)table_lookup_row(28, ((struct Setup *)settings)->parts[25]))[8];
    ((struct Car *)work)->values[22] = ((unsigned char *)table_lookup_row(21, ((struct Setup *)settings)->parts[8]))[8];
    ((struct Car *)work)->values[23] = ((unsigned char *)table_lookup_row(2, ((struct Setup *)settings)->parts[2]))[8];
    ((struct Car *)work)->values[24] = 0;
    ((struct Car *)work)->values[25] = 0;
    ((struct Car *)work)->values[26] = ((unsigned char *)table_lookup_row(13, ((struct Setup *)settings)->parts[5]))[4];
}

extern void compute_car_performance_summary(void *, unsigned char *);

struct car_setup {
    unsigned int words[33];
};
struct garage_entry {
    unsigned int id;
    unsigned int variant;
    struct car_setup setup;
    unsigned char pad_8c[8];
    unsigned short field_94;
    unsigned short field_96;
    unsigned short power;
    unsigned char pad_9a[10];
};
struct car_state {
    struct car_setup setup;
    unsigned char pad_84[5970];
    short field_17d6;
};

static void GTMenuUpdateGarageSetupAndStats(struct garage_entry *entry, struct car_state *car)
{
    struct {
        unsigned short field_0;
        unsigned short power;
        unsigned short field_4;
        unsigned char field_6;
    } stats;
    int flag;
    unsigned short bits;

    entry->setup = car->setup;
    compute_car_performance_summary(car, (unsigned char *)&stats);
    bits = entry->power & 0xc000;
    entry->power = bits | stats.power;
    entry->field_96 = stats.field_4;
    bits = entry->field_94 & 0xe000;
    entry->field_94 = bits | stats.field_0;
    entry->field_94 = (entry->field_94 & 0x1fff) | (stats.field_6 << 13);
    flag = car->field_17d6 > 0;
    entry->power = (entry->power & 0x7fff) | (flag << 15);
}

int apply_car_part_selection();

static void GTMenuApplySetting6AndCopySetup(void *arg1, void *arg2)
{
    struct Record {
        unsigned int data[30];
        unsigned char pad[2];
        unsigned char flags;
        unsigned char tail[9];
    };
    struct Record *src = arg1;
    struct Record *dst = arg2;

    apply_car_part_selection(src, 6, *(short *)((char *)arg1 + 0x17bc));
    src->flags |= 0xc0;
    *dst = *src;
}

extern short g_gtmenu_current_garage_car_index;
int build_selected_car_part_refs();
extern void buildCarSettingsFromRecord();
int buildCarSettingsTable();

static void GTMenuMapPartToSettingAndGrade(int index, short *out)
{
    int first = 0;
    int group = 0;

    switch (index) {
    case 35:
    case 36:
    case 37:
        first = 35;
        group = 0;
        break;
    case 1:
        first = 1;
        group = 1;
        break;
    case 2:
        first = 2;
        group = 2;
        break;
    case 13:
    case 14:
    case 15:
        first = 13;
        group = 6;
        break;
    case 3:
    case 4:
    case 5:
        first = 3;
        group = 7;
        break;
    case 10:
    case 11:
    case 12:
        first = 10;
        group = 8;
        break;
    case 33:
        first = 33;
        group = 9;
        break;
    case 6:
        first = 6;
        group = 10;
        break;
    case 32:
        first = 32;
        group = 11;
        break;
    case 9:
        first = 9;
        group = 12;
        break;
    case 29:
    case 30:
    case 31:
        first = 29;
        group = 13;
        break;
    case 7:
        first = 7;
        group = 14;
        break;
    case 46:
    case 47:
    case 48:
    case 49:
        first = 46;
        group = 15;
        break;
    case 16:
    case 17:
        first = 16;
        group = 16;
        break;
    case 26:
    case 27:
    case 28:
        first = 26;
        group = 17;
        break;
    case 18:
    case 19:
    case 20:
        first = 18;
        group = 18;
        break;
    case 34:
        first = 34;
        group = 19;
        break;
    case 0:
        first = 0;
        group = 20;
        break;
    case 38:
        first = 38;
        group = 21;
        break;
    case 21:
    case 22:
    case 23:
    case 24:
    case 25:
        first = 21;
        group = 22;
        break;
    }
    out[1] = index - first + 1;
    out[0] = group;
}

extern RowGarage g_gtmenu_garage;

void GTMenuGarageCountLoop(void)
{
    int i = 0;
    int count = (short)g_gtmenu_garage.count;
    int more;

    do {
        more = i < count;
        i++;
    } while (more);
}

void GTMenuBuildCurrentCarSettings(void)
{
    unsigned char result[448];
    unsigned char table[448];
    unsigned char refs[200];
    struct Parts {
        int words[33];
    } parts;
    int i;

    if (g_gtmenu_current_garage_car_index < 0)
        return;

    for (i = sizeof(parts); --i >= 0; )
        ;
    build_selected_car_part_refs(g_gtmenu_car_parts_workspace, refs);
    buildCarSettingsTable(refs, table);
    parts = *(struct Parts *)g_gtmenu_car_parts_workspace;
    buildCarSettingsFromRecord(&parts, result);
    for (i = sizeof(result); --i >= 0; )
        ;
}

void GTMenuLoadGarageCarIntoRaceBlock(int index)
{
    unsigned char *base = &g_race_block_base;
    void *work = (void *)(((unsigned int)base + 0xc6c0) & ~3);
    RowGarage *garage = (RowGarage *)(base + 0x3c74);
    RowCar *car;

    GTMenuResetCarWork(work);
    car = &garage->cars[index];
    GTMenuLoadCarPartsByGrade(work, car->id);
    GTMenuLoadSetupAndPartGrades((unsigned int)work, (unsigned int)&car->mods);
}

extern unsigned char g_race_hud_second_record_base[];
static unsigned char s_gtmenu_two_column_text_layout[184] = {
    0, 0, 35, 0, 0, 0, 0, 0, 1, 0, 1, 0, 0, 0, 22, 0, 2, 0, 2,
    0, 0, 0, 44, 0, 3, 0, 39, 0, 0, 0, 66, 0, 4, 0, 39, 0, 0, 0,
    88, 0, 6, 0, 13, 0, 0, 0, 110, 0, 7, 0, 3, 0, 0, 0, 132, 0, 8,
    0, 10, 0, 0, 0, 154, 0, 9, 0, 33, 0, 0, 0, 176, 0, 10, 0, 6, 0,
    0, 0, 198, 0, 11, 0, 32, 0, 0, 0, 220, 0, 12, 0, 9, 0, 240, 0, 0,
    0, 13, 0, 29, 0, 240, 0, 22, 0, 14, 0, 7, 0, 240, 0, 44, 0, 15, 0,
    46, 0, 240, 0, 66, 0, 16, 0, 16, 0, 240, 0, 88, 0, 17, 0, 26, 0, 240,
    0, 110, 0, 18, 0, 18, 0, 240, 0, 132, 0, 19, 0, 34, 0, 240, 0, 154, 0,
    20, 0, 0, 0, 240, 0, 176, 0, 21, 0, 38, 0, 240, 0, 198, 0, 22, 0, 21,
    0, 240, 0, 220, 0, 255, 255, 0, 0, 0, 0, 0, 0,
};
static unsigned int GTMenuGetIndexedDisplayText(unsigned int);

static void GTMenuDrawInstalledPartLabels(void *context, int x, int y)
{
    struct Entry {
        short index, first, x, y;
    };
    unsigned char *base = g_race_hud_second_record_base;
    unsigned char *work = (unsigned char *)(((unsigned int)base + 280) & ~3);
    struct Entry *entry = (struct Entry *)s_gtmenu_two_column_text_layout;
    int index, value;

next:
    index = entry->index;
    if (index < 0)
        return;
    value = *(short *)(index * 2 + work + 6064);
    if (value > 0) {
        int text = GTMenuGetIndexedDisplayText(entry->first + value - 1);
        gtmenu_draw_wtext_left(context, text, x + entry->x, y + entry->y, 0x606060, 0);
    }
    entry++;
    goto next;
}

static void GTMenuPopulateGarageCarWork(int index, unsigned int row)
{
    unsigned char *base = &g_race_block_base;
    void *work = g_gtmenu_car_parts_workspace;
    RowGarage *garage = (RowGarage *)(row * sizeof(RowGarage) + 0x3c74 + base);
    RowCar *car;

    GTMenuResetCarWork(work);
    car = &garage->cars[index];
    GTMenuLoadCarPartsByGrade(work, car->id);
    GTMenuLoadSetupAndPartGrades((unsigned int)work, (unsigned int)&car->mods);
}

void GTMenuLoadGarageCarByRow(int arg1, unsigned int arg2)
{
    GTMenuPopulateGarageCarWork(arg1, arg2);
}

unsigned int GTMenu_GetCarSetup(void)
{
    return (unsigned int)g_gtmenu_car_parts_workspace;
}

int count_available_setting_16_upgrades();

unsigned int GTMenuHasSetting16Upgrades(void)
{
    return count_available_setting_16_upgrades(g_gtmenu_car_parts_workspace) > 0;
}


static unsigned int GTMenuCountSetting16Upgrades(void)
{
    return count_available_setting_16_upgrades(g_gtmenu_car_parts_workspace);
}

extern short g_gtmenu_part34_variant_index;

struct GTMenuUpgradeAvailabilityView {
    unsigned char pad_00[5492];
    unsigned int field_1574;
    unsigned char pad_1578[568];
    short field_17b0;
    short field_17b2;
    short field_17b4;
    unsigned char pad_17b6[6];
    short field_17bc;
    short field_17be;
    short field_17c0;
    short field_17c2;
    short field_17c4;
    short field_17c6;
    short field_17c8;
    short field_17ca;
    short field_17cc;
    short field_17ce;
    short field_17d0;
    short field_17d2;
    short field_17d4;
    short field_17d6;
    short field_17d8;
    short field_17da;
    short field_17dc;
};

unsigned int GTMenu_SelectFirstUpgradeValue(void)
{
    struct GTMenuUpgradeAvailabilityView *base = (struct GTMenuUpgradeAvailabilityView *)((unsigned char *)g_gtmenu_car_parts_workspace);
    unsigned int ret;

    count_available_setting_16_upgrades(base);
    ret = base->field_1574;
    g_gtmenu_part34_variant_index = 1;
    return ret;
}

extern int g_gtmenu_car_aspiration_code;

unsigned int GTMenu_SelectNextUpgradeValue(void)
{
    unsigned char *base = (unsigned char *)g_gtmenu_car_parts_workspace;
    int max = count_available_setting_16_upgrades(base);

    if (++g_gtmenu_part34_variant_index > max) {
        g_gtmenu_part34_variant_index = 1;
    }
    return *(unsigned int *)(base + g_gtmenu_part34_variant_index * 28 + 5464);
}

static unsigned int GTMenu_IsCurrentCarTurbo(void)
{
    unsigned int var1;

    var1 = *(unsigned char *)&g_gtmenu_car_aspiration_code == 0;
    return var1;
}

extern short g_gtmenu_car_race_mod_setting;

static unsigned int GTMenu_IsCurrentCarModified(void)
{
    unsigned int var1;

    var1 = (int)g_gtmenu_car_race_mod_setting > 0;
    return var1;
}

static unsigned int GTMenu_MeetsStockSettingsRequirement(void)
{
    struct GTMenuUpgradeAvailabilityView *base = (struct GTMenuUpgradeAvailabilityView *)((unsigned char *)g_gtmenu_car_parts_workspace);
    int ret = base->field_17b0 <= 0;

    if (base->field_17b2 > 0) {
        ret = 0;
    }
    if (base->field_17b4 > 0) {
        ret = 0;
    }
    if (base->field_17bc > 0) {
        ret = 0;
    }
    if (base->field_17be > 0) {
        ret = 0;
    }
    if (base->field_17c0 > 0) {
        ret = 0;
    }
    if (base->field_17c2 > 0) {
        ret = 0;
    }
    if (base->field_17c4 > 0) {
        ret = 0;
    }
    if (base->field_17c6 > 0) {
        ret = 0;
    }
    if (base->field_17c8 > 0) {
        ret = 0;
    }
    if (base->field_17ca > 0) {
        ret = 0;
    }
    if (base->field_17cc > 0) {
        ret = 0;
    }
    if (base->field_17ce > 0) {
        ret = 0;
    }
    if (base->field_17d0 > 0) {
        ret = 0;
    }
    if (base->field_17d2 > 0) {
        ret = 0;
    }
    if (base->field_17d4 > 0) {
        ret = 0;
    }
    if (base->field_17d6 > 0) {
        ret = 0;
    }
    if (base->field_17d8 > 0) {
        ret = 0;
    }
    if (base->field_17da > 0) {
        ret = 0;
    }
    if (base->field_17dc > 0) {
        ret = 0;
    }
    return ret;
}

static unsigned int GTMenu_HasCarModificationSetting(unsigned int car_id, void *settings)
{
    struct CarWork {
        unsigned char pad[6102];
        short field_17d6;
    };
    unsigned char *base = &g_race_block_base;
    struct CarWork *work = (struct CarWork *)(((unsigned int)base + 0x10bd8) & ~3);

    GTMenuResetCarWork(work);
    GTMenuLoadCarPartsByGrade(work, car_id);
    GTMenuLoadSetupAndPartGrades((unsigned int)work, (unsigned int)settings);
    GTMenuApplySetting6AndCopySetup(work, settings);
    return work->field_17d6 > 0;
}

int get_car_data_table_directory();
int table_directory_find_entry_by_key();

int GTMenu_GetCarPurchasePrice(unsigned int arg1, unsigned int arg2, unsigned int arg3, unsigned int arg4)
{
    unsigned int var1;
    unsigned int var2;
    unsigned int var3;

    var1 = get_car_data_table_directory(arg1, arg2, arg3, arg4);
    var2 = table_directory_find_entry_by_key(var1, 30, arg1);
    if (var2 != 0) {
        var3 = *(unsigned int *)(void *)(var2 + 68);
        return var3;
    }
    return 0;
}

static int s_gtmenu_car_lookup_ids[4] = { 2621479, 2752553, 2883627, -65491 };
int set_bitmap_bit_and_get_byte();
int find_car_part_row_by_kind();

static unsigned int GTMenu_BuildInitialCarPartFlags(unsigned int arg1, void *arg2, unsigned int arg3, unsigned int arg4)
{
    unsigned int data = get_car_data_table_directory(arg1, arg2, arg3, arg4);
    unsigned int entry = table_directory_find_entry_by_key(data, 30, arg1);
    int i, id;
    unsigned char *p;

    if (!*(unsigned char *)(entry + 64)) {
        return 0;
    }
    i = 6;
    for (p = (unsigned char *)arg2 + i; i >= 0; i--) {
        *p-- = 0;
    }
    for (i = 0; (id = ((short *)&s_gtmenu_car_lookup_ids[0])[i]) >= 0; i++) {
        if (find_car_part_row_by_kind(id, arg1, 0) >= 0) {
            set_bitmap_bit_and_get_byte(id, arg2);
        }
    }
    return (unsigned int)arg2;
}

int initialize_car_record_from_id();

static unsigned int GTMenu_IsCarTable17ValueBelowThree(unsigned int arg1)
{
    struct {
        unsigned char pad_0x0[16];
        unsigned short field_0x10;
        unsigned char pad_0x12[114];
    } settings;
    unsigned char *row;

    initialize_car_record_from_id(arg1, &settings);
    row = table_lookup_row(17, settings.field_0x10);
    return row[9] < 3;
}

int GTMenu_CheckCarPurchase(int arg0, int price, int player)
{
    struct garage_slot {
        short count;
        short pad_0x2;
        struct garage_entry entries[100];
        int credits;
        unsigned char pad_0x4018[16];
    };
    struct save_data {
        unsigned char pad[15476];
        struct garage_slot garages[2];
    };
    struct save_data *save = (struct save_data *)&g_race_block_base;
    struct garage_slot *garage = &save->garages[player];

    if (garage->credits < price) {
        return -1;
    }
    if (garage->count == 100) {
        return -2;
    }
    return 1;
}

struct MenuList;
struct CarSettings;

int GTMenu_PurchaseCar(unsigned int car_id, int color, int price, int player)
{
    struct garage_slot {
        short count;
        short pad_0x2;
        struct garage_entry entries[100];
        int credits;
        unsigned char pad_0x4018[16];
    };
    struct save_data {
        unsigned char pad[15476];
        struct garage_slot garages[2];
    };
    struct save_data *save = (struct save_data *)&g_race_block_base;
    int settings[33];
    unsigned char colors[8];
    struct garage_slot *garage;
    int flag_a;
    int flag_b;
    int success;
    unsigned char *color_ptr;

    garage = &save->garages[player];
    initialize_car_record_from_id(car_id, settings);
    flag_a = GTMenu_HasCarModificationSetting(car_id, settings);
    if (garage->credits < price) {
        return -1;
    }
    flag_b = GTMenu_IsCarTable17ValueBelowThree(car_id);
    color_ptr = ((unsigned char *(*)(unsigned int, void *))GTMenu_BuildInitialCarPartFlags)(car_id, colors);
    success = gtmenu_add_car_entry((struct MenuList *)garage, car_id, color, (struct CarSettings *)settings, price, flag_a, flag_b, color_ptr) == 1;
    if (success) {
        garage->credits -= price;
        return 1;
    }
    return -2;
}

unsigned int GTMenu_GetCarSalePrice(void)
{
    return 0;
}

extern unsigned int adjust_clamped_eight_digit_total(unsigned int arg1, unsigned int arg2);

void GTMenu_SellGarageCar(int index, int player)
{
    struct garage_entry {
        unsigned int car_id;
        unsigned char rest[160];
    };
    struct garage_slot {
        short count;
        short pad_0x2;
        struct garage_entry entries[100];
        int credits;
        unsigned char pad_0x4018[16];
    };
    struct save_data {
        unsigned char pad[15476];
        struct garage_slot garages[2];
    };
    struct save_data *save = (struct save_data *)&g_race_block_base;
    struct garage_slot *garage;
    struct garage_entry *entry;
    int price;

    garage = &save->garages[player];
    entry = &garage->entries[index];
    price = ((int (*)(unsigned int))GTMenu_GetCarPurchasePrice)(entry->car_id);
    gtmenu_remove_car_entry((struct MenuList *)garage, index);
    adjust_clamped_eight_digit_total((unsigned int)garage, price / 4);
}

int GTMenu_GetCarPartPrice(unsigned int arg1, unsigned int arg2)
{
    int result;

    if (find_car_part_row_by_kind(arg2, arg1, &result) < 0) {
        result = -1;
    }
    return result;
}

extern int g_race_prize_tally_total;

extern unsigned int GetCarPartOwnershipStatus(unsigned int, int);

int GTMenu_CheckPartPurchase(int index, int part, int player)
{
    struct garage_slot {
        short count;
        short pad_0x2;
        struct garage_entry entries[100];
        int credits;
        unsigned char pad_0x4018[16];
    };
    struct save_data {
        unsigned char pad[15476];
        struct garage_slot garages[2];
    };
    struct save_data *save = (struct save_data *)&g_race_block_base;
    struct garage_slot *garage = ({ struct garage_slot *slot = &save->garages[player]; slot; });
    struct garage_entry *entry = &garage->entries[index];
    int price;
    int owned;

    price = GTMenu_GetCarPartPrice(entry->id, part);
    if (find_car_part_row_by_kind(part, entry->id, 0) < 0)
        return -8;
    if (garage->credits < price)
        return -1;
    if (GetCarPartOwnershipStatus((unsigned int)entry, part))
        return -3;

    switch (part) {
    case 19:
        owned = GetCarPartOwnershipStatus((unsigned int)entry, 18) == 1;
        if (!owned)
            return -5;
        break;
    case 20:
        owned = GetCarPartOwnershipStatus((unsigned int)entry, 19) == 1;
        if (!owned)
            return -6;
        break;
    case 34:
        owned = GetCarPartOwnershipStatus((unsigned int)entry, 20) == 1;
        if (!owned)
            return -7;
        break;
    }
    return 1;
}

extern unsigned int set_record_bit_and_add_to_total(unsigned int, int, unsigned int);

int GTMenu_PurchaseCarPart(int index, int part, int player)
{
    struct garage_slot {
        short count;
        short pad_0x2;
        struct garage_entry entries[100];
        int credits;
        unsigned char pad_0x4018[16];
    };
    struct save_data {
        unsigned char pad[15476];
        struct garage_slot garages[2];
    };
    struct save_data *save = (struct save_data *)&g_race_block_base;
    struct garage_slot *garage = &save->garages[player];
    struct garage_entry *entry = &garage->entries[index];
    int price = GTMenu_GetCarPartPrice(entry->id, part);
    int result = GTMenu_CheckPartPurchase(index, part, player);

    if (result != 1)
        return result;
    set_record_bit_and_add_to_total((unsigned int)entry, part, price);
    garage->credits -= price;
    return 1;
}

int GTMenu_InstallCarPart(int index, int part, int player, unsigned int variant)
{
    struct garage_slot {
        short count;
        short pad_0x2;
        struct garage_entry entries[100];
        int credits;
        unsigned char pad_0x4018[16];
    };
    struct save_data {
        unsigned char pad[15476];
        struct garage_slot garages[2];
    };
    struct save_data *save = (struct save_data *)&g_race_block_base;
    struct garage_slot *garage = &save->garages[player];
    struct garage_entry *entry = &garage->entries[index];
    struct PartTable {
        char pad[5464];
        struct {
            unsigned int value;
            char rest[24];
        } rows[1];
    };
    unsigned int value;
    short pair[2];
    int owned = GetCarPartOwnershipStatus((unsigned int)entry, part) == 1;

    if (!owned)
        return -4;
    if (find_car_part_row_by_kind(part, entry->id, 0) < 0)
        return -8;

    switch (part) {
    case 34:
        apply_car_part_selection(g_gtmenu_car_parts_workspace, 19, g_gtmenu_part34_variant_index);
        value = ((struct PartTable *)g_gtmenu_car_parts_workspace)->rows[g_gtmenu_part34_variant_index].value;
        entry->variant = variant;
        *(unsigned int *)entry->pad_8c = value;
        GTMenuUpdateGarageSetupAndStats(&garage->entries[index], (struct car_state *)g_gtmenu_car_parts_workspace);
        break;
    case 39:
    case 40:
    case 41:
    case 42:
    case 43:
    case 44:
    case 45:
        apply_car_part_selection(g_gtmenu_car_parts_workspace, 3, part - 38);
        apply_car_part_selection(g_gtmenu_car_parts_workspace, 4, part - 38);
        GTMenuUpdateGarageSetupAndStats(&garage->entries[index], (struct car_state *)g_gtmenu_car_parts_workspace);
        break;
    default:
        GTMenuMapPartToSettingAndGrade(part, pair);
        apply_car_part_selection(g_gtmenu_car_parts_workspace, pair[0], pair[1]);
        GTMenuUpdateGarageSetupAndStats(&garage->entries[index], (struct car_state *)g_gtmenu_car_parts_workspace);
        break;
    }
    return 1;
}

extern void build_car_part_refs_with_override(void *, void *, int, int);

void GTMenu_GetCarPartSettingRefs(int index, int part, int player, void *refs)
{
    struct garage_slot {
        short count;
        short pad_0x2;
        struct garage_entry entries[100];
        int credits;
        unsigned char pad_0x4018[16];
    };
    struct save_data {
        unsigned char pad[15476];
        struct garage_slot garages[2];
    };
    struct save_data *save = (struct save_data *)&g_race_block_base;
    struct garage_slot *garage = &save->garages[player];
    struct garage_entry *entry;
    short pair[2];

    build_car_part_refs_with_override(g_gtmenu_car_parts_workspace, refs, -1, 0);
    entry = &garage->entries[index];
    if (find_car_part_row_by_kind(part, entry->id, 0) < 0)
        return;
    if (part < 46) {
        if (part >= 39)
            return;
    }
    GTMenuMapPartToSettingAndGrade(part, pair);
    build_car_part_refs_with_override(g_gtmenu_car_parts_workspace, refs, pair[0], pair[1]);
}

void GTMenu_UpdatePart45Installation(int index, unsigned int row, int mask)
{
    unsigned char *base = &g_race_block_base;
    RowGarage *garage = (RowGarage *)(row * sizeof(RowGarage) + 0x3c74 + base);
    RowCar *entry;
    short *car;

    GTMenuPopulateGarageCarWork(index, row);
    entry = &garage->cars[index];
    if (mask & GetCarPartOwnershipStatus((unsigned int)entry, 45)) {
        GTMenu_InstallCarPart(index, 45, 0, 0);
    } else {
        car = (short *)g_gtmenu_car_parts_workspace;
        if ((car[3035] == 7) | (car[3036] == 7)) {
            apply_car_part_selection(car, 3, 0);
            apply_car_part_selection(car, 4, 0);
            GTMenuUpdateGarageSetupAndStats((struct garage_entry *)entry, (struct car_state *)car);
        }
    }
}

struct MenuCarData;

int GTMenu_PurchaseGarageCarSetup(int index, unsigned int id, int price, int player)
{
    struct garage_slot {
        short count;
        short pad_0x2;
        struct garage_entry entries[100];
        int credits;
        unsigned char pad_0x4018[16];
    };
    struct save_data {
        unsigned char pad[15476];
        struct garage_slot garages[2];
    };
    struct save_data *save = (struct save_data *)&g_race_block_base;
    struct garage_slot *garage = &save->garages[player];
    int result = GTMenu_CheckPurchaseAmount(price, player);

    if (result != 1) {
        return result;
    }
    GTMenuLoadCarData((struct MenuCarData *)g_gtmenu_car_parts_workspace, GTMenuLookupCarDataById(id));
    GTMenuUpdateGarageSetupAndStats(&garage->entries[index], (struct car_state *)g_gtmenu_car_parts_workspace);
    garage->credits -= price;
    return 1;
}

int GTMenu_CheckPurchaseAmount(int price, int player)
{
    struct garage_slot {
        short count;
        short pad_0x2;
        unsigned char entries[100][164];
        int credits;
        unsigned char pad_0x4018[16];
    };
    struct save_data {
        unsigned char pad[15476];
        struct garage_slot garages[2];
    };
    struct save_data *save = (struct save_data *)&g_race_block_base;

    if (save->garages[player].credits < price) {
        return -1;
    }
    return 1;
}

static const char s_gtmenu_car_code_gb0cn[] = "gb0cn";
static const char s_gtmenu_car_code_gbc3n[] = "gbc3n";
static const char s_gtmenu_car_code_gbc8n[] = "gbc8n";
static const char s_gtmenu_car_code_gb28n[] = "gb28n";
static const char s_gtmenu_car_code_gb2cn[] = "gb2cn";
static const char s_gtmenu_car_code_gb52n[] = "gb52n";
static const char s_gtmenu_car_code_gb74n[] = "gb74n";
static const char s_gtmenu_car_code_gb84n[] = "gb84n";
const char *g_gtmenu_excluded_car_codes[9] = {
    s_gtmenu_car_code_gb0cn, s_gtmenu_car_code_gbc3n, s_gtmenu_car_code_gbc8n, s_gtmenu_car_code_gb28n, s_gtmenu_car_code_gb2cn,
    s_gtmenu_car_code_gb52n, s_gtmenu_car_code_gb74n, s_gtmenu_car_code_gb84n, 0,
};
extern unsigned int encode_five_character_code(char *);

int GTMenu_IsCarOutsideExclusionList(unsigned int id)
{
    int i = 0;
    char *entry;

    while ((entry = g_gtmenu_excluded_car_codes[i]) != 0) {
        if (id == encode_five_character_code(entry)) {
            return 0;
        }
        i++;
    }
    return 1;
}

unsigned int GTMenu_HasAtLeast50RacePrizes(void)
{
    unsigned int var1;

    var1 = *(int *)&g_race_prize_tally_total >= 50;
    return var1;
}

unsigned short g_gtmenu_missing_car_name[8] = { 'N', 'o', ' ', 'N', 'a', 'm', 'e', 0 };

static int s_gtmenu_car_flag_off_text = 0;
static int s_gtmenu_car_flag_on_text = 127;

unsigned int GTMenu_GetCarFlagText(unsigned int arg1)
{
    unsigned int result = (unsigned int)&s_gtmenu_car_flag_off_text;

    if (arg1)
        result = (unsigned int)&s_gtmenu_car_flag_on_text;
    return result;
}

extern int get_loaded_packed_text_entry();

int GTMenu_GetPrimaryCarText(int arg1)
{
    struct {
        char pad[60];
        unsigned short field_3c;
    } *entry;

    entry = (void *)table_directory_find_entry_by_key(get_car_data_table_directory(), 30, arg1);
    if (entry != 0) {
        return get_loaded_packed_text_entry(entry->field_3c);
    }
    return (int)g_gtmenu_missing_car_name;
}

int GTMenu_GetSecondaryCarText(int arg1)
{
    struct {
        char pad[62];
        unsigned short field_3e;
    } *entry;

    entry = (void *)table_directory_find_entry_by_key(get_car_data_table_directory(), 30, arg1);
    if (entry != 0) {
        return get_loaded_packed_text_entry(entry->field_3e);
    }
    return (int)g_gtmenu_missing_car_name;
}

extern int g_gtmenu_text_indices[25];
int get_loaded_packed_text_entry();

extern int get_car_variant_values_and_codes();

int GTMenuFindCarVariantIndex(int arg1, int arg2)
{
    int local0;
    signed char *arr;
    int count;
    int i;

    count = get_car_variant_values_and_codes(arg1, &local0, &arr);
    for (i = 0; i < count; i++) {
        if (arr[i] == arg2) {
            return i;
        }
    }
    return 0;
}

static unsigned int GTMenuGetIndexedDisplayText(unsigned int index)
{
    return get_loaded_packed_text_entry(((short *)&g_gtmenu_text_indices[0])[index]);
}

extern int crt_strcmp();

int get_packed_record_nibble();
#if GT2_LOCALE_WEST
const char g_gtmenu_prefix_pfl[4] = "PFL";
const char g_gtmenu_prefix_epl[4] = "EPL";

/* Reads the NUL-terminated strings "PFL" and "EPL" one byte at a time. */
static unsigned int GTMenuHasPFLOrEPLEventPrefix(unsigned int arg1)
{
    char buf[4];
    int i;

    for (i = 0; i < 3; i++) {
        buf[i] = ((char *)arg1)[i];
        if (((char *)arg1)[i] == '\0') {
            break;
        }
    }
    buf[i] = '\0';
    if (crt_strcmp(buf, g_gtmenu_prefix_pfl) == 0) {
        return 1;
    }
    return crt_strcmp(buf, g_gtmenu_prefix_epl) == 0;
}

static const char s_gtmenu_event_code_gjl0001[] = "GJL0001";
static const char s_gtmenu_event_code_gjl0002[] = "GJL0002";
static const char s_gtmenu_event_code_gjl0003[] = "GJL0003";
static const char s_gtmenu_event_code_gbl0001[] = "GBL0001";
static const char s_gtmenu_event_code_gbl0002[] = "GBL0002";
static const char s_gtmenu_event_code_gbl0003[] = "GBL0003";
static const char s_gtmenu_code_GFL0001[] = "GFL0001";
static const char s_gtmenu_code_GFL0002[] = "GFL0002";
static const char s_gtmenu_code_GGL0001[] = "GGL0001";
static const char s_gtmenu_code_GGL0002[] = "GGL0002";
static const char s_gtmenu_code_GGL0003[] = "GGL0003";
static const char s_gtmenu_code_GIL0001[] = "GIL0001";
static const char s_gtmenu_code_GIL0002[] = "GIL0002";
static const char s_gtmenu_code_GUL0001[] = "GUL0001";
static const char s_gtmenu_code_GUL0002[] = "GUL0002";
static const char s_gtmenu_code_GUL0003[] = "GUL0003";
const char *g_gtmenu_national_league_event_codes[17] = {
    s_gtmenu_event_code_gjl0001, s_gtmenu_event_code_gjl0002, s_gtmenu_event_code_gjl0003, s_gtmenu_event_code_gbl0001, s_gtmenu_event_code_gbl0002,
    s_gtmenu_event_code_gbl0003, s_gtmenu_code_GFL0001, s_gtmenu_code_GFL0002, s_gtmenu_code_GGL0001, s_gtmenu_code_GGL0002,
    s_gtmenu_code_GGL0003, s_gtmenu_code_GIL0001, s_gtmenu_code_GIL0002, s_gtmenu_code_GUL0001, s_gtmenu_code_GUL0002,
    s_gtmenu_code_GUL0003, 0,
};


static unsigned int GTMenuCheckPFLOrEPLPrerequisites(void)
{
    unsigned char *save = &g_race_block_base;
    unsigned char *state = save + 0xb8;
    unsigned int result = 1;
    int i;
    unsigned int id;

    for (i = 0; (id = ((unsigned int *)g_gtmenu_national_league_event_codes)[i]) != 0; i++) {
        unsigned int index = GTMenuFindEventIndexByName(id);
        if (get_packed_record_nibble(state, index) != 1) {
            result = 0;
        }
    }
    return result;
}

static const char s_gtmenu_code_PFL0001[] = "PFL0001";
static const char s_gtmenu_code_PFL0002[] = "PFL0002";
static const char s_gtmenu_code_PFL0003[] = "PFL0003";
static const char s_gtmenu_code_EPL0001[] = "EPL0001";
static const char s_gtmenu_code_EPL0002[] = "EPL0002";
static const char s_gtmenu_code_EPL0003[] = "EPL0003";
const char *g_gtmenu_pfl_epl_event_codes[7] = {
    s_gtmenu_code_PFL0001, s_gtmenu_code_PFL0002, s_gtmenu_code_PFL0003, s_gtmenu_code_EPL0001, s_gtmenu_code_EPL0002,
    s_gtmenu_code_EPL0003, 0,
};


static unsigned int GTMenuCheckGTWPrerequisites(void)
{
    unsigned char *save = &g_race_block_base;
    unsigned char *state = save + 0xb8;
    unsigned int result = 1;
    int i;
    unsigned int id;

    for (i = 0; (id = ((unsigned int *)g_gtmenu_pfl_epl_event_codes)[i]) != 0; i++) {
        unsigned int index = GTMenuFindEventIndexByName(id);
        if (get_packed_record_nibble(state, index) != 1) {
            result = 0;
        }
    }
    return result;
}

#endif

const char g_gtmenu_gtw_event_prefix[4] = "GTW";

unsigned int GTMenuHasGTWEventPrefix(unsigned int arg1)
{
    char buf[4];
    int i;

    for (i = 0; i < 3; i++) {
        buf[i] = ((char *)arg1)[i];
        if (((char *)arg1)[i] == '\0') {
            break;
        }
    }
    buf[i] = '\0';
    return crt_strcmp(buf, g_gtmenu_gtw_event_prefix) == 0;
}

unsigned int GTMenuHasLEventPrefix(unsigned int arg1)
{
    unsigned int var1;

    var1 = *(signed char *)(void *)arg1 == 76;
    return var1;
}

static const char s_gtmenu_g400_event_name[] = "G400";
static const char s_gtmenu_g1000_event_name[] = "G1000";
static const char s_gtmenu_gmax_event_name[] = "GMAX";
int crt_strcmp();

int GTMenuGetGEventIndex(const char *name)
{
    if (crt_strcmp(name, &s_gtmenu_g400_event_name[0]) == 0) {
        return 7;
    }
    if (crt_strcmp(name, &s_gtmenu_g1000_event_name[0]) == 0) {
        return 8;
    }
    if (crt_strcmp(name, &s_gtmenu_gmax_event_name[0]) == 0) {
        return 9;
    }
    return -1;
}

static const char s_gtmenu_free_race_prefix[] = "FREERACE";
static const char s_gtmenu_free_champ_prefix[] = "FREECHAMP";

unsigned int GTMenuIsFreeRaceOrChampionship(const char *name)
{
    char buf[64];
    int i;

    for (i = 0; i < 8; i++) {
        buf[i] = name[i];
        if (name[i] == '\0') {
            break;
        }
    }
    buf[i] = '\0';
    if (crt_strcmp(buf, s_gtmenu_free_race_prefix) == 0) {
        return 1;
    }
    for (i = 0; i < 9; i++) {
        buf[i] = name[i];
        if (name[i] == '\0') {
            break;
        }
    }
    buf[i] = '\0';
    return crt_strcmp(buf, s_gtmenu_free_champ_prefix) == 0;
}

static const char s_gtmenu_free_race_01_name[] = "FREERACE01";
static const char s_gtmenu_free_race_02_name[] = "FREERACE02";
static const char s_gtmenu_free_race_03_name[] = "FREERACE03";


unsigned int GTMenuGetFreeRaceIndex(const char *name)
{
    if (crt_strcmp(name, &s_gtmenu_free_race_01_name[0]) == 0) {
        return 0;
    }
    if (crt_strcmp(name, &s_gtmenu_free_race_02_name[0]) == 0) {
        return 1;
    }
    if (crt_strcmp(name, &s_gtmenu_free_race_03_name[0]) == 0) {
        return 2;
    }
    return 3;
}

extern const char *g_gtmenu_sorted_event_names[248];
extern int g_gtmenu_event_code_count;
extern short g_gtmenu_event_name_char_index[256];

void GTMenuBuildEventNameSearchIndex(void)
{
    short count = g_gtmenu_event_code_count;
    int i;

    for (i = 255; i >= 0; i--) {
        g_gtmenu_event_name_char_index[i] = count;
    }
    for (i = g_gtmenu_event_code_count - 1; i >= 0; i--) {
        int key = g_gtmenu_sorted_event_names[i][0];
        if (i < g_gtmenu_event_name_char_index[key]) {
            g_gtmenu_event_name_char_index[key] = i;
        }
    }
    for (i = 0; i < 256; i++) {
        if (g_gtmenu_event_name_char_index[i] >= g_gtmenu_event_code_count) {
            g_gtmenu_event_name_char_index[i] = 0;
        }
    }
}

unsigned int GTMenuFindEventIndexByName(char *name)
{
    int i;

    for (i = g_gtmenu_event_name_char_index[*name]; i < g_gtmenu_event_code_count; i++) {
        if (crt_strcmp(g_gtmenu_sorted_event_names[i], name) == 0)
            return i;
    }
    return 0;
}

static unsigned int GTMenuDecodeDecimalDigit(int arg1)
{
    unsigned int var1;

    var1 = arg1 - 48;
    if (var1 > 9) {
        return 0;
    }
    return var1;
}

int crt_strlen();

static void GTMenuCopyEventNameWithoutSuffix(char *dest, char *src)
{
    int len = crt_strlen(src) - 2;
    int i;

    for (i = 0; i < len; i++) {
        *dest++ = *src++;
    }
    *dest = '\0';
}

int g_gtmenu_numbered_event_key_format[2] = { 807760677, 25650 };
int crt_sprintf_gtos_alias();

static unsigned int GTMenuFormatNumberedEventName(void *arg1, void *arg2, unsigned int arg3)
{
    unsigned int var1;

    var1 = crt_sprintf_gtos_alias(arg1, &g_gtmenu_numbered_event_key_format[0], arg2, arg3);
    return var1;
}

static int GTMenuParseEventCountSuffix(char *name)
{
    int len = crt_strlen(name);
    int value;
    int i;
    char *suffix;

    if (len < 2)
        return 0;
    suffix = name + len - 2;
    value = 0;
    for (i = 0; i < 2; i++) {
        value *= 10;
        value += GTMenuDecodeDecimalDigit(*suffix++);
    }
    return value;
}

extern unsigned int clear_adjusted_values_record(void *);
extern int g_gtmenu_event_directory;
extern int disp_wait_vsync(int);
extern struct CarSpec *packed_directory_find_row_by_name();
extern signed char *packed_directory_get_name_entry();
extern unsigned int compute_name_key(const unsigned char *);

void GTMenuBuildEventList(void *list, char *name)
{
    struct EventList {
        short field_0;
        short count;
        unsigned int hashes[6];
        short flags[6];
        char names[6][16];
    };
    struct EventSpec {
        unsigned short field_0;
        unsigned short row;
        char pad[65];
        unsigned char flag;
    };
    char prefix[64];
    char key[64];
    unsigned int state;
    int group;
    int count, i;

    clear_adjusted_values_record(list);
    group = g_gtmenu_event_directory;
    state = disp_wait_vsync(0);
    GTMenuCopyEventNameWithoutSuffix(prefix, name);
    count = GTMenuParseEventCountSuffix(prefix);
    ((struct EventList *)list)->count = count;
    for (i = 0; i < count; i++) {
        struct EventSpec *spec;
        unsigned char *text;

        if (count > 1)
            GTMenuFormatNumberedEventName(key, prefix, i + 1);
        else
            strcpy(key, name);
        spec = (struct EventSpec *)packed_directory_find_row_by_name(group, key);
        text = (unsigned char *)packed_directory_get_name_entry(group, spec->row);
        if (crt_strcmp(text, "none") == 0)
            text = GTMenuPickRandomEventFallbackName(&state);
        ((struct EventList *)list)->flags[i] = spec->flag;
        ((struct EventList *)list)->hashes[i] = compute_name_key(text);
        strcpy(((struct EventList *)list)->names[i], key);
    }
}

struct GTMenuEventBattleWorkView {
    unsigned char pad_00[2];
    unsigned short field_02;
    unsigned char pad_04[24];
    unsigned char field_1c;
    unsigned char pad_1d[8971];
    unsigned short field_2328;
    unsigned short field_232a;
};

static void GTMenuClearEventPrizes(struct GTMenuEventBattleWorkView *arg1)
{
    int i;

    for (i = 5; i >= 0; i--)
        ((unsigned int *)arg1)[i + 1] = 0;
    arg1->field_1c = 0;
}

static const char s_gtmenu_license_lis_test_format[] = "LIS%02d";
static const char s_gtmenu_license_lia_test_format[] = "LIA%02d";
static const char s_gtmenu_license_lib_test_format[] = "LIB%02d";
static const char s_gtmenu_license_lic_test_format[] = "LIC%02d";
static const char s_gtmenu_license_lja_test_format[] = "LJA%02d";
static const char s_gtmenu_license_ljb_test_format[] = "LJB%02d";
const char *g_gtmenu_license_test_formats[6] = {
    s_gtmenu_license_lis_test_format, s_gtmenu_license_lia_test_format, s_gtmenu_license_lib_test_format, s_gtmenu_license_lic_test_format, s_gtmenu_license_lja_test_format,
    s_gtmenu_license_ljb_test_format,
};
static const char s_gtmenu_license_lis_prefix[] = "LIS";
static const char s_gtmenu_license_code_lia[] = "LIA";
static const char s_gtmenu_license_code_lib[] = "LIB";
static const char s_gtmenu_license_code_lic[] = "LIC";
static const char s_gtmenu_license_code_lja[] = "LJA";
static const char s_gtmenu_license_code_ljb[] = "LJB";
const char *g_gtmenu_license_test_prefixes[6] = {
    s_gtmenu_license_lis_prefix, s_gtmenu_license_code_lia, s_gtmenu_license_code_lib, s_gtmenu_license_code_lic, s_gtmenu_license_code_lja,
    s_gtmenu_license_code_ljb,
};


extern int crt_strcmp(const char *, const char *);
static int GTMenuFindPrizeEventPrefixIndex(const char *name)
{
    char prefix[16];
    int i, result = 0;

    strcpy(prefix, name);
    prefix[3] = 0;
    for (i = 0; i < 6; i++) {
        if (crt_strcmp(g_gtmenu_license_test_prefixes[i], prefix) == 0)
            result = i;
    }
    return result;
}

extern int next_seeded_random();

static inline void rng_seed(unsigned *rng, unsigned init)
{
    *rng = init;
}

void GTMenuLoadEventPrizes(struct GTMenuEventBattleWorkView *list, char *name)
{
    char prefix[64], key[64];
    int settings[33];
    unsigned char colors[8];
    unsigned seed;
    unsigned short *event;
    int *cars;
    int i, j, data;

    rng_seed(&seed, disp_wait_vsync(0));
    GTMenuClearEventPrizes(list);
    if (GTMenuHasLEventPrefix((unsigned)name)) {
        int index = GTMenuFindPrizeEventPrefixIndex(name);
        crt_sprintf_gtos_alias(key, g_gtmenu_license_test_formats[index], 0);
    } else {
        GTMenuCopyEventNameWithoutSuffix(prefix, name);
        if (GTMenuParseEventCountSuffix(prefix) > 1)
            GTMenuFormatNumberedEventName(key, prefix, 1);
        else
            strcpy(key, name);
    }
    event = GTMenuLookupEvent(key);
    ((int *)list)[0] = event[76] * 100;
    ((int *)list)[1] = event[60] * 100;
    ((int *)list)[2] = event[61] * 100;
    ((int *)list)[3] = event[62] * 100;
    ((int *)list)[4] = event[63] * 100;
    ((int *)list)[5] = event[64] * 100;
    ((int *)list)[6] = event[65] * 100;
    for (j = 5; j >= 0; j--)
        ;
    cars = (int *)(event + 66);
    data = get_car_data_table_directory();
    for (i = 0; ; i++) {
        void *palette;
        signed char *values;
        int id, count, value, price, a, b;
        unsigned char *ptr;
        if (i >= 4)
            return;
        id = *cars++;
        if (!id)
            return;
        count = get_car_variant_values_and_codes(id, &palette, &values);
        value = values[(unsigned)next_seeded_random(&seed) % count];
        initialize_car_record_from_id(id, settings);
        price = ((int *)table_directory_find_entry_by_key(data, 30, id))[17];
        a = GTMenu_HasCarModificationSetting(id, settings);
        b = GTMenu_IsCarTable17ValueBelowThree(id);
        ptr = ((unsigned char *(*)(unsigned int, void *))GTMenu_BuildInitialCarPartFlags)(id, colors);
        gtmenu_init_car_entry((struct CarMenuEntry *)((char *)list + 32 + i * 164),
                      id, id, value, (struct CarSettings *)settings, price, a, b, ptr);
        list->field_1c++;
    }
}

extern int g_gtmenu_requested_music_id;
extern short g_gtmenu_music_start_countdown;
extern short g_gtmenu_music_active;
unsigned int gtmenu_init_music();

unsigned int GTMenuInitMusicPlayback(unsigned int arg1, unsigned int arg2, unsigned int arg3, unsigned int arg4)
{
    unsigned int var1;

    *(unsigned int *)&g_gtmenu_requested_music_id = 0xffffffff;
    *(unsigned short *)&g_gtmenu_music_start_countdown = 0;
    *(unsigned short *)&g_gtmenu_music_active = 0;
    var1 = gtmenu_init_music(arg1, arg2, arg3, arg4);
    return var1;
}

static void GTMenuQueueMusicChange(int arg1)
{
    unsigned char var1;

    var1 = *(unsigned int *)&g_gtmenu_requested_music_id == arg1;
    if (var1) {
        return;
    }
    gtmenu_stop_music();
    *(int *)&g_gtmenu_requested_music_id = arg1;
    *(unsigned short *)&g_gtmenu_music_start_countdown = 2;
}

void GTMenuStopActiveMusic(void)
{
    unsigned char var1;

    var1 = g_gtmenu_music_active == 0;
    if (var1) {
        return;
    }
    gtmenu_stop_music();
    *(unsigned short *)&g_gtmenu_music_active = 0;
}

void GTMenuUpdateMusicChange(void)
{
    unsigned int var1;
    unsigned char var2;
    unsigned int var3;
    unsigned int var4;

    var1 = *(unsigned short *)&g_gtmenu_music_start_countdown;
    var2 = (int)g_gtmenu_music_start_countdown < 1;
    if (var2) {
        return;
    }
    var3 = var1 - 1;
    *(unsigned short *)&g_gtmenu_music_start_countdown -= 1;
    if (var3 << 16 != 0) {
        return;
    }
    var4 = *(unsigned int *)&g_gtmenu_requested_music_id;
    gtmenu_select_music(var4);
    *(unsigned short *)&g_gtmenu_music_active = 1;
}

static const char s_gtmenu_course_name_autumn[] = "autumn";
static const char s_gtmenu_course_name_grindel[] = "grindel";
static const char s_gtmenu_course_name_short[] = "short";
static const char s_gtmenu_course_name_circuit[] = "circuit";
static const char s_gtmenu_course_name_testline[] = "testline";
static const char s_gtmenu_course_name_laguna[] = "laguna";
static const char s_gtmenu_course_name_parma[] = "parma";
static const char s_gtmenu_course_name_new_parama_s[] = "new_paramaS";
static const char s_gtmenu_course_name_roma[] = "roma";
static const char s_gtmenu_course_name_roma_short[] = "roma_short";
static const char s_gtmenu_course_name_seattle[] = "seattle";
static const char s_gtmenu_course_seatt_s[] = "seatt_s";
static const char s_gtmenu_course_s_speed[] = "s_speed";
static const char s_gtmenu_course_tahiti_t[] = "tahiti_t";
static const char s_gtmenu_course_speed[] = "speed";
static const char s_gtmenu_course_mountain[] = "mountain";
static const char s_gtmenu_course_test_in2[] = "test_in2";
static const char s_gtmenu_course_sprint2[] = "sprint2";
static const char s_gtmenu_course_shortway[] = "shortway";
static const char s_gtmenu_course_roma_night[] = "roma_night";
static const char s_gtmenu_course_highway[] = "highway";
static const char s_gtmenu_course_rev_autumn[] = "rev_autumn";
static const char s_gtmenu_course_reverse[] = "reverse";
static const char s_gtmenu_course_rev_short[] = "rev_short";
static const char s_gtmenu_course_rev_circuit[] = "rev_circuit";
static const char s_gtmenu_course_rev_testline[] = "rev_testline";
static const char s_gtmenu_course_parma_rev[] = "parma_rev";
static const char s_gtmenu_course_new_parma_s_rev[] = "new_parmaS_rev";
static const char s_gtmenu_course_rev_roma[] = "rev_roma";
static const char s_gtmenu_course_rev_roma_short[] = "rev_roma_short";
static const char s_gtmenu_course_seattle_r[] = "seattle_r";
static const char s_gtmenu_course_seatt_s_r[] = "seatt_s_r";
static const char s_gtmenu_course_tahiti_t_rev[] = "tahiti_t_rev";
static const char s_gtmenu_course_rev_mountain[] = "rev_mountain";
static const char s_gtmenu_course_rev_test_in2[] = "rev_test_in2";
static const char s_gtmenu_course_rev_sprint2[] = "rev_sprint2";
static const char s_gtmenu_course_rshortway[] = "Rshortway";
static const char s_gtmenu_course_rev_roma_night[] = "rev_roma_night";
static const char s_gtmenu_course_rhighway[] = "Rhighway";
static const char s_gtmenu_license_lis_format[] = "LIS%02d";
static const char s_gtmenu_license_lia_format[] = "LIA%02d";
static const char s_gtmenu_license_lib_format[] = "LIB%02d";
static const char s_gtmenu_license_lic_format[] = "LIC%02d";
static const char s_gtmenu_license_lja_format[] = "LJA%02d";
static const char s_gtmenu_license_ljb_format[] = "LJB%02d";
static const char s_gtmenu_license_group_lis_prefix[] = "LIS";
static const char s_gtmenu_license_lia_prefix[] = "LIA";
static const char s_gtmenu_license_lib_prefix[] = "LIB";
static const char s_gtmenu_license_lic_prefix[] = "LIC";
static const char s_gtmenu_license_lja_prefix[] = "LJA";
static const char s_gtmenu_license_ljb_prefix[] = "LJB";
const char *g_gtmenu_random_course_names_and_license_formats[46] = {
    s_gtmenu_course_name_autumn, s_gtmenu_course_name_grindel, s_gtmenu_course_name_short, s_gtmenu_course_name_circuit, s_gtmenu_course_name_testline,
    s_gtmenu_course_name_laguna, s_gtmenu_course_name_parma, s_gtmenu_course_name_new_parama_s, s_gtmenu_course_name_roma, s_gtmenu_course_name_roma_short,
    s_gtmenu_course_name_seattle, s_gtmenu_course_seatt_s, s_gtmenu_course_s_speed, s_gtmenu_course_tahiti_t, s_gtmenu_course_speed,
    s_gtmenu_course_mountain, s_gtmenu_course_test_in2, s_gtmenu_course_sprint2, s_gtmenu_course_shortway, s_gtmenu_course_roma_night,
    s_gtmenu_course_highway, s_gtmenu_course_rev_autumn, s_gtmenu_course_reverse, s_gtmenu_course_rev_short, s_gtmenu_course_rev_circuit,
    s_gtmenu_course_rev_testline, s_gtmenu_course_parma_rev, s_gtmenu_course_new_parma_s_rev, s_gtmenu_course_rev_roma, s_gtmenu_course_rev_roma_short,
    s_gtmenu_course_seattle_r, s_gtmenu_course_seatt_s_r, s_gtmenu_course_tahiti_t_rev, s_gtmenu_course_rev_mountain, s_gtmenu_course_rev_test_in2,
    s_gtmenu_course_rev_sprint2, s_gtmenu_course_rshortway, s_gtmenu_course_rev_roma_night, s_gtmenu_course_rhighway, 0,
    /* The six license format strings follow the terminated course list. */
    s_gtmenu_license_lis_format, s_gtmenu_license_lia_format, s_gtmenu_license_lib_format, s_gtmenu_license_lic_format, s_gtmenu_license_lja_format, s_gtmenu_license_ljb_format,
};

const char *g_gtmenu_license_group_prefixes[6] = {
    s_gtmenu_license_group_lis_prefix, s_gtmenu_license_lia_prefix, s_gtmenu_license_lib_prefix, s_gtmenu_license_lic_prefix, s_gtmenu_license_lja_prefix, s_gtmenu_license_ljb_prefix,
};

/* The six event indices reference the same 248 names in lexical order. */
const char g_gtmenu_event_name_4wd0001[8] = "4WD0001";
const char g_gtmenu_event_name_4wd0002[8] = "4WD0002";
const char g_gtmenu_event_name_4wd0003[8] = "4WD0003";
const char g_gtmenu_event_name_7ln0001[8] = "7LN0001";
const char g_gtmenu_event_name_7lr0001[8] = "7LR0001";
const char g_gtmenu_event_name_80s0001[8] = "80S0001";
const char g_gtmenu_event_name_80s0002[8] = "80S0002";
const char g_gtmenu_event_name_80s0003[8] = "80S0003";
const char g_gtmenu_code_80S0004[8] = "80S0004";
const char g_gtmenu_code_80S0005[8] = "80S0005";
const char g_gtmenu_code_A1N0001[8] = "A1N0001";
const char g_gtmenu_code_A7N0001[8] = "A7N0001";
const char g_gtmenu_code_ADN0001[8] = "ADN0001";
const char g_gtmenu_code_ADR0001[8] = "ADR0001";
const char g_gtmenu_code_ARN0001[8] = "ARN0001";
const char g_gtmenu_code_ARR0001[8] = "ARR0001";
const char g_gtmenu_code_BMN0001[8] = "BMN0001";
const char g_gtmenu_code_BMR0001[8] = "BMR0001";
const char g_gtmenu_code_BRN0001[8] = "BRN0001";
const char g_gtmenu_code_BRR0001[8] = "BRR0001";
const char g_gtmenu_code_BVN0001[8] = "BVN0001";
const char g_gtmenu_code_BVR0001[8] = "BVR0001";
const char g_gtmenu_code_CBM0001[8] = "CBM0001";
const char g_gtmenu_code_CBM0002[8] = "CBM0002";
const char g_gtmenu_race_code_CBM0003[8] = "CBM0003";
const char g_gtmenu_race_code_CCN0001[8] = "CCN0001";
const char g_gtmenu_race_code_CCR0001[8] = "CCR0001";
const char g_gtmenu_race_code_DNN0001[8] = "DNN0001";
const char g_gtmenu_race_code_DNR0001[8] = "DNR0001";
const char g_gtmenu_race_code_DO20001[8] = "DO20001";
const char g_gtmenu_race_code_DO20002[8] = "DO20002";
const char g_gtmenu_race_code_DO20003[8] = "DO20003";
const char g_gtmenu_race_code_DO30001[8] = "DO30001";
const char g_gtmenu_race_code_DO30002[8] = "DO30002";
const char g_gtmenu_race_code_DO30003[8] = "DO30003";
const char g_gtmenu_race_code_DO70001[8] = "DO70001";
const char g_gtmenu_race_code_DO70002[8] = "DO70002";
const char g_gtmenu_race_code_DO70003[8] = "DO70003";
const char g_gtmenu_race_code_DOC0001[8] = "DOC0001";
const char g_gtmenu_race_code_DOC0002[8] = "DOC0002";
const char g_gtmenu_race_filename_doc0003[8] = "DOC0003";
const char g_gtmenu_race_filename_don0001[8] = "DON0001";
const char g_gtmenu_race_filename_don0002[8] = "DON0002";
const char g_gtmenu_race_filename_don0003[8] = "DON0003";
const char g_gtmenu_race_filename_dot0001[8] = "DOT0001";
const char g_gtmenu_race_filename_dot0002[8] = "DOT0002";
const char g_gtmenu_race_filename_dot0003[8] = "DOT0003";
const char g_gtmenu_race_filename_drc0001[8] = "DRC0001";
const char g_gtmenu_race_filename_drc0002[8] = "DRC0002";
const char g_gtmenu_race_filename_drc0003[8] = "DRC0003";
const char g_gtmenu_race_filename_drn0001[8] = "DRN0001";
const char g_gtmenu_race_filename_drn0002[8] = "DRN0002";
const char g_gtmenu_race_filename_drn0003[8] = "DRN0003";
const char g_gtmenu_race_filename_drt0001[8] = "DRT0001";
const char g_gtmenu_race_filename_drt0002[8] = "DRT0002";
const char g_gtmenu_race_filename_drt0003[8] = "DRT0003";
const char g_gtmenu_code_DVN0001[8] = "DVN0001";
const char g_gtmenu_code_DVR0001[8] = "DVR0001";
const char g_gtmenu_code_EFM0001[8] = "EFM0001";
const char g_gtmenu_code_EFN0001[8] = "EFN0001";
const char g_gtmenu_code_EFR0001[8] = "EFR0001";
const char g_gtmenu_code_EGV0001[8] = "EGV0001";
const char g_gtmenu_code_ELS0001[8] = "ELS0001";
const char g_gtmenu_code_EPL0001[8] = "EPL0001";
const char g_gtmenu_code_EPL0002[8] = "EPL0002";
const char g_gtmenu_code_EPL0003[8] = "EPL0003";
const char g_gtmenu_code_EPS0001[8] = "EPS0001";
const char g_gtmenu_code_ERM0001[8] = "ERM0001";
const char g_gtmenu_code_ES50001[8] = "ES50001";
const char g_gtmenu_code_EST0001[8] = "EST0001";
const char g_gtmenu_code_ETM0001[8] = "ETM0001";
const char g_gtmenu_code_FCN0001[8] = "FCN0001";
const char g_gtmenu_event_code_fcr0001[8] = "FCR0001";
const char g_gtmenu_event_code_ff_cup_1[8] = "FFC0001";
const char g_gtmenu_event_code_ff_cup_2[8] = "FFC0002";
const char g_gtmenu_event_code_ff_cup_3[8] = "FFC0003";
const char g_gtmenu_event_code_fpm0001[8] = "FPM0001";
const char g_gtmenu_event_code_fpn0001[8] = "FPN0001";
const char g_gtmenu_event_code_fpr0001[8] = "FPR0001";
const char g_gtmenu_event_code_fps0001[8] = "FPS0001";
const char g_gtmenu_event_code_frc0001[8] = "FRC0001";
const char g_gtmenu_event_code_frc0002[8] = "FRC0002";
const char g_gtmenu_event_code_frc0003[8] = "FRC0003";
const char g_gtmenu_event_code_freechamp0501[16] = "FREECHAMP0501";
const char g_gtmenu_event_code_freechamp0502[16] = "FREECHAMP0502";
const char g_gtmenu_event_code_freechamp0503[16] = "FREECHAMP0503";
const char g_gtmenu_event_code_freechamp0504[16] = "FREECHAMP0504";
const char g_gtmenu_event_code_freechamp0505[16] = "FREECHAMP0505";
const char g_gtmenu_event_code_freerace01[12] = "FREERACE01";
const char g_gtmenu_event_code_freerace02[12] = "FREERACE02";
const char g_gtmenu_event_code_freerace03[12] = "FREERACE03";
const char g_gtmenu_event_code_frn0001[8] = "FRN0001";
const char g_gtmenu_event_code_frr0001[8] = "FRR0001";
const char g_gtmenu_event_code_g1000[8] = "G1000";
const char g_gtmenu_event_code_g400[8] = "G400";
const char g_gtmenu_event_code_gan0001[8] = "GAN0001";
const char g_gtmenu_event_code_gar0001[8] = "GAR0001";
const char g_gtmenu_event_code_gbl0001[8] = "GBL0001";
const char g_gtmenu_event_code_gbl0002[8] = "GBL0002";
const char g_gtmenu_event_code_gbl0003[8] = "GBL0003";
const char g_gtmenu_event_code_gbn0001[8] = "GBN0001";
const char g_gtmenu_event_code_gcc0001[8] = "GCC0001";
const char g_gtmenu_event_code_gcc0002[8] = "GCC0002";
const char g_gtmenu_event_code_gcc0003[8] = "GCC0003";
const char g_gtmenu_code_gfl0001[8] = "GFL0001";
const char g_gtmenu_code_gfl0002[8] = "GFL0002";
const char g_gtmenu_code_ggl0001[8] = "GGL0001";
const char g_gtmenu_code_ggl0002[8] = "GGL0002";
const char g_gtmenu_code_ggl0003[8] = "GGL0003";
const char g_gtmenu_code_gil0001[8] = "GIL0001";
const char g_gtmenu_code_gil0002[8] = "GIL0002";
const char g_gtmenu_code_gjl0001[8] = "GJL0001";
const char g_gtmenu_code_gjl0002[8] = "GJL0002";
const char g_gtmenu_code_gjl0003[8] = "GJL0003";
const char g_gtmenu_code_gmax[8] = "GMAX";
const char g_gtmenu_code_gmn0001[8] = "GMN0001";
const char g_gtmenu_code_gmr0001[8] = "GMR0001";
const char g_gtmenu_code_gon0001[8] = "GON0001";
const char g_gtmenu_code_gor0001[8] = "GOR0001";
const char g_gtmenu_code_gt30501[8] = "GT30501";
const char g_gtmenu_code_GT30502[8] = "GT30502";
const char g_gtmenu_code_GT30503[8] = "GT30503";
const char g_gtmenu_code_GT30504[8] = "GT30504";
const char g_gtmenu_code_GT30505[8] = "GT30505";
const char g_gtmenu_code_GT50501[8] = "GT50501";
const char g_gtmenu_code_GT50502[8] = "GT50502";
const char g_gtmenu_code_GT50503[8] = "GT50503";
const char g_gtmenu_code_GT50504[8] = "GT50504";
const char g_gtmenu_code_GT50505[8] = "GT50505";
const char g_gtmenu_code_GTA0001[8] = "GTA0001";
const char g_gtmenu_code_GTA0002[8] = "GTA0002";
const char g_gtmenu_code_GTA0003[8] = "GTA0003";
const char g_gtmenu_code_GTA0004[8] = "GTA0004";
const char g_gtmenu_code_GTA0005[8] = "GTA0005";
const char g_gtmenu_code_GTC0001[8] = "GTC0001";
const char g_gtmenu_code_GTC0002[8] = "GTC0002";
const char g_gtmenu_code_GTC0003[8] = "GTC0003";
const char g_gtmenu_code_GTW0501[8] = "GTW0501";
const char g_gtmenu_code_GTW0502[8] = "GTW0502";
const char g_gtmenu_code_GTW0503[8] = "GTW0503";
const char g_gtmenu_code_GTW0504[8] = "GTW0504";
const char g_gtmenu_code_GTW0505[8] = "GTW0505";
const char g_gtmenu_code_GUL0001[8] = "GUL0001";
const char g_gtmenu_code_GUL0002[8] = "GUL0002";
const char g_gtmenu_code_GUL0003[8] = "GUL0003";
const char g_gtmenu_code_GVM0001[8] = "GVM0001";
const char g_gtmenu_code_GVN0001[8] = "GVN0001";
const char g_gtmenu_code_GVR0001[8] = "GVR0001";
const char g_gtmenu_code_GVS0001[8] = "GVS0001";
const char g_gtmenu_code_H2N0001[8] = "H2N0001";
const char g_gtmenu_code_H2R0001[8] = "H2R0001";
const char g_gtmenu_code_HBN0001[8] = "HBN0001";
const char g_gtmenu_code_HCN0001[8] = "HCN0001";
const char g_gtmenu_code_HCR0001[8] = "HCR0001";
const char g_gtmenu_code_HNN0001[8] = "HNN0001";
const char g_gtmenu_code_HRN0001[8] = "HRN0001";
const char g_gtmenu_code_HTC0001[8] = "HTC0001";
const char g_gtmenu_code_HTC0002[8] = "HTC0002";
const char g_gtmenu_code_HTC0003[8] = "HTC0003";
const char g_gtmenu_code_IAN0001[8] = "IAN0001";
const char g_gtmenu_code_IAR0001[8] = "IAR0001";
const char g_gtmenu_code_IIN0001[8] = "IIN0001";
const char g_gtmenu_code_IIR0001[8] = "IIR0001";
const char g_gtmenu_code_ILN0001[8] = "ILN0001";
const char g_gtmenu_code_ILR0001[8] = "ILR0001";
const char g_gtmenu_code_IOM0001[8] = "IOM0001";
const char g_gtmenu_code_ION0001[8] = "ION0001";
const char g_gtmenu_code_IOR0001[8] = "IOR0001";
const char g_gtmenu_code_IOS0001[8] = "IOS0001";
const char g_gtmenu_code_KZN0001[8] = "KZN0001";
const char g_gtmenu_code_KZR0001[8] = "KZR0001";
const char g_gtmenu_code_LIA00[8] = "LIA00";
const char g_gtmenu_code_LIB00[8] = "LIB00";
const char g_gtmenu_code_LIC00[8] = "LIC00";
const char g_gtmenu_code_LIS00[8] = "LIS00";
const char g_gtmenu_code_LJA00[8] = "LJA00";
const char g_gtmenu_code_LJB00[8] = "LJB00";
const char g_gtmenu_code_MEN0001[8] = "MEN0001";
const char g_gtmenu_code_MMN0001[8] = "MMN0001";
const char g_gtmenu_code_MMR0001[8] = "MMR0001";
const char g_gtmenu_code_MRC0001[8] = "MRC0001";
const char g_gtmenu_code_MRC0002[8] = "MRC0002";
const char g_gtmenu_code_MRC0003[8] = "MRC0003";
const char g_gtmenu_code_MSC0001[8] = "MSC0001";
const char g_gtmenu_code_MSC0002[8] = "MSC0002";
const char g_gtmenu_code_MSC0003[8] = "MSC0003";
const char g_gtmenu_code_N1N0001[8] = "N1N0001";
const char g_gtmenu_code_N1R0001[8] = "N1R0001";
const char g_gtmenu_code_NGN0001[8] = "NGN0001";
const char g_gtmenu_code_NGR0001[8] = "NGR0001";
const char g_gtmenu_code_NMN0001[8] = "NMN0001";
const char g_gtmenu_code_NMR0001[8] = "NMR0001";
const char g_gtmenu_code_NPN0001[8] = "NPN0001";
const char g_gtmenu_code_NSN0001[8] = "NSN0001";
const char g_gtmenu_code_PFL0001[8] = "PFL0001";
const char g_gtmenu_code_PFL0002[8] = "PFL0002";
const char g_gtmenu_code_PFL0003[8] = "PFL0003";
const char g_gtmenu_code_PSC0001[8] = "PSC0001";
const char g_gtmenu_code_PSC0002[8] = "PSC0002";
const char g_gtmenu_code_PSC0003[8] = "PSC0003";
const char g_gtmenu_code_Q2N0001[8] = "Q2N0001";
const char g_gtmenu_code_QMN0001[8] = "QMN0001";
const char g_gtmenu_code_QMR0001[8] = "QMR0001";
const char g_gtmenu_code_QSN0001[8] = "QSN0001";
const char g_gtmenu_code_QSR0001[8] = "QSR0001";
const char g_gtmenu_code_SAN0001[8] = "SAN0001";
const char g_gtmenu_code_SAR0001[8] = "SAR0001";
const char g_gtmenu_code_SIN0001[8] = "SIN0001";
const char g_gtmenu_code_SLS0001[8] = "SLS0001";
const char g_gtmenu_code_SLS0002[8] = "SLS0002";
const char g_gtmenu_code_SLS0003[8] = "SLS0003";
const char g_gtmenu_code_SND0001[8] = "SND0001";
const char g_gtmenu_code_SND0002[8] = "SND0002";
const char g_gtmenu_code_SND0003[8] = "SND0003";
const char g_gtmenu_code_STT0001[8] = "STT0001";
const char g_gtmenu_code_STT0002[8] = "STT0002";
const char g_gtmenu_code_STT0003[8] = "STT0003";
const char g_gtmenu_code_STT0004[8] = "STT0004";
const char g_gtmenu_code_STT0005[8] = "STT0005";
const char g_gtmenu_code_TAN0001[8] = "TAN0001";
const char g_gtmenu_code_TAR0001[8] = "TAR0001";
const char g_gtmenu_code_TCN0001[8] = "TCN0001";
const char g_gtmenu_code_TCN0002[8] = "TCN0002";
const char g_gtmenu_code_TCN0003[8] = "TCN0003";
const char g_gtmenu_code_TCT0001[8] = "TCT0001";
const char g_gtmenu_code_TCT0002[8] = "TCT0002";
const char g_gtmenu_code_TCT0003[8] = "TCT0003";
const char g_gtmenu_code_TLN0001[8] = "TLN0001";
const char g_gtmenu_code_TLR0001[8] = "TLR0001";
const char g_gtmenu_code_TMN0001[8] = "TMN0001";
const char g_gtmenu_code_TSN0001[8] = "TSN0001";
const char g_gtmenu_code_TVN0001[8] = "TVN0001";
const char g_gtmenu_code_TVR0001[8] = "TVR0001";
const char g_gtmenu_code_VTN0001[8] = "VTN0001";
const char g_gtmenu_code_VTR0001[8] = "VTR0001";
const char g_gtmenu_code_WGN0001[8] = "WGN0001";
const char g_gtmenu_code_WGN0002[8] = "WGN0002";
const char g_gtmenu_code_WGN0003[8] = "WGN0003";
const char g_gtmenu_code_WLK0001[8] = "WLK0001";
const char g_gtmenu_code_WLK0002[8] = "WLK0002";
const char g_gtmenu_code_WLK0003[8] = "WLK0003";
const char g_gtmenu_code_WOS0001[8] = "WOS0001";
const char g_gtmenu_code_WOS0002[8] = "WOS0002";
const char g_gtmenu_code_WOS0003[8] = "WOS0003";
const char g_gtmenu_code_XAN0001[8] = "XAN0001";
const char g_gtmenu_code_XAR0001[8] = "XAR0001";
const char g_gtmenu_code_XCN0001[8] = "XCN0001";
const char g_gtmenu_event_code_xcr0001[9] = "XCR0001";


const char *g_gtmenu_sorted_event_names[248] = {
    g_gtmenu_event_name_4wd0001, g_gtmenu_event_name_4wd0002, g_gtmenu_event_name_4wd0003, g_gtmenu_event_name_7ln0001, g_gtmenu_event_name_7lr0001, g_gtmenu_event_name_80s0001,
    g_gtmenu_event_name_80s0002, g_gtmenu_event_name_80s0003, g_gtmenu_code_80S0004, g_gtmenu_code_80S0005, g_gtmenu_code_A1N0001, g_gtmenu_code_A7N0001,
    g_gtmenu_code_ADN0001, g_gtmenu_code_ADR0001, g_gtmenu_code_ARN0001, g_gtmenu_code_ARR0001, g_gtmenu_code_BMN0001, g_gtmenu_code_BMR0001,
    g_gtmenu_code_BRN0001, g_gtmenu_code_BRR0001, g_gtmenu_code_BVN0001, g_gtmenu_code_BVR0001, g_gtmenu_code_CBM0001, g_gtmenu_code_CBM0002,
    g_gtmenu_race_code_CBM0003, g_gtmenu_race_code_CCN0001, g_gtmenu_race_code_CCR0001, g_gtmenu_race_code_DNN0001, g_gtmenu_race_code_DNR0001, g_gtmenu_race_code_DO20001,
    g_gtmenu_race_code_DO20002, g_gtmenu_race_code_DO20003, g_gtmenu_race_code_DO30001, g_gtmenu_race_code_DO30002, g_gtmenu_race_code_DO30003, g_gtmenu_race_code_DO70001,
    g_gtmenu_race_code_DO70002, g_gtmenu_race_code_DO70003, g_gtmenu_race_code_DOC0001, g_gtmenu_race_code_DOC0002, g_gtmenu_race_filename_doc0003, g_gtmenu_race_filename_don0001,
    g_gtmenu_race_filename_don0002, g_gtmenu_race_filename_don0003, g_gtmenu_race_filename_dot0001, g_gtmenu_race_filename_dot0002, g_gtmenu_race_filename_dot0003, g_gtmenu_race_filename_drc0001,
    g_gtmenu_race_filename_drc0002, g_gtmenu_race_filename_drc0003, g_gtmenu_race_filename_drn0001, g_gtmenu_race_filename_drn0002, g_gtmenu_race_filename_drn0003, g_gtmenu_race_filename_drt0001,
    g_gtmenu_race_filename_drt0002, g_gtmenu_race_filename_drt0003, g_gtmenu_code_DVN0001, g_gtmenu_code_DVR0001, g_gtmenu_code_EFM0001, g_gtmenu_code_EFN0001,
    g_gtmenu_code_EFR0001, g_gtmenu_code_EGV0001, g_gtmenu_code_ELS0001, g_gtmenu_code_EPL0001, g_gtmenu_code_EPL0002, g_gtmenu_code_EPL0003,
    g_gtmenu_code_EPS0001, g_gtmenu_code_ERM0001, g_gtmenu_code_ES50001, g_gtmenu_code_EST0001, g_gtmenu_code_ETM0001, g_gtmenu_code_FCN0001,
    g_gtmenu_event_code_fcr0001, g_gtmenu_event_code_ff_cup_1, g_gtmenu_event_code_ff_cup_2, g_gtmenu_event_code_ff_cup_3, g_gtmenu_event_code_fpm0001, g_gtmenu_event_code_fpn0001,
    g_gtmenu_event_code_fpr0001, g_gtmenu_event_code_fps0001, g_gtmenu_event_code_frc0001, g_gtmenu_event_code_frc0002, g_gtmenu_event_code_frc0003, g_gtmenu_event_code_freechamp0501,
    g_gtmenu_event_code_freechamp0502, g_gtmenu_event_code_freechamp0503, g_gtmenu_event_code_freechamp0504, g_gtmenu_event_code_freechamp0505, g_gtmenu_event_code_freerace01, g_gtmenu_event_code_freerace02,
    g_gtmenu_event_code_freerace03, g_gtmenu_event_code_frn0001, g_gtmenu_event_code_frr0001, g_gtmenu_event_code_g1000, g_gtmenu_event_code_g400, g_gtmenu_event_code_gan0001,
    g_gtmenu_event_code_gar0001, g_gtmenu_event_code_gbl0001, g_gtmenu_event_code_gbl0002, g_gtmenu_event_code_gbl0003, g_gtmenu_event_code_gbn0001, g_gtmenu_event_code_gcc0001,
    g_gtmenu_event_code_gcc0002, g_gtmenu_event_code_gcc0003, g_gtmenu_code_gfl0001, g_gtmenu_code_gfl0002, g_gtmenu_code_ggl0001, g_gtmenu_code_ggl0002,
    g_gtmenu_code_ggl0003, g_gtmenu_code_gil0001, g_gtmenu_code_gil0002, g_gtmenu_code_gjl0001, g_gtmenu_code_gjl0002, g_gtmenu_code_gjl0003,
    g_gtmenu_code_gmax, g_gtmenu_code_gmn0001, g_gtmenu_code_gmr0001, g_gtmenu_code_gon0001, g_gtmenu_code_gor0001, g_gtmenu_code_gt30501,
    g_gtmenu_code_GT30502, g_gtmenu_code_GT30503, g_gtmenu_code_GT30504, g_gtmenu_code_GT30505, g_gtmenu_code_GT50501, g_gtmenu_code_GT50502,
    g_gtmenu_code_GT50503, g_gtmenu_code_GT50504, g_gtmenu_code_GT50505, g_gtmenu_code_GTA0001, g_gtmenu_code_GTA0002, g_gtmenu_code_GTA0003,
    g_gtmenu_code_GTA0004, g_gtmenu_code_GTA0005, g_gtmenu_code_GTC0001, g_gtmenu_code_GTC0002, g_gtmenu_code_GTC0003, g_gtmenu_code_GTW0501,
    g_gtmenu_code_GTW0502, g_gtmenu_code_GTW0503, g_gtmenu_code_GTW0504, g_gtmenu_code_GTW0505, g_gtmenu_code_GUL0001, g_gtmenu_code_GUL0002,
    g_gtmenu_code_GUL0003, g_gtmenu_code_GVM0001, g_gtmenu_code_GVN0001, g_gtmenu_code_GVR0001, g_gtmenu_code_GVS0001, g_gtmenu_code_H2N0001,
    g_gtmenu_code_H2R0001, g_gtmenu_code_HBN0001, g_gtmenu_code_HCN0001, g_gtmenu_code_HCR0001, g_gtmenu_code_HNN0001, g_gtmenu_code_HRN0001,
    g_gtmenu_code_HTC0001, g_gtmenu_code_HTC0002, g_gtmenu_code_HTC0003, g_gtmenu_code_IAN0001, g_gtmenu_code_IAR0001, g_gtmenu_code_IIN0001,
    g_gtmenu_code_IIR0001, g_gtmenu_code_ILN0001, g_gtmenu_code_ILR0001, g_gtmenu_code_IOM0001, g_gtmenu_code_ION0001, g_gtmenu_code_IOR0001,
    g_gtmenu_code_IOS0001, g_gtmenu_code_KZN0001, g_gtmenu_code_KZR0001, g_gtmenu_code_LIA00, g_gtmenu_code_LIB00, g_gtmenu_code_LIC00,
    g_gtmenu_code_LIS00, g_gtmenu_code_LJA00, g_gtmenu_code_LJB00, g_gtmenu_code_MEN0001, g_gtmenu_code_MMN0001, g_gtmenu_code_MMR0001,
    g_gtmenu_code_MRC0001, g_gtmenu_code_MRC0002, g_gtmenu_code_MRC0003, g_gtmenu_code_MSC0001, g_gtmenu_code_MSC0002, g_gtmenu_code_MSC0003,
    g_gtmenu_code_N1N0001, g_gtmenu_code_N1R0001, g_gtmenu_code_NGN0001, g_gtmenu_code_NGR0001, g_gtmenu_code_NMN0001, g_gtmenu_code_NMR0001,
    g_gtmenu_code_NPN0001, g_gtmenu_code_NSN0001, g_gtmenu_code_PFL0001, g_gtmenu_code_PFL0002, g_gtmenu_code_PFL0003, g_gtmenu_code_PSC0001,
    g_gtmenu_code_PSC0002, g_gtmenu_code_PSC0003, g_gtmenu_code_Q2N0001, g_gtmenu_code_QMN0001, g_gtmenu_code_QMR0001, g_gtmenu_code_QSN0001,
    g_gtmenu_code_QSR0001, g_gtmenu_code_SAN0001, g_gtmenu_code_SAR0001, g_gtmenu_code_SIN0001, g_gtmenu_code_SLS0001, g_gtmenu_code_SLS0002,
    g_gtmenu_code_SLS0003, g_gtmenu_code_SND0001, g_gtmenu_code_SND0002, g_gtmenu_code_SND0003, g_gtmenu_code_STT0001, g_gtmenu_code_STT0002,
    g_gtmenu_code_STT0003, g_gtmenu_code_STT0004, g_gtmenu_code_STT0005, g_gtmenu_code_TAN0001, g_gtmenu_code_TAR0001, g_gtmenu_code_TCN0001,
    g_gtmenu_code_TCN0002, g_gtmenu_code_TCN0003, g_gtmenu_code_TCT0001, g_gtmenu_code_TCT0002, g_gtmenu_code_TCT0003, g_gtmenu_code_TLN0001,
    g_gtmenu_code_TLR0001, g_gtmenu_code_TMN0001, g_gtmenu_code_TSN0001, g_gtmenu_code_TVN0001, g_gtmenu_code_TVR0001, g_gtmenu_code_VTN0001,
    g_gtmenu_code_VTR0001, g_gtmenu_code_WGN0001, g_gtmenu_code_WGN0002, g_gtmenu_code_WGN0003, g_gtmenu_code_WLK0001, g_gtmenu_code_WLK0002,
    g_gtmenu_code_WLK0003, g_gtmenu_code_WOS0001, g_gtmenu_code_WOS0002, g_gtmenu_code_WOS0003, g_gtmenu_code_XAN0001, g_gtmenu_code_XAR0001,
    g_gtmenu_code_XCN0001, g_gtmenu_event_code_xcr0001,
};
int g_gtmenu_text_indices[25] = {
    65536, 196610, 327684, 458758, 589832, 720906, 851980, 983054, 1114128, 1245202,
    1376276, 1507350, 1638424, 1769498, 1900572, 2031646, 2162720, 2293794, 2424868, 2555942,
    2687016, 2818090, 2949164, 3080238, 3211312,
};
int g_gtmenu_event_code_count = 248;

int next_seeded_random();

void *GTMenuPickRandomEventFallbackName(unsigned int *state)
{
    unsigned int count = 0;

    while (((void **)g_gtmenu_random_course_names_and_license_formats)[count]) {
        count++;
    }
    return ((void **)g_gtmenu_random_course_names_and_license_formats)[next_seeded_random(state) % count];
}


static int GTMenuFindLicenseGroupByPrefix(unsigned int name)
{
    char prefix[16];
    int group = 0;
    int i;

    strcpy(prefix, name);
    prefix[3] = 0;
    for (i = 0; i < 6; i++) {
        if (crt_strcmp(g_gtmenu_license_group_prefixes[i], prefix) == 0)
            group = i;
    }
    return group;
}

extern int g_license_s_rank_records;

static unsigned int GTMenuIsLicenseGroupComplete(unsigned int group)
{
    struct Test {
        char field_0;
        char result;
        char pad[162];
    };
    unsigned int complete = 1;
    int i;
    unsigned char *save = &g_race_block_base;

    for (i = 0; ; i++) {
        struct Test *test = (struct Test *)(save + (group * 1640 + 0x1418));
        if (i >= 10) {
            break;
        }
        if (test[i].result == 0) {
            complete = 0;
        }
    }
    return complete;
}

static int GTMenuGetHighestCompletedLicenseGroup(void)
{
    if (GTMenuIsLicenseGroupComplete(0)) {
        return 0;
    }
    if (GTMenuIsLicenseGroupComplete(1)) {
        return 1;
    }
    if (GTMenuIsLicenseGroupComplete(2)) {
        return 2;
    }
    if (GTMenuIsLicenseGroupComplete(3)) {
        return 3;
    }
    if (GTMenuIsLicenseGroupComplete(4)) {
        return 4;
    }
    if (GTMenuIsLicenseGroupComplete(5)) {
        return 5;
    }
    return 6;
}

extern struct TableDirectory *override_table_directory;
extern void *table_directory_get_entry(struct TableDirectory *, int, int);

static unsigned int GTMenuGetEventAllowedCarList(int arg1)
{
    void *table = override_table_directory;
    int idx = arg1 - 1;

    if (idx < 0) {
        return 0;
    }
    return (unsigned int)table_directory_get_entry(table, 2, idx);
}

typedef struct {
    unsigned char pad_0x0[71];
    unsigned char field_0x47;
    unsigned char pad_0x48[45];
    unsigned char field_0x75;
    unsigned char field_0x76;
    unsigned char field_0x77;
    unsigned short field_0x78;
    unsigned short field_0x7a;
    unsigned short field_0x7c;
    unsigned short field_0x7e;
    unsigned short field_0x80;
    unsigned short field_0x82;
    unsigned char pad_0x84[18];
    unsigned short field_0x96;
    unsigned short field_0x98;
    unsigned char field_0x9a;
    unsigned char field_0x9b;
} GTMenuPackedEventRow;
struct CarSpec * packed_directory_find_row_by_name();

static unsigned int GTMenuLoadEventPrizesAndRequirements(struct MenuEvent *arg1, unsigned int arg2, unsigned int arg3, int arg4)
{
    unsigned int var1;
    GTMenuPackedEventRow *var2;
    unsigned int var10;
    unsigned int var11;
    unsigned int var12;
    unsigned int var13;
    unsigned short var14;
    unsigned int var15;
    unsigned int var16;
    unsigned short var18;
    unsigned int p;
    int count;

    var1 = *(unsigned int *)&g_gtmenu_event_directory;
    var2 = (GTMenuPackedEventRow *)packed_directory_find_row_by_name(var1, arg2);
    arg1->value = (unsigned int)var2->field_0x98 * 100;
    arg1->prizes[0] = (unsigned int)var2->field_0x78 * 100;
    arg1->prizes[1] = (unsigned int)var2->field_0x7a * 100;
    arg1->prizes[2] = (unsigned int)var2->field_0x7c * 100;
    arg1->prizes[3] = (unsigned int)var2->field_0x7e * 100;
    arg1->prizes[4] = (unsigned int)var2->field_0x80 * 100;
    arg1->prizes[5] = (unsigned int)var2->field_0x82 * 100;
    var10 = var2->field_0x76;
    var11 = var2->field_0x75;
    var12 = var2->field_0x47;
    var13 = var2->field_0x77;
    var14 = var2->field_0x96;
    var15 = var2->field_0x9a;
    var16 = var2->field_0x9b;
    var18 = arg1->flags;
    count = 0;
    arg1->first = arg4;
    arg1->count = 0;
    arg1->limit = var14;
    arg1->flags = ((((var18 & 0xfffe | var11) & 0xfff1 | var12 << 1) & 0xff8f | var13 << 4) & 0xfe7f | var15 << 7) & 0xf9ff | var16 << 9;
    p = GTMenuGetEventAllowedCarList(var10);
    if (p != 0) {
        int i;
        unsigned int *src = (unsigned int *)p;
        unsigned int *dst = (unsigned int *)((arg4 << 2) + arg3);
        for (i = 0; i < 32; i++) {
            unsigned int val = src[i];
            if (val == 0) {
                break;
            }
            dst[count] = val;
            count++;
        }
        arg1->count = count;
    }
    return count;
}

extern struct MenuEvent g_gtmenu_event_records[248];
extern int g_gtmenu_event_eligible_car_ids[1000];

void GTMenuBuildEventTables(void)
{
    int count = 0;
    int i;

    for (i = 0; i < 248; i++) {
        count += GTMenuLoadEventPrizesAndRequirements(&g_gtmenu_event_records[i],
                               g_gtmenu_sorted_event_names[i], (unsigned int)g_gtmenu_event_eligible_car_ids, count);
    }
}

unsigned int GTMenuGetEventPowerLimit(unsigned int arg1)
{
    struct Entry {
        char pad[30];
        short value;
        char tail[4];
    };
    unsigned int index = GTMenuFindEventIndexByName(arg1);
    const struct Entry *entry = (const struct Entry *)g_gtmenu_event_records + index;

    return entry->value;
}

unsigned int GTMenuEventRequiresPart45(unsigned int arg1)
{
    struct ReqFlags {
        unsigned short bit0 : 1;
        unsigned short license : 3;
        unsigned short drivetrain : 3;
        unsigned short aspiration : 2;
        unsigned short race_mod : 2;
    };
    struct Entry {
        char pad[28];
        struct ReqFlags flags;
        char tail[6];
    };
    unsigned int index = GTMenuFindEventIndexByName(arg1);
    const struct Entry *entry = (const struct Entry *)g_gtmenu_event_records + index;
    struct ReqFlags flags = entry->flags;
    const struct ReqFlags *req = &flags;

    return req->bit0;
}

unsigned int GTMenuEventAllowsMissingPart45(unsigned int arg1)
{
    struct ReqFlags {
        unsigned short bit0 : 1;
        unsigned short license : 3;
        unsigned short drivetrain : 3;
        unsigned short aspiration : 2;
        unsigned short race_mod : 2;
    };
    struct Entry {
        char pad[28];
        struct ReqFlags flags;
        char tail[6];
    };
    unsigned int index = GTMenuFindEventIndexByName(arg1);
    const struct Entry *entry = (const struct Entry *)g_gtmenu_event_records + index;
    struct ReqFlags flags = entry->flags;
    const struct ReqFlags *req = &flags;

    return req->bit0 ^ 1;
}

unsigned int GTMenuGetEventAspirationRequirement(unsigned int arg1)
{
    struct ReqFlags {
        unsigned short bits;
    };
    struct Entry {
        char pad[28];
        struct ReqFlags flags;
        char tail[6];
    };
    unsigned int index = GTMenuFindEventIndexByName(arg1);
    const struct Entry *entry = (const struct Entry *)g_gtmenu_event_records + index;
    struct ReqFlags flags = entry->flags;
    const struct ReqFlags *req = &flags;
    unsigned int result = 0;

    switch ((req->bits & 0x180) >> 7) {
    case 1:
        result = 1;
        break;
    case 2:
        result = 2;
        break;
    }
    return result;
}

static int GTMenuGetEventLicenseIndex(int index)
{
    struct ReqFlags {
        unsigned short bits;
    };
    struct Entry {
        char pad[28];
        struct ReqFlags flags;
        char tail[6];
    };
    const struct Entry *entry = (const struct Entry *)g_gtmenu_event_records + index;
    struct ReqFlags flags = entry->flags;
    const struct ReqFlags *req = &flags;
    int result = -1;

    switch ((req->bits & 0x0e) >> 1) {
    case 1:
        result = 5;
        break;
    case 2:
        result = 4;
        break;
    case 3:
        result = 3;
        break;
    case 4:
        result = 2;
        break;
    case 5:
        result = 1;
        break;
    case 6:
        result = 0;
        break;
    }
    return result;
}

static int GTMenuGetEventPowerLimitByIndex(unsigned int index)
{
    struct Entry {
        char pad[30];
        short value;
        char tail[4];
    };
    const struct Entry *entry = (struct Entry *)g_gtmenu_event_records + index;

    return entry->value;
}

int g_gtmenu_license_group_result_codes[6] = { -2147483627, -2147483626, -2147483628, -2147483630, -2147483629, -2147483629 };

static unsigned int GTMenuGetEventPrizeCredits(int index, int slot)
{
    struct Entry {
        unsigned int header;
        unsigned int values[6];
        char tail[8];
    };
    const struct Entry *entry = (const struct Entry *)g_gtmenu_event_records + index;

    return entry->values[slot];
}

static unsigned int GTMenuGetEventCreditValue(int index)
{
    struct Entry {
        unsigned int value;
        char tail[32];
    };
    const struct Entry *entry = (const struct Entry *)g_gtmenu_event_records + index;

    return entry->value;
}

int GTMenuCheckEventEntryEligibility(char *name, unsigned int *message)
{
    struct ReqFlags {
        unsigned short bits;
    };
    struct Entry {
        char pad[28];
        struct ReqFlags flags;
        short limit;
        unsigned short first;
        unsigned char count;
    };
    struct Car {
        int id;
        char pad[144];
        unsigned short drive;
        short unused;
        unsigned short power;
        char tail[10];
    };
    struct Garage {
        int header;
        struct Car cars[100];
        int unused;
        short current;
    };
    unsigned char *base = &g_race_block_base;
    struct Garage *garage = (struct Garage *)(base + 15476);
    int index = garage->current;
    int saved = index;
    struct Entry *entry;
    struct Car *car;
    int id, power, drive, license, modified, turbo, special, part;
#if !GT2_LOCALE_JP
    int passed;
#endif
    int i, first, count;
    struct ReqFlags flags1, flags2, flags3, flags4, flags5;
    const struct ReqFlags *req;

    *message = 0x80000002;
    if (index < 0)
        return -1;
#if !GT2_LOCALE_JP
    if (GTMenuHasPFLOrEPLEventPrefix((unsigned int)name)) {
        *message = 0x8000002f;
        passed = GTMenuCheckPFLOrEPLPrerequisites() == 1;
        if (!passed)
            return -9;
    }
    if (GTMenuHasGTWEventPrefix((unsigned int)name)) {
        *message = 0x80000030;
        passed = GTMenuCheckGTWPrerequisites() == 1;
        if (!passed)
            return -10;
    }
#endif
    entry = (struct Entry *)g_gtmenu_event_records + GTMenuFindEventIndexByName(name);
    car = &garage->cars[saved];
    id = car->id;
    power = car->power & 0x3fff;
    drive = car->drive >> 13;
    license = 6 - GTMenuGetHighestCompletedLicenseGroup();
    modified = GTMenu_IsCurrentCarModified();
    turbo = GTMenu_IsCurrentCarTurbo();
    special = GTMenu_MeetsStockSettingsRequirement();
    part = GetCarPartOwnershipStatus((unsigned int)car, 45);
    flags1 = entry->flags;
    req = &flags1;
    switch (req->bits & 1) {
    case 1:
        if (part)
            break;
        *message = 0x80000025;
        return -2;
    }
    flags2 = entry->flags;
    req = &flags2;
    switch ((req->bits & 0xe) >> 1) {
    case 0:
        break;
    case 1:
        if (license < 1) {
            *message = 0x80000013;
            return -3;
        }
        break;
    case 2:
        if (license < 2) {
            *message = 0x80000012;
            return -3;
        }
        break;
    case 3:
        if (license < 3) {
            *message = 0x80000014;
            return -3;
        }
        break;
    case 4:
        if (license < 4) {
            *message = 0x80000016;
            return -3;
        }
        break;
    case 5:
        if (license < 5) {
            *message = 0x80000015;
            return -3;
        }
        break;
    case 6:
        if (license < 6) {
            *message = 0x80000017;
            return -3;
        }
        break;
    }
    *message = 0x80000023;
    flags3 = entry->flags;
    req = &flags3;
    switch ((req->bits & 0x70) >> 4) {
    case 0:
        break;
    case 1:
        if (drive != 1)
            return -4;
        break;
    case 2:
        if (drive != 0)
            return -4;
        break;
    case 3:
        if (drive != 3)
            return -4;
        break;
    case 4:
        if (drive != 4)
            return -4;
        break;
    case 5:
        if (drive != 2)
            return -4;
        break;
    }
    flags4 = entry->flags;
    req = &flags4;
    switch ((req->bits & 0x180) >> 7) {
    case 0:
        break;
    case 1:
        *message = 0x80000026;
        if (!turbo)
            return -5;
        break;
    case 2:
        *message = 0x80000027;
        if (turbo)
            return -5;
        break;
    }
    *message = 0x8000001e;
    flags5 = entry->flags;
    req = &flags5;
    switch ((req->bits & 0x600) >> 9) {
    case 0:
        break;
    case 1:
        *message = 0x80000029;
        if (modified)
            return -6;
        break;
    case 2:
        *message = 0x80000028;
        if (!modified)
            return -6;
        break;
    case 3:
        *message = 0x8000002c;
        if (!special)
            return -6;
        break;
    }
    *message = 0x8000002b;
    if (entry->limit > 0 && power > entry->limit)
        return -7;
    *message = 0x8000001e;
    i = 0;
    count = entry->count;
    if (count > 0) {
        first = entry->first;
        for (;; i++) {
            if (i >= entry->count) goto denied;
            if (g_gtmenu_event_eligible_car_ids[first + i] == id)
                goto allowed;
        }
denied:
        return -8;
    }
allowed:
    *message = 0x8000001e;
    return 1;
}


unsigned int GTMenuCheckGroupPrerequisite(unsigned int name, unsigned int *result)
{
    int group = GTMenuFindLicenseGroupByPrefix(name);

    *result = (&g_gtmenu_license_group_result_codes[0])[group];
    if (group < 5) {
        int complete = GTMenuIsLicenseGroupComplete(group + 1) == 1;
        if (!complete)
            return -3;
    }
    return 1;
}

extern int g_gtmenu_total_race_count;


/* Race files are grouped by event and class. The names also occur
 * in the sorted event index above, in a different order. */
struct RaceFile { const char *name; int value; };

enum { race_file_base = GT2_RACE_FILE_BASE };

struct RaceFile g_gtmenu_race_file_map[28] = {
    { g_gtmenu_race_filename_don0001, race_file_base + 2 },
    { g_gtmenu_race_code_DO20001, race_file_base },
    { g_gtmenu_race_filename_dot0001, race_file_base + 6 },
    { g_gtmenu_race_code_DO30001, race_file_base + 1 },
    { g_gtmenu_race_code_DO70001, race_file_base + 8 },
    { g_gtmenu_race_code_DOC0001, race_file_base + 4 },
    { g_gtmenu_race_filename_drn0001, race_file_base + 3 },
    { g_gtmenu_race_filename_drt0001, race_file_base + 7 },
    { g_gtmenu_race_filename_drc0001, race_file_base + 5 },
    { g_gtmenu_race_filename_don0002, race_file_base + 11 },
    { g_gtmenu_race_code_DO20002, race_file_base + 9 },
    { g_gtmenu_race_filename_dot0002, race_file_base + 15 },
    { g_gtmenu_race_code_DO30002, race_file_base + 10 },
    { g_gtmenu_race_code_DO70002, race_file_base + 17 },
    { g_gtmenu_race_code_DOC0002, race_file_base + 13 },
    { g_gtmenu_race_filename_drn0002, race_file_base + 12 },
    { g_gtmenu_race_filename_drt0002, race_file_base + 16 },
    { g_gtmenu_race_filename_drc0002, race_file_base + 14 },
    { g_gtmenu_race_filename_don0003, race_file_base + 20 },
    { g_gtmenu_race_code_DO20003, race_file_base + 18 },
    { g_gtmenu_race_filename_dot0003, race_file_base + 24 },
    { g_gtmenu_race_code_DO30003, race_file_base + 19 },
    { g_gtmenu_race_code_DO70003, race_file_base + 26 },
    { g_gtmenu_race_filename_doc0003, race_file_base + 22 },
    { g_gtmenu_race_filename_drn0003, race_file_base + 21 },
    { g_gtmenu_race_filename_drt0003, race_file_base + 25 },
    { g_gtmenu_race_filename_drc0003, race_file_base + 23 },
    { 0, -1 },
};

int GTMenuLookupValueByName(const char *name)
{
    int i;

    for (i = 0; g_gtmenu_race_file_map[i].name; i++) {
        if (crt_strcmp(name, g_gtmenu_race_file_map[i].name) == 0) {
            return g_gtmenu_race_file_map[i].value;
        }
    }
#if GT2_US_ARCADE
    return 151;
#elif GT2_EARLY_JP_ARCADE_LAYOUT
    return 55;
#else
    return 166;
#endif
}

static unsigned int GTMenuGetRaceCount(void)
{
    unsigned int var1;

    var1 = *(unsigned int *)&g_gtmenu_total_race_count;
    return var1;
}

extern int g_gtmenu_total_win_count;

static unsigned int GTMenuGetWinCount(void)
{
    unsigned int var1;

    var1 = *(unsigned int *)&g_gtmenu_total_win_count;
    return var1;
}

static unsigned int GTMenuGetWinPercentageHundredths(void)
{
    unsigned int wins = GTMenuGetWinCount();
    unsigned int races = GTMenuGetRaceCount();

    if (races == 0)
        return 0;
    if (wins > 429496u)
        wins = 429496u;
    return wins * 10000 / races;
}

static unsigned int GTMenuGetRaceStatRatioHundredths(void)
{
    struct StatPair {
        char pad[0x50];
        unsigned int num;
        unsigned int den;
    };
    unsigned char *base = &g_race_block_base;
    struct StatPair *s = (struct StatPair *)(base + 184);
    unsigned int den = s->den;
    unsigned int num = s->num;

    if (den == 0)
        return 0;
    return num * 100 / den;
}

static int GTMenuGetCompletionPercentHundredths(void)
{
    int i;
    int count = 0;
    unsigned char *base = &g_race_block_base;
    unsigned char *state = base + 184;

    for (i = 0; i < g_gtmenu_event_code_count; i++) {
        if (get_packed_record_nibble(state, i) == 1)
            count++;
    }
#if GT2_NTSC_ARCADE
    return count * 10000 / (g_gtmenu_event_code_count - 25);
#else
    return count * 10000 / (g_gtmenu_event_code_count - 29);
#endif
}

static unsigned int GTMenuGetSavedSplitCredits(unsigned int *first, unsigned int *second)
{
    struct PairState {
        char pad[0x58];
        unsigned int first;
        unsigned int second;
    };
    unsigned char *base = &g_race_block_base;
    struct PairState *state = (struct PairState *)(base + 184);

    *first = state->first;
    *second = state->second;
    return *second;
}

static int GTMenuGetGarageCarCount(void)
{
    return (short)g_gtmenu_garage.count;
}

static void GTMenuSumGarageCarCredits(unsigned int *high, unsigned int *low)
{
    struct GarageEntry {
        unsigned char pad[144];
        unsigned int field_90;
        unsigned char pad94[16];
    };
    struct Garage {
        short count;
        short pad2;
        struct GarageEntry entries[100];
    };
    unsigned char *base = &g_race_block_base;
    struct Garage *garage = (struct Garage *)(base + 15476);
    unsigned int hi, lo;
    int i;

    i = hi = lo = 0;
    for (; ; i++) {
        struct GarageEntry *entry;
        if (i >= garage->count)
            break;
        entry = &garage->entries[i];
        lo += entry->field_90;
        if (lo > 100000000) {
            hi++;
            lo -= 100000000;
        }
    }
    *high = hi;
    *low = lo;
}

static int GTMenuFindMostPowerfulGarageCarIndex(void)
{
    struct garage_slot {
        short count;
        short pad_0x2;
        struct garage_entry entries[100];
    };
    unsigned char *base = &g_race_block_base;
    struct garage_slot *garage = (struct garage_slot *)(base + 15476);
    int best = -1;
    int max_power = 0;
    int i;

    for (i = 0; ; i++) {
        struct garage_entry *entry;
        int power;
        if (i >= garage->count)
            break;
        entry = &garage->entries[i];
        power = entry->power & 0x3fff;
        if (power > max_power) {
            max_power = power;
            best = i;
        }
    }
    return best;
}

static int GTMenuCountLicenseTestsByGrade(int type)
{
    struct Record {
        char pad;
        signed char type;
        char rest[162];
    };
    struct Save {
        char pad[5144];
        struct Record records[6][10];
    };
    int count = 0;
    int i, j;

    for (i = 0; ; i++) {
        struct Save *save;
        struct Record *row;
        if (i >= 6)
            break;
        save = (struct Save *)&g_race_block_base;
        row = save->records[i];
        for (j = 0; ; j++) {
            struct Record *record;
            if (j >= 10)
                break;
            record = &row[j];
            if (record->type == type)
                count++;
        }
    }
    return count;
}

static int battle_compute_car_sort_key(int x, int value)
{
    int result = 35001;
    int square = x * x;
    int scaled = value * 300000;
    if (square > 0)
        result = scaled / square;
    return result;
}

static void battle_set_clamped_car_sort_key(struct GTMenuEventBattleWorkView *arg1, unsigned int arg2)
{
    if (arg2 >= 0xffff) {
        arg2 = 0xfffe;
    }
    arg1->field_02 = arg2;
}

static void battle_pack_car_flags(unsigned int arg1, unsigned int arg2, unsigned int arg3, unsigned int arg4)
{
    unsigned int var1;
    unsigned char var2;

    var1 = arg1 + 4;
    var2 = (((unsigned int)*(unsigned char *)(void *)var1 & 254 | arg2) & 241 | arg3 << 1) & 239 | arg4 << 4;
    *(unsigned char *)(void *)var1 = var2;
}

void battle_work_init(struct GTMenuEventBattleWorkView *arg1)
{
    unsigned int var1;
    unsigned short var2;

    var1 = *(unsigned int *)&override_table_directory;
    arg1->field_2328 = 0;
    var2 = *(unsigned short *)(void *)(var1 + 22);
    arg1->field_232a = var2;
}

extern void *resolve_packed_event_row(int model);
extern void build_packed_car_record_with_overrides(void *source, int *dest);
extern unsigned short compute_car_max_power(void *spec, unsigned short *dyno);

int battle_step_load(void *data)
{
    struct LoadWork {
        unsigned char entries[1500][6];
        short cur_step;
        short total_steps;
    } *work = data;
    int settings[34];
    unsigned char spec[448];
    unsigned short dyno[54];
    int done = 1;

    if (work->cur_step < work->total_steps) {
        unsigned char *entry = work->entries[work->cur_step];
        unsigned char *row;
        int flag;
        int power;

        build_packed_car_record_with_overrides(resolve_packed_event_row(work->cur_step + 1), settings);
        buildCarSettingsFromRecord(settings, spec);
        compute_car_max_power(spec, dyno);
        row = table_lookup_row(5, ((unsigned short *)settings)[14]);
        flag = row[14] != 0;
        power = dyno[0];
        entry[0] = power / 10;
        battle_set_clamped_car_sort_key((unsigned int)entry, battle_compute_car_sort_key(dyno[0], *(short *)(spec + 90)));
        battle_pack_car_flags((unsigned int)entry, flag, spec[138], ((unsigned char *)settings)[84] == 0);
        work->cur_step++;
        done = 0;
    }
    return done;
}

struct BattleWork {
    struct BattleEntry {
        short field_0;
        unsigned short key;
        short field_4;
    } entries[1500];
    short cur_step;
    short total_steps;
    short slots[1500];
};

static void battle_insert_slot_by_key(struct BattleWork *work, int index, int count)
{
    int low = 0;
    int high = count;
    int pos = count;
    int key = (work->entries + index)->key;

    if (pos > 0) {
        while (1) {
            pos = (low + high) >> 1;
            if (key < (work->entries + work->slots[pos])->key) {
                if (low == pos) {
                    break;
                }
                high = pos;
            } else {
                if (low == pos) {
                    pos = high;
                    break;
                }
                low = pos;
            }
        }
    }
    while (pos < count) {
        work->slots[count] = work->slots[count - 1];
        count--;
    }
    work->slots[pos] = index;
}

void battle_step_prepare(struct BattleWork *work)
{
    int k;
    int i;
    int count = 0;

    for (k = 0; k < work->total_steps; k++) {
        work->slots[k] = -1;
    }
    for (i = 0; i < work->total_steps; i++) {
        battle_insert_slot_by_key(work, i, count);
        count++;
    }
}

int get_car_variant_values_and_codes();

void battle_step_finalize(struct BattleWork *work, void *res_a, void *res_b, int limit, int offset)
{
    int off = offset;
    struct Request { short x, value; char flag; } *req = res_a;
    struct Result { int count; short slots[1500]; };
    int pos, i, index, count;
    int key = battle_compute_car_sort_key(req->x, req->value);
    int flag, max;
    max = limit - off;
    flag = req->flag != 0;
    pos = 0;
    for (;;) {
        {
            int n = work->total_steps;
            if (pos >= n) break;
        }
        if (key < (work->entries + work->slots[pos])->key)
            break;
        pos++;
    }
    pos -= off;
    if (pos < 0)
        pos = 0;
    if (pos >= work->total_steps)
        pos = work->total_steps - 1;
    count = 0;
    for (i = pos; ; i--) {
        {
            int n = i;
            if (n < 0) break;
        }
        index = work->slots[i];
        if (!flag) {
            if (!(*(unsigned char *)&work->entries[index].field_4 & 1))
                ((struct Result *)res_b)->slots[count++] = index;
        } else {
            if (*(unsigned char *)&work->entries[index].field_4 & 1)
                ((struct Result *)res_b)->slots[count++] = index;
        }
        if (count >= max) {
            ((struct Result *)res_b)->count = count;
            return;
        }
    }
    for (i = pos; ; i++) {
        {
            int n = work->total_steps;
            if (i >= n) break;
        }
        index = work->slots[i];
        if (!flag) {
            if (!(*(unsigned char *)&work->entries[index].field_4 & 1))
                ((struct Result *)res_b)->slots[count++] = index;
        } else {
            if (*(unsigned char *)&work->entries[index].field_4 & 1)
                ((struct Result *)res_b)->slots[count++] = index;
        }
        if (count >= max)
            break;
    }
    ((struct Result *)res_b)->count = count;
}

unsigned int GTMenuGetPreviewCarVariantCode(CarPaletteState *arg1)
{
    int local_10;
    char *local_c;
    int ret;

    ret = 45;
    if (arg1->field_0x1c != 0) {
        get_car_variant_values_and_codes(arg1->field_0xc, &local_10, &local_c);
        ret = local_c[arg1->field_0x11];
    }
    return ret;
}

static void GTMenuCopyPreviewCarVariantText(CarPaletteState *state, unsigned int arg2)
{
    *(short *)arg2 = 0;
    if (state->field_0x1c != 0) {
        unsigned int val = GTMenuGetPreviewCarVariantCode(state);
        GTMenuCopyCarVariantText(arg2, state->field_0xc, val);
    }
}

typedef struct {
    unsigned char pad_0x0[28];
    unsigned char field_0x1c;
    unsigned char pad_0x1d[7];
    void *field_0x24;
} GTMenuCarPreviewColorCountView;

static int GTMenuGetPreviewCarColorCount(GTMenuCarPreviewColorCountView *arg1)
{
    if (*(signed char *)&arg1->field_0x1c == 0) {
        return -1;
    }
    return *(unsigned short *)arg1->field_0x24;
}

void GTMenuCyclePreviewCarColor(unsigned char *arg1, int arg2)
{
    int count;

    count = GTMenuGetPreviewCarColorCount((GTMenuCarPreviewColorCountView *)arg1);
    if (*(signed char *)(arg1 + 28) == 0) {
        return;
    }
    arg2 += *(signed char *)(arg1 + 17);
    while (arg2 < 0) {
        arg2 += count;
    }
    while (arg2 >= count) {
        arg2 -= count;
    }
    arg1[17] = arg2;
    arg1[356] = 1;
}

typedef struct {
    unsigned char pad_0x0[16];
    signed char field_0x10;
    unsigned char field_0x11;
    unsigned char pad_0x12[10];
    signed char field_0x1c;
    unsigned char pad_0x1d[7];
    unsigned int field_0x24;
} GTMenuCarPreviewPaletteUploadView;
int transfer_texture_page_clut_bank();
int blend_masked_clut_256();

static unsigned int GTMenuApplyPreviewCarColor(GTMenuCarPreviewPaletteUploadView *arg1, int arg2)
{
    unsigned char buf[512];

    if (arg1->field_0x1c != 0) {
        int off = arg2 * 576 + 32;
        arg1->field_0x11 = arg2;
        blend_masked_clut_256(buf, arg1->field_0x24 + off, 0, 0);
        transfer_texture_page_clut_bank(buf, arg1->field_0x10, 0);
    }
}

typedef struct {
    unsigned char pad_0x0[17];
    signed char field_0x11;
    unsigned char pad_0x12[338];
    unsigned char field_0x164;
} GTMenuCarPreviewPaletteRefreshView;

unsigned int GTMenuApplyPendingPreviewColor(GTMenuCarPreviewPaletteRefreshView *arg1)
{
    unsigned int var1;
    unsigned int var2;

    var1 = (unsigned int)(int)arg1->field_0x11;
    var2 = GTMenuApplyPreviewCarColor(arg1, var1);
    arg1->field_0x164 = 0;
    return var2;
}

typedef struct {
    unsigned short field_0x0;
    unsigned short field_0x2;
    unsigned char field_0x4;
    unsigned char field_0x5;
    unsigned short field_0x6;
    unsigned short field_0x8;
    unsigned short field_0xa;
} GTMenuCenteredSpriteView;
unsigned long * gpu_alloc_draw_mode();
struct PanelSprite * ot_alloc_sprite();

static unsigned int gtmenu_draw_centered_car_preview_sprite(TitleMenuStyle *arg1, unsigned int arg2, unsigned int arg3, unsigned int arg4)
{
    int var1;
    int var2;
    GTMenuCenteredSpriteView *var3;
    int x;
    int y;

    var1 = (int)(unsigned short)arg1->index << 16;
    var2 = (int)(unsigned short)arg1->reserved << 16;
    var3 = (GTMenuCenteredSpriteView *)ot_alloc_sprite(arg2, 0x808080, arg3, arg4);
    x = arg3 - (var1 >> 17);
    y = arg4 - (var2 >> 17);
    var3->field_0x0 = x;
    var3->field_0x2 = y;
    var3->field_0x6 = 0x2924;
    var3->field_0x4 = 0;
    var3->field_0x5 = 165;
    var3->field_0x8 = var1 >> 16;
    var3->field_0xa = var2 >> 16;
    return (unsigned int)gpu_alloc_draw_mode(arg2, 9);
}

typedef struct {
    unsigned int field_0x0;
    unsigned int field_0x4;
    unsigned int field_0x8;
    unsigned char field_0xc;
    unsigned char pad_0xd;
    unsigned short field_0xe;
    unsigned short field_0x10;
} GTMenuCarPreviewConfig;
int initArcadeRingGeometry();

extern void drawSemiTransparentGradientRect(unsigned int, void *);
extern void *menu_alloc_clip(void *, unsigned int);
extern void *gpu_alloc_flat_polyline5(unsigned int, unsigned int);

static void gtmenu_draw_car_color_swatches(void * const arg1, unsigned int ot, int x, int y)
{
    struct CarPaletteState {
        unsigned char pad0[12];
        unsigned int field_0c;
        unsigned char pad10;
        signed char field_11;
        unsigned char pad12[10];
        signed char field_1c;
    };
    struct GradientSwatch {
        short x;
        short y;
        short w;
        short h;
        unsigned int c0;
        unsigned int c1;
    };
    struct SwatchRect {
        short x;
        short y;
        short w;
        short h;
    };
    struct PolyLineBox {
        unsigned int tag;
        short x0, y0;
        short x1, y1;
        short x2, y2;
        short x3, y3;
        short x4, y4;
    };
    struct GradientSwatch grad;
    unsigned short *colors;
    unsigned int dummy;
    int count;
    int i;

    if (((struct CarPaletteState *)arg1)->field_1c == 0) {
        return;
    }
    count = get_car_variant_values_and_codes(((struct CarPaletteState *)arg1)->field_0c, &colors, &dummy);
    i = 0;
    while (1) {
        unsigned int c;
        struct SwatchRect *rect;
        struct PolyLineBox *line;
        int shade;

        if (i >= count) {
            break;
        }
        x -= 12;
        c = *colors++;
        grad.x = x;
        grad.y = y;
        grad.w = 10;
        grad.h = 8;
        grad.c0 = 0;
        grad.c1 = ((c & 0x1f) << 3) | ((c & 0x3e0) << 6) | ((c & 0xf800) << 9);
        drawSemiTransparentGradientRect(ot, &grad);

        rect = (struct SwatchRect *)menu_alloc_clip((void *)ot, 0);
        rect->x = x;
        rect->y = y;
        rect->w = 10;
        rect->h = 8;

        shade = (i == ((struct CarPaletteState *)arg1)->field_11) ? 180 : 70;
        line = (struct PolyLineBox *)gpu_alloc_flat_polyline5(ot, shade | (shade << 8) | (shade << 16));
        line->x0 = line->x3 = line->x4 = x - 1;
        line->x1 = line->x2 = x + 10;
        line->y0 = line->y1 = line->y4 = y - 1;
        line->y2 = line->y3 = y + 8;
        i++;
    }
    gpu_alloc_draw_mode(ot, 544);
}

extern void *matrix_set_identity(void *);
extern void *matrix_rotate_local_y(void *, int);
extern void *matrix_rotate_local_x(void *, int);
extern void *matrix_translate_local(void *, void *);
extern void projection_set_bounds(void *, int, int, int, int, int, int);
extern void camera_setup_render_target(void *, void *, void *, int);
extern int compute_scaled_front_wheel_height_delta(void *);
extern void initialize_four_wheel_transforms(void *);
extern void render_vehicle_model_lod(void *, void *, int);
extern void drawArcadeRing(void *, unsigned long *, void *, int, unsigned long);

static void gtmenu_render_car_preview(void *state, void *draw, void *camera)
{
    struct Vector3 {
        long x, y, z;
    };
    struct Matrix {
        short m[3][3];
        long t[3];
    };
    struct Model {
        unsigned char active, flag1, flag2, flag3, shade;
        unsigned short tpage, clut;
        void *data;
        struct Matrix coord;
        unsigned char work[64];
        struct Matrix local;
    };
    struct Preview {
        unsigned short tpage, clut;
        char pad4[16];
        int fade;
        char pad24[4];
        signed char active;
        void *data;
        char pad36[8];
        char ring[312];
    } *preview = state;
    struct Draw {
        char pad[8];
        unsigned long *ot;
    } *ctx = draw;
    struct View {
        short x, y, w, h;
        char work[148];
        struct Vector3 position;
        short angle1, angle2;
        char pad172[16];
        short left, top, width, height;
        short x0, x1, y0, y1, distance, far_clip;
        signed char show_ring, blend;
        unsigned long color;
    } *view = camera;
    struct Matrix transform;
    struct Vector3 v;
    struct Model model;
    int fade;
    int height;
    void *p;

    if (!preview->active)
        return;

    matrix_set_identity(&transform);
    matrix_rotate_local_y(&transform, -view->angle2);
    matrix_rotate_local_x(&transform, -view->angle1);
    {
        struct Matrix *m = &transform;
        int x = view->position.x;
        int y = view->position.y;
        int z = view->position.z;
        int left, top, w, h;

        v.x = x;
        v.y = y;
        v.z = z;
        matrix_translate_local(m, &v);
        left = view->left;
        top = view->top;
        w = view->width;
        h = view->height;
        view->x = left;
        view->y = top;
        view->w = w;
        view->h = h;
        projection_set_bounds(view, view->x0, view->x1, view->y0, view->y1,
                      view->distance, view->far_clip);
        camera_setup_render_target(view, m, ctx->ot, 16);
    }

    model.active = 1;
    model.flag1 = 0;
    model.flag2 = 0;
    model.flag3 = 1;
    model.data = preview->data;
    model.tpage = preview->tpage;
    model.clut = preview->clut;
    model.shade = 64;
    if (preview->fade >= 0) {
        fade = preview->fade;
        if (fade > 4096)
            fade = 4096;
        model.shade = (4096 - fade) / 64;
    }

    matrix_set_identity(&model.coord);
    height = compute_scaled_front_wheel_height_delta(model.data);
    v.x = 0;
    v.y = height;
    v.z = 0;
    p = &v;
    matrix_translate_local(&model.coord, p);
    p = &model;
    initialize_four_wheel_transforms(p);
    matrix_set_identity(&model.local);
    render_vehicle_model_lod(view, p, 0);

    if (view->show_ring) {
        matrix_set_identity(&transform);
        matrix_rotate_local_x(&transform, -view->angle1);
        {
            struct Matrix *m = &transform;
            int x = view->position.x;
            int y = view->position.y;
            int z = view->position.z;

            v.x = x;
            v.y = y;
            v.z = z;
            matrix_translate_local(m, &v);
            camera_setup_render_target(view, m, ctx->ot, 16);
        }
        drawArcadeRing(preview->ring, ctx->ot + 40, view, view->blend != 0, view->color);
    }
}

static unsigned int gtmenu_init_car_preview(unsigned char *state, const GTMenuCarPreviewConfig *config)
{
    struct Triple {
        unsigned int words[3];
    };

    state[29] = 0;
    *(unsigned short *)state = config->field_0xe;
    *(unsigned short *)(state + 2) = config->field_0x10;
    state[16] = config->field_0xc;
    *(struct Triple *)(state + 32) = *(const struct Triple *)config;
    state[28] = 0;
    state[17] = 0;
    state[356] = 0;
    return initArcadeRingGeometry(state + 44, 0x60000);
}

void GTMenuDeactivateCarPreview(char *arg0)
{
    *(unsigned char *)((char *)arg0 + 28) = 0;
}

typedef struct {
    unsigned char pad_0x0[10];
    unsigned short field_0xa;
    unsigned short field_0xc;
    unsigned short field_0xe;
    unsigned char pad_0x10[12];
    unsigned short field_0x1c;
} GTMenuPreviewGarageSetupView;
typedef struct {
    unsigned short field_0x0;
    unsigned short field_0x2;
    unsigned short field_0x4;
    unsigned short field_0x6;
} GTMenuPreviewSpecRecordView;
typedef struct {
    unsigned char pad_0x0[8];
    unsigned short field_0x8;
    unsigned short field_0xa;
} GTMenuPreviewTable3Row;
typedef struct {
    unsigned char pad_0x0[4];
    unsigned short field_0x4;
    unsigned short field_0x6;
    unsigned short field_0x8;
    unsigned char pad_0xa[34];
    unsigned short field_0x2c;
} GTMenuPreviewTable6Row;
extern int g_gtmenu_panel_record_value_format;

static void gtmenu_ensure_current_garage_car_preview(void *data)
{
    struct Preview {
        char pad[29];
        signed char current;
    };
    struct GarageEntry {
        unsigned int id;
        unsigned int variant;
        unsigned int wheel;
        unsigned char pad[128];
        unsigned int car_id;
        unsigned char pad2[18];
        unsigned short arg;
    };
    struct Garage {
        int header;
        struct GarageEntry entries[100];
        int credits;
        short selected;
    };
    struct Preview *preview = data;
    unsigned char *base = &g_race_block_base;
    struct Garage *garage = (struct Garage *)(base + 15476);
    int selected = garage->selected;

    if (selected >= 0 && !preview->current) {
        struct GarageEntry *entry = &garage->entries[selected];
        unsigned int car_id = entry->car_id;
        int color = GTMenuFindCarVariantIndex(car_id, entry->variant);
        unsigned int arg = entry->arg;
        GTMenuLoadCarPreview(preview, car_id, color, selected, 1, entry->wheel, arg);
    }
}

extern unsigned short *volume_find_pair_by_key(unsigned int);
extern void volume_read_entry(int, void *);
extern void volume_read_entry_alt(int, void *);
extern void *tim_upload_clut_to_rect(void *, void *);
extern void *tim_upload_pixels_to_rect(void *, void *);
extern void relocate_car_model_and_set_texture_page(void *, int);
extern void get_default_wheel_geometry_params(void *, void *, void *);
extern void build_front_and_rear_wheel_geometry(void *, void *, void *);
extern void processTextureRect(void *, void *, int);
extern unsigned int load_wheel_file_by_code(unsigned int, void *);
extern unsigned int place_tim_on_texture_page(void *, int, int);
extern unsigned int set_palette_entry_from_rgb555(unsigned int *, int, unsigned int);
static void gtmenu_build_stock_car_preview_info(void *, unsigned int);
static void gtmenu_build_garage_car_preview_info(unsigned int, unsigned int, GTMenuPreviewGarageSetupView *, unsigned int, GTMenuPreviewSpecRecordView *);

void GTMenuLoadCarPreview(void *data, unsigned int id, int color, int index, int use_source, unsigned int source, int arg)
{
    struct Preview {
        int pad, model, texture;
        unsigned int id;
        signed char page, color;
        short pad2;
        int value;
        short width, height;
        char ready, current;
        short pad3;
        unsigned int *palette;
        unsigned char *images;
        unsigned short *work;
        char pad4[314];
        unsigned char spec[448];
        unsigned char record[110];
        unsigned char info[1];
    };
    struct Garage {
        int header;
        struct garage_entry entries[100];
        int credits;
        short selected;
    };
    #define preview ((struct Preview *)data)
    short front[4], rear[4];
    struct { short x, y, w, h; } rect;
    unsigned short settings[66];
    unsigned short *key = volume_find_pair_by_key(id);
    unsigned int *palette = preview->palette;
    unsigned char *images = preview->images;
    unsigned short *work = preview->work;
    unsigned int *block, *pixels;
    int page;

    preview->model = key[2];
    preview->texture = key[3];
    preview->id = id;
    preview->color = color;
    page = preview->page;
    preview->current = 0;
    preview->value = arg;

    volume_read_entry(preview->texture, palette);
    block = palette + 2;
    rect.x = 576;
    rect.y = 164;
    rect.w = ((unsigned short *)block)[4];
    rect.h = ((unsigned short *)block)[5];
    tim_upload_clut_to_rect(palette, &rect);

    pixels = (unsigned int *)((char *)block + palette[2]);
    rect.x = 576;
    rect.y = 165;
    rect.w = ((unsigned short *)pixels)[4];
    rect.h = ((unsigned short *)pixels)[5];
    tim_upload_pixels_to_rect(palette, &rect);
    preview->width = ((unsigned short *)pixels)[4] * 4;
    preview->height = ((unsigned short *)pixels)[5];

    volume_read_entry_alt(preview->model, palette);
    volume_read_entry_alt(preview->model + 1, images);
    relocate_car_model_and_set_texture_page(palette, page);
    get_default_wheel_geometry_params(palette, front, rear);
    build_front_and_rear_wheel_geometry(palette + 16, front, rear);
    rect.x = ((unsigned int)page % 16) << 6;
    rect.y = ((page >> 4) & 1) << 8;
    rect.w = 64;
    rect.h = 224;
    processTextureRect(&rect, images + 17312, 0);
    preview->ready = 1;
    GTMenuApplyPreviewCarColor((GTMenuCarPreviewPaletteUploadView *)preview, preview->color);

    if (use_source && (source & ~0x1f00)) {
        load_wheel_file_by_code(source, work);
        place_tim_on_texture_page(work, page, 1);
        set_palette_entry_from_rgb555(palette, 0, work[10]);
    }

    if (index < 0) {
        initialize_car_record_from_id(id, settings);
        buildCarSettingsFromRecord(settings, preview->spec);
        compute_car_max_power(preview->spec, preview->record);
        gtmenu_build_stock_car_preview_info(preview->info, id);
    } else {
        unsigned char *base = &g_race_block_base;
        struct Garage *garage = (struct Garage *)(base + 15476);
        struct garage_entry *entry = &garage->entries[index];
        unsigned char *spec = preview->spec;
        GTMenuPreviewSpecRecordView *record;
        unsigned int car_id;

        buildCarSettingsFromRecord(&entry->setup, spec);
        record = (GTMenuPreviewSpecRecordView *)preview->record;
        compute_car_max_power(spec, record);
        car_id = entry->id;
        gtmenu_build_garage_car_preview_info((unsigned int)preview->info, car_id,
                      (GTMenuPreviewGarageSetupView *)&entry->setup, (unsigned int)spec, record);
        if (index == garage->selected)
            preview->current = 1;
    }
#undef preview
}

extern short race_wheel_offsets_by_car_flags[];

static void gtmenu_update_preview_wheels(void *arg1, unsigned int source, int index)
{
    struct Preview {
        char pad[16];
        signed char slot;
        char pad2[15];
        unsigned int *palette;
        int pad3;
        unsigned short *work;
    };
    struct Preview *preview = arg1;
    unsigned short *work = preview->work;
    unsigned int *palette = preview->palette;
    short front[4], rear[4];
    int offset;

    load_wheel_file_by_code(source, work);
    place_tim_on_texture_page(work, preview->slot, 1);
    set_palette_entry_from_rgb555(palette, 0, work[10]);
    offset = race_wheel_offsets_by_car_flags[index];
    get_default_wheel_geometry_params(palette, front, rear);
    front[3] = rear[3] = offset;
    build_front_and_rear_wheel_geometry(palette + 16, front, rear);
}

static void gtmenu_build_stock_car_preview_info(void *dest, unsigned int car_id)
{
    struct CarInfo {
        unsigned short type;
        unsigned int values[9];
        unsigned int id;
        unsigned int extra[4];
    } *info = dest;
    unsigned short settings[66];
    struct PanelInfo *panel;
    unsigned short *row3, *row5, *row6;
    unsigned char *row13;

    panel = (struct PanelInfo *)table_directory_find_entry_by_key(get_car_data_table_directory(), 30, car_id);
    initialize_car_record_from_id(car_id, settings);
    row3 = table_lookup_row(3, settings[5]);
    row5 = table_lookup_row(5, settings[14]);
    row6 = table_lookup_row(6, settings[6]);
    row13 = table_lookup_row(13, settings[7]);

    info->type = panel->type;
    info->values[0] = row3[4];
    info->values[1] = row3[5];
    info->values[2] = row5[13];
    info->values[3] = row3[7];
    info->values[4] = row6[22];
    info->values[5] = row13[8];
    info->values[6] = row6[2];
    info->values[7] = row6[4];
    info->values[8] = row6[3];
    info->extra[0] = row6[23];
    info->extra[1] = row6[24] * 10;
    info->extra[2] = row6[25];
    info->extra[3] = row6[26];
    info->id = panel->id;
}

static void gtmenu_build_garage_car_preview_info(unsigned int arg1, unsigned int arg2, GTMenuPreviewGarageSetupView *arg3, unsigned int arg4, GTMenuPreviewSpecRecordView *record)
{
    unsigned int var2;
    struct PanelInfo *var3;
    unsigned int var4;
    GTMenuPreviewTable3Row *var5;
    unsigned int var6;
    unsigned int var7;
    unsigned int var8;
    GTMenuPreviewTable6Row *var9;
    unsigned int var10;
    unsigned int var11;
    unsigned short var12;
    unsigned int var13;
    unsigned int var14;
    unsigned int var15;
    unsigned int var16;
    unsigned int var17;
    unsigned int var18;
    unsigned int var19;
    unsigned int var20;
    unsigned int var21;
    unsigned int var22;
    unsigned int var23;
    unsigned int var24;
    unsigned int var25;
    int var26;
    unsigned int var27;
    int var28;
    unsigned short var29;
    unsigned int var30;
    unsigned char text[64];

    var2 = get_car_data_table_directory();
    var3 = (struct PanelInfo *)table_directory_find_entry_by_key(var2, 30, arg2);
    var4 = arg3->field_0xa;
    var5 = (GTMenuPreviewTable3Row *)table_lookup_row(3, var4);
    var6 = arg3->field_0x1c;
    var7 = table_lookup_row(5, var6);
    var8 = arg3->field_0xc;
    var9 = (GTMenuPreviewTable6Row *)table_lookup_row(6, var8);
    var10 = arg3->field_0xe;
    var11 = table_lookup_row(13, var10);
    var12 = var3->type;
    *(unsigned short *)(void *)arg1 = var12;
    var13 = var5->field_0x8;
    *(unsigned int *)(void *)(arg1 + 4) = var13;
    var14 = var5->field_0xa;
    *(unsigned int *)(void *)(arg1 + 8) = var14;
    var15 = *(unsigned short *)(void *)(var7 + 26);
    *(unsigned int *)(void *)(arg1 + 12) = var15;
    var16 = var9->field_0x2c;
    *(unsigned int *)(void *)(arg1 + 20) = var16;
    var17 = *(unsigned char *)(void *)(var11 + 8);
    *(unsigned int *)(void *)(arg1 + 24) = var17;
    var18 = var9->field_0x4;
    *(unsigned int *)(void *)(arg1 + 28) = var18;
    var19 = var9->field_0x8;
    *(unsigned int *)(void *)(arg1 + 32) = var19;
    var20 = var9->field_0x6;
    *(unsigned int *)(void *)(arg1 + 36) = var20;
    var21 = (unsigned int)(int)*(short *)(void *)(arg4 + 90);
    *(unsigned int *)(void *)(arg1 + 16) = var21;
    var22 = record->field_0x0;
    *(unsigned int *)(void *)(arg1 + 44) = var22;
    var23 = record->field_0x2;
    *(unsigned int *)(void *)(arg1 + 48) = var23;
    var24 = record->field_0x4;
    *(unsigned int *)(void *)(arg1 + 56) = 0xffffffff;
    *(unsigned int *)(void *)(arg1 + 52) = var24;
    var25 = record->field_0x6;
    crt_sprintf_gtos_alias(text, &g_gtmenu_panel_record_value_format, var25);
    var26 = 0;
    var27 = arg1;
    for (;;) {
        var28 = crt_strlen(text);
        if (var26 >= var28) {
            break;
        }
        var29 = (unsigned short)(short)(char)text[var26];
        *(unsigned short *)(void *)(var27 + 60) = var29;
        var26 += 1;
        var27 += 2;
    }
    *(unsigned short *)(void *)(arg1 + ((unsigned int)var26 << 1) + 60) = 0;
    var30 = var3->id;
    *(unsigned int *)(void *)(arg1 + 40) = var30;
}

typedef struct {
    unsigned char pad_0x0[28];
    unsigned char field_0x1c;
    unsigned char pad_0x1d[915];
    unsigned int field_0x3b0;
} GTMenuPreviewFirstLookupView;
static int s_gtmenu_car_preview_empty_text = 0;

static unsigned int gtmenu_get_preview_engine_text_first(GTMenuPreviewFirstLookupView *entry)
{
    unsigned int result;

    if (*(signed char *)&entry->field_0x1c)
        result = get_loaded_packed_text_entry(entry->field_0x3b0);
    else
        result = (unsigned int)&s_gtmenu_car_preview_empty_text;
    return result;
}

typedef struct {
    unsigned char pad_0x0[28];
    unsigned char field_0x1c;
    unsigned char pad_0x1d[919];
    unsigned int field_0x3b4;
} GTMenuPreviewSecondLookupView;

unsigned int GTMenuGetPreviewEngineTextSecond(GTMenuPreviewSecondLookupView *arg1, unsigned int arg2, unsigned int arg3, unsigned int arg4)
{
    unsigned int result;

    if (*(signed char *)&arg1->field_0x1c)
        result = get_loaded_packed_text_entry(arg1->field_0x3b4, arg2, arg3, arg4);
    else
        result = (unsigned int)&s_gtmenu_car_preview_empty_text;
    return result;
}

typedef struct {
    unsigned char pad_0x0[28];
    unsigned char field_0x1c;
    unsigned char pad_0x1d[923];
    unsigned int field_0x3b8;
} GTMenuPreviewThirdLookupView;

static unsigned int gtmenu_get_preview_engine_text_third(GTMenuPreviewThirdLookupView *arg1)
{
    unsigned int result;

    if (*(signed char *)&arg1->field_0x1c)
        result = get_loaded_packed_text_entry(arg1->field_0x3b8);
    else
        result = (unsigned int)&s_gtmenu_car_preview_empty_text;
    return result;
}

static unsigned int gtmenu_get_preview_torque_rpm_text(unsigned int arg1)
{
    int var1;
    unsigned int var2;

    var1 = *(int *)(void *)(arg1 + 972);
    if (var1 < 0) {
        var2 = arg1 + 976;
    } else {
        var2 = get_loaded_packed_text_entry(var1);
    }
    return var2;
}

extern int frame_timer_read(void);
extern void on_pre_update__11psxViewLoop(void *);
static void GTMenuDrawCurrentEventPanels(unsigned char *, unsigned int);
static void GTMenuSwitchPanelEvent(unsigned int, int, unsigned int);
extern unsigned int GTMenuFindEntryPanelCursorTarget();
static unsigned int GTMenuFindItemPanelCursorTarget();
extern short g_title_ctx_ptr;
extern struct GTMenuStateBox g_gtmenu_box_b;

void on_pre_update__6GTMenu(void *arg0)
{
    struct MenuContext {
        unsigned char pad0[64];
        int field_40;
        unsigned char pad1[46];
        short field_72;
        signed char cb_active;
        unsigned char pad2[3];
        int (*cb)(void *, int, int);
        void *cb_arg;
        unsigned char pad3[24];
        unsigned int field_98;
        unsigned char pad4[260];
        unsigned int field_1a0;
        unsigned int field_1a4;
        unsigned int field_1a8;
        unsigned int field_1ac;
        signed char field_1b0;
        signed char field_1b1;
        short pad_1b2;
        unsigned int field_1b4;
        unsigned int field_1b8;
        int field_1bc;
        unsigned int field_1c0;
        signed char state;
        unsigned char pad_1c5[3];
        unsigned int field_1c8;
        signed char field_1cc;
        signed char field_1cd;
        short field_1ce;
        unsigned char field_1d0[300];
        unsigned char panel[40];
        unsigned char preview[1328];
        unsigned int field_854;
        unsigned int field_858;
    };
    struct MenuContext *self = arg0;
    int dirty;

    self->field_854 = frame_timer_read();
    on_pre_update__11psxViewLoop(self);
    dirty = 0;

    if (self->cb_active) {
        self->cb_active = self->cb(self->cb_arg, 1, 0);
    }

    GTMenuDrawCurrentEventPanels(self->panel, self->field_98);

    if (self->field_1cc == 1) {
        gtmenu_update_preview_wheels(self->preview, self->field_1c8, self->field_1cd);
        dirty = 1;
    }

    if (self->state == 1) {
        unsigned int first;
        unsigned int second;
        int has_first;
        int has_second;
        int cond;

        GTMenuSwitchPanelEvent((unsigned int)self->panel, self->field_1bc, self->field_1c0);
        first = GTMenuFindEntryPanelCursorTarget(self->panel);
        second = GTMenuFindItemPanelCursorTarget(self->panel);

        has_first = g_title_ctx_ptr > 0;
        cond = first ? (self->field_1c0 & has_first) : 0;
        if (cond) {
            self->field_1ce = 1;
            gtmenu_set_cursor_target(self->field_1d0, (void *)first);
        } else {
            has_second = g_gtmenu_box_b.count > 0;
            cond = second ? (self->field_1c0 & has_second) : 0;
            if (cond) {
                self->field_1ce = 2;
                gtmenu_set_cursor_target(self->field_1d0, (void *)second);
            } else {
                gtmenu_refresh_cursor_target(self->field_1d0);
            }
        }

        dirty = 1;
        self->state = 0;
        if (self->field_1b0 > 0) {
            gtmenu_configure_panel(self->panel, self->field_1a0, self->field_1a4, self->field_1a8,
                          self->field_1ac, self->field_1b1 != 0, self->field_1b4, self->field_1b8);
        }
        self->field_1b0 = 0;
    }

    if (self->state == 0) {
        switch (self->field_1b0) {
        case 0:
            break;
        case 1:
            gtmenu_configure_panel(self->panel, self->field_1a0, self->field_1a4, self->field_1a8,
                          self->field_1ac, self->field_1b1 != 0, self->field_1b4, self->field_1b8);
            dirty = 1;
            self->field_1b0 = 0;
            break;
        default:
            self->field_1b0--;
            break;
        }
    }

    if (dirty) {
        self->field_72 = 4;
    }
    if (self->field_72 > 0) {
        self->field_40 = 0;
    }
    self->field_858 = frame_timer_read();
}

unsigned int GTMenuTryRegisterUpdateCallback(unsigned int arg1, unsigned int arg2, unsigned int arg3)
{
    unsigned int var1;
    unsigned char var2;

    var1 = arg1 + 116;
    var2 = *(signed char *)(void *)var1 != 0;
    if (var2) {
        return 0;
    }
    *(unsigned char *)(void *)var1 = 1;
    *(unsigned int *)(void *)(arg1 + 120) = arg2;
    *(unsigned int *)(void *)(arg1 + 124) = arg3;
    return 1;
}

void GTMenuStopUpdateCallback(unsigned int arg1, unsigned int arg2)
{
    unsigned int entry1;
    unsigned int var1;
    char var2;
    unsigned int var3;
    unsigned int var4;
    unsigned int var5;

    var1 = arg1 + 116;
    var2 = *(char *)(void *)var1;
    if (var2 != 0) {
        var3 = *(unsigned int *)(void *)(arg1 + 120);
        var4 = *(unsigned int *)(void *)(arg1 + 124);
        var5 = ((int (*)())var3)(var4, 0, 2, entry1);
        *(unsigned char *)(void *)var1 = 0;
    }
}

unsigned int GTMenuCheckPanelCursorEligibility(void *arg1)
{
    struct EventState {
        char pad[8];
        unsigned int flags;
        char pad2[62];
        unsigned char group;
    };
    struct EventState *state = arg1;
    unsigned int result = 1;
    unsigned int flags = state->flags;

    if ((flags & 0xffff) == 0 && ((flags >> 18) & 1)) {
        result = 0;
        switch (state->group) {
        case 0:
            result = GTMenuIsLicenseGroupComplete(1);
            break;
        case 1:
            result = GTMenuIsLicenseGroupComplete(0);
            break;
        }
    }
    return result;
}

unsigned int GTMenu_IsPanelItemEligible(unsigned int arg1, unsigned int arg2, int *arg3)
{
    struct EventState {
        char pad[8];
        unsigned int flags;
        char pad2[62];
        unsigned char group;
    };
    struct EventState *state = (struct EventState *)arg1;
    unsigned int flags = state->flags;
    unsigned int result = 0;

    if ((flags >> 27) & 1) {
        if (!((flags >> 19) & 1)) {
            if (((flags >> 23) & 1) || ((flags >> 22) & 1)) {
            blocked:
                return 0;
            }
            if ((flags >> 21) & 1)
                goto blocked;
            return ((flags >> 20) & 1) ^ 1;
        }
    } else {
        switch (flags & 0xffff) {
        case 7:
        case 10:
        case 14:
        case 15:
        case 17:
            break;
        case 157:
            if ((int)GTMenuCountSetting16Upgrades() >= 2)
                return 1;
            break;
        case 0:
            if ((state->flags >> 18) & 1) {
                switch (state->group) {
                case 0:
                    result = GTMenuIsLicenseGroupComplete(1);
                    break;
                case 1:
                    result = GTMenuIsLicenseGroupComplete(0);
                    break;
                }
            } else {
                return 1;
            }
            break;
        case 1:
        case 2:
        case 3:
        case 4:
        case 5:
        case 6:
        case 8:
        case 9:
        case 11:
        case 12:
        case 13:
        case 16:
        case 18:
        case 19:
        case 20:
        case 21:
        case 22:
        case 23:
        case 24:
        case 25:
        case 26:
        case 27:
        case 28:
        case 29:
        case 30:
        case 31:
        case 32:
        case 33:
        case 34:
        case 35:
        case 36:
        case 37:
        case 38:
        case 39:
        case 40:
        case 41:
        case 42:
        case 43:
        case 44:
        case 45:
        case 46:
        case 47:
        case 48:
        case 49:
        case 50:
        case 51:
        case 52:
        case 53:
        case 54:
        case 55:
        case 56:
        case 57:
        case 58:
        case 59:
        case 60:
        case 61:
        case 62:
        case 63:
        case 64:
        case 65:
        case 66:
        case 67:
        case 68:
        case 69:
        case 70:
        case 80:
        case 149:
        case 150:
        case 170:
        case 171:
        case 187:
            result = 1;
            break;
        }
    }
    return result;
}

static void GTMenuDrawAlignedCarName(void *draw, int index, int x, int y, int style,
                   int right, int prefix, int suffix, unsigned int color)
{
    int tx = x, ty = y;
    int name = GTMenu_GetPrimaryCarText(index);
    int extra = GTMenu_GetSecondaryCarText(index);

    if (right) {
        if (suffix) {
            int width = gtmenu_draw_wtext_right(draw, (const unsigned short *)extra, tx, ty, color, style);
            width += 8;
            tx -= width;
        }
        tx -= gtmenu_draw_wtext_right(draw, (const unsigned short *)name, tx, ty, color, style);
        if (prefix)
            gtmenu_draw_wtext_right(draw, (const unsigned short *)GTMenu_GetCarFlagText(1), tx, ty, color, style);
    } else {
        if (prefix)
            tx += gtmenu_draw_wtext_left(draw, GTMenu_GetCarFlagText(1), tx, ty, color, style);
        tx += gtmenu_draw_wtext_left(draw, name, tx, ty, color, style) + 8;
        if (suffix)
            gtmenu_draw_wtext_left(draw, extra, tx, ty, color, style);
    }
}

extern void gtmenu_format_signed_decimal_wide(short *, int);
extern int format_lap_record_time(char *, unsigned);
extern int ot_layer_set_clip();
extern unsigned g_gtmenu_icons_24x24[][3], g_gtmenu_icons_40x26[][3], g_gtmenu_icon_16x20[];
extern int g_gtmenu_panel_entry_count;
extern int g_gtmenu_panel_flags;
extern char g_gtmenu_event_power_limit_format[];
extern signed char g_title_first_unlock_records[][164];
extern signed char g_title_second_unlock_records[][164];
extern signed char g_license_ic_rank_records[][164];
extern signed char g_license_ib_rank_records[][164];
extern signed char g_license_ia_rank_records[][164];
extern unsigned g_gtmenu_icon_40x24[], g_gtmenu_wide_icons_84px[][3];
extern short g_title_ctx_ptr;
extern struct GTMenuStateBox g_gtmenu_box_b;
extern unsigned char g_gtmenu_action_record[];
extern char g_gtmenu_car_dimension_format[], g_gtmenu_display_weight_format[], g_gtmenu_multiplied_displacement_format[], g_gtmenu_displacement_format[], g_gtmenu_power_ps_format[], g_gtmenu_power_rpm_format[], g_gtmenu_torque_format[], g_gtmenu_display_power_format[];
extern unsigned g_gtmenu_icons_40x72[5][3];
extern char g_gtmenu_car_spec_label_0[];
extern char g_gtmenu_car_spec_label_1[];
extern char g_gtmenu_car_spec_label_2[];
extern char g_gtmenu_car_spec_label_3[];
extern char g_gtmenu_car_spec_label_4[];
char *g_gtmenu_car_spec_panel_labels[5] = {
    (void *)&g_gtmenu_car_spec_label_0, (void *)&g_gtmenu_car_spec_label_1, (void *)&g_gtmenu_car_spec_label_2, (void *)&g_gtmenu_car_spec_label_3,
    (void *)&g_gtmenu_car_spec_label_4,
};
extern unsigned char g_arcade_course_rank_flags[];
void GTMenuDrawDynamicPanelContent(char *scene, char *ot, int phase, void *back, void *layer)
{
#if GT2_US_ARCADE
    typedef struct { unsigned char bytes[159]; } Record;
#elif GT2_EARLY_JP_ARCADE_LAYOUT
    typedef struct { unsigned char bytes[114]; } Record;
#else
    typedef struct { unsigned char bytes[136]; } Record;
#endif
    extern Record g_gtmenu_panel_text_record;
    struct Item {
        short x, y, right, bottom;
        unsigned flags;
        char name[62];
        unsigned char type, slot;
    } *p;
    unsigned short wide[256];
    char text[256];
    short rect[4];
    unsigned a, b, d, e;
    int i = 0;
    unsigned char *stats = g_arcade_course_rank_flags;
    RowGarage *garage = &g_gtmenu_garage;
    char *save = (char *)&g_race_block_base;
    int index, alt, x, y, bottom, right;
    unsigned id, *icon, *sprite;
    signed char *rank;
    do {
        signed char (*ranksB)[164] = g_title_first_unlock_records;
        signed char (*ranksA)[164] = g_title_second_unlock_records;
        signed char (*ranksIC)[164] = g_license_ic_rank_records;
        signed char (*ranksIB)[164] = g_license_ib_rank_records;
        signed char (*ranksIA)[164] = g_license_ia_rank_records;
        signed char (*ranksS)[164] = (signed char (*)[164])&g_license_s_rank_records;
        unsigned char *record = g_gtmenu_action_record;
        int marked;
        int count = g_gtmenu_panel_entry_count;
        if (i >= count) break;
        p = GTMenuGetPanelEntry(i);
        id = p->flags & 65535;
        marked = p->flags >> 27 & 1;
        alt = (p->flags & -2147483648LL) != 0;
        if (marked) {
            int n;
            index = GTMenuFindEventIndexByName(p->name);
            if (id == 207) {
                gtmenu_format_credits(wide, GTMenuGetEventCreditValue(index));
                gtmenu_draw_wtext_right(ot, wide, p->right, p->bottom, 0x6e6e6e, alt);
            }
            if (p->flags >> 19 & 1) {
                n = get_packed_record_nibble(save + 184, index);
                if (n) {
                    if (n < 0) goto draw_number;
                    if (n < 4) {
                        icon = g_gtmenu_icons_24x24[4 - n];
                        sprite = (unsigned *)ot_alloc_sprite(ot, 0x808080);
                        x = p->x;
                        right = p->right;
                        y = p->y;
                        bottom = p->bottom;
                        x += right;
                        x >>= 1;
                        y += bottom;
                        y >>= 1;
                        x -= ((short *)icon)[2] >> 1;
                        y -= ((short *)icon)[3] >> 1;
                        y <<= 16;
                        x += y;
                        sprite[0] = x;
                        sprite[1] = icon[0];
                        sprite[2] = icon[1];
                        gpu_alloc_draw_mode(ot, ((unsigned short *)icon)[4]);
                    } else {
draw_number:
                        crt_sprintf_gtos_alias(text, "%d", n);
                        gtmenu_draw_text_left(ot, text, ((p->x + p->right) >> 1) - 4, ((p->y + p->bottom) >> 1) + 4, 0x6e6e6e, alt);
                    }
                }
            }
            if (p->flags >> 23 & 1) {
                int n = get_packed_record_nibble(save + 184, index);
                if (n) {
                    if (n == 1) {
                        icon = g_gtmenu_icon_16x20;
                        sprite = (unsigned *)ot_alloc_sprite(ot, 0x808080);
                        x = p->x;
                        right = p->right;
                        y = p->y;
                        bottom = p->bottom;
                        x += right;
                        x >>= 1;
                        y += bottom;
                        y >>= 1;
                        {
                            int dx = (((short *)icon)[2] >> 1) + 2;
                            int dy = (((short *)icon)[3] >> 1) - 6;
                            x -= dx;
                            y -= dy;
                        }
                        y <<= 16;
                        x += y;
                        sprite[0] = x;
                        sprite[1] = icon[0];
                        sprite[2] = icon[1];
                        gpu_alloc_draw_mode(ot, ((unsigned short *)icon)[4]);
                    } else {
                        crt_sprintf_gtos_alias(text, "%d", n);
                        gtmenu_draw_text_left(ot, text, p->x, p->bottom, 0x6e6e6e, alt);
                    }
                }
            }
            if (p->flags >> 22 & 1) {
                int n = p->slot - 1;
                if (n >= 0) {
                    gtmenu_format_credits(wide, GTMenuGetEventPrizeCredits(index, n));
                    gtmenu_draw_wtext_right(ot, wide, p->right, p->bottom, 0x6e6e6e, alt);
                }
            }
            if (p->flags >> 21 & 1) {
                int n = GTMenuGetEventPowerLimitByIndex(index);
#if GT2_US_ARCADE
                strcpy(text, g_gtmenu_event_power_limit_format + 7);
#else
                strcpy(text, g_gtmenu_event_power_limit_format + 6);
#endif
                if (n > 0) crt_sprintf_gtos_alias(text, g_gtmenu_event_power_limit_format, GT2_PS_TO_DISPLAY_POWER(n));
                gtmenu_draw_text_left(ot, text, p->x, p->bottom, 0x6e6e6e, alt);
            }
            if (p->flags >> 20 & 1) {
                int n = GTMenuGetEventLicenseIndex(index) + 1;
                if (n >= 0) {
                    icon = g_gtmenu_icons_40x26[n];
                    sprite = (unsigned *)ot_alloc_sprite(ot, 0x808080);
                    x = p->x;
                    right = p->right;
                    y = p->y;
                    bottom = p->bottom;
                    x += right;
                    x >>= 1;
                    y += bottom;
                    y >>= 1;
                    x -= ((short *)icon)[2] >> 1;
                    y -= ((short *)icon)[3] >> 1;
                    y <<= 16;
                    x += y;
                    sprite[0] = x;
                    sprite[1] = icon[0];
                    sprite[2] = icon[1];
                    gpu_alloc_draw_mode(ot, ((unsigned short *)icon)[4]);
                }
            }
        }
        switch (id) {
        case 0: {
            int n;
            if (p->flags >> 18 & 1) {
                n = 0;
                switch (p->type) {
                case 0: n = GTMenuIsLicenseGroupComplete(1); break;
                case 1: n = GTMenuIsLicenseGroupComplete(0); break;
                }
                if (n) {
                    icon = g_gtmenu_icon_40x24;
                    sprite = (unsigned *)ot_alloc_sprite(ot, 0x808080);
                    x = p->x;
                    right = p->right;
                    y = p->y;
                    bottom = p->bottom;
                    x += right;
                    x >>= 1;
                    y += bottom;
                    y >>= 1;
                    x -= ((short *)icon)[2] >> 1;
                    y -= ((short *)icon)[3] >> 1;
                    y <<= 16;
                    x += y;
                    sprite[0] = x;
                    sprite[1] = icon[0];
                    sprite[2] = icon[1];
                    gpu_alloc_draw_mode(ot, ((unsigned short *)icon)[4]);
                }
            }
            break;
        }
        case 188: {
            int n;
            n = GTMenuGetCompletionPercentHundredths();
            crt_sprintf_gtos_alias(text, "%d.%02d", n/100, n%100);
            gtmenu_draw_text_right(ot, text, p->right, p->bottom, 0x6e6e6e, alt);
            break;
        }
        case 189:
            GTMenuGetSavedSplitCredits(&a, &b);
            gtmenu_format_split_credits(wide, a, b);
            gtmenu_draw_wtext_right(ot, wide, p->right, p->bottom, 0x6e6e6e, alt);
            break;
        case 190: {
            int n;
            n = GTMenuGetRaceCount();
            crt_sprintf_gtos_alias(text, "%d", n);
            gtmenu_draw_text_right(ot, text, p->right, p->bottom, 0x6e6e6e, alt);
            break;
        }
        case 191: {
            int n;
            n = GTMenuGetWinCount();
            crt_sprintf_gtos_alias(text, "%d", n);
            gtmenu_draw_text_right(ot, text, p->right, p->bottom, 0x6e6e6e, alt);
            break;
        }
        case 192: {
            int n;
            n = GTMenuGetWinPercentageHundredths();
            crt_sprintf_gtos_alias(text, "%d.%02d", n/100, n%100);
            gtmenu_draw_text_right(ot, text, p->right, p->bottom, 0x6e6e6e, alt);
            break;
        }
        case 193: {
            int n;
            n = GTMenuGetRaceStatRatioHundredths();
            crt_sprintf_gtos_alias(text, "%d.%02d", n/100, n%100);
            gtmenu_draw_text_right(ot, text, p->right, p->bottom, 0x6e6e6e, alt);
            break;
        }
        case 194: {
            int n;
            n = GTMenuGetGarageCarCount();
            crt_sprintf_gtos_alias(text, "%d", n);
            gtmenu_draw_text_right(ot, text, p->right, p->bottom, 0x6e6e6e, alt);
            break;
        }
        case 195:
            GTMenuSumGarageCarCredits(&d, &e);
            gtmenu_format_split_credits(wide, d, e);
            gtmenu_draw_wtext_right(ot, wide, p->right, p->bottom, 0x6e6e6e, alt);
            break;
        case 196: {
            int n;
            if (save[15312] > 0) {
                int key = *(int *)(save+15316);
                int showSuffix = 1;
                int x = p->right;
                gtmenu_format_hundredths_wide(wide, *(int *)(save+15320));
                n = gtmenu_draw_wtext_right(ot, wide, x, p->bottom, 0x6e6e6e, alt) + 12;
                GTMenuDrawAlignedCarName(ot, key, x - n, p->bottom, alt, 1, 0, showSuffix, 0x6e6e6e);
            }
            break;
        }
        case 197: {
            int n;
            {
                int x = p->right;
                n = GTMenuFindMostPowerfulGarageCarIndex();
                if (n >= 0) {
                    RowCar *car = (RowCar *)(n * sizeof(RowCar) + (unsigned)garage->cars);
                    int key = car->id, w;
                    gtmenu_format_value_wide(wide, GT2_PS_TO_DISPLAY_POWER(car->flags & 0x3fff));
                    w = gtmenu_draw_wtext_right(ot, wide, x, p->bottom, 0x6e6e6e, alt) + 12;
                    {
                        int bottom = p->bottom;
                        int showSuffix = 1;
                        int flag = car->flags >> 15;
                        GTMenuDrawAlignedCarName(ot, key, x - w, bottom, alt, 1, flag, showSuffix, 0x6e6e6e);
                    }
                }
            }
            break;
        }
        case 198: {
            int n;
            if (save[14984] > 0) {
                int key = *(int *)(save+14988);
                int showSuffix = 1;
                int x = p->right;
                format_lap_record_time(text, *(int *)(save+14992));
                n = gtmenu_draw_text_right(ot, text, x, p->bottom, 0x6e6e6e, alt) + 12;
                GTMenuDrawAlignedCarName(ot, key, x - n, p->bottom, alt, 1, 0, showSuffix, 0x6e6e6e);
            }
            break;
        }
        case 200 ... 203:
            switch ((int)id) {
            case 200: id = 4; break;
            case 201: id = 3; break;
            case 202: id = 2; break;
            case 203: id = 1; break;
            }
            crt_sprintf_gtos_alias(text, "%d", GTMenuCountLicenseTestsByGrade(id));
            gtmenu_draw_text_right(ot, text, p->right, p->bottom, 0x6e6e6e, alt);
            break;
        case 204: {
            int n;
            n = GTMenuGetHighestCompletedLicenseGroup();
            if (n < 6) {
                icon = g_gtmenu_wide_icons_84px[n];
                sprite = (unsigned *)ot_alloc_sprite(ot, 0x808080);
                x = p->x;
                right = p->right;
                y = p->y;
                bottom = p->bottom;
                x += right;
                x >>= 1;
                y += bottom;
                y >>= 1;
                x -= ((short *)icon)[2] >> 1;
                y -= ((short *)icon)[3] >> 1;
                y <<= 16;
                x += y;
                sprite[0] = x;
                sprite[1] = icon[0];
                sprite[2] = icon[1];
                gpu_alloc_draw_mode(ot, ((unsigned short *)icon)[4]);
            }
            break;
        }
        case 157:
            if ((int)GTMenuCountSetting16Upgrades() < 2) {
                int left, top, w, h, w2, h2;
                short *r = menu_alloc_clip(ot, 0);
                left = p->x;
                r[0] = left;
                top = p->y;
                r[1] = top;
                w = p->right-p->x;
                r[2] = w;
                h = p->bottom-p->y;
                r[3] = h;
            }
            break;
        case 9:
            GTMenuSetEntryPanelPosition(&g_title_ctx_ptr, 256, 176);
            GTMenuDrawEntryPanel(&g_title_ctx_ptr, ot);
            break;
        case 80:
            GTMenuSetItemPanelPosition(&g_gtmenu_box_b, 256, 156);
            GTMenuDrawItemPanel(&g_gtmenu_box_b, ot);
            break;
        case 79:
            gtmenu_format_signed_decimal_wide(wide, *(int *)(stats + 64));
            gtmenu_draw_wtext_right(ot, wide, p->right, p->bottom, 0x6e6e6e, alt);
            break;
        case 77:
            gtmenu_format_credits(wide, garage->extra);
            gtmenu_draw_wtext_right(ot, wide, p->right, p->bottom, 0x6e6e6e, alt);
            break;
        case 208: {
            char *data = scene + 40;
            gtmenu_format_credits(wide, *(unsigned *)(data+956)>>2);
            gtmenu_draw_wtext_right(ot, wide, p->right, p->bottom, 0x6e6e6e, alt);
            break;
        }
        case 205:
            GTMenuDrawInstalledPartLabels(ot, 32, 160);
            break;
        case 178: {
            char *data = scene + 40;
            crt_sprintf_gtos_alias(text, g_gtmenu_car_dimension_format, *(int *)(data+920));
            gtmenu_draw_text_left(ot, text, p->x, p->bottom, 0x6e6e6e, alt);
            break;
        }
        case 179: {
            char *data = scene + 40;
            crt_sprintf_gtos_alias(text, g_gtmenu_car_dimension_format, *(int *)(data+924));
            gtmenu_draw_text_left(ot, text, p->x, p->bottom, 0x6e6e6e, alt);
            break;
        }
        case 180: {
            char *data = scene + 40;
            crt_sprintf_gtos_alias(text, g_gtmenu_car_dimension_format, *(int *)(data+928));
            gtmenu_draw_text_left(ot, text, p->x, p->bottom, 0x6e6e6e, alt);
            break;
        }
        case 181: {
            char *data = scene + 40;
            crt_sprintf_gtos_alias(text, g_gtmenu_display_weight_format, GT2_KG_TO_DISPLAY_WEIGHT(*(int *)(data+932)));
            gtmenu_draw_text_left(ot, text, p->x, p->bottom, 0x6e6e6e, alt);
            break;
        }
        case 182: {
            char *data = scene + 40;
            int n;
            int value = *(int *)(data+936);
            n = value;
            if (value <= 0) crt_sprintf_gtos_alias(text, "----");
            else if ((n & 0xe000) >> 13) crt_sprintf_gtos_alias(text, g_gtmenu_multiplied_displacement_format, n & ~0xe000, (n & 0xe000)>>13);
            else crt_sprintf_gtos_alias(text, g_gtmenu_displacement_format, n);
            gtmenu_draw_text_left(ot, text, p->x, p->bottom, 0x6e6e6e, alt);
            break;
        }
        case 183: {
            char *data = scene + 40;
            gtmenu_draw_text_left(ot, g_gtmenu_car_spec_panel_labels[*(int *)(data+940)], p->x, p->bottom, 0x6e6e6e, alt);
            break;
        }
        case 184: {
            char *data = scene + 40;
            int n;
            n = gtmenu_draw_wtext_left(ot, gtmenu_get_preview_engine_text_first((void *)data), p->x, p->bottom, 0x6e6e6e, alt);
            gtmenu_draw_wtext_left(ot, gtmenu_get_preview_engine_text_third((void *)data), p->x+n+12, p->bottom, 0x6e6e6e, alt);
            break;
        }
        case 185: {
            char *data = scene + 40;
            {
                int value, rpm, raw, speed;
                raw = *(int *)(data+960);
                value = raw;
                speed = *(int *)(data+964);
                rpm = speed;
                if (raw <= 0) crt_sprintf_gtos_alias(text, "----");
                else if (speed <= 0) crt_sprintf_gtos_alias(text, g_gtmenu_power_ps_format, GT2_PS_TO_DISPLAY_POWER(value));
                else crt_sprintf_gtos_alias(text, g_gtmenu_power_rpm_format, GT2_PS_TO_DISPLAY_POWER(value), rpm);
                gtmenu_draw_text_left(ot, text, p->x, p->bottom, 0x6e6e6e, alt);
            }
            break;
        }
        case 186: {
            char *data = scene + 40;
            int value = *(int *)(data+968);
            int n = value;
            if (value <= 0) {
                crt_sprintf_gtos_alias(text, "----");
                gtmenu_draw_text_left(ot, text, p->x, p->bottom, 0x6e6e6e, alt);
            } else {
                int width;
                n = GT2_KGFM_TO_DISPLAY_TORQUE(n);
                crt_sprintf_gtos_alias(text, g_gtmenu_torque_format, n/10, n%10);
                width = gtmenu_draw_text_left(ot, text, p->x, p->bottom, 0x6e6e6e, alt);
                gtmenu_draw_wtext_left(ot, gtmenu_get_preview_torque_rpm_text((unsigned)data), p->x+width, p->bottom, 0x6e6e6e, alt);
            }
            break;
        }
        case 154: {
            char *data = scene + 40;
            int n;
            int value = *(short *)(data+916);
            n = value;
            if (value <= 0) crt_sprintf_gtos_alias(text, "----");
            else crt_sprintf_gtos_alias(text, "'%d", n);
            gtmenu_draw_text_left(ot, text, p->x, p->bottom, 0x6e6e6e, alt);
            break;
        }
        case 151: {
            char *data = scene + 40;
            icon = g_gtmenu_icons_40x72[*(int *)(data+940)];
            sprite = (unsigned *)ot_alloc_sprite(ot, 0x808080);
            x = p->x;
            right = p->right;
            y = p->y;
            bottom = p->bottom;
            x += right;
            x >>= 1;
            y += bottom;
            y >>= 1;
            x -= ((short *)icon)[2] >> 1;
            y -= ((short *)icon)[3] >> 1;
            y <<= 16;
            x += y;
            sprite[0] = x;
            sprite[1] = icon[0];
            sprite[2] = icon[1];
            gpu_alloc_draw_mode(ot, ((unsigned short *)icon)[4]);
            break;
        }
        case 76: {
            char *data = scene + 40;
            crt_sprintf_gtos_alias(text, g_gtmenu_display_weight_format, GT2_KG_TO_DISPLAY_WEIGHT(*(int *)(data+932)));
            gtmenu_draw_text_left(ot, text, p->x, p->bottom, 0x6e6e6e, alt);
            break;
        }
        case 74: {
            char *data = scene + 40;
            crt_sprintf_gtos_alias(text, g_gtmenu_display_power_format, GT2_PS_TO_DISPLAY_POWER(*(int *)(data+960)));
            gtmenu_draw_text_left(ot, text, p->x, p->bottom, 0x6e6e6e, alt);
            break;
        }
        case 71: {
            int n;
            int x = p->x;
            n = garage->current;
            if (n >= 0) {
                RowCar *car = (RowCar *)(n * sizeof(RowCar) + (unsigned)garage->cars);
                int key = car->id;
                int bottom = p->bottom;
                int flag = car->flags >> 15;
                GTMenuDrawAlignedCarName(ot, key, x, bottom, alt, 0, flag, 0, 0x6e6e6e);
            }
            break;
        }
        case 73: {
            int n;
            int value = *(int *)(record+32);
            n = value;
            if (value < 0) gtmenu_draw_text_left(ot, "----", p->x, p->bottom, 0x145a78, alt);
            else {
                gtmenu_format_value_wide(wide, GT2_PS_TO_DISPLAY_POWER(n));
                gtmenu_draw_wtext_right(ot, wide, p->right, p->bottom, 0x145a78, alt);
            }
            break;
        }
        case 72:
            gtmenu_format_value_wide(wide, GT2_PS_TO_DISPLAY_POWER(*(int *)(record+28)));
            gtmenu_draw_wtext_right(ot, wide, p->right, p->bottom, 0x145a78, alt);
            break;
        case 155:
            if ((unsigned)(*(unsigned short *)g_gtmenu_action_record - 3) < 2) {
                int name = GTMenuGetIndexedDisplayText(*(int *)(record+24));
                int x = (p->x+p->right)>>1;
                gtmenu_draw_wtext_left(ot, name, x-(gtmenu_measure_wtext((void *)name)>>1), p->bottom, 0x646464, alt);
            }
            break;
        case 6:
            if ((p->flags >> 29 ^ 1) & 1) {
                gtmenu_format_credits(wide, ((int (*)(unsigned int))GTMenu_GetCarPurchasePrice)(*(unsigned *)(p->name + 4)));
                gtmenu_draw_wtext_right(ot, wide, p->right-80, p->bottom+20, 0x2808080, alt);
            }
            break;
        case 78: {
            int n;
            int type = *(short *)g_gtmenu_action_record;
            int typeDiff = type ^ 1;
            if (!typeDiff) {
                gtmenu_format_credits(wide, *(int *)(record+48));
                gtmenu_draw_wtext_right(ot, wide, p->right, p->bottom, 0x6e6e6e, alt);
            } else if (!(typeDiff = type ^ 5)) {
                n = *(int *)(record+48);
                if (n > 0) {
                    gtmenu_format_credits(wide, n);
                    gtmenu_draw_wtext_right(ot, wide, p->right, p->bottom, 0x6e6e6e, alt);
                }
            } else if (*(int *)(record+36)) {
                gtmenu_draw_text_left(ot, (const char *)g_gtmenu_panel_text_record.bytes + 16, p->x, p->bottom, 0xf05028, alt);
            } else if ((n = *(int *)(record+48)) >= 0) {
                gtmenu_format_credits(wide, n);
                gtmenu_draw_wtext_right(ot, wide, p->right, p->bottom, 0x6e6e6e, alt);
            } else gtmenu_draw_text_left(ot, (const char *)g_gtmenu_panel_text_record.bytes, p->x, p->bottom, 0x2850f0, alt);
            break;
        }
        case 17:
            gtmenu_draw_centered_car_preview_sprite((void *)(scene + 40), (unsigned)back, (p->x+p->right)>>1, (p->y+p->bottom)>>1);
            break;
        case 148:
            gtmenu_draw_car_color_swatches(scene + 40, (unsigned)back, p->right, p->y);
            break;
        case 7:
            GTMenuCopyPreviewCarVariantText((void *)(scene + 40), (unsigned)wide);
            gtmenu_draw_wtext_right(back, wide, p->right, p->bottom, 0x6e6e6e, alt);
            break;
        case 10: {
            int n;
            {
                int left, top, w, h, w2, h2;
                short *view = (short *)(scene+1144);
                int width = p->right - p->x;
                int height = p->bottom - p->y;
                view[94] = 0;
                view[95] = 0;
                view[96] = width;
                view[97] = height;
                w2 = p->right - p->x;
                h2 = p->bottom - p->y;
                n = ((w2 << 8) / h2) >> 1;
                view[98] = -n;
                view[99] = n;
                view[100] = 179;
                view[101] = -50;
                view[102] = 800;
                view[103] = 32767;
                gtmenu_render_car_preview(scene + 40, layer, view);
                left = p->x;
                rect[0] = left;
                w = p->right-p->x;
                rect[2] = w;
                top = p->y;
                rect[1] = top;
                h = p->bottom-p->y;
                rect[3] = h;
                ot_layer_set_clip(layer, rect);
            }
            break;
        }
        case 94 ... 103: {
            int n;
            int rankIndex = id - 94;
            rank = (signed char *)(rankIndex * sizeof(*ranksB) + (unsigned)ranksB);
            n = rank[1] - 1;
            if (n >= 0) {
                icon = g_gtmenu_icons_24x24[n];
                sprite = (unsigned *)ot_alloc_sprite(ot, 0x808080);
                x = p->x;
                right = p->right;
                y = p->y;
                bottom = p->bottom;
                x += right;
                x >>= 1;
                y += bottom;
                y >>= 1;
                x -= ((short *)icon)[2] >> 1;
                y -= ((short *)icon)[3] >> 1;
                y <<= 16;
                x += y;
                sprite[0] = x;
                sprite[1] = icon[0];
                sprite[2] = icon[1];
                gpu_alloc_draw_mode(ot, ((unsigned short *)icon)[4]);
            }
            break;
        }
        case 105 ... 114: {
            int n;
            int rankIndex = id - 105;
            rank = (signed char *)(rankIndex * sizeof(*ranksA) + (unsigned)ranksA);
            n = rank[1] - 1;
            if (n >= 0) {
                icon = g_gtmenu_icons_24x24[n];
                sprite = (unsigned *)ot_alloc_sprite(ot, 0x808080);
                x = p->x;
                right = p->right;
                y = p->y;
                bottom = p->bottom;
                x += right;
                x >>= 1;
                y += bottom;
                y >>= 1;
                x -= ((short *)icon)[2] >> 1;
                y -= ((short *)icon)[3] >> 1;
                y <<= 16;
                x += y;
                sprite[0] = x;
                sprite[1] = icon[0];
                sprite[2] = icon[1];
                gpu_alloc_draw_mode(ot, ((unsigned short *)icon)[4]);
            }
            break;
        }
        case 83 ... 92: {
            int n;
            int rankIndex = id - 83;
            rank = (signed char *)(rankIndex * sizeof(*ranksIC) + (unsigned)ranksIC);
            n = rank[1] - 1;
            if (n >= 0) {
                icon = g_gtmenu_icons_24x24[n];
                sprite = (unsigned *)ot_alloc_sprite(ot, 0x808080);
                x = p->x;
                right = p->right;
                y = p->y;
                bottom = p->bottom;
                x += right;
                x >>= 1;
                y += bottom;
                y >>= 1;
                x -= ((short *)icon)[2] >> 1;
                y -= ((short *)icon)[3] >> 1;
                y <<= 16;
                x += y;
                sprite[0] = x;
                sprite[1] = icon[0];
                sprite[2] = icon[1];
                gpu_alloc_draw_mode(ot, ((unsigned short *)icon)[4]);
            }
            break;
        }
        case 116 ... 125: {
            int n;
            int rankIndex = id - 116;
            rank = (signed char *)(rankIndex * sizeof(*ranksIB) + (unsigned)ranksIB);
            n = rank[1] - 1;
            if (n >= 0) {
                icon = g_gtmenu_icons_24x24[n];
                sprite = (unsigned *)ot_alloc_sprite(ot, 0x808080);
                x = p->x;
                right = p->right;
                y = p->y;
                bottom = p->bottom;
                x += right;
                x >>= 1;
                y += bottom;
                y >>= 1;
                x -= ((short *)icon)[2] >> 1;
                y -= ((short *)icon)[3] >> 1;
                y <<= 16;
                x += y;
                sprite[0] = x;
                sprite[1] = icon[0];
                sprite[2] = icon[1];
                gpu_alloc_draw_mode(ot, ((unsigned short *)icon)[4]);
            }
            break;
        }
        case 127 ... 136: {
            int n;
            int rankIndex = id - 127;
            rank = (signed char *)(rankIndex * sizeof(*ranksIA) + (unsigned)ranksIA);
            n = rank[1] - 1;
            if (n >= 0) {
                icon = g_gtmenu_icons_24x24[n];
                sprite = (unsigned *)ot_alloc_sprite(ot, 0x808080);
                x = p->x;
                right = p->right;
                y = p->y;
                bottom = p->bottom;
                x += right;
                x >>= 1;
                y += bottom;
                y >>= 1;
                x -= ((short *)icon)[2] >> 1;
                y -= ((short *)icon)[3] >> 1;
                y <<= 16;
                x += y;
                sprite[0] = x;
                sprite[1] = icon[0];
                sprite[2] = icon[1];
                gpu_alloc_draw_mode(ot, ((unsigned short *)icon)[4]);
            }
            break;
        }
        case 138 ... 147: {
            int n;
            int rankIndex = id - 138;
            rank = (signed char *)(rankIndex * sizeof(*ranksS) + (unsigned)ranksS);
            n = rank[1] - 1;
            if (n >= 0) {
                icon = g_gtmenu_icons_24x24[n];
                sprite = (unsigned *)ot_alloc_sprite(ot, 0x808080);
                x = p->x;
                right = p->right;
                y = p->y;
                bottom = p->bottom;
                x += right;
                x >>= 1;
                y += bottom;
                y >>= 1;
                x -= ((short *)icon)[2] >> 1;
                y -= ((short *)icon)[3] >> 1;
                y <<= 16;
                x += y;
                sprite[0] = x;
                sprite[1] = icon[0];
                sprite[2] = icon[1];
                gpu_alloc_draw_mode(ot, ((unsigned short *)icon)[4]);
            }
            break;
        }
        }
        i++;
    } while (1);
    if (*scene && ((unsigned)g_gtmenu_panel_flags >> 9 & 1)) {
        short *rect = menu_alloc_clip(ot + 12, 0);
        rect[0] = rect[1] = 0;
        rect[2] = 512;
        rect[3] = 504;
    }
}

typedef struct {
    unsigned char pad_0x0[156];
    unsigned int field_0x9c;
    unsigned int field_0xa0;
    unsigned int field_0xa4;
    unsigned short field_0xa8;
    unsigned short field_0xaa;
    unsigned short field_0xac;
    unsigned char pad_0xae[2];
    unsigned int field_0xb0;
    unsigned int field_0xb4;
    unsigned int field_0xb8;
    unsigned char pad_0xbc[16];
    unsigned short field_0xcc;
    unsigned char pad_0xce[2];
    unsigned char field_0xd0;
    unsigned char field_0xd1;
    unsigned char pad_0xd2[2];
    unsigned int field_0xd4;
} GTMenuPartStyleView;

void GTMenuInitPanelAnimationStyle(char *part)
{
    GTMenuPartStyleView *style = (GTMenuPartStyleView *)part;

    style->field_0xd0 = 1;
    style->field_0xa8 = 160;
    style->field_0xaa = 0x1500;
    style->field_0xd1 = 0;
    style->field_0xd4 = 0x525252;
    style->field_0xac = 0;
    style->field_0xb0 = 0;
    style->field_0xb4 = 0;
    style->field_0xb8 = 0;
    style->field_0xa0 = 0;
    style->field_0x9c = 0;
    style->field_0xa4 = 0x94ccc;
    style->field_0xcc = 400;
}

static void GTMenuAdvancePanelAnimationAngle(unsigned int arg1, unsigned int arg2)
{
    unsigned int var1;
    unsigned int var2;

    var1 = arg1 + 170;
    var2 = *(unsigned short *)(void *)var1;
    *(unsigned short *)(void *)(arg1 + 168) = 110;
    *(unsigned short *)(void *)var1 = var2 + arg2 & 0x3fff;
}


void GTMenuStartFastPanelAnimation(GTMenuActionByteShortView *arg1)
{
    arg1->field_0x552 = 1;
    arg1->field_0x554 = 64;
}

extern unsigned char g_overlay_transition_state[];
extern int g_gtmenu_active_panel_ptr;
extern unsigned int GTMenuLoadPanelResourceTables(unsigned int, unsigned int);
void GTMenuInitEventPanelState(unsigned char *menu, int *init, const GTMenuCarPreviewConfig *config)
{
    struct Buffers { int a, b, c; };
    unsigned char *state = g_overlay_transition_state;
    *(struct Buffers *)(menu + 28) = *(struct Buffers *)init;
    *(int *)(menu + 8) = -1;
    *(int *)(menu + 12) = -1;
    menu[0] = 0;
    *(int *)(menu + 4) = *(int *)(state + 8);
    *(short *)(menu + 1360) = *(short *)(state + 12);
    *(int *)(menu + 16) = 0;
    *(int *)(menu + 20) = 0;
    menu[1362] = 0;
    *(short *)(menu + 1364) = 0;
    gtmenu_init_car_preview(menu + 40, config);
    GTMenuInitPanelAnimationStyle((char *)menu + 1144);
    GTMenuLoadPanelResourceTables(init[1], 22720);
    GTMenuLoadRaceBlockTexturePage((void *)init[0]);
    GTMenuSetPanelResourceBuffers(init[2], init[0]);
    GTMenuSwitchPanelEvent((unsigned int)menu, *(int *)(menu + 4), 0);
    if (*(short *)(menu + 1360) >= 0)
        GTMenuQueueMusicChange(*(short *)(menu + 1360));
    *(int *)(menu + 8) = g_gtmenu_active_panel_ptr;
}

static void GTMenuDrawCurrentEventPanels(unsigned char *menu, unsigned int ot)
{
    unsigned char *panel;
    GTMenuDrawEventPanels(ot + 4, *(unsigned int *)(menu + 36), *(unsigned int *)(menu + 24));
    panel = menu + 40;
    if (*(signed char *)(panel + 356)) {
        GTMenuApplyPendingPreviewColor((GTMenuCarPreviewPaletteRefreshView *)panel);
    }
}

void GTMenuUpdatePanelAnimation(unsigned int arg1)
{
    unsigned int var1;
    unsigned int var2;
    unsigned char var3;
    unsigned int var4;
    unsigned int var5;

    var1 = arg1 + 1144;
    GTMenuAdvancePanelAnimationAngle(var1, 12);
    var2 = arg1 + 1362;
    var3 = *(signed char *)(void *)var2 == 0;
    if (!var3) {
        var4 = arg1 + 1364;
        var5 = (unsigned int)*(unsigned short *)(void *)var4 - 1;
        *(unsigned short *)(void *)var4 = var5;
        if ((int)(var5 << 16) <= 0) {
            *(unsigned char *)(void *)var2 = 0;
            *(unsigned int *)(void *)(arg1 + 60) = 0;
        }
        GTMenuAdvancePanelAnimationAngle(var1, 113);
    }
}

extern int g_gtmenu_panel_entry_count, g_gtmenu_panel_flags;
extern unsigned char g_gtmenu_action_record[], g_gtmenu_panel_music_selection;
extern void gtmenu_compute_part_power_preview(void *, int);
extern void gtmenu_set_current_car_part_record(void *, int);
static void GTMenuSwitchPanelEvent(unsigned int arg1, int index, unsigned int keep)
{

    struct Panel {
        char active;
        int index, previous, older, reserved[2];
        unsigned int *result;
        int event, unused, packet;
        char data[1320];
        short selection;
    };
#define panel ((struct Panel *)arg1)
    int old = panel->index;
    unsigned int flags = g_gtmenu_panel_flags;
    int selection, valid;
    panel->index = index;
    GTMenuSetPanelEvent(index, panel->event);
    panel->result = GTMenuEvaluatePanelEvent(panel->event, panel->packet);
    panel->active = 1;
    if (((unsigned int)g_gtmenu_panel_flags >> 8) & 1) {
        int changed = ((flags >> 8) & 1) ^ 1;
        if (changed) {
            panel->older = panel->previous;
            panel->previous = old;
        }
    } else if (index & 0x80000000u) {
        if (!(old & 0x80000000u)) {
            panel->older = panel->previous;
            panel->previous = old;
        }
    } else {
        panel->older = panel->previous;
        panel->previous = g_gtmenu_active_panel_ptr;
    }
    for (index = 0;; index++) {
        unsigned int *entry, *item;
        int id;
        if (index >= g_gtmenu_panel_entry_count) break;
        entry = GTMenuGetPanelEntry(index);
        item = entry;
        id = entry[2] & 0xffff;
        if ((entry[2] >> 28) & 1) {
            gtmenu_ensure_current_garage_car_preview(panel->data);
            gtmenu_set_type5_record(g_gtmenu_action_record);
        }
        if ((unsigned)(id - 20) <= 50) {
            id -= 20;
            gtmenu_compute_part_power_preview(g_gtmenu_action_record, id);
            gtmenu_set_current_car_part_record(g_gtmenu_action_record, id);
        }
        if (id == 9) GTMenuSetEntryPanelEntry(&g_title_ctx_ptr, (int)entry);
        if (id == 80) {
            if (!keep) GTMenuInitItemPanel(&g_gtmenu_box_b, 0);
            GTMenuSetItemPanelItem(&g_gtmenu_box_b, (unsigned int)item, *(unsigned char *)&g_gtmenu_panel_flags);
        }
    }
    selection = g_gtmenu_panel_music_selection;
    valid = selection ^ 255;
    if (valid && selection != panel->selection) {
        GTMenuQueueMusicChange(selection);
        panel->selection = selection;
    }
#undef panel
}

unsigned int GTMenuFindEntryPanelCursorTarget(void)
{
    int var1;
    unsigned int var2;

    var1 = 0;
    for (;;) {
        if (var1 >= *(int *)&g_gtmenu_panel_entry_count) {
            return 0;
        }
        var2 = GTMenuGetPanelEntry(var1);
        if (*(unsigned short *)(void *)(var2 + 8) != 9) {
            var1 = var1 + 1;
        } else {
            return var2;
        }
    }
}

static unsigned int GTMenuFindItemPanelCursorTarget(void)
{
    int var1;
    unsigned int var2;

    var1 = 0;
    for (;;) {
        if (var1 >= *(int *)&g_gtmenu_panel_entry_count) {
            return 0;
        }
        var2 = GTMenuGetPanelEntry(var1);
        if (*(unsigned short *)(void *)(var2 + 8) != 80) {
            var1 = var1 + 1;
        } else {
            return var2;
        }
    }
}

void gtmenu_panel_noop(void)
{
}

/* The retail linker rounds this unit's read-only contribution to eight
 * bytes relative to its start.  Subsection 1 follows even deferred RTTI. */
