#ifndef RACE_HUD_SPLIT_INTERNAL_H
#define RACE_HUD_SPLIT_INTERNAL_H

#include "race/race_block.h"
#include "race/race_context.h"
#include "race/race_game_state.h"
#include "cd/volume_directory.h"
#include "race/race_session.h"
#include "race/race_timing.h"
#include "race/race_course_render.h"
#include "psx_scratchpad.h"
#include "menu/menu_draw.h"
#include "gt2_crt.h"
#include "gt2_config.h"
#include "gt2_units.h"
#include "gt2_volume_ids.h"
#include "gt2_text_layout.h"
#include "gt2_timing.h"
#include "gt2_hud_layout.h"
#include "car/car_update_time_step.h"
#include "car/race_car_dimensions.h"
/* public HUD layout declarations are included by race_hud.h dependencies */
#include "race_ui/race_hud_internal.h"
#include "render/matrix_translation.h"
#include "routine_api.h"
#include "menu/menu_assets.h"
#include "car/race_car_simulation.h"
#include "race_ui/race_key_text.h"
#include "race/race_progress.h"
#include "race/race_view_setup.h"
#include <sys/types.h>
#include <libgte.h>
#include <libgpu.h>
#include "race/race_late_hooks.h"
#include "race/input_stream.h"
#include "rect.h"
#include "gte_inline.h"
#include "psx_intrinsics.h"
#include "runtime/resident_hooks.h"

enum {
    RACE_HUD_MODE_POSITION_ONLY = 0,
    RACE_HUD_MODE_FULL = 1,
    RACE_HUD_MODE_INPUTS = 2,
    RACE_HUD_NOTICE_WRONG_WAY = 1,
    RACE_HUD_NOTICE_PIT_ENTRY = 2,
    RACE_HUD_NOTICE_PIT_SERVICE = 3,
    RACE_HUD_NOTICE_PIT_EXIT = 4,
    RACE_HUD_NOTICE_PIT_SPEED = 5,
    RACE_HUD_NOTICE_PIT_CLEAR = 6,
    RACE_HUD_NOTICE_PIT_BRAKE = 7,
    RACE_HUD_NOTICE_PIT_BLOCKED = 8,
    RACE_HUD_NOTICE_PIT_EMPTY = 9,
    RACE_HUD_NOTICE_PIT_WAIT = 10,
    RACE_HUD_NOTICE_PIT_COMPLETE = 11,
    RACE_HUD_NOTICE_PIT_RESUME = 12
};

struct RaceBannerEntry {
    int packed_uv_clut;
    int packed_dimensions;
    int texture_page;
};

extern unsigned char race_banner_animation_curve[17];
extern unsigned char race_banner_hold_color[4];
extern unsigned race_license_badge_hold_color;
extern unsigned char race_banner_edge_color[4];
extern unsigned char race_finish_label_fade_start_color[4];
extern unsigned char race_finish_label_fade_end_color[4];
extern unsigned race_series_standings_row_color;
extern unsigned char race_finish_time_row_color[4];
extern unsigned char race_results_row_initial_color[4];
extern unsigned char race_license_result_fade_start_color[4];
extern unsigned race_license_gold_result_color;
extern unsigned race_license_silver_result_color;
extern unsigned race_license_bronze_result_color;
extern unsigned race_license_default_result_color;
extern short race_tachometer_dial_images[6][6];
extern short race_speed_digit_images[10 * 6];
extern short race_speed_unit_images[2 * 6];
extern short race_gear_images[12 * 6];
extern short race_positions[6 * 6];
extern short gauge_face[6];
extern short gauge_overlay[6];
extern struct RaceBannerEntry race_banner_sequence_images[2];
extern short pedal_gauge[2 * 6];
extern short race_left_tire_level_image[6];
extern short race_right_tire_images[2 * 6];
extern short race_steering_indicator_images[2 * 6];
extern unsigned char g_race_hud_time_frames;
extern signed char race_tachometer_scale_limits[11];
extern signed char race_gear_image_indices[10];
extern int race_tachometer_needle_layer_a[6];
extern int race_tachometer_needle_layer_b[6];
extern int race_boost_needle_layer_a[6];
extern int race_boost_needle_layer_b[6];
extern short race_hud_label_rect[8];
extern unsigned char race_hud_notification_fade_color[4];
extern unsigned char race_pedal_bar_x_offsets[4];
extern unsigned int race_pedal_bar_colors[3];
extern unsigned char race_tire_level_low_color[4];
extern unsigned char race_tire_level_high_color[4];
extern RECT race_sprite_48_clut_rect;
extern RECT race_sprite_48_image_rect;
extern RECT race_sprite_32_clut_rect;
extern RECT race_sprite_32_image_rect;
extern const char race_hud_replay_time_open_bracket[];
extern const char race_hud_replay_time_close_bracket[];
extern const char race_hud_lap_number_format[];

extern struct TimBlock *upload_tim_to_vram(struct TimHeader *, RECT *, RECT *);
extern int format_lap_record_time(char *, unsigned int);
extern void rank_record_values_descending(char *, char *);
extern void drawNumericTextCentered(KeyText *, char *, int, int, int, int, int, int);
extern void drawTextWithFixedWidthDigitsRightAligned(KeyText *, char *, int, int, int, int, int);
extern void format_clamped_hundredths(char *, unsigned int);
extern char *crt_strcat(char *, const char *);

void race_hud_init_countdown(short *, unsigned short);
void race_hud_update_countdown_audio(short *, unsigned char *);
void race_hud_draw_countdown(short *, unsigned long *);
void race_hud_init_finish_display(short *);
int race_hud_update_finish_display(short *, int *);
void race_hud_draw_finish_results(short *const finish_frame, unsigned long *draw);
void race_hud_rotate_point(short *, int, int, int);
int race_hud_init_tachometer(struct RaceSimulationCarEntry *, int);
void race_hud_draw_tachometer_dial(unsigned long *, struct RaceSimulationCarEntry *, int, int);
int race_hud_draw_tachometer_readout(unsigned long *, struct RaceSimulationCarEntry *, int, int);
void race_hud_draw_boost_gauge(unsigned long *, struct RaceSimulationCarEntry *, unsigned int, unsigned int);
void race_hud_init(unsigned char *);
int race_hud_update(unsigned char *, int *);
void race_hud_draw_single_view(struct RaceHudView *, struct RaceSimulationCarEntry *, struct RaceHudCamera *);
void race_hud_draw_replay_car_name(struct RaceHudView *, int);
void race_hud_draw_split_view(struct RaceHudView *, struct RaceSimulationCarEntry *, struct RaceHudCamera *);
void race_load_sprite_texture_pair(unsigned char *, unsigned int *);

#endif
