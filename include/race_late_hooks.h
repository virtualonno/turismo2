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

typedef struct RaceTransitionGauge {
    short width;
    short height;
    short duration;
    unsigned short flags;
    unsigned int left_color;
    unsigned int right_color;
    unsigned int start_color;
    unsigned int end_color;
    short frame;
} RaceTransitionGauge;

typedef struct RaceCenteredLabelPanel {
    RaceTransitionGauge gauge;
    char label[40];
} RaceCenteredLabelPanel;

typedef struct RaceValuePanel {
    RaceTransitionGauge gauge;
    char label[40];
    int value;
    unsigned int tint;
    short frame;
    unsigned short flags;
} RaceValuePanel;

typedef struct RaceMenuListState {
    short count;
    unsigned short wrap_flags;
    short page_step;
    short cursor;
    unsigned char _unk_0x08[10];
    short base_y;
    short fade_frames;
    unsigned short flags;
    short next_row;
    short row_timer;
    short row_delay;
    unsigned char active;
    unsigned char _unk_0x1f[1];
    short step;
    short blink;
    short fade;
    short focus;
    int (*callback)(int, void *, int);
    void *arg;
} RaceMenuListState;

typedef struct RaceMenuListEvent {
    RaceMenuListState *state;
    unsigned long *ot;
    void *input;
    short x;
    short y;
    short bright;
    short row;
    signed char enabled;
} RaceMenuListEvent;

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

struct RaceLateHookContext;
struct TailPage;

extern int g_race_font_medium;
extern const char g_license_empty_prefix[];

unsigned int race_init_message_buffer(unsigned int message_buffer);
unsigned int race_init_secondary_message_buffer(unsigned int message_buffer);
unsigned int race_init_message_buffer_with_next_page(unsigned int next_page, unsigned int message_buffer);
unsigned int race_bind_settings_menu_workspace(unsigned int workspace);
unsigned int race_shared_record_page_init(void);
int race_shared_record_page_update(int active);
unsigned int race_shared_record_page_draw(struct RaceLateHookContext *ctx);
void race_results_menu_init(int mode);
int race_results_menu_update(void);
void race_results_menu_draw(void);
void race_detailed_results_init(void);
int race_detailed_results_update(int active);
void race_detailed_results_draw(struct TailPage *page);
void race_results_name_entry_init(void);
int race_results_name_entry_update(void);
unsigned int race_results_name_entry_draw(struct RaceLateHookContext *draw_context, unsigned int unused, unsigned int transition_detail_arg3, unsigned int transition_detail_arg4);
void race_compact_results_init(void);
int race_compact_results_update(int active);
void race_compact_results_draw(struct TailPage *page);

#endif
