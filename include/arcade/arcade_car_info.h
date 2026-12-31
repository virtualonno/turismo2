#ifndef ARCADE_CAR_INFO_H
#define ARCADE_CAR_INFO_H

#include "menu/cursor_image.h"
#include "race_ui/race_key_text.h"

struct PanelImage { unsigned uv; short width, height; unsigned short page; };
typedef struct CursorImage ArcadeStrip;

struct PanelCaption {
    char data[16];
    short x, y;
    char secondary_text[16];
    short index;
    char tail[6];
};

struct PanelIcon {
    short count, first;
    unsigned char flags;
    short spread, x, y;
    unsigned char shade, peak;
    unsigned short scale;
    struct PanelImage *image;
    short frame, tail;
};

struct ArcadeCarGraphItem {
    short word, x, y;
    char data[62];
};

struct ArcadeCarRatingCodes {
    signed char code[3];
};

struct ArcadePanel {
    struct PanelCaption captions[2];
    struct PanelIcon icons[2];
    struct ArcadeCarGraphItem items[2];
    struct ArcadeCarRatingCodes codes[2];
    unsigned char rating_codes_align[2];
    char rows[2][3][52];
    char lists[2][592];
    char labels[2][134];
    char power_text[2][256];
    short hp[2][80];
    short tq[2][80];
    signed char shown[2];
    signed char selected;
};

struct ChoicePanel {
    short x, y;
    struct PanelCaption captions[3];
    char choice;
    unsigned char state;
    unsigned char height, width;
    short frame, timer;
    unsigned short flags;
};

struct ArcadeListItem {
    unsigned char flags;
    short height;
    unsigned int displayObject;
    unsigned int style;
    unsigned int content;
    int action;
};

struct ArcadeList {
    signed char count;
    unsigned char flags;
    signed char page_step;
    short width, height, row_spacing;
    struct ArcadeListItem *items;
    short x, y;
    signed char cursor;
    signed char revealed;
    short step, blink, revealDelay, focus;
};

typedef struct {
    char data[32];
    char *text;
    short index;
    char tail[6];
} ArcadePanelListItem;

typedef struct {
    int head;
    ArcadePanelListItem title;
    ArcadePanelListItem options[2];
    signed char choice;
    unsigned char state;
    unsigned char height;
    unsigned char width;
    short timer;
    short delay;
    unsigned short flags;
} ArcadePrompt;

extern const char g_arcade_initial_car_caption[8];

void arcade_init_car_info_display(struct ArcadePanel *panelAddress);
void arcade_set_car_info_selection(struct ArcadePanel *panel, int value);
void arcade_switch_car_info_slot(struct ArcadePanel *panel);
struct ArcadeCarPerformanceCurve;
struct ArcadeCarRatingCodes;
struct ArcadeCaptionDrawState;
struct ArcadeDrawFont;
struct ArcadeSourceTable;
void arcade_set_car_info(struct ArcadePanel *const p, int image, struct ArcadeCarPerformanceCurve *data, struct ArcadeCarRatingCodes *codes, short *spec, int count, int entries, KeyText *font);
void arcade_update_car_info_display(struct ArcadePanel *panel);
void arcade_draw_car_info_element(struct ArcadePanel *panel, unsigned long *draw, int x, int y, int arg, int active, int kind);
struct ArcadeCarSummaryTable;
struct ArcadeTextItem;
struct ArcadeChoiceMenuConfig;
void arcade_build_car_summary_table(struct ArcadeCarSummaryTable *out, struct ArcadeSourceTable *src);
void arcade_hide_caption(ArcadePanelListItem *item);
void arcade_draw_player_choice_panel(struct ArcadeCaptionDrawState *item, unsigned long *ot, struct ArcadeDrawFont *arg);
void arcade_init_choice_menu(ArcadePrompt *prompt, struct ArcadeChoiceMenuConfig *config);
void arcade_open_choice_menu(ArcadePrompt *prompt);
void arcade_reset_choice_menu(ArcadePrompt *prompt);
void arcade_close_choice_menu(ArcadePrompt *prompt);
int arcade_update_choice_menu(struct ChoicePanel *p, unsigned int *input);
void arcade_draw_choice_menu(struct ChoicePanel *p, unsigned long *draw, KeyText *font);
void arcade_init_menu_list(struct ArcadeList *data);
void arcade_open_menu_list(struct ArcadeList *list);
void arcade_close_menu_list(struct ArcadeList *listData);
void *arcade_update_menu_list(struct ArcadeList *data, unsigned int *input);
unsigned int arcade_draw_menu_list(struct ArcadeList *list, unsigned long *ot, KeyText *arg);

#endif
