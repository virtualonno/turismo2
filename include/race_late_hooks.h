#ifndef RACE_LATE_HOOKS_H
#define RACE_LATE_HOOKS_H

typedef struct SettingChoice {
    char *label, *help;
    int value;
} SettingChoice;

typedef struct SettingItem {
    char *label, *help;
    SettingChoice *choices;
    unsigned int flags;
} SettingItem;

typedef struct SettingsPage {
    char *title, *help;
    unsigned int color;
    int index;
    SettingItem items[8];
} SettingsPage;

typedef struct SetupLabel {
    char *label, *help;
    void *value;
    unsigned int flags;
} SetupLabel;

typedef struct SetupItem {
    SetupLabel *label;
    int id;
} SetupItem;

typedef struct SetupPage {
    char *title, *help;
    unsigned int color;
    int index;
    SetupItem items[16];
} SetupPage;

typedef struct RacePage {
    void (*start)();
    int (*update)();
    void (*draw)();
    unsigned int color;
    char *title;
    int state[4];
} RacePage;

typedef struct RaceTextBox {
    unsigned int layout[4];
    void *font;
    unsigned int color, highlight;
} RaceTextBox;

typedef struct RaceMenuLink {
    char *text;
    int action;
} RaceMenuLink;

typedef struct RacePageLabel {
    unsigned int layout, flags;
    char *label;
    unsigned int color;
    const char *suffix;
    unsigned int background;
    int index;
    unsigned int size;
} RacePageLabel;

struct RaceWidget {
    unsigned int layout[4];
    void *font;
    unsigned int colors[3];
    unsigned int state[7];
};

struct RaceNotice {
    unsigned int center;
    char *label[3];
    unsigned int color[4];
    unsigned int size, spacing;
    void *font;
    int count;
};

struct RacePrompt {
    unsigned int center;
    char *label;
    unsigned int color[3];
    unsigned int size;
    void *font;
};

struct RaceResultsPanel { int data[6]; short index, reserved; };

extern short g_race_prize_bar_layout[14];
typedef struct {
    void *font;
    unsigned int flags;
    short width, height, count, x, y, reserved;
} RaceNameInput;

typedef struct {
    unsigned int color, flags;
    short width, height, x, y;
    void *font;
} RaceNumberStyle;

struct RaceIcon {
    unsigned int uv, size;
    unsigned short page;
};

extern struct RaceNotice g_race_notice, g_race_results_notice;
extern struct RacePrompt g_race_results_prompt;
extern RaceNameInput g_race_results_name_input;
extern RacePageLabel g_race_results_title_label, g_race_results_shared_panel_label, g_race_results_second_panel_label, g_race_results_third_panel_label;
extern RaceTextBox g_race_results_text_box;
extern struct RaceResultsPanel g_race_results_main_panel, g_race_results_shared_panel, g_race_results_second_panel, g_race_results_third_panel;
extern RaceNumberStyle g_race_results_medium_number_style, g_race_results_panel_number_style, g_race_results_body_number_style;
extern unsigned int g_race_detailed_results_page_state[13];
extern RacePage g_race_shared_record_page, g_race_results_menu_page, g_race_detailed_results_page, g_race_results_name_entry_page, g_race_compact_results_page;
extern struct RaceIcon g_race_settings_banner_icon, g_race_setup_banner_icon, g_race_setting_choice_icons[];
extern int g_race_setup_color_black;
extern int g_race_setup_color_brown;
extern int g_race_setup_color_light_gray;
extern int g_race_setup_color_deep_blue;
extern int g_race_setup_color_pale_blue;
extern struct SetupPage *g_race_active_setup_pages[5];

unsigned int race_init_message_buffer(unsigned int arg1);
unsigned int race_init_secondary_message_buffer(unsigned int arg1);
unsigned int race_init_message_buffer_with_next_page(unsigned int arg1, unsigned int arg2);
unsigned int race_bind_settings_menu_workspace(unsigned int arg1);

#endif
