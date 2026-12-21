#ifndef OVL1_TITLE_INTERNAL_H
#define OVL1_TITLE_INTERNAL_H

#include "gt2_config.h"
#include "title_storage.h"
#include "title_menu_controls.h"
#include "title_menu_data.h"
#include "title_text.h"
#include "title_selection_types.h"
#include "title_choice.h"
#include "title_select_list.h"
#include "menu_list_api.h"
#include "menu_draw.h"
#include "texture_state.h"
#include "title_entry.h"
#include "title_hooks.h"
#include "title.h"

typedef struct {
    short x, y, w, h;
} TitleRect;

typedef struct {
    unsigned int uv;
    union {
        unsigned int size;
        struct { unsigned short w, h; } parts;
    } extent;
    unsigned short page;
    unsigned char _unk_0x0a[2];
} TitleBindingSprite;

struct TitleBindingIcon {
    unsigned int uv;
    short w, h;
    unsigned short page;
    unsigned char _unk_0x0a[2];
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
    unsigned char _unk_0x05[3];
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
    unsigned char _unk_0x18[12];
    short fade_timer;
    short fade_state;
    int (*callback)(int, void *, int);
    TitleListView *view;
    void *layout;
} TitleList;

typedef struct {
    TitleList *list;
    void *ot;
    void *input;
    short x;
    short y;
    short level;
} TitleListItemCtx;

typedef struct {
    unsigned int time;
    unsigned char body[32];
} TitleBestTimeRecord;

typedef struct {
    unsigned char _unk_0x00[180];
    unsigned char _unk_0xb4[180];
    unsigned char _unk_0x168[176];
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

typedef struct {
    signed char count;
    TitleRankedRecord records[1];
} TitleRankedRecordList;

typedef struct {
    int code;
    int color;
    unsigned char _unk_0x08[132];
    int model;
    int price;
    unsigned char _unk_0x94[16];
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
    void *heading;
    short headingSize, headingStyle;
    void *body;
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
    unsigned char _unk_0x00[9];
    char current;
    char reserved[4];
    char previous;
    unsigned char _unk_0x0f[1];
    char active;
    char changed;
};

struct TitleChoicePanelCtx {
    struct TitleChoicePanelState *state;
    void *input;
    void *draw;
    short x, y, color;
};

struct TitleSliderTextContext {
    int font[3];
    unsigned int low : 21, mode : 2, high : 9;
    void *draw;
    int color;
    int reserved[2];
};

struct TitleGaugeEntry {
    unsigned char _unk_0x00[4];
    unsigned short value;
    unsigned char _unk_0x06[18];
    unsigned short inverse;
    unsigned short tail;
};

struct TitleGaugeBlock {
    int words[6];
    short inverse, tail;
};

struct TitleGaugeMenu {
    short choice, slot, mode, reserved;
    int range[5], first[2], second[2];
    struct TitleGaugeBlock gauge[3];
};

struct TitlePadState {
    unsigned int held, pressed, released, repeat;
};

struct TitlePlayerPad {
    unsigned char _unk_0x00[2];
#if !GT2_PAD_TRACKS_CONNECTION
    short state;
    unsigned char rest[96];
#else
    unsigned char state;
    unsigned char rest[97];
#endif
};

struct TitleChoiceContext {
    unsigned char _unk_0x00[220];
    struct TitlePlayerPad players[2];
    struct TitlePadState pads[2];
};

struct TitleSlotSettingsEntry {
    unsigned char _unk_0x00[32];
    unsigned char slot_code;
    unsigned char _unk_0x21[1];
    unsigned char flag;
    unsigned char binding_code;
    unsigned char rest[82 - 36];
};

struct TitleReplayBlock {
    char data[128];
};

struct TitleReplayEntry {
    char rowMode[80];
    short first, count;
    char rest[8];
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

struct TitleGlobalText;

/* Shared OVL1_TITLE globals (non-TITLE_BSS) */
extern TitleSpriteDef g_title_menu_wide_sprite;
extern TitleMenuHandler g_title_menu_handlers[12];

extern Vec3 g_title_font_0;
extern char g_title_font_3[];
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
extern struct TitleGlobalText g_global_text_table;
extern const char g_title_global_text_data[];
extern struct TitlePageData g_title_hook_menu_page_data;
extern struct TitlePageData g_title_transition_mode1_page_data;
extern struct TitlePageData g_title_transition_mode2_page_data;
extern struct TitlePageData g_title_third_hook_page_data;
extern struct TitlePageData g_title_transition_mode1_next_page_data;

/* Shared OVL1_TITLE & Resident helpers */
void set_mode_flag__8BaseMenu(void *menu);
void base_menu_stop_cd_stream(int param);
void DrawColoredBox(void *ot, int color, TitleRect *rect);
void menu_draw_fading_horizontal_arrow(void *unused, void *ot, int x, int y, int w, int h, int t);
void menu_draw_fading_vertical_arrow(void *unused, void *ot, int x, int y, int w, int h, int t);
void menu_draw_gradient_box(void *ot, TitleCarSwatch *swatch, int level);
int getMenuListFadeLevel(void *list);
int insert_named_rank_entry(void *table, void *rec, char *name);
int insert_ranked_record_if_better(void *dst, void *rec, int mode);
void append_ranking_table(TitleGarage *garage, TitleCar *car);
int get_car_variant_value_by_code(int model, int color);
char *get_car_variant_trailing_data(int model);
unsigned char *card_get_saved_best_records(void *a, void *b);
void card_init_game_save_header(unsigned char *buffer);
void volume_read_file_alt(int file_id, signed char *buf);
void *card_menu_bind_transition_state(struct TitleSetup *setup);
int card_menu_update(void *input, ...);
void startScreenTransitionMode1(void);
void startScreenTransitionMode2(void);
void startScreenTransitionMode4WithBuffer(void *buffer);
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
