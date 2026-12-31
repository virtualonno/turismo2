#ifndef TITLE_MENU_CONTROLS_H
#define TITLE_MENU_CONTROLS_H


#include "title_ui/title_fade.h"
#include "title/title_replay_controls.h"
#include "title_ui/title_page_data.h"
#include "title/title_setup.h"
#include "render/vector_copy.h"
#include "render/sprite_payload.h"
#include "render/tim_upload.h"
#include "menu/level_meter.h"
#include "menu/menu_slider_reset_state.h"
#include "render/resident_render_api.h"
#include "gtmenu/battle_progress.h"

struct BaseMenu;
struct TitleRowStyle;
struct MenuSlotSet;
struct SlotSet;
struct SlotMenu;
struct SlotMenuSource;
typedef SpritePayload TitleSpritePrim;

extern char g_title_transition_gauge_label[];
extern const char g_titleTextResource[];
extern unsigned char g_arcade_record_gauge_label_0[];
extern const char g_title_locale_label_japanese[], g_title_locale_label_america[], g_title_locale_label_english[], g_title_locale_label_france[], g_title_locale_label_german[], g_title_locale_label_italic[], g_title_locale_label_spain[];
extern char g_arcadeRecordLoadingPromptText[], g_arcadeRecordLoadedRecordsPromptText[], g_arcadeRecordInvalidBlockErrorText[], g_arcadeRecordCardReadErrorText[];
extern struct TitlePageData g_title_load_and_language_pages[2];
struct TitleFontSlot;
extern struct TitleFontSlot g_title_font_1, g_title_font_2;
extern char g_title_save_loading_text[];
extern char g_title_save_loaded_text[];
extern char g_title_record_state_8_message[];
extern char g_title_record_state_6_message[];
extern int g_title_language_list[13];
extern char *g_title_language_labels[7];
extern int g_title_confirmed_list_selection;
extern int g_title_language_menu_list[13];
extern short g_title_language_fade_timer[2];
extern short g_title_menu_action_by_row[8];
extern short g_title_menu_sprite_index_by_row[8];
extern struct TitleRowStyle g_title_menu_row_style;
extern char (*g_title_menu_row_sprites_by_mode[7])[12];
extern unsigned char g_overlay_transition_state[];
extern char g_title_option_default_and_value_format[];
extern char g_title_option_slider_labels_and_format[];

void slot_menu_init(struct SlotMenu *menu, struct SlotMenuSource *src, int selected);
void slot_menu_open(struct SlotMenu *menu);
void slot_menu_begin_close(struct SlotSet *menu);
int slot_menu_update(struct MenuSlotSet *menu, unsigned int *input);
void slot_menu_draw(struct SlotMenu *menu, unsigned long *ot, KeyText *text);
void resetMenuSlider(MenuSliderResetState *slider);
int updateMenuSlider(short *slider, unsigned int *input);
void menu_advance_rect_transition(short *p);
void menu_advance_gauge_transition(short *p);
unsigned int *menu_alloc_textured_sprite(unsigned int *ot, unsigned int color);
unsigned long *gpu_alloc_draw_mode(unsigned long *ot, int mode);

void play_menu_sfx(int);
void initKeyText(KeyText *, int);
void applyFontStyle(Vec3 *, Vec3 *);
unsigned int menu_interpolate_color(const unsigned char *start, const unsigned char *end, int step, int total);
void drawSpacedTextCentered(KeyText *font, const char *s, int x, int y, int spacing);
int menu_get_gauge_transition_level(short *gauge);
void menu_draw_transition_gauge(short *, unsigned long *, int, int);
void menu_draw_centered_transition_rect(short *p, unsigned long *ot);
void drawSemiTransparentGradientRect(unsigned long *, struct GradientRect *);
void drawSemiTransparentGrayscaleGradientRect(unsigned long *, struct GradientRect *);
void drawMenuSlider(short *sliderState, unsigned long *ot, KeyText *textContext);
void load_overlay_with_callback(const char *src, char *dest);
unsigned long *ot_alloc_sprite(unsigned long *, unsigned long);
void push_page__8BaseMenuP12BaseMenuPage(struct BaseMenu *, struct TitlePageData *);


void gpu_dma_sync(void);
void menu_clamp_selection(short *, int, int);
int drawTextWithFixedWidthDigits(KeyText *, char *, int, int, int, int, int);
int drawSpacedTextRightAligned(KeyText *text, char *str, int x, int y, int spacing);
void drawTextWithFixedWidthDigitsRightAligned(KeyText *, char *, int, int, int, int, int);
int crt_sprintf_gtos_alias(char *, const char *, ...);

#endif
