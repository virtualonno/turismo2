#ifndef INCLUDE_RACE_HUD_INTERNAL_H
#define INCLUDE_RACE_HUD_INTERNAL_H

#include "cd/volume_directory.h"
#include "race_ui/race_hud_display.h"
#include "render/color_rect.h"
#include "car/packed_lookup_api.h"
#include "render/rounded_end_box.h"
#include "race/race_late_hooks.h"
#include "rect.h"
#include "car/packed_table_directory.h"
#include "render/gradient_rect.h"

struct CarSpec;
struct RaceIcon;
struct RaceRecord;
struct RaceEntries;
struct LapLog;

extern char race_hud_start_finish_and_results_labels[];
extern char race_replay_label[];
extern char race_kids_prize_label[];
extern char race_win_label[];
extern char race_lose_label[];
extern Vec3 race_hud_announcement_font_style;
extern Vec3 race_pause_font_style;
extern Vec3 race_hud_label_font_style;
extern char race_points_format[];
extern char race_finish_gap_formats[];
extern struct RaceEntries g_race_context;
extern unsigned char g_race_car_resource_table[];
extern struct RaceIcon g_race_finish_banner_u80_v0[];
extern struct RaceIcon g_race_finish_banner_u0_v84[];
extern struct RaceIcon g_race_finish_banner_u128_v84[];
extern struct RaceIcon g_race_finish_square_banner[];
extern char race_license_bronze_result_label[];
extern char race_license_silver_label[];
extern char race_license_gold_label[];
extern char g_race_vs_winner_messages[];
extern char race_bonus_win_lose_messages[];
extern char race_series_standings_title[];
extern char race_series_race_points_title[];
extern int g_race_hundredths_unit_text;
extern int g_race_elapsed_time;
extern unsigned char g_race_timing_mode;
extern char race_hud_total_and_lap_time_labels[];
extern struct RaceRecord g_selected_race_text_record;
extern char race_hud_record_panel_labels[];
extern int g_race_hud_second_record_base;
extern char race_time_warning_label[];
extern char race_time_notification_messages[];
extern int g_race_tire_wear_enabled;
extern char race_hud_car_message_1[];
extern char race_hud_car_message_2[];
extern char race_hud_car_message_3[];
extern char race_hud_car_message_4[];
extern char race_hud_car_message_5[];
extern char race_hud_car_message_6[];
extern char race_hud_car_message_7[];
extern char race_hud_car_message_8[];
extern char race_hud_car_message_9[];
extern char race_hud_car_message_10[];
extern char race_hud_car_message_11[];
extern char race_hud_car_message_12[];
extern char g_car_resource_workspace[];
extern char race_hud_replay_car_heading[];

extern unsigned long *allocSpritePrim(unsigned long *ot, unsigned long color);
extern void play_menu_sfx(int sfx_id);
extern int drawSpacedTextRightAligned(KeyText *text, char *str, int x, int y, int spacing);
extern int crt_sprintf_gtos_alias(char *dst, const char *fmt, ...);

extern unsigned long *gpu_alloc_draw_mode(unsigned long *draw, int mode);
extern char *strcpy(char *dst, const char *src);
extern void drawOpaqueGradientRect(unsigned long *draw, struct GradientRect *rect);
extern int race_get_logged_lap_time(struct LapLog *log, int lap_index);
extern unsigned int race_get_mode_rule_class(void);
extern int measureSpacedText(KeyText *font, char *s, int spacing);

#endif /* INCLUDE_RACE_HUD_INTERNAL_H */
