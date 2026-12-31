/*
 * Save-game record helpers: packed 4-bit event nibbles, split-credit math,
 * Arcade course unlock flags, ranked Machine Test tables, and Garage slots.
 */
#include "boot/resident_boot_common.h"
#include "gt2_config.h"
#include <memory.h>
#include <strings.h>
#include "car/car_gear_ratios.h"
#include "car/engine_curve.h"
#include "car/packed_table.h"
#include "race/race_block.h"
#include "car/table_hook.h"
#include "car/car_parts.h"
#include "save/save_records_and_garage.h"

enum {
    CAR_PART_KIND_SUSPENSION = 0,
    CAR_PART_KIND_BRAKES = 1,
    CAR_PART_KIND_BRAKE_CONTROLLER = 2,
    CAR_PART_KIND_FRONT_TIRE = 3,
    CAR_PART_KIND_REAR_TIRE = 4,
    CAR_PART_KIND_DRIVETRAIN = 5,
    CAR_PART_KIND_TRANSMISSION = 6,
    CAR_PART_KIND_CLUTCH = 7,
    CAR_PART_KIND_FLYWHEEL = 8,
    CAR_PART_KIND_DRIVESHAFT = 9,
    CAR_PART_KIND_COMPUTER = 10,
    CAR_PART_KIND_PORT_POLISH = 11,
    CAR_PART_KIND_ENGINE_BALANCE = 12,
    CAR_PART_KIND_NA_TUNING = 13,
    CAR_PART_KIND_DISPLACEMENT = 14,
    CAR_PART_KIND_TURBO = 15,
    CAR_PART_KIND_INTERCOOLER = 16,
    CAR_PART_KIND_MUFFLER = 17,
    CAR_PART_KIND_WEIGHT_REDUCTION = 18,
    CAR_PART_KIND_RACING_MOD = 19,
    CAR_PART_KIND_ASC = 20,
    CAR_PART_KIND_TCS = 21,
    CAR_PART_KIND_LSD = 22,
    CAR_PART_KIND_KEEP_CURRENT = -1
};

int g_race_tick_offset;

struct Entry { unsigned char flag; unsigned char entry_metadata[35]; };
struct State { char head[4664]; struct Entry entries[1]; };
struct NibbleTable { unsigned char nibble_table_state[96]; unsigned char nibbles[1]; };
struct SlotSet { int id; union { int slots[4]; struct SlotSetTail { unsigned char slot_set_state[12]; short count; } tail; } u; };
/* Read an event record from the low nibble for even indices or the high nibble for odd indices. */
int get_packed_record_nibble(struct NibbleTable *table, int index)
{
    unsigned char b = table->nibbles[index / 2];

    if (index & 1)
        return b >> 4;
    return b & 0xf;
}

/* Store a nonzero result if the event has no record or the new result is lower. Return whether the record changed. */
int update_best_record_nibble(struct NibbleTable *table, int index, int value)
{
    int old = get_packed_record_nibble(table, index);
    int changed = 0;
    if (index < 0)
        return changed;
    if (!value)
        return 0;
    if ((!old) | (value < old)) {
        int pos = index / 2;
        int b = table->nibbles[pos];
        if (!(index & 1))
            b = (b & 0xf0) | value;
        else
            b = (b & 15) | (value << 4);
        table->nibbles[pos] = b;
        changed = 1;
    }
    return changed;
}

/* Accumulate the finish position and race count. Increment and return the win count for first place, otherwise return 1. */
unsigned int record_race_finish_position(unsigned int save_addr, unsigned int finish_pos)
{
    unsigned int sum_addr;
    unsigned int races_addr;
    unsigned int pos_sum;
    unsigned int race_count;
    unsigned int wins_addr;
    unsigned int win_count;

    sum_addr = save_addr + 80;
    races_addr = save_addr + 84;
    pos_sum = *(unsigned int *)sum_addr + finish_pos;
    race_count = *(unsigned int *)races_addr + 1;
    *(unsigned int *)sum_addr = pos_sum;
    *(unsigned int *)races_addr = race_count;
    if (finish_pos != 1) {
        win_count = 1;
    } else {
        wins_addr = save_addr + 76;
        win_count = *(unsigned int *)wins_addr + 1;
        *(unsigned int *)wins_addr = win_count;
    }
    return win_count;
}

/* Add to the low decimal credit group, carrying once when it exceeds 100,000,000 and saturating the high group on overflow. */
void add_split_credits(unsigned int save_addr, unsigned int amount)
{
    unsigned int low_addr;
    unsigned int low_val;
    unsigned int high_addr;
    int high_val;
    unsigned int adjusted_low;

    low_addr = save_addr + 92;
    low_val = *(unsigned int *)low_addr + amount;
    *(unsigned int *)low_addr = low_val;
    if (low_val < 0x5f5e101) {
        adjusted_low = low_val > 0x5f5e100;
    } else {
        high_addr = save_addr + 88;
        high_val = *(int *)high_addr + 1;
        *(int *)high_addr = high_val;
        if (high_val < 0) {
            *(unsigned int *)high_addr = 0x7fffffff;
        }
        adjusted_low = *(unsigned int *)low_addr + 0xfa0a1f00;
        *(unsigned int *)low_addr = adjusted_low;
    }
}

void update_progress_flags_and_count(unsigned char *flags, int index, int mask)
{
    unsigned char *p;
    int count, increment;
    unsigned int value;

    if (index < 0)
        return;
    if (index >= 32)
        return;
    p = &flags[index];
    value = *p | mask;
    *p = value;
    /* Bits 0..2 mark Easy/Normal/Difficult completion; bits 3..5 count Normal
     * wins when Difficult is unset and grant bit 2 (Difficult/Reverse) at 5 wins. */
    increment = ((value >> 2) & 1) ^ 1;
    if (increment && mask == 2) {
        count = (*p & 0x38) >> 3;
        count++;
        if (count >= 5) {
            count = 5;
            *p |= 4;
        }
        *p = (*p & 0xc7) | (count << 3);
    }
}

/* Mark the lap time and split endpoints unavailable and clear the count. */
void reset_slot_set(struct SlotSet *set)
{
    int i;

    set->id = -1;
    for (i = 0; i < 4; i++)
        set->u.slots[i] = -1;
    set->u.tail.count = 0;
}

/* Return the elapsed time between successive split endpoints, using the lap finish when needed. Return -1 for missing or equal endpoints. */
int get_lap_record_split_time(struct SlotSet *set, int i)
{
    int end = set->id;
    int start = 0;

    if (i < 3)
        end = set->u.slots[i];
    if (--i >= 0)
        start = set->u.slots[i];
    if ((end == -1) & (start != -1))
        end = set->id;
    if (end == start)
        end = -1;
    if ((end == -1) | (start == -1))
        return -1;
    return end - start;
}

/* Clear the ranking header, five lap timing records and their associated names. */
void reset_rank_table(char *table)
{
    int i;
    char *row;
    int offset;

    table[0] = 0;
    table[1] = 0;
    table[2] = 0;
    i = 0;
    row = table;
    offset = 4;
    do {
        reset_slot_set((struct SlotSet *)(table + offset));
        row[104] = 0;
        row += 12;
        i++;
        offset += sizeof(struct SlotSet);
    } while (i < 5);
}

static __inline__ unsigned slot_id(const struct SlotSet *set)
{
    return set->id;
}

/* Return the first empty or slower slot in the five-entry ranking, or -1 if the candidate is invalid or does not qualify. */
int find_rank_table_insert_index(unsigned int table_addr, unsigned int set_addr)
{
    struct SlotSetTable {
        unsigned char head[4];
        struct SlotSet sets[5];
    } *table = (struct SlotSetTable *)table_addr;
    const struct SlotSet *set = (const struct SlotSet *)set_addr;
    int i;

    if (!~slot_id(set))
        return -1;
    for (i = 0; ; i++) {
        int size = sizeof(table->sets) / sizeof(table->sets[0]);
        if (i >= size)
            break;
        if (!~slot_id(&table->sets[i]))
            return i;
        if (slot_id(&table->sets[i]) > slot_id(set))
            return i;
    }
    return -1;
}


struct RankTable {
    unsigned char head[4];
    struct SlotSet sets[5];
    char names[5][12];
};


/* Insert a qualifying record and its name together, shifting lower-ranked entries down. The candidate must have a valid insertion position. */
void insert_named_rank_entry(struct RankTable *table, struct SlotSet *set, char *name)
{
    int pos;
    int i;

    pos = find_rank_table_insert_index((unsigned int)table, (unsigned int)set);
    for (i = 3; i >= pos; i--) {
        strcpy(table->names[i + 1], table->names[i]);
        table->sets[i + 1] = table->sets[i];
    }
    table->sets[pos] = *set;
    strcpy(table->names[pos], name);
}

struct NameSlots {
    int head;
    struct NameSlotEntry {
        int value;
        int id;
        char name[12];
    } slots[8];
};

/* Bounds-checked Machine Test name writer added on post-NTSC-Arcade builds. */
#if GT2_BOUNDED_RANKING_SLOTS
void set_name_slot_text(struct NameSlots *table, unsigned int index, char *name)
{
    if (index < 8)
        strcpy(table->slots[index].name, name);
}
#endif

/* Clear the eight Machine Test name slots and mark every identifier empty. */
void reset_name_slots(struct NameSlots *table)
{
    int i, offset, empty;
    memset(table, 0, sizeof(*table));
    i = 0;
    empty = -1;
    offset = i;
loop:
    if (i < 8) {
        ((struct NameSlots *)(offset + (unsigned int)table))->slots[0].id = empty;
        offset += sizeof(table->slots[0]);
        i++;
        goto loop;
    }
}

struct Record { int id; unsigned int value; int rest[3]; };

static __inline__ int record_id(const struct Record *p)
{
    return p->id;
}

static __inline__ unsigned record_score(const struct Record *p)
{
    return p->value;
}

/* Self-heal Machine Test tables corrupted past 8 entries by NTSC Arcade builds. */
#if GT2_BOUNDED_RANKING_SLOTS
#define RANKING_CLAMP_CORRUPT_COUNT(list) \
    if ((unsigned char)(list)->count > 8) (list)->count = 0
#define RANKING_INCREMENT_COUNT(list) \
    if ((list)->count < 8) (list)->count++
#else
#define RANKING_CLAMP_CORRUPT_COUNT(list)
#define RANKING_INCREMENT_COUNT(list) (list)->count++
#endif

struct Ranking { signed char count; struct Record records[8]; };

int insert_ranked_record_if_better(struct Ranking *data, struct Record *entry, int descending)
{
    struct Record *item = entry;
    struct Ranking *list = data;
    int i, j, k;

    RANKING_CLAMP_CORRUPT_COUNT(list);
    for (i = 0; ; i++) {
        int count = list->count;
        if (i >= count)
            break;
        if (record_id(item) == record_id(&list->records[i])) {
            unsigned int old = record_score(&list->records[i]);
            unsigned int value = record_score(item);
            int better = descending ? old < value : value < old;
            if (!better)
                return -1;
            for (j = i + 1; j < list->count; j++)
                list->records[j - 1] = list->records[j];
            (list->records + list->count)[-1].value = -1;
            list->count--;
            break;
        }
    }
    for (i = 0; ; i++) {
        int count = list->count;
        if (i >= count)
            break;
        {
            unsigned int old = record_score(&list->records[i]);
            unsigned int value = record_score(item);
            int better = descending ? old < value : value < old;
            if (better)
                goto insert;
        }
    }
    if (i >= 8)
        return -1;
insert:
    for (k = 6; k >= i; k--)
        list->records[k + 1] = list->records[k];
    list->records[i] = *item;
    RANKING_INCREMENT_COUNT(list);
    return i;
}

struct LapLog {
    short head;
    short laps;
    short kept;
    short best_lap;
    struct SlotSet history[10];
    struct SlotSet best;
    struct SlotSet current;
    int last;
};

/* Clear lap counters and invalidate the ten history entries, best and current laps, and last recorded time. */
void race_reset_lap_log(unsigned int log_addr)
{
    unsigned int entry_offset;
    int slot_index;

    ((struct LapLog *)log_addr)->head = 0;
    ((struct LapLog *)log_addr)->laps = 0;
    ((struct LapLog *)log_addr)->kept = 0;
    ((struct LapLog *)log_addr)->best_lap = -1;
    reset_slot_set((unsigned int)&((struct LapLog *)log_addr)->best);
    reset_slot_set((unsigned int)&((struct LapLog *)log_addr)->current);
    slot_index = 0;
    entry_offset = 8;
    do {
        reset_slot_set(log_addr + entry_offset);
        slot_index += 1;
        entry_offset += 20;
    } while (slot_index < 10);
    ((struct LapLog *)log_addr)->last = -1;
}

/* Return the requested lap time or -1 if the lap falls outside the retained history. */
int race_get_logged_lap_time(struct LapLog *log, int lap)
{
    lap -= log->laps - log->kept;
    if (lap < 0) {
        return -1;
    }
    return lap < log->kept ? (lap + log->history)->id : -1;
}


/* Append a completed lap to the ten-lap history, update the best valid time, and reset the current lap record. */
void race_record_completed_lap(struct LapLog *log, int lap, int time, unsigned short count, int invalid)
{
    int better;

    if (invalid)
        time = -1;
    if (log->laps == lap)
        return;
    log->current.id = time;
    log->current.u.tail.count = count;
    if (++log->kept > 10) {
        memcpy(&log->history[0], &log->history[1], sizeof(struct SlotSet) * 9);
        log->kept = 10;
    }
    better = 0;
    log->history[log->kept - 1] = log->current;
    if (log->current.id != -1)
        better = (unsigned int)log->current.id < (unsigned int)log->best.id;
    if (better) {
        log->best_lap = log->laps;
        log->best = log->current;
    }
    if (++log->laps >= 1000)
        log->laps = 999;
    reset_slot_set(&log->current);
}

/* Clear the second 16-byte field and copy the supplied string into it. The caller must provide a string that fits. */
char *copy_string_to_second_16byte_field(void *base, const char *src)
{
    char *dest = (char *)base + 16;
    memset(dest, 0, 16);
    return strcpy(dest, src);
}

struct SessionCourse {
    char head[32];
    char course_name[32];
    int course;
};

struct CourseEntry {
    char *name;
};

/* Store the course key and copy its lookup name into the session configuration. */
void set_session_course_by_key(struct SessionCourse *config, int course)
{
    struct CourseEntry *entry;

    config->course = course;
    entry = (struct CourseEntry *)get_course_entry(find_course_index(course));
    memset(config->course_name, 0, 32);
    strcpy(config->course_name, entry->name);
}

/* Compute the course name key and select the corresponding session course. */
void set_session_course_by_name(struct SessionCourse *config, const unsigned char *text)
{
    set_session_course_by_key(config, compute_name_key(text));
}

struct ThreeWordRecord {
    unsigned int first;
    unsigned int sentinel;
    unsigned int third;
};

/* Clear three words and mark the middle word unavailable with an all-ones sentinel. */
unsigned int init_three_word_record_with_sentinel(unsigned int record_addr)
{
    struct ThreeWordRecord *record = (struct ThreeWordRecord *)record_addr;
    memset(record_addr, 0, 12);
    record->sentinel = 0xffffffff;
    return 0xffffffff;
}

/* Clear the complete 148-byte record, including its six values and adjustments. */
unsigned int clear_adjusted_values_record(unsigned int record_addr)
{
    unsigned int result;

    result = memset(record_addr, 0, 148);
    return result;
}

struct AdjustedValues { unsigned char adjusted_values_state[136]; signed char values[6]; signed char adjustments[6]; };
/* Add each of the six signed adjustments to its corresponding record value in place. */
void apply_record_value_adjustments(struct AdjustedValues * record)
{
    struct AdjustedValues *stats;
    int index;

    stats = (struct AdjustedValues *)record;
    for (index = 0; index < 6; index++) {
        stats->values[index] = stats->values[index] + stats->adjustments[index];
    }
}

/* Build a stable descending permutation of the six record values without changing the values themselves. */
void rank_record_values_descending(char *data, char *order)
{
    int i, j, k, pos, value;

    i = 0;
next:
    if (i < 6) {
        value = (data + i)[136];
        pos = i;
        j = 0;
scan:
        if (j < i) {
            if ((data + order[j])[136] < value) {
                k = i;
                do {
                    order[k] = order[k - 1];
                    k--;
                } while (k > j);
                pos = j;
                goto insert;
            }
            j++;
            goto scan;
        }
insert:
        order[pos] = i;
        i++;
        goto next;
    }
}

/* Zero the complete game-state block and return its starting address. */
unsigned int clear_game_state_block(unsigned int block_addr)
{
    unsigned int result;

    result = memset(block_addr, 0, 0x15a5c);
    return result;
}

/* Resolve the active course identifier and return its 36-byte record in the race block. */
struct CourseRecord *get_current_course_record(void)
{
    int i = 1;
    int index = find_course_index(((struct RaceBlock *)g_race_block_base)[i].id);
    int offset = index * 36 + 536;
    return g_race_block_base + offset;
}

/* Apply a signed delta and store a total between zero and 99,999,999. Return the intermediate value before the lower clamp. */
unsigned int adjust_clamped_eight_digit_total(unsigned int save_addr, unsigned int delta)
{
    unsigned int total_addr;
    int updated;
    int clamped;

    total_addr = save_addr + 0x4014;
    updated = *(int *)total_addr + (int)delta;
    *(int *)total_addr = updated;
    if (updated >= 100000000) {
        *(unsigned int *)total_addr = 0x5f5e0ff;
    }
    clamped = *(int *)total_addr;
    if (clamped < 0) {
        *(unsigned int *)total_addr = 0;
    }
    return clamped;
}

struct RankingEntry { unsigned int key; unsigned int score; unsigned int data[3]; };
struct RankingTable { signed char count; struct RankingEntry entries[8]; };
struct RankingList { short count; struct RankingTable tables[100]; };
/* Append a ranking table and return 1, or return 0 when all 100 table slots are occupied. */
unsigned int append_ranking_table(struct RankingList * listAddress,struct RankingTable * tableAddress)
{
    struct RankingList *list;

    list = (struct RankingList *)listAddress;
    if (list->count >= 100) {
        return 0;
    }
    list->tables[list->count] = *(struct RankingTable *)tableAddress;
    list->count++;
    return 1;
}

struct BitSet { unsigned char part_ownership_state[154]; unsigned char bits[1]; };
/* Return whether the ownership bitmap contains the specified car part bit. */
unsigned int GetCarPartOwnershipStatus(struct BitSet *bitset, int part_bit)
{
    int mask = 1 << (part_bit % 8);
    return (bitset->bits[part_bit >> 3] & mask) != 0;
}

struct BitRecord { unsigned char bit_record_state[144]; int total; unsigned char bit_record_reserved[6]; unsigned char bits[1]; };

/* Set the indexed bit and add the amount to the running total even if the bit was already set. */
int set_record_bit_and_add_to_total(struct BitRecord *rec, int index, int amount)
{
    int mask = 1 << (index % 8);

    rec->bits[index >> 3] |= mask;
    rec->total += amount;
    return rec->total;
}

/* Set the indexed bit and return the updated byte containing it. */
unsigned int set_bitmap_bit_and_get_byte(int bitIndex, unsigned int bitmap)
{
    unsigned int mask;
    unsigned char *byte;
    unsigned int result;

    mask = 1U << (bitIndex % 8);
    byte = (unsigned char *)bitmap + (bitIndex >> 3);
    result = *byte | mask;
    *byte = result;
    return result;
}

typedef struct TireParameterRecord { int w[1]; } TireParameterRecord;
typedef struct TirePairRecord { int w[2]; } TirePairRecord;
typedef struct CarPartRecord12 { int w[3]; } CarPartRecord12;
typedef struct CarPartRecord16 { int w[4]; } CarPartRecord16;
typedef struct CarPartRecord20 { int w[5]; } CarPartRecord20;
typedef struct CarBodyRecord { int w[6]; } CarBodyRecord;
typedef struct RacingModificationRecord { int w[7]; } RacingModificationRecord;
typedef struct LimitedSlipDifferentialRecord { int w[8]; } LimitedSlipDifferentialRecord;
typedef struct TransmissionPartRecord { int w[9]; } TransmissionPartRecord;
typedef struct TireCurveRecord { int w[16]; } TireCurveRecord;
typedef struct CarPartRecord76 { int w[19]; } CarPartRecord76;
typedef struct PartData {
    char head[2440];
    CarPartRecord76 suspension[4];
    char suspension_ids[16];
    CarPartRecord12 brakes[2];
    char brakes_ids[8];
    CarPartRecord16 brake_controller[15];
    TireParameterRecord front_tire_params[10];
    TireCurveRecord front_tire_curve[10];
    TirePairRecord tire_pair[30];
    TireParameterRecord rear_tire_params[10];
    TireCurveRecord rear_tire_curve[10];
    TransmissionPartRecord transmission[4];
    char transmission_ids[16];
    CarPartRecord16 clutch[5];
    CarPartRecord12 flywheel[5];
    char flywheel_ids[4];
    CarPartRecord12 driveshaft[2];
    char driveshaft_ids[8];
    CarPartRecord12 computer[2];
    char computer_ids[8];
    CarPartRecord12 port_polish[2];
    char port_polish_ids[8];
    CarPartRecord12 engine_balance[2];
    char engine_balance_ids[8];
    CarPartRecord12 na_tuning[5];
    char na_tuning_ids[4];
    CarPartRecord12 displacement[2];
    char displacement_ids[8];
    CarPartRecord20 turbo[6];
    CarPartRecord12 intercooler[4];
    CarPartRecord12 muffler[5];
    char muffler_ids[4];
    CarPartRecord12 weight_reduction[5];
    char weight_reduction_ids[4];
    RacingModificationRecord racing_mod[5];
    char racing_mod_ids[20];
    CarPartRecord16 asc[2];
    char asc_ids[8];
    CarPartRecord16 tcs[2];
    char tcs_ids[8];
    LimitedSlipDifferentialRecord lsd[6];
    char lsd_ids[24];
    CarBodyRecord body[1];
    char body_id[4];
    CarPartRecord20 dimensions[1];
    char dimensions_id[4];
    CarPartRecord76 engine[1];
    char engine_id[4];
    CarPartRecord16 drivetrain[1];
    char drivetrain_id[4];
    short index[27];
} PartData;
typedef struct PartRefs {
    void *head;
    void *slot[29];
} PartRefs;

void build_selected_car_part_refs(PartData *parts, PartRefs *refs);

void calculate_selected_car_gear_ratios(void *state, unsigned short *ratios)
{
    unsigned char refs[200];
    unsigned char table[448];

    build_selected_car_part_refs(state, (PartRefs *)refs);
    buildCarSettingsTable((CarPartRows *)refs, (CarSettingsSpec *)table);
    table[426] = 0;
    calculateGearRatios(table, table[427] * 10, (unsigned int)ratios);
}

struct GearRatioBoundsState {
    unsigned char gear_ratio_state[123];
    unsigned char auto_setup_level;
    unsigned short final_drive_ratio;
    unsigned short front_tire_index;
    unsigned short rear_tire_index;
};

/* Rebuild gear ratios using the saved tire indices, final drive and automatic setup level, then calculate their adjustment limits. */
void process_gear_ratio_bounds(struct GearRatioBoundsState *state, unsigned short *ratios, unsigned short *min_ratios, unsigned short *max_ratios)
{
    unsigned char refs[200];
    unsigned char table[448];
    PartData *parts = (PartData *)state;
    unsigned int front = state->front_tire_index;
    unsigned int rear = state->rear_tire_index;

    build_selected_car_part_refs(parts, (PartRefs *)refs);
    ((PartRefs *)refs)->slot[9] = &parts->front_tire_params[front];
    ((PartRefs *)refs)->slot[10] = &parts->front_tire_curve[front];
    ((PartRefs *)refs)->slot[11] = &parts->tire_pair[front];
    ((PartRefs *)refs)->slot[12] = &parts->rear_tire_params[rear];
    ((PartRefs *)refs)->slot[13] = &parts->rear_tire_curve[rear];
    ((CarPartRows *)refs)->final_drive = state->final_drive_ratio;
    ((CarPartRows *)refs)->target_speed_code = state->auto_setup_level;
    buildCarSettingsTable((CarPartRows *)refs, (CarSettingsSpec *)table);
    table[426] = 0;
    calculateGearRatios(table, table[427] * 10, (unsigned int)ratios);
    calculateGearRatioBounds(table[42], (unsigned int)ratios, (unsigned int)min_ratios, (unsigned int)max_ratios);
}

/* Return whether the indexed transmission entry enables gear-ratio calculation. */
int check_gear_ratio_settings(struct State *state, int index)
{
    return state->entries[index].flag != 0;
}

struct CarPartGroupTables {
    int reserved[418];
    int drivetrain_ids[268];
    int suspension_ids[10];
    int brake_ids[10];
    int brake_controller_ids[42];
    int front_tire_ids[230];
    int rear_tire_ids[216];
    int transmission_ids[20];
    int clutch_ids[16];
    int flywheel_ids[10];
    int driveshaft_ids[8];
    int computer_ids[8];
    int port_polish_ids[8];
    int engine_balance_ids[14];
    int na_tuning_ids[10];
    int displacement_ids[27];
    int turbo_ids[14];
    int intercooler_ids[15];
    int muffler_ids[16];
    int weight_reduction_ids[39];
    int racing_mod_ids[13];
    int asc_ids[10];
    int tcs_ids[50];
    int lsd_ids[1];
};

/* Commit a part selection and update dependent settings, including transmission ratios and incompatible engine upgrades. */
void apply_car_part_selection(CarSource *parts, int kind, int index)
{
    unsigned short ratios[8];
    int i;

    ((short *)&parts->grades)[kind] = index;
    switch (kind) {
    case 0:
        parts->rec.fields[7] = ((struct CarPartGroupTables *)parts)->suspension_ids[index];
        PackedTable_ProcessPartEntry(CAR_TABLE_SUSPENSION, (int)&parts->suspension[index], parts);
        break;
    case 1:
        parts->rec.fields[0] = ((struct CarPartGroupTables *)parts)->brake_ids[index];
        break;
    case 2:
        parts->rec.fields[1] = ((struct CarPartGroupTables *)parts)->brake_controller_ids[index];
        PackedTable_ProcessPartEntry(CAR_TABLE_BRAKE_CONTROLLER, (int)&parts->brake_controller[index], parts);
        break;
    case 3:
        parts->rec.fields[9] = ((struct CarPartGroupTables *)parts)->front_tire_ids[index];
        break;
    case 4:
        parts->rec.fields[10] = ((struct CarPartGroupTables *)parts)->rear_tire_ids[index];
        break;
    case 5:
        parts->rec.fields[26] = ((struct CarPartGroupTables *)parts)->drivetrain_ids[index];
        break;
    case 6:
        parts->rec.fields[6] = ((struct CarPartGroupTables *)parts)->transmission_ids[index];
        PackedTable_ProcessPartEntry(CAR_TABLE_TRANSMISSION, (int)&parts->transmission[index], parts);
        if (check_gear_ratio_settings((struct State *)parts, index)) {
            calculate_selected_car_gear_ratios(parts, ratios);
            for (i = 0; i < 8; i++)
                ((unsigned short *)parts)[30 + i] = ratios[i];
            ((struct GearRatioBoundsState *)parts)->auto_setup_level = ((unsigned char *)&parts->rec)[78];
            ((struct GearRatioBoundsState *)parts)->final_drive_ratio = parts->rec.fields[36];
            ((struct GearRatioBoundsState *)parts)->front_tire_index = parts->grades.front_tire;
            ((struct GearRatioBoundsState *)parts)->rear_tire_index = parts->grades.rear_tire;
        }
        break;
    case 7:
        parts->rec.fields[20] = ((struct CarPartGroupTables *)parts)->clutch_ids[index];
        break;
    case 8:
        parts->rec.fields[19] = ((struct CarPartGroupTables *)parts)->flywheel_ids[index];
        break;
    case 9:
        parts->rec.fields[21] = ((struct CarPartGroupTables *)parts)->driveshaft_ids[index];
        break;
    case 10:
        parts->rec.fields[16] = ((struct CarPartGroupTables *)parts)->computer_ids[index];
        break;
    case 11:
        parts->rec.fields[13] = ((struct CarPartGroupTables *)parts)->port_polish_ids[index];
        break;
    case 12:
        parts->rec.fields[14] = ((struct CarPartGroupTables *)parts)->engine_balance_ids[index];
        break;
    case 13:
        parts->rec.fields[18] = ((struct CarPartGroupTables *)parts)->turbo_ids[0];
        PackedTable_ProcessPartEntry(CAR_TABLE_TURBO, (int)&parts->turbo[0], parts);
        parts->grades.turbo = 0;
        parts->grades.intercooler = 0;
        parts->rec.fields[23] = ((struct CarPartGroupTables *)parts)->intercooler_ids[0];
        parts->rec.fields[17] = ((struct CarPartGroupTables *)parts)->na_tuning_ids[index];
        break;
    case 14:
        parts->rec.fields[15] = ((struct CarPartGroupTables *)parts)->displacement_ids[index];
        break;
    case 15:
        parts->grades.na_tuning = 0;
        parts->rec.fields[17] = ((struct CarPartGroupTables *)parts)->na_tuning_ids[0];
        parts->rec.fields[18] = ((struct CarPartGroupTables *)parts)->turbo_ids[index];
        PackedTable_ProcessPartEntry(CAR_TABLE_TURBO, (int)&parts->turbo[index], parts);
        break;
    case 16:
        parts->rec.fields[23] = ((struct CarPartGroupTables *)parts)->intercooler_ids[index];
        break;
    case 17:
        parts->rec.fields[22] = ((struct CarPartGroupTables *)parts)->muffler_ids[index];
        break;
    case 18:
        parts->rec.fields[11] = ((struct CarPartGroupTables *)parts)->weight_reduction_ids[index];
        break;
    case 19:
        parts->rec.fields[12] = ((struct CarPartGroupTables *)parts)->racing_mod_ids[index];
        PackedTable_ProcessPartEntry(CAR_TABLE_RACING_MOD, (int)&parts->racing_mod[index], parts);
        break;
    case 20:
        parts->rec.fields[24] = ((struct CarPartGroupTables *)parts)->asc_ids[index];
        PackedTable_ProcessPartEntry(CAR_TABLE_ASC, (int)&parts->asc[index], parts);
        break;
    case 21:
        parts->rec.fields[25] = ((struct CarPartGroupTables *)parts)->tcs_ids[index];
        PackedTable_ProcessPartEntry(CAR_TABLE_TCS, (int)&parts->tcs[index], parts);
        break;
    case 22:
        parts->rec.fields[8] = ((struct CarPartGroupTables *)parts)->lsd_ids[index];
        PackedTable_ProcessPartEntry(CAR_TABLE_LSD, (int)&parts->lsd[index], parts);
        break;
    }
}

/* Read the indexed value for a car-part kind, preserving the supplied fallback for an unrecognized kind. */
int get_car_part_group_value(const struct CarPartGroupTables *state, int kind, int index, int value)
{
    switch (kind) {
    case CAR_PART_KIND_SUSPENSION: value = state->suspension_ids[index]; break;
    case CAR_PART_KIND_BRAKES: value = state->brake_ids[index]; break;
    case CAR_PART_KIND_BRAKE_CONTROLLER: value = state->brake_controller_ids[index]; break;
    case CAR_PART_KIND_FRONT_TIRE: value = state->front_tire_ids[index]; break;
    case CAR_PART_KIND_REAR_TIRE: value = state->rear_tire_ids[index]; break;
    case CAR_PART_KIND_DRIVETRAIN: value = state->drivetrain_ids[index]; break;
    case CAR_PART_KIND_TRANSMISSION: value = state->transmission_ids[index]; break;
    case CAR_PART_KIND_CLUTCH: value = state->clutch_ids[index]; break;
    case CAR_PART_KIND_FLYWHEEL: value = state->flywheel_ids[index]; break;
    case CAR_PART_KIND_DRIVESHAFT: value = state->driveshaft_ids[index]; break;
    case CAR_PART_KIND_COMPUTER: value = state->computer_ids[index]; break;
    case CAR_PART_KIND_PORT_POLISH: value = state->port_polish_ids[index]; break;
    case CAR_PART_KIND_ENGINE_BALANCE: value = state->engine_balance_ids[index]; break;
    case CAR_PART_KIND_NA_TUNING: value = state->na_tuning_ids[index]; break;
    case CAR_PART_KIND_DISPLACEMENT: value = state->displacement_ids[index]; break;
    case CAR_PART_KIND_TURBO: value = state->turbo_ids[index]; break;
    case CAR_PART_KIND_INTERCOOLER: value = state->intercooler_ids[index]; break;
    case CAR_PART_KIND_MUFFLER: value = state->muffler_ids[index]; break;
    case CAR_PART_KIND_WEIGHT_REDUCTION: value = state->weight_reduction_ids[index]; break;
    case CAR_PART_KIND_RACING_MOD: value = state->racing_mod_ids[index]; break;
    case CAR_PART_KIND_ASC: value = state->asc_ids[index]; break;
    case CAR_PART_KIND_TCS: value = state->tcs_ids[index]; break;
    case CAR_PART_KIND_LSD: value = state->lsd_ids[index]; break;
    }
    return value;
}

struct PackedPartSettingsDest;

/* Build the selected part references and apply a candidate part override. A kind of -1 keeps the current selection. */
void build_car_part_refs_with_override(PartData *parts, PartRefs *refs, int kind, int index)
{
    unsigned short ratios[8];
    int i;

    build_selected_car_part_refs(parts, refs);
    switch (kind) {
    case CAR_PART_KIND_KEEP_CURRENT:
        break;
    case CAR_PART_KIND_SUSPENSION:
        refs->slot[7] = &parts->suspension[index];
        PackedTable_ProcessPartReference(CAR_TABLE_SUSPENSION, (int)refs->slot[7], (struct PackedPartSettingsDest *)refs);
        break;
    case CAR_PART_KIND_BRAKES:
        refs->slot[0] = &parts->brakes[index];
        PackedTable_ProcessPartReference(CAR_TABLE_BRAKES, (int)refs->slot[CAR_TABLE_BRAKES], (struct PackedPartSettingsDest *)refs);
        break;
    case CAR_PART_KIND_BRAKE_CONTROLLER:
        refs->slot[1] = &parts->brake_controller[index];
        PackedTable_ProcessPartReference(CAR_TABLE_BRAKE_CONTROLLER, (int)refs->slot[CAR_TABLE_BRAKE_CONTROLLER], (struct PackedPartSettingsDest *)refs);
        break;
    case CAR_PART_KIND_FRONT_TIRE:
        refs->slot[9] = &parts->front_tire_params[index];
        refs->slot[10] = &parts->front_tire_curve[index];
        refs->slot[11] = &parts->tire_pair[index];
        break;
    case CAR_PART_KIND_REAR_TIRE:
        refs->slot[12] = &parts->rear_tire_params[index];
        refs->slot[13] = &parts->rear_tire_curve[index];
        break;
    case CAR_PART_KIND_TRANSMISSION:
        refs->slot[6] = &parts->transmission[index];
        PackedTable_ProcessPartReference(CAR_TABLE_TRANSMISSION, (int)refs->slot[6], (struct PackedPartSettingsDest *)refs);
        if (check_gear_ratio_settings((struct State *)parts, index)) {
            calculate_selected_car_gear_ratios(parts, ratios);
            for (i = 0; i < 8; i++)
                ((unsigned short *)refs)[62 + i] = ratios[i];
        }
        break;
    case CAR_PART_KIND_CLUTCH:
        refs->slot[23] = &parts->clutch[index];
        PackedTable_ProcessPartReference(CAR_TABLE_CLUTCH, (int)refs->slot[23], (struct PackedPartSettingsDest *)refs);
        break;
    case CAR_PART_KIND_FLYWHEEL:
        refs->slot[22] = &parts->flywheel[index];
        PackedTable_ProcessPartReference(CAR_TABLE_FLYWHEEL, (int)refs->slot[22], (struct PackedPartSettingsDest *)refs);
        break;
    case CAR_PART_KIND_DRIVESHAFT:
        refs->slot[24] = &parts->driveshaft[index];
        PackedTable_ProcessPartReference(CAR_TABLE_DRIVESHAFT, (int)refs->slot[24], (struct PackedPartSettingsDest *)refs);
        break;
    case CAR_PART_KIND_COMPUTER:
        refs->slot[19] = &parts->computer[index];
        PackedTable_ProcessPartReference(CAR_TABLE_COMPUTER, (int)refs->slot[19], (struct PackedPartSettingsDest *)refs);
        break;
    case CAR_PART_KIND_PORT_POLISH:
        refs->slot[16] = &parts->port_polish[index];
        PackedTable_ProcessPartReference(CAR_TABLE_PORT_POLISH, (int)refs->slot[16], (struct PackedPartSettingsDest *)refs);
        break;
    case CAR_PART_KIND_ENGINE_BALANCE:
        refs->slot[17] = &parts->engine_balance[index];
        PackedTable_ProcessPartReference(CAR_TABLE_ENGINE_BALANCE, (int)refs->slot[17], (struct PackedPartSettingsDest *)refs);
        break;
    case CAR_PART_KIND_NA_TUNING:
        refs->slot[20] = &parts->na_tuning[index];
        PackedTable_ProcessPartReference(CAR_TABLE_NA_TUNING, (int)refs->slot[20], (struct PackedPartSettingsDest *)refs);
        refs->slot[21] = &parts->turbo[0];
        PackedTable_ProcessPartReference(CAR_TABLE_TURBO, (int)refs->slot[21], (struct PackedPartSettingsDest *)refs);
        refs->slot[26] = &parts->intercooler[0];
        PackedTable_ProcessPartReference(CAR_TABLE_INTERCOOLER, (int)refs->slot[26], (struct PackedPartSettingsDest *)refs);
        break;
    case CAR_PART_KIND_DISPLACEMENT:
        refs->slot[18] = &parts->displacement[index];
        PackedTable_ProcessPartReference(CAR_TABLE_DISPLACEMENT, (int)refs->slot[18], (struct PackedPartSettingsDest *)refs);
        break;
    case CAR_PART_KIND_TURBO:
        refs->slot[21] = &parts->turbo[index];
        PackedTable_ProcessPartReference(CAR_TABLE_TURBO, (int)refs->slot[21], (struct PackedPartSettingsDest *)refs);
        refs->slot[20] = &parts->na_tuning[0];
        PackedTable_ProcessPartReference(CAR_TABLE_LSD, (int)&parts->lsd[0], (struct PackedPartSettingsDest *)refs);
        break;
    case CAR_PART_KIND_INTERCOOLER:
        refs->slot[26] = &parts->intercooler[index];
        PackedTable_ProcessPartReference(CAR_TABLE_INTERCOOLER, (int)refs->slot[26], (struct PackedPartSettingsDest *)refs);
        break;
    case CAR_PART_KIND_MUFFLER:
        refs->slot[25] = &parts->muffler[index];
        PackedTable_ProcessPartReference(CAR_TABLE_MUFFLER, (int)refs->slot[25], (struct PackedPartSettingsDest *)refs);
        break;
    case CAR_PART_KIND_WEIGHT_REDUCTION:
        refs->slot[14] = &parts->weight_reduction[index];
        PackedTable_ProcessPartReference(CAR_TABLE_WEIGHT_REDUCTION, (int)refs->slot[14], (struct PackedPartSettingsDest *)refs);
        break;
    case CAR_PART_KIND_RACING_MOD:
        refs->slot[15] = &parts->racing_mod[index];
        PackedTable_ProcessPartReference(CAR_TABLE_RACING_MOD, (int)refs->slot[15], (struct PackedPartSettingsDest *)refs);
        break;
    case CAR_PART_KIND_ASC:
        refs->slot[27] = &parts->asc[index];
        PackedTable_ProcessPartReference(CAR_TABLE_ASC, (int)refs->slot[CAR_TABLE_ASC], (struct PackedPartSettingsDest *)refs);
        break;
    case CAR_PART_KIND_TCS:
        refs->slot[28] = &parts->tcs[index];
        PackedTable_ProcessPartReference(CAR_TABLE_TCS, (int)refs->slot[CAR_TABLE_TCS], (struct PackedPartSettingsDest *)refs);
        break;
    case CAR_PART_KIND_LSD:
        refs->slot[8] = &parts->lsd[index];
        PackedTable_ProcessPartReference(CAR_TABLE_LSD, (int)refs->slot[8], (struct PackedPartSettingsDest *)refs);
        break;
    }
}

/* Copy car settings and resolve the selected part indices into the reference slots consumed by the settings builder. */
void build_selected_car_part_refs(PartData *parts, PartRefs *refs)
{
    int i;

    PackedTable_CopyCarSettingsInputFields((int)refs, (int)parts);
    refs->slot[7] = &parts->suspension[parts->index[0]];
    refs->slot[0] = &parts->brakes[parts->index[1]];
    refs->slot[1] = &parts->brake_controller[parts->index[2]];
    refs->slot[6] = &parts->transmission[parts->index[6]];
    refs->slot[23] = &parts->clutch[parts->index[7]];
    refs->slot[22] = &parts->flywheel[parts->index[8]];
    refs->slot[24] = &parts->driveshaft[parts->index[9]];
    refs->slot[19] = &parts->computer[parts->index[10]];
    refs->slot[16] = &parts->port_polish[parts->index[11]];
    refs->slot[17] = &parts->engine_balance[parts->index[12]];
    refs->slot[20] = &parts->na_tuning[parts->index[13]];
    refs->slot[18] = &parts->displacement[parts->index[14]];
    refs->slot[21] = &parts->turbo[parts->index[15]];
    refs->slot[26] = &parts->intercooler[parts->index[16]];
    refs->slot[25] = &parts->muffler[parts->index[17]];
    refs->slot[14] = &parts->weight_reduction[parts->index[18]];
    refs->slot[15] = &parts->racing_mod[parts->index[19]];
    refs->slot[27] = &parts->asc[parts->index[20]];
    refs->slot[28] = &parts->tcs[parts->index[21]];
    refs->slot[8] = &parts->lsd[parts->index[22]];
    refs->slot[2] = &parts->body[parts->index[23]];
    refs->slot[3] = &parts->dimensions[parts->index[24]];
    refs->slot[4] = &parts->engine[parts->index[25]];
    refs->slot[5] = &parts->drivetrain[parts->index[26]];
    i = parts->index[3];
    refs->slot[9] = &parts->front_tire_params[i];
    refs->slot[10] = &parts->front_tire_curve[i];
    refs->slot[11] = &parts->tire_pair[i];
    i = parts->index[4];
    refs->slot[12] = &parts->rear_tire_params[i];
    refs->slot[13] = &parts->rear_tire_curve[i];
}
