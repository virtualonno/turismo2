#ifndef ARCADE_CAR_INFO_H
#define ARCADE_CAR_INFO_H

struct PanelImage { unsigned uv; short width, height; unsigned short page; };
struct ArcadeStrip { unsigned uv, size; unsigned short page; };

struct ArcadeList;
struct ArcadePanel;
struct ChoicePanel;
struct PanelList;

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
    unsigned char field_89;
    unsigned char field_8a;
    unsigned char field_8b;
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
void arcade_close_choice_menu(ArcadePrompt *prompt);
int arcade_update_choice_menu(struct ChoicePanel *p, unsigned int *input);
void arcade_draw_choice_menu(struct ChoicePanel *p, unsigned long *draw, void *font);
void arcade_init_menu_list(void *data);
void arcade_open_menu_list(struct PanelList *list);
void arcade_close_menu_list(void *listData);
void *arcade_update_menu_list(void *data, void *input);
unsigned int arcade_draw_menu_list(struct ArcadeList *list, unsigned long *ot, void *arg);

#endif
