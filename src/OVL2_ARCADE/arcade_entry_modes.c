#include "gt2_config.h"
#include "gt2_timing.h"
#include "arcade_car_info.h"
#include "arcade_entry_modes.h"
#include "arcade_sequence.h"
#include "arcade_course_spec.h"

extern int g_arcade_entry_mode_flag;

extern unsigned char g_race_block_base;
struct ArcadeEntryAvailabilityFlags { unsigned char a : 1, b : 1, c : 1; };

/* Negative indices are always available. Only flagged records with nonnegative indices in the first table contribute to the aggregate result. */
static void arcade_refresh_entry_availability(void)
{
    unsigned char *base = &g_race_block_base;
    struct ArcadeEntryAvailabilityFlags *flags = (struct ArcadeEntryAvailabilityFlags *)(184 + base);
    int i;

    g_arcade_entry_mode_flag = 0;
    for (i = 0;; i++) {
        int idx;
        if (i >= gArcadeCarCountsByMode[0])
            break;
        idx = gArcadeCarAvailabilityIndices0[i];
        if (idx >= 0) {
            gArcadeCarAvailability0[i] = 0;
            if (flags[idx].b | flags[idx].c) {
                gArcadeCarAvailability0[i] = 1;
                g_arcade_entry_mode_flag = 1;
            }
        } else {
            gArcadeCarAvailability0[i] = 1;
        }
    }
    for (i = 0;; i++) {
        int idx;
        if (i >= gArcadeCarCountsByMode[6])
            break;
        idx = gArcadeCarAvailabilityIndices4[i];
        if (idx >= 0) {
            gArcadeCarAvailability4[i] = 0;
            if (flags[idx].b | flags[idx].c)
                gArcadeCarAvailability4[i] = 1;
        } else {
            gArcadeCarAvailability4[i] = 1;
        }
    }
}

int arcade_has_flagged_primary_entry(void)
{
    return g_arcade_entry_mode_flag;
}

extern unsigned char g_arcade_slot0_car_summary_table[0x3f0];
extern short g_arcade_selected_entry_mode;

struct ArcadeEntryModeState {
    char pad_00[20];
    int mode;
    int flag;
};

struct ArcadeEntryModeContext {
    char pad_00[456];
    struct ArcadeEntryModeState *entry;
};

/* The zero-flag path uses byte-addressed work buffers 1008 bytes apart and writes a halfword value of 5 before refreshing availability. */
void arcade_init_entry_mode(struct ArcadeEntryModeContext *arg, int flag)
{
    struct ArcadeEntryModeState *entry = arg->entry;

    entry->flag = flag;
    entry->mode = 1;
    if (flag != 0) {
        entry->mode = GT2_MENU_DELAY_FRAMES;
        arcade_stop_default_sequence();
    } else {
        arcade_play_default_sequence();
        {
            unsigned char *dst = (unsigned char *)&g_arcade_slot0_car_summary_table;
            unsigned char *src = (unsigned char *)&g_race_block_base;
            arcade_build_car_summary_table(dst, src + 15476);
            arcade_build_car_summary_table(dst + 1008, src + 31900);
        }
        arcade_init_entry_tables();
        *(short *)&g_arcade_selected_entry_mode = 5;
        arcade_refresh_entry_availability();
    }
}
