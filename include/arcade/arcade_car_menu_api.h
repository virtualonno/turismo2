#ifndef ARCADE_CAR_MENU_API_H
#define ARCADE_CAR_MENU_API_H

#include "arcade/arcade_car_selection.h"
#include "arcade/arcade_car_info.h"
#include "arcade/arcade_selection.h"
#include "render/view_clip.h"
#include "race_ui/race_key_text.h"

typedef struct { short x, y, w, h; } ArcadeClipRect;

extern const char gArcadeCarCode_bmmgn[];
extern const char gArcadeCarCode_brmcn[];
extern unsigned char g_arcade_car_info_display[3200];
extern short g_arcade_car_selection_state[24];
extern unsigned char g_arcade_car_preview_state[224];
extern unsigned char g_arcade_primary_choice_menu[152];
extern unsigned char g_arcade_secondary_choice_menu[152];
extern char g_arcade_car_power_format[];
extern struct CursorImage g_arcade_car_list_row_strip;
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
unsigned long *ot_alloc_sprite(unsigned long *ot, unsigned long rgb);
unsigned int encode_five_character_code(const char *characters);
unsigned int crt_strcmp(const char *lhs, const char *rhs);
void menu_draw_centered_transition_rect(short *p, unsigned long *ot);

struct ArcadeCarSelection;
void arcade_set_long_timer_preset(struct ArcadeCarSelection *loader);
void arcade_set_short_timer_preset(struct ArcadeCarSelection *loader);
struct ArcadeGradientFade;
struct ArcadeTextItem;
struct ArcadeTextStyle;
struct ArcadeScaledImage;
void arcade_draw_layer_element(struct ArcadeGradientFade *element, unsigned long *layer, int x, int y);
void arcade_hide_car_info(struct ArcadePanel *panel);
void menu_advance_rect_transition(short *p);
unsigned int get_car_variant_values_and_codes(unsigned int car_code, unsigned short **values_out, unsigned char **codes_out);
unsigned int get_car_variant_trailing_data(unsigned int car_code);
unsigned int get_car_variant_value_by_code(unsigned int car_code, unsigned int variant_code);
int measureTextWithFixedWidthDigits(KeyText *, char *, int, int);
int drawTextWithFixedWidthDigits(KeyText *, char *, int, int, int, int, int);
void drawSpacedTextCentered(KeyText *, const char *, int, int, int);
struct FontMeasureCtx;
struct UiAnimState;
int getMenuListFadeLevel(struct UiAnimState *);
void arcade_draw_scaled_image(unsigned long *, struct ArcadeScaledImage *, int, int, int, int);
void arcade_start_caption(ArcadePanelListItem *, int);
void arcade_start_layer_element(unsigned int);
void arcade_init_player_choice_panel(struct ArcadeTextItem *, struct ArcadeTextStyle *);
struct ArcadeLayerElement;
struct ArcadeLayerElementConfig;
void arcade_init_layer_element(struct ArcadeLayerElement *, struct ArcadeLayerElementConfig *);
void arcade_update_caption(struct PanelCaption *);
void arcade_update_layer_element(unsigned int);
void arcade_begin_layer_element_exit(struct ArcadeLayerElement *);

#endif
