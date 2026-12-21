#ifndef TITLE_MENU_CONTROLS_H
#define TITLE_MENU_CONTROLS_H

#include "title_fade.h"
#include "title_replay_controls.h"
#include "title_page_data.h"
#include "title_setup.h"
#include "vector_copy.h"

struct TitleRowStyle;
typedef struct { unsigned int xy, uv_clut, wh; } TitleSpritePrim;

extern char g_title_transition_gauge_label[];
extern const char g_titleTextResource[];
extern unsigned char g_arcade_record_gauge_label_0[];
extern const char g_title_locale_label_japanese[], g_title_locale_label_america[], g_title_locale_label_english[], g_title_locale_label_france[], g_title_locale_label_german[], g_title_locale_label_italic[], g_title_locale_label_spain[];
extern char g_arcadeRecordLoadingPromptText[], g_arcadeRecordLoadedRecordsPromptText[], g_arcadeRecordInvalidBlockErrorText[], g_arcadeRecordCardReadErrorText[];
extern struct TitlePageData g_title_load_and_language_pages[2];
extern Vec3 g_title_font_1, g_title_font_2;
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

void slot_menu_init(void *menu, void *config, int selected);
void slot_menu_open(void *menu);
void slot_menu_begin_close(void *menu);
int slot_menu_update(void *menu, unsigned int *input);
void slot_menu_draw(void *menu, unsigned long *ot, void *text);
void resetMenuSlider(struct TitleFade *slider);
int updateMenuSlider(struct TitleFade *slider, unsigned int *input);
void menu_advance_rect_transition(void *rect);
void menu_advance_gauge_transition(void *gauge);
unsigned int *menu_alloc_textured_sprite(unsigned int *ot, unsigned int color);
unsigned long *gpu_alloc_draw_mode(unsigned long *ot, int mode);

void play_menu_sfx(int);
void initKeyText(void *, int);
void applyFontStyle(void *, void *);
unsigned int menu_interpolate_color(void *, void *, int, int);
void drawSpacedTextCentered(void *font, char *s, int x, int y, int spacing);
int menu_get_gauge_transition_level(void *gauge);
void menu_draw_transition_gauge(void *, unsigned long *, int, int);
void menu_draw_centered_transition_rect(void *, void *);
void drawSemiTransparentGradientRect(unsigned long *, void *);
void drawMenuSlider(void *, void *, void *);
void load_overlay_with_callback(const char *, void *);
TitleSpritePrim *ot_alloc_sprite(void *, unsigned int);
void battle_progress_init(void *);
void battle_progress_update(void *, int);
void push_page__8BaseMenuP12BaseMenuPage(void *, void *);
void level_meter_draw(void *, unsigned int);
void gpu_upload_tim_block_to_rect(u_long *p, RECT *r);
void gpu_dma_sync(void);
void menu_clamp_selection(short *, int, int);
int drawTextWithFixedWidthDigits(void *, char *, int, int, int, int, int);
void drawSpacedTextRightAligned(void *, char *, int, int, int);
void drawTextWithFixedWidthDigitsRightAligned(void *, char *, int, int, int, int, int);
int crt_sprintf_gtos_alias(char *, const char *, ...);

#endif
