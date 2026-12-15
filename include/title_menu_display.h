#ifndef TITLE_MENU_DISPLAY_H
#define TITLE_MENU_DISPLAY_H

#include "title_menu_data.h"

typedef struct {
    unsigned int words[3];
} TitleMenuRecord;

typedef struct {
    unsigned char reserved[8];
    void *data;
    void *state;
    unsigned char reserved2[32];
    short value;
} TitleMenuHeader;

typedef struct {
    TitleMenuHeader *menu;
    void *data;
    void *state;
    TitleMenuRecord *records[3];
    short value;
} TitleMenuSetup;

extern TitleMenuRecord g_title_menu_record_c, g_title_menu_record_a, g_title_menu_record_b;

typedef int (*TitleMenuHandler)(int, int);

typedef struct {
    short mode;
    short index;
    TitleMenuHandler handler;
    unsigned char reserved_before_card_slot[8];
    short card_slot;
    unsigned char reserved_after_card_slot[22];
    void *first;
    void *second;
    int reserved2;
    TitleMenuStyle style;
    TitleMenuItem items[6];
    TitleMenuLayout layout;
} TitleMenuDisplay;

unsigned char *title_load_bind_menu_setup(TitleMenuSetup *);
void title_load_start_menu(int);
int title_load_update_menu(void *input);
unsigned int title_load_draw_menu(unsigned long *, unsigned int, unsigned int);
unsigned int title_load_get_saved_records(void);
unsigned int title_load_get_saved_record_table(void);
void *title_load_get_saved_record_list_a(void);
void *title_load_get_saved_record_list_b(void);
void *title_load_get_saved_record_list_c(void);
unsigned char *title_load_get_completion_flags(void);
unsigned char *title_load_get_saved_car_list(void);


extern unsigned int g_title_menu_display_words[12];

signed char title_load_read_selected_file(signed char *buf);
#endif
