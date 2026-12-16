/*
 * GT Mode 248-entry sorted event table, license/power/drivetrain eligibility
 * checks, Event Synthesizer course selection, and menu BGM control.
 */
#include "gtmenu_hooks_internal.h"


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

static const char g_gtmenu_gtw_event_prefix[4] = "GTW";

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


static void GTMenuCopyEventNameWithoutSuffix(char *dest, char *src)
{
    int len = crt_strlen(src) - 2;
    int i;

    for (i = 0; i < len; i++) {
        *dest++ = *src++;
    }
    *dest = '\0';
}

static int g_gtmenu_numbered_event_key_format[2] = { 807760677, 25650 };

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

extern unsigned int clear_adjusted_values_record(unsigned int record_addr);
extern int disp_wait_vsync(int);
struct CarSpec *packed_directory_find_row_by_name(void *directory, const char *name);
signed char *packed_directory_get_name_entry(void *directory, int row);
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
static const char *g_gtmenu_license_test_formats[6] = {
    s_gtmenu_license_lis_test_format, s_gtmenu_license_lia_test_format, s_gtmenu_license_lib_test_format, s_gtmenu_license_lic_test_format, s_gtmenu_license_lja_test_format,
    s_gtmenu_license_ljb_test_format,
};
static const char s_gtmenu_license_lis_prefix[] = "LIS";
static const char s_gtmenu_license_code_lia[] = "LIA";
static const char s_gtmenu_license_code_lib[] = "LIB";
static const char s_gtmenu_license_code_lic[] = "LIC";
static const char s_gtmenu_license_code_lja[] = "LJA";
static const char s_gtmenu_license_code_ljb[] = "LJB";
static const char *g_gtmenu_license_test_prefixes[6] = {
    s_gtmenu_license_lis_prefix, s_gtmenu_license_code_lia, s_gtmenu_license_code_lib, s_gtmenu_license_code_lic, s_gtmenu_license_code_lja,
    s_gtmenu_license_code_ljb,
};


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
unsigned int gtmenu_init_music(void);

unsigned int GTMenuInitMusicPlayback(void)
{
    unsigned int var1;

    *(unsigned int *)&g_gtmenu_requested_music_id = 0xffffffff;
    *(unsigned short *)&g_gtmenu_music_start_countdown = 0;
    *(unsigned short *)&g_gtmenu_music_active = 0;
    var1 = gtmenu_init_music();
    return var1;
}

void GTMenuQueueMusicChange(int arg1)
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
/* Retail typo for "new_parmaS" (Apricot Hill); lookup misses and falls back to course 0. */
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
static const char *g_gtmenu_random_course_names_and_license_formats[46] = {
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

static const char *g_gtmenu_license_group_prefixes[6] = {
    s_gtmenu_license_group_lis_prefix, s_gtmenu_license_lia_prefix, s_gtmenu_license_lib_prefix, s_gtmenu_license_lic_prefix, s_gtmenu_license_lja_prefix, s_gtmenu_license_ljb_prefix,
};

/* The six event indices reference the same 248 names in lexical order. */
static const char g_gtmenu_event_name_4wd0001[8] = "4WD0001";
static const char g_gtmenu_event_name_4wd0002[8] = "4WD0002";
static const char g_gtmenu_event_name_4wd0003[8] = "4WD0003";
static const char g_gtmenu_event_name_7ln0001[8] = "7LN0001";
static const char g_gtmenu_event_name_7lr0001[8] = "7LR0001";
static const char g_gtmenu_event_name_80s0001[8] = "80S0001";
static const char g_gtmenu_event_name_80s0002[8] = "80S0002";
static const char g_gtmenu_event_name_80s0003[8] = "80S0003";
static const char g_gtmenu_code_80S0004[8] = "80S0004";
static const char g_gtmenu_code_80S0005[8] = "80S0005";
static const char g_gtmenu_code_A1N0001[8] = "A1N0001";
static const char g_gtmenu_code_A7N0001[8] = "A7N0001";
static const char g_gtmenu_code_ADN0001[8] = "ADN0001";
static const char g_gtmenu_code_ADR0001[8] = "ADR0001";
static const char g_gtmenu_code_ARN0001[8] = "ARN0001";
static const char g_gtmenu_code_ARR0001[8] = "ARR0001";
static const char g_gtmenu_code_BMN0001[8] = "BMN0001";
static const char g_gtmenu_code_BMR0001[8] = "BMR0001";
static const char g_gtmenu_code_BRN0001[8] = "BRN0001";
static const char g_gtmenu_code_BRR0001[8] = "BRR0001";
static const char g_gtmenu_code_BVN0001[8] = "BVN0001";
static const char g_gtmenu_code_BVR0001[8] = "BVR0001";
static const char g_gtmenu_code_CBM0001[8] = "CBM0001";
static const char g_gtmenu_code_CBM0002[8] = "CBM0002";
static const char g_gtmenu_race_code_CBM0003[8] = "CBM0003";
static const char g_gtmenu_race_code_CCN0001[8] = "CCN0001";
static const char g_gtmenu_race_code_CCR0001[8] = "CCR0001";
static const char g_gtmenu_race_code_DNN0001[8] = "DNN0001";
static const char g_gtmenu_race_code_DNR0001[8] = "DNR0001";
static const char g_gtmenu_race_code_DO20001[8] = "DO20001";
static const char g_gtmenu_race_code_DO20002[8] = "DO20002";
static const char g_gtmenu_race_code_DO20003[8] = "DO20003";
static const char g_gtmenu_race_code_DO30001[8] = "DO30001";
static const char g_gtmenu_race_code_DO30002[8] = "DO30002";
static const char g_gtmenu_race_code_DO30003[8] = "DO30003";
static const char g_gtmenu_race_code_DO70001[8] = "DO70001";
static const char g_gtmenu_race_code_DO70002[8] = "DO70002";
static const char g_gtmenu_race_code_DO70003[8] = "DO70003";
static const char g_gtmenu_race_code_DOC0001[8] = "DOC0001";
static const char g_gtmenu_race_code_DOC0002[8] = "DOC0002";
static const char g_gtmenu_race_filename_doc0003[8] = "DOC0003";
static const char g_gtmenu_race_filename_don0001[8] = "DON0001";
static const char g_gtmenu_race_filename_don0002[8] = "DON0002";
static const char g_gtmenu_race_filename_don0003[8] = "DON0003";
static const char g_gtmenu_race_filename_dot0001[8] = "DOT0001";
static const char g_gtmenu_race_filename_dot0002[8] = "DOT0002";
static const char g_gtmenu_race_filename_dot0003[8] = "DOT0003";
static const char g_gtmenu_race_filename_drc0001[8] = "DRC0001";
static const char g_gtmenu_race_filename_drc0002[8] = "DRC0002";
static const char g_gtmenu_race_filename_drc0003[8] = "DRC0003";
static const char g_gtmenu_race_filename_drn0001[8] = "DRN0001";
static const char g_gtmenu_race_filename_drn0002[8] = "DRN0002";
static const char g_gtmenu_race_filename_drn0003[8] = "DRN0003";
static const char g_gtmenu_race_filename_drt0001[8] = "DRT0001";
static const char g_gtmenu_race_filename_drt0002[8] = "DRT0002";
static const char g_gtmenu_race_filename_drt0003[8] = "DRT0003";
static const char g_gtmenu_code_DVN0001[8] = "DVN0001";
static const char g_gtmenu_code_DVR0001[8] = "DVR0001";
static const char g_gtmenu_code_EFM0001[8] = "EFM0001";
static const char g_gtmenu_code_EFN0001[8] = "EFN0001";
static const char g_gtmenu_code_EFR0001[8] = "EFR0001";
static const char g_gtmenu_code_EGV0001[8] = "EGV0001";
static const char g_gtmenu_code_ELS0001[8] = "ELS0001";
static const char g_gtmenu_code_EPL0001[8] = "EPL0001";
static const char g_gtmenu_code_EPL0002[8] = "EPL0002";
static const char g_gtmenu_code_EPL0003[8] = "EPL0003";
static const char g_gtmenu_code_EPS0001[8] = "EPS0001";
static const char g_gtmenu_code_ERM0001[8] = "ERM0001";
static const char g_gtmenu_code_ES50001[8] = "ES50001";
static const char g_gtmenu_code_EST0001[8] = "EST0001";
static const char g_gtmenu_code_ETM0001[8] = "ETM0001";
static const char g_gtmenu_code_FCN0001[8] = "FCN0001";
static const char g_gtmenu_event_code_fcr0001[8] = "FCR0001";
static const char g_gtmenu_event_code_ff_cup_1[8] = "FFC0001";
static const char g_gtmenu_event_code_ff_cup_2[8] = "FFC0002";
static const char g_gtmenu_event_code_ff_cup_3[8] = "FFC0003";
static const char g_gtmenu_event_code_fpm0001[8] = "FPM0001";
static const char g_gtmenu_event_code_fpn0001[8] = "FPN0001";
static const char g_gtmenu_event_code_fpr0001[8] = "FPR0001";
static const char g_gtmenu_event_code_fps0001[8] = "FPS0001";
static const char g_gtmenu_event_code_frc0001[8] = "FRC0001";
static const char g_gtmenu_event_code_frc0002[8] = "FRC0002";
static const char g_gtmenu_event_code_frc0003[8] = "FRC0003";
static const char g_gtmenu_event_code_freechamp0501[16] = "FREECHAMP0501";
static const char g_gtmenu_event_code_freechamp0502[16] = "FREECHAMP0502";
static const char g_gtmenu_event_code_freechamp0503[16] = "FREECHAMP0503";
static const char g_gtmenu_event_code_freechamp0504[16] = "FREECHAMP0504";
static const char g_gtmenu_event_code_freechamp0505[16] = "FREECHAMP0505";
static const char g_gtmenu_event_code_freerace01[12] = "FREERACE01";
static const char g_gtmenu_event_code_freerace02[12] = "FREERACE02";
static const char g_gtmenu_event_code_freerace03[12] = "FREERACE03";
static const char g_gtmenu_event_code_frn0001[8] = "FRN0001";
static const char g_gtmenu_event_code_frr0001[8] = "FRR0001";
static const char g_gtmenu_event_code_g1000[8] = "G1000";
static const char g_gtmenu_event_code_g400[8] = "G400";
static const char g_gtmenu_event_code_gan0001[8] = "GAN0001";
static const char g_gtmenu_event_code_gar0001[8] = "GAR0001";
static const char g_gtmenu_event_code_gbl0001[8] = "GBL0001";
static const char g_gtmenu_event_code_gbl0002[8] = "GBL0002";
static const char g_gtmenu_event_code_gbl0003[8] = "GBL0003";
static const char g_gtmenu_event_code_gbn0001[8] = "GBN0001";
static const char g_gtmenu_event_code_gcc0001[8] = "GCC0001";
static const char g_gtmenu_event_code_gcc0002[8] = "GCC0002";
static const char g_gtmenu_event_code_gcc0003[8] = "GCC0003";
static const char g_gtmenu_code_gfl0001[8] = "GFL0001";
static const char g_gtmenu_code_gfl0002[8] = "GFL0002";
static const char g_gtmenu_code_ggl0001[8] = "GGL0001";
static const char g_gtmenu_code_ggl0002[8] = "GGL0002";
static const char g_gtmenu_code_ggl0003[8] = "GGL0003";
static const char g_gtmenu_code_gil0001[8] = "GIL0001";
static const char g_gtmenu_code_gil0002[8] = "GIL0002";
static const char g_gtmenu_code_gjl0001[8] = "GJL0001";
static const char g_gtmenu_code_gjl0002[8] = "GJL0002";
static const char g_gtmenu_code_gjl0003[8] = "GJL0003";
static const char g_gtmenu_code_gmax[8] = "GMAX";
static const char g_gtmenu_code_gmn0001[8] = "GMN0001";
static const char g_gtmenu_code_gmr0001[8] = "GMR0001";
static const char g_gtmenu_code_gon0001[8] = "GON0001";
static const char g_gtmenu_code_gor0001[8] = "GOR0001";
static const char g_gtmenu_code_gt30501[8] = "GT30501";
static const char g_gtmenu_code_GT30502[8] = "GT30502";
static const char g_gtmenu_code_GT30503[8] = "GT30503";
static const char g_gtmenu_code_GT30504[8] = "GT30504";
static const char g_gtmenu_code_GT30505[8] = "GT30505";
static const char g_gtmenu_code_GT50501[8] = "GT50501";
static const char g_gtmenu_code_GT50502[8] = "GT50502";
static const char g_gtmenu_code_GT50503[8] = "GT50503";
static const char g_gtmenu_code_GT50504[8] = "GT50504";
static const char g_gtmenu_code_GT50505[8] = "GT50505";
static const char g_gtmenu_code_GTA0001[8] = "GTA0001";
static const char g_gtmenu_code_GTA0002[8] = "GTA0002";
static const char g_gtmenu_code_GTA0003[8] = "GTA0003";
static const char g_gtmenu_code_GTA0004[8] = "GTA0004";
static const char g_gtmenu_code_GTA0005[8] = "GTA0005";
static const char g_gtmenu_code_GTC0001[8] = "GTC0001";
static const char g_gtmenu_code_GTC0002[8] = "GTC0002";
static const char g_gtmenu_code_GTC0003[8] = "GTC0003";
static const char g_gtmenu_code_GTW0501[8] = "GTW0501";
static const char g_gtmenu_code_GTW0502[8] = "GTW0502";
static const char g_gtmenu_code_GTW0503[8] = "GTW0503";
static const char g_gtmenu_code_GTW0504[8] = "GTW0504";
static const char g_gtmenu_code_GTW0505[8] = "GTW0505";
static const char g_gtmenu_code_GUL0001[8] = "GUL0001";
static const char g_gtmenu_code_GUL0002[8] = "GUL0002";
static const char g_gtmenu_code_GUL0003[8] = "GUL0003";
static const char g_gtmenu_code_GVM0001[8] = "GVM0001";
static const char g_gtmenu_code_GVN0001[8] = "GVN0001";
static const char g_gtmenu_code_GVR0001[8] = "GVR0001";
static const char g_gtmenu_code_GVS0001[8] = "GVS0001";
static const char g_gtmenu_code_H2N0001[8] = "H2N0001";
static const char g_gtmenu_code_H2R0001[8] = "H2R0001";
static const char g_gtmenu_code_HBN0001[8] = "HBN0001";
static const char g_gtmenu_code_HCN0001[8] = "HCN0001";
static const char g_gtmenu_code_HCR0001[8] = "HCR0001";
static const char g_gtmenu_code_HNN0001[8] = "HNN0001";
static const char g_gtmenu_code_HRN0001[8] = "HRN0001";
static const char g_gtmenu_code_HTC0001[8] = "HTC0001";
static const char g_gtmenu_code_HTC0002[8] = "HTC0002";
static const char g_gtmenu_code_HTC0003[8] = "HTC0003";
static const char g_gtmenu_code_IAN0001[8] = "IAN0001";
static const char g_gtmenu_code_IAR0001[8] = "IAR0001";
static const char g_gtmenu_code_IIN0001[8] = "IIN0001";
static const char g_gtmenu_code_IIR0001[8] = "IIR0001";
static const char g_gtmenu_code_ILN0001[8] = "ILN0001";
static const char g_gtmenu_code_ILR0001[8] = "ILR0001";
static const char g_gtmenu_code_IOM0001[8] = "IOM0001";
static const char g_gtmenu_code_ION0001[8] = "ION0001";
static const char g_gtmenu_code_IOR0001[8] = "IOR0001";
static const char g_gtmenu_code_IOS0001[8] = "IOS0001";
static const char g_gtmenu_code_KZN0001[8] = "KZN0001";
static const char g_gtmenu_code_KZR0001[8] = "KZR0001";
static const char g_gtmenu_code_LIA00[8] = "LIA00";
static const char g_gtmenu_code_LIB00[8] = "LIB00";
static const char g_gtmenu_code_LIC00[8] = "LIC00";
static const char g_gtmenu_code_LIS00[8] = "LIS00";
static const char g_gtmenu_code_LJA00[8] = "LJA00";
static const char g_gtmenu_code_LJB00[8] = "LJB00";
static const char g_gtmenu_code_MEN0001[8] = "MEN0001";
static const char g_gtmenu_code_MMN0001[8] = "MMN0001";
static const char g_gtmenu_code_MMR0001[8] = "MMR0001";
static const char g_gtmenu_code_MRC0001[8] = "MRC0001";
static const char g_gtmenu_code_MRC0002[8] = "MRC0002";
static const char g_gtmenu_code_MRC0003[8] = "MRC0003";
static const char g_gtmenu_code_MSC0001[8] = "MSC0001";
static const char g_gtmenu_code_MSC0002[8] = "MSC0002";
static const char g_gtmenu_code_MSC0003[8] = "MSC0003";
static const char g_gtmenu_code_N1N0001[8] = "N1N0001";
static const char g_gtmenu_code_N1R0001[8] = "N1R0001";
static const char g_gtmenu_code_NGN0001[8] = "NGN0001";
static const char g_gtmenu_code_NGR0001[8] = "NGR0001";
static const char g_gtmenu_code_NMN0001[8] = "NMN0001";
static const char g_gtmenu_code_NMR0001[8] = "NMR0001";
static const char g_gtmenu_code_NPN0001[8] = "NPN0001";
static const char g_gtmenu_code_NSN0001[8] = "NSN0001";
static const char g_gtmenu_code_PFL0001[8] = "PFL0001";
static const char g_gtmenu_code_PFL0002[8] = "PFL0002";
static const char g_gtmenu_code_PFL0003[8] = "PFL0003";
static const char g_gtmenu_code_PSC0001[8] = "PSC0001";
static const char g_gtmenu_code_PSC0002[8] = "PSC0002";
static const char g_gtmenu_code_PSC0003[8] = "PSC0003";
static const char g_gtmenu_code_Q2N0001[8] = "Q2N0001";
static const char g_gtmenu_code_QMN0001[8] = "QMN0001";
static const char g_gtmenu_code_QMR0001[8] = "QMR0001";
static const char g_gtmenu_code_QSN0001[8] = "QSN0001";
static const char g_gtmenu_code_QSR0001[8] = "QSR0001";
static const char g_gtmenu_code_SAN0001[8] = "SAN0001";
static const char g_gtmenu_code_SAR0001[8] = "SAR0001";
static const char g_gtmenu_code_SIN0001[8] = "SIN0001";
static const char g_gtmenu_code_SLS0001[8] = "SLS0001";
static const char g_gtmenu_code_SLS0002[8] = "SLS0002";
static const char g_gtmenu_code_SLS0003[8] = "SLS0003";
static const char g_gtmenu_code_SND0001[8] = "SND0001";
static const char g_gtmenu_code_SND0002[8] = "SND0002";
static const char g_gtmenu_code_SND0003[8] = "SND0003";
static const char g_gtmenu_code_STT0001[8] = "STT0001";
static const char g_gtmenu_code_STT0002[8] = "STT0002";
static const char g_gtmenu_code_STT0003[8] = "STT0003";
static const char g_gtmenu_code_STT0004[8] = "STT0004";
static const char g_gtmenu_code_STT0005[8] = "STT0005";
static const char g_gtmenu_code_TAN0001[8] = "TAN0001";
static const char g_gtmenu_code_TAR0001[8] = "TAR0001";
static const char g_gtmenu_code_TCN0001[8] = "TCN0001";
static const char g_gtmenu_code_TCN0002[8] = "TCN0002";
static const char g_gtmenu_code_TCN0003[8] = "TCN0003";
static const char g_gtmenu_code_TCT0001[8] = "TCT0001";
static const char g_gtmenu_code_TCT0002[8] = "TCT0002";
static const char g_gtmenu_code_TCT0003[8] = "TCT0003";
static const char g_gtmenu_code_TLN0001[8] = "TLN0001";
static const char g_gtmenu_code_TLR0001[8] = "TLR0001";
static const char g_gtmenu_code_TMN0001[8] = "TMN0001";
static const char g_gtmenu_code_TSN0001[8] = "TSN0001";
static const char g_gtmenu_code_TVN0001[8] = "TVN0001";
static const char g_gtmenu_code_TVR0001[8] = "TVR0001";
static const char g_gtmenu_code_VTN0001[8] = "VTN0001";
static const char g_gtmenu_code_VTR0001[8] = "VTR0001";
static const char g_gtmenu_code_WGN0001[8] = "WGN0001";
static const char g_gtmenu_code_WGN0002[8] = "WGN0002";
static const char g_gtmenu_code_WGN0003[8] = "WGN0003";
static const char g_gtmenu_code_WLK0001[8] = "WLK0001";
static const char g_gtmenu_code_WLK0002[8] = "WLK0002";
static const char g_gtmenu_code_WLK0003[8] = "WLK0003";
static const char g_gtmenu_code_WOS0001[8] = "WOS0001";
static const char g_gtmenu_code_WOS0002[8] = "WOS0002";
static const char g_gtmenu_code_WOS0003[8] = "WOS0003";
static const char g_gtmenu_code_XAN0001[8] = "XAN0001";
static const char g_gtmenu_code_XAR0001[8] = "XAR0001";
static const char g_gtmenu_code_XCN0001[8] = "XCN0001";
static const char g_gtmenu_event_code_xcr0001[9] = "XCR0001";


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


unsigned int GTMenuIsLicenseGroupComplete(unsigned int group)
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

int GTMenuGetHighestCompletedLicenseGroup(void)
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
        char rowMode[30];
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
        char rowMode[28];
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
        char rowMode[28];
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
        char rowMode[28];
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

int GTMenuGetEventLicenseIndex(int index)
{
    struct ReqFlags {
        unsigned short bits;
    };
    struct Entry {
        char rowMode[28];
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

int GTMenuGetEventPowerLimitByIndex(unsigned int index)
{
    struct Entry {
        char rowMode[30];
        short value;
        char tail[4];
    };
    const struct Entry *entry = (struct Entry *)g_gtmenu_event_records + index;

    return entry->value;
}

static int g_gtmenu_license_group_result_codes[6] = { -2147483627, -2147483626, -2147483628, -2147483630, -2147483629, -2147483629 };

unsigned int GTMenuGetEventPrizeCredits(int index, int slot)
{
    struct Entry {
        unsigned int header;
        unsigned int values[6];
        char tail[8];
    };
    const struct Entry *entry = (const struct Entry *)g_gtmenu_event_records + index;

    return entry->values[slot];
}

unsigned int GTMenuGetEventCreditValue(int index)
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
        char rowMode[28];
        struct ReqFlags flags;
        short limit;
        unsigned short first;
        unsigned char count;
    };
    unsigned char *base = &g_race_block_base;
    GarageSlot *garage = (GarageSlot *)(base + 15476);
    int index = garage->selected;
    int saved = index;
    struct Entry *entry;
    GarageEntry *car;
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
    car = &garage->entries[saved];
    id = car->car_id;
    /* Enforced in raw metric PS; Western UI displays floor(ps * 1000 / 1014) HP. */
    power = car->power & 0x3fff;
    drive = car->weight_and_drive >> 13;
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



/* Race files are grouped by event and class. The names also occur
 * in the sorted event index above, in a different order. */
struct RaceFile { const char *name; int value; };

enum { race_file_base = GT2_RACE_FILE_BASE };

static struct RaceFile g_gtmenu_race_file_map[28] = {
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
    return GT2_VOL_DEFAULT_RACE;
}
