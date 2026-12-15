#ifndef ARCADE_CAR_MENU_API_H
#define ARCADE_CAR_MENU_API_H

#include "arcade_car_selection.h"
#include "arcade_car_info.h"

typedef struct { short x, y, w, h; } ArcadeClipRect;

extern const char gArcadeCarCode_bmmgn[];
extern const char gArcadeCarCode_brmcn[];
extern unsigned char g_arcade_car_info_display[3200];
extern short g_arcade_car_selection_state[24];
extern unsigned char g_arcade_car_preview_state[224];
extern unsigned char g_arcade_primary_choice_menu[152];
extern unsigned char g_arcade_secondary_choice_menu[152];
extern char g_arcade_car_power_format[];
extern struct ArcadeStrip g_arcade_car_list_row_strip;
extern short g_arcade_saved_car_index_map[];
extern unsigned char g_arcade_slot0_car_summary_table[0x3f0];
extern int g_arcade_selected_car_image_key;
extern int g_arcade_left_player_selection_index;
extern char g_arcade_pair_car_info_displays[][3200];
extern unsigned char g_arcade_pair_primary_choice_menus[][152], g_arcade_pair_secondary_choice_menus[][152];
extern int g_arcade_right_player_selection_index;
extern short g_arcade_pair_saved_car_index_maps[];
extern char g_arcade_pair_label_elements[], g_arcade_pair_player_captions[], g_arcade_pair_class_captions[], g_arcade_pair_car_selections[], g_arcade_pair_car_previews[];
extern char g_arcade_player_choice_labels[];
extern short g_arcade_left_car_selection_index, g_arcade_right_car_selection_index;

unsigned long *gpu_alloc_draw_mode(unsigned long *ot, int mode);
unsigned int encode_five_character_code(const char *code);
unsigned int crt_strcmp(const char *lhs, const char *rhs);
void menu_draw_centered_transition_rect(void *rect, void *ot);
int ot_layer_set_clip(void *layer, ArcadeClipRect *clip);
void arcade_set_long_timer_preset(void *loader);
void arcade_set_short_timer_preset(void *loader);
void arcade_draw_layer_element(void *element, void *layer, int x, int y);
void arcade_hide_car_info(void *);
void menu_advance_rect_transition(void *);
void arcade_selection_begin_fade_in(void *);
int arcade_selection_update(void *, void *);
int get_car_variant_values_and_codes(int, int *, int *);
char *get_car_variant_trailing_data(int);
int get_car_variant_value_by_code(int, int);
int measureTextWithFixedWidthDigits(void *, char *, int, int);
int drawTextWithFixedWidthDigits(void *, char *, int, int, int, int, int);
void drawSpacedTextCentered(void *, char *, int, int, int);
int getMenuListFadeLevel(void *);
void arcade_draw_scaled_image(void *, void *, int, int, int, int);
void arcade_start_caption(void *, int);
void arcade_start_layer_element(unsigned int);
void arcade_init_player_choice_panel(void *, void *);
void arcade_init_layer_element(void *, void *);
void arcade_update_caption(void *);
void arcade_update_layer_element(unsigned int);
void arcade_begin_layer_element_exit(void *);

#endif
