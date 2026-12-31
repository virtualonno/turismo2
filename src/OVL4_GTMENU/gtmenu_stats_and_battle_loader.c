/*
 * GT Mode career completion percentage, license-medal tallies, split-credit
 * totals, and Event Synthesizer opponent-pool sorting/loading.
 */
#include "gtmenu_hooks_internal.h"
#include "routine_api.h"

unsigned int GTMenuGetRaceCount(void)
{
    unsigned int count;

    count = *(unsigned int *)&g_gtmenu_total_race_count;
    return count;
}

unsigned int GTMenuGetWinCount(void)
{
    unsigned int count;

    count = *(unsigned int *)&g_gtmenu_total_win_count;
    return count;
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
    unsigned char *base = g_race_block_base;
    struct GTMenuCareerStatBlock *s = (struct GTMenuCareerStatBlock *)(base + 184);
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
    unsigned char *base = g_race_block_base;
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
    unsigned char *base = g_race_block_base;
    struct GTMenuCareerStatBlock *state = (struct GTMenuCareerStatBlock *)(base + 184);

    *first = state->split_credits_hi;
    *second = state->split_credits_lo;
    return *second;
}

int GTMenuGetGarageCarCount(void)
{
    return (short)g_gtmenu_garage.count;
}

void GTMenuSumGarageCarCredits(unsigned int *high, unsigned int *low)
{
    unsigned char *base = g_race_block_base;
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
    unsigned char *base = g_race_block_base;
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
    int count = 0;
    int i, j;

    for (i = 0; ; i++) {
        SaveData *save;
        struct GTMenuLicenseRecordSlot *row;
        if (i >= 6)
            break;
        save = (SaveData *)g_race_block_base;
        row = (struct GTMenuLicenseRecordSlot *)save->license_records[i];
        for (j = 0; ; j++) {
            struct GTMenuLicenseRecordSlot *record;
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

static void battle_set_clamped_car_sort_key(struct BattleEntry *entry, unsigned int sort_key)
{
    if (sort_key >= 0xffff) {
        sort_key = 0xfffe;
    }
    entry->key = sort_key;
}

static void battle_pack_car_flags(unsigned int entry_addr, unsigned int racing_flag, unsigned int drive_type, unsigned int has_custom_color)
{
    unsigned int flags_addr;
    unsigned char packed_flags;

    flags_addr = entry_addr + 4;
    packed_flags = (((unsigned int)*(unsigned char *)flags_addr & 254 | racing_flag) & 241 | drive_type << 1) & 239 | has_custom_color << 4;
    *(unsigned char *)flags_addr = packed_flags;
}

struct OverrideTableDirHeaderView {
    unsigned char pad_00[22];
    unsigned short entry_count;
};

void battle_work_init(struct BattleWork *work)
{
    unsigned int dir_addr;
    unsigned short entry_count;

    dir_addr = *(unsigned int *)&override_table_directory;
    work->cur_step = 0;
    entry_count = ((struct OverrideTableDirHeaderView *)dir_addr)->entry_count;
    work->total_steps = entry_count;
}

int battle_step_load(struct BattleWork *work)
{
    int settings[34];
    CarSettingsSpec spec;
    unsigned short dyno[54];
    int done = 1;

    if (work->cur_step < work->total_steps) {
        struct BattleEntry *entry = &work->entries[work->cur_step];
        unsigned char *row;
        int flag;
        int power;

        build_packed_car_record_with_overrides(resolve_packed_event_row(work->cur_step + 1), settings);
        buildCarSettingsFromRecord((CarRecord *)settings, &spec);
        compute_car_max_power(&spec, dyno);
        row = table_lookup_row(5, ((unsigned short *)settings)[14]);
        flag = row[14] != 0;
        power = dyno[0];
        entry->power_tens = power / 10;
        battle_set_clamped_car_sort_key(entry, battle_compute_car_sort_key(dyno[0], spec.mass_kg));
        battle_pack_car_flags((unsigned int)entry, flag, spec.front_downforce, ((unsigned char *)settings)[84] == 0);
        work->cur_step++;
        done = 0;
    }
    return done;
}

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


void battle_step_finalize(struct BattleWork *work, struct BattleCarStats *res_a, struct BattleResultList *res_b, int limit, int offset)
{
    int off = offset;
    struct BattleCarStats *req = res_a;
    int pos, i, index, count;
    int key = battle_compute_car_sort_key(req->power, req->weight);
    int flag, max;
    max = limit - off;
    flag = req->racing_flag != 0;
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
            if (!(*(unsigned char *)&work->entries[index].flags & 1))
                ((struct BattleResultList *)res_b)->slots[count++] = index;
        } else {
            if (*(unsigned char *)&work->entries[index].flags & 1)
                ((struct BattleResultList *)res_b)->slots[count++] = index;
        }
        if (count >= max) {
            ((struct BattleResultList *)res_b)->count = count;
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
            if (!(*(unsigned char *)&work->entries[index].flags & 1))
                ((struct BattleResultList *)res_b)->slots[count++] = index;
        } else {
            if (*(unsigned char *)&work->entries[index].flags & 1)
                ((struct BattleResultList *)res_b)->slots[count++] = index;
        }
        if (count >= max)
            break;
    }
    ((struct BattleResultList *)res_b)->count = count;
}
