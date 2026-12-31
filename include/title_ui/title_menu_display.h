#ifndef TITLE_MENU_DISPLAY_H
#define TITLE_MENU_DISPLAY_H

#include "title_ui/title_menu_data.h"

struct TextureState;
struct TitleRankedRecordList;

typedef struct {
    short mode;
    short index;
    TitleMenuHandler handler;
    struct TextureState *data;
    unsigned char *state;
    short card_slot;
    unsigned char timer_reserved[2];
    unsigned int buttons_pressed;
    unsigned int buttons_held;
    unsigned int buttons_repeat;
    unsigned char key_chord_active;
    unsigned char key_chord_align[3];
    char *error_text;
    char *first;
    char *second;
    short value;
} TitleMenuHeader;

typedef struct {
    TitleMenuHeader *menu;
    struct TextureState *data;
    unsigned char *state;
    TitleMenuRecord *records[3];
    short value;
} TitleMenuSetup;

extern TitleMenuRecord g_title_menu_record_c, g_title_menu_record_a, g_title_menu_record_b;

typedef struct {
    short mode;
    short index;
    TitleMenuHandler handler;
    struct TextureState *data;
    unsigned char *state;
    short card_slot;
    unsigned char timer_reserved[2];
    unsigned int buttons_pressed;
    unsigned int buttons_held;
    unsigned int buttons_repeat;
    unsigned char key_chord_active;
    unsigned char key_chord_align[3];
    char *error_text;
    char *first;
    char *second;
    short font_id;
    short delay_timer;
    TitleMenuStyle style;
    TitleMenuItem items[6];
    TitleMenuLayout layout;
} TitleMenuDisplay;

unsigned char *title_load_bind_menu_setup(TitleMenuSetup *);
void title_load_start_menu(int);
int title_load_update_menu(unsigned int *input);
unsigned int title_load_draw_menu(unsigned long *, unsigned int, unsigned int);
unsigned int title_load_get_saved_records(void);
unsigned int title_load_get_saved_record_table(void);
struct TitleRankedRecordList *title_load_get_saved_record_list_a(void);
struct TitleRankedRecordList *title_load_get_saved_record_list_b(void);
struct TitleRankedRecordList *title_load_get_saved_record_list_c(void);
unsigned char *title_load_get_completion_flags(void);
unsigned char *title_load_get_saved_car_list(void);


extern unsigned int g_title_menu_display_words[12];

int title_load_read_selected_file(signed char *buf);
#endif
