/* Car preparation overlay: part table loading, RGB555-to-HSV color selection, garage slot updates, and race setup entry construction. */
#include "car_prep_entry.h"
#include "carprep_init.h"
#include "packed_table.h"
#include <string.h>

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

typedef struct {
    unsigned short lo;
    unsigned short hi;
    unsigned short mid;
    unsigned char grade;
} CarSpec;

typedef struct {
    int car_id;
    unsigned char pad_04[4];
    CarRecord rec;
    unsigned char pad_8c[8];
    unsigned short spec_lo;
    unsigned short spec_mid;
    unsigned short spec_hi;
    unsigned char pad_9a[10];
} CarSlot;

typedef struct {
    int count;
    CarSlot entries[100];
    unsigned char pad_4014[20];
} CarGarageSlot;

typedef struct {
    unsigned char pad_00[0x3c74];
    CarGarageSlot slots[4];
} CarPrepGameState;

typedef struct {
    unsigned char pad[2];
    char mode;
    unsigned char pad_3[3];
    short first, second;
    unsigned char pad_a[14];
    char car_flag;
    unsigned char pad_19[135];
    short slot_first[2];
    short slot_second[2];
    unsigned char pad_a8[14];
    char slot_flag[2];
    unsigned char pad_b8[528];
    int active;
    int force_parts;
    unsigned char pad_2d0[4];
} CarPrepState;

static CarPrepState s_carprep_state_copy;
static unsigned char s_carprep_work_buffer[0xc8000];
static CarSource s_carprep_car_source;
extern CarPrepGameState g_game_state;

static void carprep_load_part_tables(CarSource *p, int id);
static void carprep_load_record_parts(CarSource *car, const CarRecord *record);
void compute_car_performance_summary(CarSource *src, CarSpec *spec);
int apply_car_part_selection(void *dst, int slot, int val);

static inline CarSlot *get_garage_entry(CarPrepGameState *gs, int a, int b)
{
    CarGarageSlot *slot = &gs->slots[a];
    return &slot->entries[b];
}

static inline int car_part_value(int table, int row, int field)
{
    const unsigned char *part = table_lookup_row(table, row);
    return part[field];
}

void initialize_car_record_from_id(int id, CarRecord *rec);
int find_car_part_row_by_kind(int kind, int id, int flag);
int find_car_table5_row_by_variant(int id, unsigned char n, int *out);

static void carprep_load_part_tables(CarSource *p, int id)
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

static void carprep_load_record_parts(CarSource *car, const CarRecord *record)
{
    car->rec = *record;
    car->first_parts[0] = car_part_value(18, record->fields[7], 8);
    car->first_parts[1] = car_part_value(0, record->fields[0], 8);
    car->first_parts[2] = car_part_value(1, record->fields[1], 8);
    car->part_3 = car_part_value(22, record->fields[9], 8);
    car->part_4 = car_part_value(23, record->fields[10], 4);
    car->middle_parts[1] = car_part_value(17, record->fields[6], 8);
    car->middle_parts[2] = car_part_value(15, record->fields[20], 8);
    car->middle_parts[3] = car_part_value(14, record->fields[19], 8);
    car->middle_parts[4] = car_part_value(16, record->fields[21], 8);
    car->middle_parts[5] = car_part_value(10, record->fields[16], 8);
    car->middle_parts[6] = car_part_value(7, record->fields[13], 8);
    car->middle_parts[7] = car_part_value(8, record->fields[14], 8);
    car->middle_parts[8] = car_part_value(11, record->fields[17], 8);
    car->middle_parts[9] = car_part_value(9, record->fields[15], 8);
    car->middle_parts[10] = car_part_value(12, record->fields[18], 8);
    car->middle_parts[11] = car_part_value(19, record->fields[23], 8);
    car->middle_parts[12] = car_part_value(20, record->fields[22], 8);
    car->middle_parts[13] = car_part_value(4, record->fields[11], 11);
    car->tuned = car_part_value(5, record->fields[12], 14);
    car->last_parts[0] = car_part_value(27, record->fields[24], 8);
    car->last_parts[1] = car_part_value(28, record->fields[25], 8);
    car->last_parts[2] = car_part_value(21, record->fields[8], 8);
    car->last_parts[3] = car_part_value(2, record->fields[2], 8);
    car->last_parts[4] = 0;
    car->last_parts[5] = 0;
    car->last_parts[6] = car_part_value(13, record->fields[5], 4);
}

static void carprep_write_slot_specs(CarSlot *dst, CarSource *src)
{
    CarSpec spec;
    int tuned; unsigned short hi, lo;

    dst->rec = src->rec;
    compute_car_performance_summary(src, &spec);
    hi = dst->spec_hi & 0xc000; dst->spec_hi = hi | spec.hi;
    dst->spec_mid = spec.mid;
    lo = dst->spec_lo & 0xe000; dst->spec_lo = lo | spec.lo;
    dst->spec_lo = (dst->spec_lo & 0x1fff) | (spec.grade << 13);
    tuned = src->tuned > 0;
    dst->spec_hi = (dst->spec_hi & 0x7fff) | (tuned << 15);
}

static void carprep_update_garage_parts(int a, int b, int c)
{
    CarSlot *entry = get_garage_entry(&g_game_state, a, b);

    carprep_clear_work_buffer(&s_carprep_car_source);
    carprep_load_part_tables(&s_carprep_car_source, entry->car_id);
    carprep_load_record_parts(&s_carprep_car_source, &entry->rec);
    if (c != 0) {
        apply_car_part_selection(&s_carprep_car_source, 3, 7);
        apply_car_part_selection(&s_carprep_car_source, 4, 7);
    } else if ((s_carprep_car_source.part_3 == 7) | (s_carprep_car_source.part_4 == 7)) {
        apply_car_part_selection(&s_carprep_car_source, 3, 0);
        apply_car_part_selection(&s_carprep_car_source, 4, 0);
    }
    carprep_write_slot_specs(entry, &s_carprep_car_source);
}

static int carprep_max3(int a, int b, int c)
{
    if (a > b) {
        if (c > a)
            return c;
    } else {
        if (c > b)
            return c;
        return b;
    }
    return a;
}

static int carprep_min3(int a, int b, int c)
{
    if (a < b) {
        if (c < a)
            return c;
    } else {
        if (c < b)
            return c;
        return b;
    }
    return a;
}

typedef struct {
    unsigned char pad[92];
    CarPrepEntry entries[1];
} CarPrepList;

char *get_car_variant_trailing_data(int id);
void build_packed_car_record(void *src, CarRecord *dst);
void buildCarSettingsFromRecord(CarRecord *rec, void *data);

static inline void *entry_data(CarPrepGameState *gs, int i)
{
    return (char *)gs + (0x14fda + i * 448);
}

static void carprep_rgb555_to_hsv(unsigned short col, short *hsv)
{
    int r, g, b;
    int max, min;
    int s, h;

    r = col & 0x1f;
    g = (col & 0x3e0) >> 5;
    b = (col & 0x7c00) >> 10;
    max = carprep_max3(r, g, b);
    min = carprep_min3(r, g, b);
    if (max == 0) {
        s = 0;
    } else {
        s = ((max - min) << 5) / max;
    }
    h = 0;
    if (s != 0) {
        int rc = ((max - r) << 5) / (max - min);
        int gc = ((max - g) << 5) / (max - min);
        int bc = ((max - b) << 5) / (max - min);

        if (r == max) {
            h = bc - gc;
        }
        if (g == max) {
            h = 64 + rc - bc;
        }
        if (b == max) {
            h = 128 + gc - rc;
        }
        h *= 60;
        while (h < 0) {
            h += 11520;
        }
        while (h >= 11520) {
            h -= 11520;
        }
    }
    hsv[0] = h >> 5;
    hsv[1] = s;
    hsv[2] = max;
}

typedef struct {
    unsigned char pad[5];
    unsigned char color_id;
    unsigned short color_val;
} CarColorDst;

extern unsigned char g_five_character_decode_table[];
unsigned short get_car_variant_value_by_code(int car_id, int color_id);
int get_car_variant_values_and_codes(int car_id, unsigned short **out_colors, unsigned char **out_ids);
unsigned int next_seeded_random(int seed);

static inline unsigned char lookup_color_id(int idx)
{
    return g_five_character_decode_table[idx & 0x3f];
}

struct StrideTable {
    char *base;
    unsigned short stride;
};

struct TableDirectory {
    char header[6];
    unsigned short selector;
    struct StrideTable tables[1];
};

#include "packed_table_directory.h"

typedef struct {
    int car_id;
    signed char pad_4;
    unsigned char color_id;
    unsigned short color_val;
    unsigned short model;
} CarPick;

extern int table_directory_mode;
extern struct TableDirectory *override_table_directory;
int count_nonzero_entries_after_header_16(const unsigned int *models);
char *stride_table_get_row(struct StrideTable *table, int index);
int is_car_available_in_current_region(int car_id);

#include "carprep_setup.h"
static int carprep_pick_model_and_color(CarPick *dst, struct PackedTableDirectory *group, const ModelList *models,
                  int seed, CarPick *taken, int ntaken)
{
    short hsv[3];
    unsigned short *colors;
    unsigned char *ids;
    struct StrideTable *table;
    int tries;
    int count;
    unsigned int model;
    unsigned short color;
    int index;
    int i;
    int car_id;
    unsigned char id;
    unsigned short col;
    unsigned int n, k;
    int r;
    int hit;
    int ok;
    struct StrideTable *t;

    if (table_directory_mode == 2)
        t = &override_table_directory->tables[1];
    else
        t = &group->tables[1];
    tries = 64;
    table = t;
    count = count_nonzero_entries_after_header_16((const unsigned int *)models);
    if (count <= 0)
        return 0;
    goto pick;
retry:
    tries--;
pick:
    {
        k = next_seeded_random(seed) % count;
        color = models->entry[k] >> 26;
        model = models->entry[k];
        ok = is_car_available_in_current_region(*(int *)stride_table_get_row(table, (model & 0xffff) - 1)) == 1;
        if (!ok) goto pick;
    }
    for (i = 0; ; i++) {
        int cid;

        if (i >= ntaken)
            break;
        hit = taken[i].model == (model & 0xffff);
        cid = *(int *)stride_table_get_row(table, (model & 0xffff) - 1);
        hit |= taken[i].car_id == cid;
        if (hit) {
            r = next_seeded_random(seed);
            if (((r & 31) < 29) & (tries > 0))
                goto retry;
        }
    }
car_id = *(int *)stride_table_get_row(table, (model & 0xffff) - 1);
    index = model;
    if (color != 0) {
        id = lookup_color_id(color);
        col = get_car_variant_value_by_code(car_id, (char)id);
    } else {
        n = get_car_variant_values_and_codes(car_id, &colors, &ids);
        i = 0;
        do {
            k = next_seeded_random(seed) % n;
            carprep_rgb555_to_hsv(colors[k], hsv);
            if (hsv[1] > 5)
                break;
            i++;
        } while (i < 2);
        id = ids[k];
        col = colors[k];
    }
    dst->car_id = car_id;
    dst->color_id = id;
    dst->color_val = col;
    dst->model = index;
    return color;
}

static void carprep_select_car_color(CarColorDst *dst, int car_id, int color_index, int seed)
{
    unsigned short *colors;
    unsigned char *ids;
    unsigned char id;
    unsigned short col;

    if (color_index != 0) {
        id = lookup_color_id(color_index);
        col = get_car_variant_value_by_code(car_id, (char)id);
    } else {
        unsigned int count = get_car_variant_values_and_codes(car_id, &colors, &ids);
        unsigned int idx = next_seeded_random(seed) % count;
        id = ids[idx];
        col = colors[idx];
    }
    dst->color_id = id;
    dst->color_val = col;
}

extern int g_gtmenu_event_directory;
extern int g_license_test_table_directory;

#include "race.h"

extern RaceOpts g_race_options;
int disp_wait_vsync(int);
char *packed_directory_get_name_entry(void *tables, int id);
RaceDef *packed_directory_find_row_by_name(void *tables, char *name);
void copy_string_to_second_16byte_field(RaceSetup *setup, char *name);
void set_session_course_by_name(RaceSetup *setup, char *desc);
void *resolve_packed_event_row(int model);
void build_packed_car_record_with_overrides(void *src, CarRecord *dst);

static inline void *race_tables(int flag)
{
    void *t = (void *)g_license_test_table_directory;
    void *a = (void *)g_gtmenu_event_directory;
    if (flag != 0)
        t = a;
    return t;
}

RaceSetup *carprep_prepare_race_setup(int load, int flag, RaceDef *def, void *car1, CarPick *pick1, void *car2, CarPick *pick2)
{
    CarPick picks[6];
    int seed;
    void *tables;
    RaceSetup *setup;
    const ModelList *models;
    CarPick *pick, *list;
    int npicks, i, j, n;
    unsigned char *gs;
    unsigned long base;

    gs = (unsigned char *)&g_game_state;
    base = (unsigned long)gs;
    setup = (RaceSetup *)(gs + 0xbf7c);
    tables = race_tables(flag);
    if (load == 0) {
        models = (const ModelList *)def;

        setup->field_58 = 0;
        seed = disp_wait_vsync(0);
        memset(setup, 0, sizeof(*setup));
        setup->tag = *(RaceTag *)(base + 1);
        setup->kind[0] = 2;
        setup->kind[1] = 2;
        setup->kind[2] = 4;
        setup->kind[3] = 5;
        setup->b12 = 0;
        setup->b13 = def->opts.b[0] == 0;
        setup->b14 = 0;
        setup->b15 = def->opts.b[1];
        copy_string_to_second_16byte_field(setup, packed_directory_get_name_entry(tables, def->name_id));
        set_session_course_by_name(setup, packed_directory_get_name_entry(tables, def->desc_id));
        strcpy(setup->title, packed_directory_get_name_entry(tables, def->title_id));
        setup->field_57c = -1;
        setup->field_582 = -1;
        setup->field_584 = -1;
        setup->field_586 = 0;
        setup->field_580 = 0;
        setup->flags = (setup->flags | 1) & ~6;
        npicks = 0;
        if (pick1 != 0) {
            picks[0] = *pick1;
            picks[0].model = 0;
            npicks = 1;
        }
        if (pick2 != 0) {
            picks[npicks] = *pick2;
            picks[npicks].model = 0;
            npicks++;
        }
        {
            int count = count_nonzero_entries_after_header_16((const unsigned int *)def);
            if (count > 0)
                n = 6;
            else if (count <= 0)
                n = 6;
        }
        setup->count = n;
        list = picks;
        for (i = 0; ; i++) {
            CarPrepEntry *entry;
            unsigned char *row;
            int type, color;

            if (i >= n)
                break;
            pick = &list[i];
            entry = &setup->entries[i];
            color = 0;
            type = 1;
            switch (i) {
            case 0:
                if (pick1 != 0)
                    type = 3;
                break;
            case 1:
                if (pick2 != 0)
                    type = 4;
                break;
            }
            memset(entry, 0, sizeof(*entry));
            if (i >= npicks) {
                color = carprep_pick_model_and_color(pick, (struct PackedTableDirectory *)tables, models,
                                      (int)&seed, list, npicks++);
                pick->pad_4 = 0;
            }
            entry->car_id = pick->car_id;
            entry->value = (char)pick->color_id;
            set_active(entry, 1);
            entry->type = n - (i + 1);
            {
                void *src = car2;
                switch (type) {
                case 2:
                case 3:
                    src = car1;
                case 4:
                    build_packed_car_record(src, &entry->rec);
                    break;
                default:
                    build_packed_car_record_with_overrides(resolve_packed_event_row(pick->model), &entry->rec);
                    row = table_lookup_row(5, entry->rec.fields[12]);
                    if (row[14] != 0) {
                        entry->car_id = *(int *)(row + 8);
                        carprep_select_car_color((CarColorDst *)pick, entry->car_id, color, (int)&seed);
                        entry->value = (char)pick->color_id;
                    }
                    break;
                }
            }
            if (flag != 0)
            {
                unsigned char *raw = (unsigned char *)&entry->rec;
                raw[122] |= 0x40;
            }
            entry->group = type;
            set_entry_flags(entry, pick->pad_4);
            strcpy(entry->name, get_car_variant_trailing_data(entry->car_id));
        }
    } else {
        def = packed_directory_find_row_by_name(tables, setup->name);
    }
    g_race_options = def->opts;
    for (j = 0; ; j++) {
        CarPrepEntry *entry;

        if (j >= setup->count)
            break;
        entry = &setup->entries[j];
        buildCarSettingsFromRecord(&entry->rec, entry_data(&g_game_state, j));
    }

    return setup;
}

CarPrepEntry *carprep_set_list_entry(CarPrepList *list, int i, int type, int group, int flags, int id, int value, void *src)
{
    CarPrepEntry *entry = &list->entries[i];
    if (type >= 0) {
        memset(entry, 0, sizeof(*entry));
        entry->active = 1;
        entry->type = type;
    }
    entry->group = group;
    entry->car_id = id;
    entry->flags = flags;
    entry->value = value;
    strcpy(entry->name, get_car_variant_trailing_data(entry->car_id));
    build_packed_car_record(src, &entry->rec);
    buildCarSettingsFromRecord(&entry->rec, entry_data(&g_game_state, i));
    return entry;
}

#include "arcade_dispatch.h"

static CarPrepEntry *carprep_set_entry_from_source(CarPrepEntryList *list, int i, int type, int group, int flags, CarPrepEntrySource *src, int a, int b)
{
    CarPrepEntry *entry = &list->entries[i];
    CarRecord *rec;
    void *data = entry_data(&g_game_state, i);
    if (type >= 0) {
        memset(entry, 0, sizeof(*entry));
        entry->active = 1;
        entry->type = type;
    }
    entry->group = group;
    entry->flags = flags;
    entry->car_id = src->car_id;
    entry->value = src->value;
    entry->rec = src->rec;
    rec = &entry->rec;
    ((unsigned char *)rec)[122] |= 0x40;
    strcpy(entry->name, get_car_variant_trailing_data(entry->car_id));
    list->field_582 = a;
    list->field_584 = b;
    buildCarSettingsFromRecord(rec, data);
    return entry;
}

int load_car_data_table_directory(void *buffer, int size);
static void carprep_populate_garage_entries(CarPrepState *state);
static void carprep_load_garage_car_source(int first, int second);
void race_session_overlay_entry(int);
void overlay_switch_to_entry(int slot, void (*callback)(int), ...);

static inline CarSlot *carprep_load_car(CarPrepGameState *gs, int a, int b, int c)
{
    CarGarageSlot *slot = &gs->slots[a];
    carprep_update_garage_parts(a, b, c);
    return &slot->entries[b];
}

static void carprep_populate_garage_entries(CarPrepState *state)
{
    unsigned long base = (unsigned long)&g_game_state;
    CarPrepEntryList *list = (CarPrepEntryList *)(base + 0xbf7c);
    CarPrepEntryList *entries = list;
    int i, a;

    switch (state->mode) {
    case 0:
        for (i = 0; ; i++) {
            if (i >= 2)
                return;
            a = state->slot_first[i];
            if (a >= 0) {
                carprep_set_entry_from_source(entries, i, i, i + 3, state->slot_flag[i],
                              (CarPrepEntrySource *)carprep_load_car(&g_game_state, a, state->slot_second[i], state->force_parts), -1, -1);
            }
        }
        break;
    case 6:
        a = state->first;
        if (a >= 0) {
            carprep_set_entry_from_source(entries, 0, 0, 3, state->car_flag,
                          (CarPrepEntrySource *)carprep_load_car(&g_game_state, a, state->second, state->force_parts), a, state->second);
        }
        break;
    case 4:
        a = state->first;
        if (a >= 0) {
            CarGarageSlot *slot = &((CarPrepGameState *)base)->slots[a];
            CarSlot *entry;
            carprep_update_garage_parts(a, state->second, state->force_parts);
            entry = &slot->entries[state->second];
            carprep_set_entry_from_source(list, 0, -1, 3, state->car_flag, (CarPrepEntrySource *)entry, a, state->second);
        }
        break;
    }
}

static void carprep_load_garage_car_source(int first, int second)
{
    unsigned long base = (unsigned long)&g_game_state;
    CarSource *dst = (CarSource *)((base + 0xc6c0) & ~3UL);
    CarSlot *entry = get_garage_entry(&g_game_state, first, second);

    carprep_clear_work_buffer(dst);
    carprep_load_part_tables(dst, entry->car_id);
    carprep_load_record_parts(dst, &entry->rec);
}

void carprep_run_overlay(void)
{
    unsigned long base = (unsigned long)&g_game_state;
    CarPrepState *state = (CarPrepState *)((base + 0xc6c0) & ~3UL);
    s_carprep_state_copy = *state;
    if (state->active) {
        g_license_test_table_directory = load_car_data_table_directory(s_carprep_work_buffer, 0xc8000);
        carprep_populate_garage_entries(&s_carprep_state_copy);
        if (state->mode == 6)
            carprep_load_garage_car_source(state->first, state->second);
    }
    overlay_switch_to_entry(0, race_session_overlay_entry, 0);
}
