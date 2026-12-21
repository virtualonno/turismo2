#ifndef ARCADE_CAR_INFO_H
#define ARCADE_CAR_INFO_H

struct PanelImage { unsigned uv; short width, height; unsigned short page; };
struct ArcadeStrip { unsigned uv, size; unsigned short page; };

struct PanelCaption {
    char data[16];
    short x, y;
    char data20[16];
    short index;
    char tail[6];
};

struct PanelIcon {
    short count, first;
    unsigned char flags;
    unsigned char _unk_0x05[1];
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
    unsigned char _unk_0x116[2];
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
    unsigned char _unk_0x01[1];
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
    unsigned char _unk_0x03[1];
    short width, height, row_spacing;
    unsigned char _unk_0x0a[2];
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

void arcade_init_car_info_display(unsigned int arg1);
void arcade_set_car_info_selection(struct ArcadePanel *panel, int value);
void arcade_switch_car_info_slot(struct ArcadePanel *panel);
void arcade_set_car_info(struct ArcadePanel *const p, int image, void *data, void *codes, short *spec, int count, int entries, void *font);
void arcade_update_car_info_display(struct ArcadePanel *panel);
void arcade_draw_car_info_element(struct ArcadePanel *panel, void *draw, int x, int y, int arg, int active, int kind);
void arcade_build_car_summary_table(void *out, void *src);
void arcade_hide_caption(ArcadePanelListItem *item);
void arcade_draw_player_choice_panel(void *item, unsigned long *ot, void *arg);
void arcade_init_choice_menu(void *prompt, void *config);
void arcade_open_choice_menu(ArcadePrompt *prompt);
void arcade_reset_choice_menu(ArcadePrompt *prompt);
void arcade_close_choice_menu(ArcadePrompt *prompt);
int arcade_update_choice_menu(struct ChoicePanel *p, unsigned int *input);
void arcade_draw_choice_menu(struct ChoicePanel *p, unsigned long *draw, void *font);
void arcade_init_menu_list(void *data);
void arcade_open_menu_list(struct ArcadeList *list);
void arcade_close_menu_list(void *listData);
void *arcade_update_menu_list(void *data, void *input);
unsigned int arcade_draw_menu_list(struct ArcadeList *list, unsigned long *ot, void *arg);

#endif
