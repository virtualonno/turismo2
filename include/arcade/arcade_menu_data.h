#ifndef ARCADE_MENU_DATA_H
#define ARCADE_MENU_DATA_H

typedef struct {
    short fields[8];
    void *font;
    int color;
    int highlight;
} ArcadePanelStyle;

typedef struct {
    unsigned char flags, mode;
    short offset;
    struct PanelIcon *icon;
    short *style;
    struct PanelImage *image;
    int value;
} ArcadeMenuItem;

typedef struct {
    char count, columns, rows, flags;
    short width, height, x, scroll;
    ArcadeMenuItem *items;
    short center, y;
    char selection;
    char state[11];
} ArcadeMenuLayout;

typedef struct {
    short x, y, width, height;
    void *callback, *arg;
} ArcadeDialog;

typedef struct {
    char *label, *first, *second;
    short index, row;
    int count;
    void *font;
} ArcadeOption;

typedef struct {
    short selection, size, count, flags, width, height;
    unsigned char columns, rows, step, spacing;
    short x, y, ticks, speed;
    int state[7];
} ArcadeChoice;

typedef struct {
    short width, height;
    int flags, color, highlight;
    short ticks, mode;
} ArcadeLabelStyle;

typedef struct {
    short width, height, ticks, flags;
    int color, highlight, shade, state;
} ArcadeRecordStyle;

extern ArcadeMenuLayout g_arcade_main_menu_list;
extern int *g_arcade_main_menu_stack_entries[];
extern unsigned char g_arcade_race_menu_option_values[];
extern ArcadeMenuLayout g_arcade_race_menu_list;
extern ArcadeMenuLayout g_arcade_pair_menu_list;
extern ArcadeMenuLayout g_arcade_level_menu_list;
extern ArcadeMenuItem g_arcade_menu_items_9[];
extern ArcadeMenuItem g_arcade_menu_items_10[];
extern ArcadeMenuItem g_arcade_menu_items_11[];
extern ArcadeMenuLayout g_arcade_class_menu_list;
extern int g_arcade_class_caption_labels[];
extern const char *g_arcade_menu_const_strings[];
extern char *g_arcade_menu_strings_1[];
extern ArcadeMenuItem g_arcade_menu_items_12[];
extern ArcadeMenuLayout g_arcade_dirt_menu_list;
extern ArcadeDialog g_arcade_menu_dialog;
extern short g_arcade_car_selection_rect_transition[];
extern short g_arcade_car_selection_rect_transition_progress;
extern ArcadeOption g_arcade_primary_choice_config;
extern ArcadeOption g_arcade_secondary_choice_config;
extern unsigned char g_arcade_primary_choice_option_values[];
extern ArcadeChoice g_arcade_menu_choice;
extern char *g_arcade_menu_strings_2[];
extern short g_arcade_two_player_car_selection_transition[];
extern short g_arcade_two_player_car_selection_transition_progress;
extern ArcadeLabelStyle g_arcade_menu_label_style_1;
extern ArcadeLabelStyle g_arcade_menu_label_style_2;
extern ArcadePanelStyle g_arcade_menu_panel_style_1;
extern ArcadeMenuItem g_arcade_menu_items_1[];
extern ArcadeMenuItem g_arcade_menu_items_2[];
extern ArcadeMenuItem g_arcade_menu_items_3[];
extern ArcadeMenuItem g_arcade_menu_items_4[];
extern ArcadeMenuItem g_arcade_menu_items_5[];
extern ArcadeMenuItem g_arcade_menu_items_6[];
extern ArcadeMenuItem g_arcade_menu_items_7[];
extern ArcadeMenuItem g_arcade_menu_items_8[];
extern ArcadeMenuLayout g_arcade_menu_layouts[];
extern ArcadePanelStyle g_arcade_menu_panel_style_2;
extern ArcadeDialog g_arcade_menu_dialog_1;
extern ArcadeDialog g_arcade_menu_dialog_2;
extern short g_arcade_player_one_car_selection_layout[];
extern short g_arcade_player_two_car_selection_layout[];
extern ArcadeOption g_arcade_alt_primary_choice_config;
extern ArcadeOption *g_arcade_primary_choice_configs[];
extern ArcadeOption g_arcade_alt_secondary_choice_config;
extern ArcadeOption *g_arcade_secondary_choice_configs[];
extern ArcadeChoice g_arcade_menu_choices[];
extern ArcadeDialog g_arcade_menu_dialog_3;
extern ArcadeRecordStyle g_arcade_record_style_1;
extern short g_arcade_record_style_1_extra;
extern ArcadeRecordStyle g_arcade_record_style_2;
extern short g_arcade_record_style_2_extra;
extern ArcadeRecordStyle g_arcade_record_style_3;
extern short g_arcade_record_style_3_extra;
extern ArcadeLabelStyle g_arcade_label_style_1;
extern ArcadeLabelStyle g_arcade_label_style_2;

#endif
