#ifndef GTMENU_HOOKS_INTERNAL_H
#define GTMENU_HOOKS_INTERNAL_H

#include "menu_draw.h"
#include "crt_string.h"
#include "gt2_config.h"
#include "gt2_volume_ids.h"
#include "gt2_text_layout.h"
#include "gt2_units.h"
#include "gt2_race_config.h"
#include <memory.h>
#include <string.h>
#include "game_state.h"
#include "car_parts.h"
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

extern CarSource g_gtmenu_car_parts_workspace;
extern unsigned char g_race_block_base;

struct GTMenuEventBattleWorkView {
    unsigned char pad_00[2];
    unsigned short field_02;
    unsigned char pad_04[24];
    unsigned char field_1c;
    unsigned char pad_1d[8971];
    unsigned short cur_step;
    unsigned short total_steps;
};

typedef struct {
    unsigned int buffers[3];
    unsigned char texture_page;
    unsigned short clut, page;
} GTMenuCarPreviewConfig;

extern int g_gtmenu_text_indices[];
extern int g_gtmenu_total_race_count;
extern int g_gtmenu_event_code_count;
extern GarageSlot g_gtmenu_garage;
extern struct TableDirectory *override_table_directory;
extern short g_gtmenu_current_garage_car_index;
extern unsigned char g_race_hud_second_record_base[];
extern short g_gtmenu_part34_variant_index;
extern int g_gtmenu_car_aspiration_code;
extern short g_gtmenu_car_race_mod_setting;
extern int g_race_prize_tally_total;
extern const char *g_gtmenu_sorted_event_names[248];
extern short g_gtmenu_event_name_char_index[256];
extern int g_gtmenu_event_directory;
extern int g_license_s_rank_records;
extern int g_gtmenu_panel_record_value_format;
extern short g_title_ctx_ptr;
extern struct GTMenuStateBox g_gtmenu_box_b;
unsigned int crt_strcmp(const char *lhs, const char *rhs);
int get_packed_record_nibble(void *table, int index);
unsigned int get_loaded_packed_text_entry(unsigned int index);
unsigned int get_car_variant_values_and_codes(unsigned int car_code, void *values_out, void *codes_out);
int get_car_data_table_directory(void);
unsigned int *table_directory_find_entry_by_key(struct TableDirectory *table, int kind, unsigned int id);
unsigned int next_seeded_random(unsigned int *state);
int crt_sprintf_gtos_alias(char *buffer, const char *format, ...);
int buildCarSettingsFromRecord(void *record, void *out);
int buildCarSettingsTable(void *input, void *out);
unsigned int GetCarPartOwnershipStatus(unsigned int car, int part);

void GTMenuDrawInstalledPartLabels(void *context, int x, int y);
unsigned int GTMenuCountSetting16Upgrades(void);
unsigned int GTMenu_IsCurrentCarTurbo(void);
unsigned int GTMenu_IsCurrentCarModified(void);
unsigned int GTMenu_MeetsStockSettingsRequirement(void);
unsigned int GTMenu_HasCarModificationSetting(unsigned int car_id, void *settings);
unsigned int GTMenu_BuildInitialCarPartFlags(unsigned int arg1, void *arg2, unsigned int arg3, unsigned int arg4);
unsigned int GTMenu_IsCarTable17ValueBelowThree(unsigned int arg1);
unsigned int GTMenuGetIndexedDisplayText(unsigned int index);

void GTMenuQueueMusicChange(int arg1);
unsigned int GTMenuIsLicenseGroupComplete(unsigned int group);
int GTMenuGetHighestCompletedLicenseGroup(void);
int GTMenuGetEventLicenseIndex(int index);
int GTMenuGetEventPowerLimitByIndex(unsigned int index);
unsigned int GTMenuGetEventPrizeCredits(int index, int slot);
unsigned int GTMenuGetEventCreditValue(int index);

unsigned int GTMenuGetRaceCount(void);
unsigned int GTMenuGetWinCount(void);
unsigned int GTMenuGetWinPercentageHundredths(void);
unsigned int GTMenuGetRaceStatRatioHundredths(void);
int GTMenuGetCompletionPercentHundredths(void);
unsigned int GTMenuGetSavedSplitCredits(unsigned int *first, unsigned int *second);
int GTMenuGetGarageCarCount(void);
void GTMenuSumGarageCarCredits(unsigned int *high, unsigned int *low);
int GTMenuFindMostPowerfulGarageCarIndex(void);
int GTMenuCountLicenseTestsByGrade(int type);

void GTMenuCopyPreviewCarVariantText(CarPaletteState *state, unsigned int arg2);
unsigned int gtmenu_draw_centered_car_preview_sprite(CarPaletteState *preview, unsigned int ot, int center_x, int center_y);
void gtmenu_draw_car_color_swatches(CarPaletteState *preview, unsigned int ot, int x, int y);
void gtmenu_render_car_preview(void *state, void *draw, void *camera);
unsigned int gtmenu_init_car_preview(unsigned char *state, const GTMenuCarPreviewConfig *config);
void gtmenu_ensure_current_garage_car_preview(void *data);
unsigned int gtmenu_get_preview_engine_text_first(CarPaletteState *preview);
unsigned int gtmenu_get_preview_engine_text_third(CarPaletteState *preview);
unsigned int gtmenu_get_preview_torque_rpm_text(CarPaletteState *preview);

void GTMenuDrawCurrentEventPanels(unsigned char *menu, unsigned int ot);
struct GtMenuEventPanel;
void GTMenuSwitchPanelEvent(struct GtMenuEventPanel *panel, int index, unsigned int keep);
unsigned int GTMenuFindItemPanelCursorTarget(void *panel);
unsigned int GTMenuFindEntryPanelCursorTarget(void *panel);
void GTMenuApplyPendingPreviewColor(CarPaletteState *preview);

#endif
