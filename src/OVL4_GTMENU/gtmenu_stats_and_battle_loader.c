/*
 * GT Mode career completion percentage, license-medal tallies, split-credit
 * totals, and Event Synthesizer opponent-pool sorting/loading.
 */
#include "gtmenu_hooks_internal.h"

unsigned int GTMenuGetRaceCount(void)
{
    unsigned int var1;

    var1 = *(unsigned int *)&g_gtmenu_total_race_count;
    return var1;
}

extern int g_gtmenu_total_win_count;

unsigned int GTMenuGetWinCount(void)
{
    unsigned int var1;

    var1 = *(unsigned int *)&g_gtmenu_total_win_count;
    return var1;
}

unsigned int GTMenuGetWinPercentageHundredths(void)
{
    unsigned int wins = GTMenuGetWinCount();
    unsigned int races = GTMenuGetRaceCount();

    if (races == 0)
        return 0;
    if (wins > 429496u)
        wins = 429496u;
    return wins * 10000 / races;
}

unsigned int GTMenuGetRaceStatRatioHundredths(void)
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

int GTMenuGetCompletionPercentHundredths(void)
{
    int i;
    int count = 0;
    unsigned char *base = &g_race_block_base;
    unsigned char *state = base + 184;

    for (i = 0; i < g_gtmenu_event_code_count; i++) {
        if (get_packed_record_nibble(state, i) == 1)
            count++;
    }
    /* GT2_EVENT_COUNT_EXCLUSIONS is 25 on NTSC Arcade (max 98.20%) and 29 on later builds (100.00%). */
    return count * 10000 / (g_gtmenu_event_code_count - GT2_EVENT_COUNT_EXCLUSIONS);
}

unsigned int GTMenuGetSavedSplitCredits(unsigned int *first, unsigned int *second)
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

int GTMenuGetGarageCarCount(void)
{
    return (short)g_gtmenu_garage.count;
}

void GTMenuSumGarageCarCredits(unsigned int *high, unsigned int *low)
{
    unsigned char *base = &g_race_block_base;
    GarageSlot *garage = (GarageSlot *)(base + 15476);
    unsigned int hi, lo;
    int i;

    i = hi = lo = 0;
    for (; ; i++) {
        GarageEntry *entry;
        if (i >= garage->count)
            break;
        entry = &garage->entries[i];
        lo += entry->total_cost;
        if (lo > 100000000) {
            hi++;
            lo -= 100000000;
        }
    }
    *high = hi;
    *low = lo;
}

int GTMenuFindMostPowerfulGarageCarIndex(void)
{
    unsigned char *base = &g_race_block_base;
    GarageSlot *garage = (GarageSlot *)(base + 15476);
    int best = -1;
    int max_power = 0;
    int i;

    for (i = 0; ; i++) {
        GarageEntry *entry;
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

int GTMenuCountLicenseTestsByGrade(int type)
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
    arg1->cur_step = 0;
    var2 = *(unsigned short *)(void *)(var1 + 22);
    arg1->total_steps = var2;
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

unsigned int get_car_variant_values_and_codes(unsigned int car_code, void *values_out, void *codes_out);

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
