#ifndef OVL1_TITLE_INTERNAL_H
#define OVL1_TITLE_INTERNAL_H

#include "cd/volume_directory.h"
#include "gt2_config.h"
#include "title_storage.h"
#include "title_ui/title_menu_controls.h"
#include "title_ui/title_menu_data.h"
#include "title_ui/title_text.h"
#include "title_ui/title_selection_types.h"
#include "title_ui/title_choice.h"
#include "title_ui/title_select_list.h"
#include "menu/menu_list_api.h"
#include "menu/menu_draw.h"
#include "render/texture_state.h"
#include "title/title_entry.h"
#include "title/title_hooks.h"
#include "title/title_replay_controls.h"
#include "car/car_prep_entry.h"
#include "title/title.h"
#include "menu/global_text.h"
#include "save/replay_entry.h"
#include "render/resident_render_api.h"

struct UiAnimState;

typedef ViewRect TitleRect;

typedef struct {
    unsigned int uv;
    union {
        unsigned int size;
        struct { unsigned short w, h; } parts;
    } extent;
    unsigned short page;
    short sprite_reserved;
} TitleBindingSprite;

struct TitleBindingIcon {
    unsigned int uv;
    short w, h;
    unsigned short page;
    short icon_reserved;
};

struct TitleInput {
    short first;
#if !GT2_PAD_TRACKS_CONNECTION
    short state;
#else
    unsigned char state;
#endif
};

typedef struct {
    int mode;
    unsigned char index;
    unsigned char mode_reserved[3];
    unsigned char code, value;
} TitleBindingMode;

struct TitleFlagRecord {
    char reserved;
    char flag;
    char rest[162];
};

typedef struct {
    unsigned char reserved[20];
    int busy;
} TitleListView;

typedef struct {
    short count;
    unsigned short wrap_flags;
    short page_step;
    short cursor;
    short width, height, spacing, flags, x, y;
    short fade_duration;
    short visible;
    short next_row;
    short row_timer;
    short row_delay;
    unsigned char active;
    unsigned char active_align;
    short step;
    short blink;
    short fade_timer;
    short fade_state;
    int (*callback)(int, void *, int);
    TitleListView *view;
    unsigned char *layout;
} TitleList;

typedef struct {
    TitleList *list;
    unsigned long *ot;
    unsigned int *input;
    short x;
    short y;
    short level;
} TitleListItemCtx;

typedef struct {
    unsigned int time;
    unsigned char body[32];
} TitleBestTimeRecord;

typedef struct {
    unsigned char options[182];
    unsigned char options_align[2];
    unsigned char career[352];
    TitleBestTimeRecord entries[128];
} TitleBestTimeState;

typedef struct {
    unsigned int time;
    unsigned char body[16];
} TitleRankedRecord;

typedef struct {
    int reserved;
    TitleRankedRecord records[5];
    char names[5][12];
} TitleRankedRecordTable;

typedef struct TitleRankedRecordList {
    signed char count;
    TitleRankedRecord records[1];
} TitleRankedRecordList;

typedef struct {
    int code;
    int color;
    CarRecord setup;
    int model;
    int price;
    unsigned short weight_and_drive;
    unsigned short torque;
    unsigned short power;
    unsigned char part_flags[8];
    unsigned short finish_time;
} TitleCar;

typedef struct {
    int count;
    TitleCar cars[1];
} TitleCarList;

typedef struct {
    short count;
    TitleCar cars[100];
    int money;
} TitleGarage;

typedef struct {
    short x, y, w, h;
    unsigned int color;
} TitleCarSwatch;

typedef struct {
    unsigned int low_bits : 21;
    unsigned int mode : 2;
    unsigned int high_bits : 9;
} TitleTextFlagBits;

typedef struct {
    Vec3 *heading;
    short headingSize, headingStyle;
    Vec3 *body;
    short bodySize, bodyStyle;
    unsigned int color;
    short x, y;
} TitleEventPanelStyle;

typedef struct {
    short *menu;
    unsigned long *ot;
    int input;
    short x, y, alpha;
} TitleOptionDrawArgs;

struct TitleChoiceMenu {
    short choice, slot, mode, reserved;
    int range[5], first[2], second[2];
    char entries[3][28];
};

struct TitleChoicePanelState {
    short pos_x, pos_y, width, height;
    unsigned char panel_mode;
    char current;
    char reserved[4];
    char previous;
    char state_reserved;
    char active;
    char changed;
};

struct TitleChoicePanelCtx {
    struct TitleChoicePanelState *state;
    unsigned int *input;
    unsigned long *draw;
    short x, y, color;
};

struct TitleSliderTextContext {
    int font[3];
    unsigned int low : 21, mode : 2, high : 9;
    unsigned long *draw;
    int color;
    int reserved[2];
};

struct TitleGaugeMenu {
    short choice, slot, mode, reserved;
    int range[5], first[2], second[2];
    TitleFourColorToggle gauge[3];
};

struct TitlePadState {
    unsigned int held, pressed, released, repeat;
};

struct TitlePlayerPad {
    unsigned char pad_header[2];
#if !GT2_PAD_TRACKS_CONNECTION
    short state;
    unsigned char rest[96];
#else
    unsigned char state;
    unsigned char rest[97];
#endif
};

struct TitleChoiceContext {
    struct PsxViewLoopDoubleBufferFields view;
    signed char cb_active;
    int (*cb)(unsigned char *, int, int);
    unsigned char *cb_arg;
    ViewOtLayer ot_layer[6];
    struct TitlePlayerPad players[2];
    struct TitlePadState pads[2];
};

struct TitleSlotSettingsEntry {
    unsigned char binding_prefix[32];
    unsigned char slot_code;
    unsigned char slot_reserved;
    unsigned char flag;
    unsigned char binding_code;
    unsigned char rest[82 - 36];
};

struct TitleReplayBlock {
    char data[128];
};

struct TitleReplayLinks {
    short head;
    short next[1];
};

struct TitleMenuControl {
    short reserved;
    short index;
    int (*handler)(int, int);
};

/* Shared OVL1_TITLE globals (non-TITLE_BSS) */
extern TitleSpriteDef g_title_menu_wide_sprite;
extern TitleMenuHandler g_title_menu_handlers[12];

struct TitleFontSlot;
extern struct TitleFontSlot g_title_font_0;
extern struct TitleFontSlot g_title_font_3;
extern unsigned char g_title_car_purchase_messages[];
extern struct TitleFlagRecord g_title_first_unlock_records[];
extern struct TitleFlagRecord g_title_second_unlock_records[];
extern char g_title_car_list_footer_strings[];
extern unsigned int g_title_menu_default_line_text[1];
extern char *g_title_menu_gauge_labels[2];
extern int g_title_load_file_indices[7];
extern struct TitleBytes g_title_default_bindings_kind0;
extern struct TitleBytes g_title_default_bindings_kind1;
extern struct TitleBytes g_title_default_bindings_kind2;
extern char g_title_binding_exit_label[];
extern char g_title_binding_defaults_label[];
extern char g_title_binding_header_text[];
extern char g_title_range_label[];
extern char g_title_first_pair_label[];
extern char g_title_second_pair_label[];
extern char g_title_choice_heading[];
extern short g_title_binding_button_sprite_indices[16];
extern char g_title_selection_text[];
extern char g_title_pair_row_labels[];
extern char g_title_range_row_labels[];
extern char g_title_select_list_a_labels[];
extern char g_title_select_list_b_labels[];
extern unsigned int g_title_menu_fade_base_color;
extern unsigned int g_title_choice_menu_text_color;
extern struct TitleSelectEntry g_title_select_list_b_entry_0;
extern struct TitleSelectEntry g_title_select_list_b_entry_1;
extern char g_title_apply_choice_text[];
extern char g_title_range_choice_texts[];
extern char g_title_first_pair_choice_texts[];
extern char g_title_second_pair_choice_texts[];
extern unsigned char g_title_range_first_limit_prompt[];
extern unsigned char g_title_second_range_limit_prompt[];
extern const char g_title_global_text_data[];
extern struct TitlePageData g_title_hook_menu_page_data;
extern struct TitlePageData g_title_transition_mode1_page_data;
extern struct TitlePageData g_title_transition_mode2_page_data;
extern struct TitlePageData g_title_third_hook_page_data;
extern struct TitlePageData g_title_transition_mode1_next_page_data;
#if !GT2_HAS_LOCALIZED_TITLE_FILES
extern char g_title_menu_row_sprites[][12];
#endif

/* Shared OVL1_TITLE & Resident helpers */
void set_mode_flag__8BaseMenu(unsigned int flag);
void base_menu_stop_cd_stream(int param);
void DrawColoredBox(unsigned long *ot, int color, ViewRect *rect);
void menu_draw_fading_horizontal_arrow(unsigned char *unused, unsigned long *ot, int x, int y, int w, int h, int t);
void menu_draw_fading_vertical_arrow(unsigned char *unused, unsigned long *ot, int x, int y, int w, int h, int t);
void menu_draw_gradient_box(unsigned long *ot, short *box, int level);
int getMenuListFadeLevel(struct UiAnimState *list);
struct RankTable;
struct SlotSet;
struct Ranking;
struct Record;
void insert_named_rank_entry(struct RankTable *table, struct SlotSet *set, char *name);
int insert_ranked_record_if_better(struct Ranking *dst, struct Record *rec, int mode);
struct RankingList;
struct RankingTable;
unsigned int append_ranking_table(struct RankingList *listAddress, struct RankingTable *tableAddress);
unsigned int get_car_variant_value_by_code(unsigned int car_code, unsigned int variant_code);
unsigned int get_car_variant_trailing_data(unsigned int car_code);
unsigned int card_get_saved_best_records(unsigned int unused, unsigned int base);
void card_init_game_save_header(unsigned char *buffer);
struct TransitionSetup;
unsigned char *card_menu_bind_transition_state(struct TransitionSetup *setup);
int card_menu_update(unsigned int *input);
void startScreenTransitionMode1(void);
void startScreenTransitionMode2(void);
void startScreenTransitionMode4WithBuffer(unsigned char *buffer);
void unpack_race_replay(unsigned int src, int player);

void title_draw_control_bindings(unsigned long *ot, int x0, int y, int alpha, int cursor0, int cursor1, int arrow);
void title_init_timer_task(int param);
void title_choice5_root_draw(void);
void title_noop_stub_c(void);
void title_task_sound_transition_enter(int param);
void title_menu_noop_callback(void);
int title_choice5_root_update(int active);
int title_task_sound_transition_update(void);
void title_init_row_menu(int param);
int title_update_row_menu(int active);
void title_draw_row_menu(struct TitleEntry *entry);
void title_menu_init_setup(void);
void title_setup_car_purchase_list(void);
void title_setup_record_merge_menu(void);
void title_setup_record_unlock_menu(void);
int title_update_car_purchase_entry_menu(int active);
int title_update_garage_list_menu(int active);
int title_update_record_merge_menu(int active);
int title_update_record_unlock_menu(int active);
unsigned int title_draw_car_purchase_entry_menu(unsigned int entry, unsigned int draw_mode, unsigned int flags);
unsigned int title_draw_record_merge_menu(unsigned int entry, unsigned int draw_mode, unsigned int flags);
unsigned int title_draw_record_unlock_menu(unsigned int entry, unsigned int draw_mode, unsigned int flags);
void title_draw_garage_list_menu(char **entry);
int title_options_update(int active);
void title_options_draw(struct TitleEntry *entry);
void title_option_selection_enter(void);
int title_option_selection_update(void);
void title_option_selection_draw(void);
void title_init_hook_menu_entry(int param);
int title_update_hook_menu_entry(void);
void title_init_transition_mode1_next_page(unsigned int stream_flag);
int title_update_transition_mode1_next_page(void);
void title_init_hook_menu(int param);
int title_update_hook_menu(int active);
void title_choice3_root_enter(int param);
int title_choice3_root_update(int active);
void title_choice3_root_draw(void);
int title_load_error_prompt(int phase, unsigned int *ot);
int title_load_select_card_slot(int phase);
int title_load_read_block(int phase, int ot);
int title_load_confirm_save_read(int phase);
int title_load_read_save(int phase, int ot);

#endif
