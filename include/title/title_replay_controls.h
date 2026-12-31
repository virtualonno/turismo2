#ifndef TITLE_REPLAY_CONTROLS_H
#define TITLE_REPLAY_CONTROLS_H

#include "title/title_vec.h"
#include "menu/screen_transition.h"
#include "race_ui/race_key_text.h"
#include "menu/event_panel.h"
#include "menu/level_meter.h"

struct InputStream;
struct ReplayDirectory;
struct ReplayEntry;
struct ResidentSlots;
struct TextureState;
struct TitleFade;
struct TitleLabelStyle;
struct TitleTextDraw;
struct BarRange;

typedef struct TitleDrawArgs {
    short *menu;
    char *draw;
    int input;
    short x, y, width;
} TitleDrawArgs;

typedef ScreenReplayDirEntry TitleSaveEntry;

typedef ScreenProgressMeter TitleProgressMeter;

typedef struct TitleSlotItem {
    short kind;
    short ok;
    short status;
} TitleSlotItem;

typedef struct TitleFourColorToggle {
    short width, height;
    unsigned short cur;
    short reserved;
    unsigned int colors[4];
    short mask;
    short tail;
} TitleFourColorToggle;

typedef struct TitleTwoColorToggle {
    unsigned int colors[2];
    short x, y, w, h;
    unsigned short cur;
    short mask;
} TitleTwoColorToggle;

typedef struct TitleCardSlotHeader {
    unsigned char card_header[512];
    signed char count;
    short sector_capacity;
} TitleCardSlotHeader;

typedef struct TitleCardSlot {
    unsigned char card_header[512];
    signed char count;
    short sector_capacity;
    short sector_table[961];
    TitleSaveEntry entries[32];
} TitleCardSlot;

typedef int (*TitleReplayHandler)(int phase, int ot);

typedef struct TitleState {
    short handler_index;
    TitleReplayHandler handler;
    struct TextureState *texture;
    short *status;
    short countdown;
    unsigned int pressed, held, repeat;
    char *error_text;
    char *message_line1;
    char *message_line2;
    short key_text_init_value;
    short timer;
    TitleFourColorToggle toggle_a;
    TitleTwoColorToggle toggle_b;
    unsigned char transfer_prompt_menu[148];
    short transfer_prompt_selection;
    short transfer_prompt_list;
    unsigned char empty_directory_menu[148];
    short empty_directory_selection;
    short empty_directory_list;
    unsigned char card_check_menu[148];
    short card_check_selection;
    short card_check_list;
    unsigned char save_entry_menu[148];
    short save_entry_selection;
    short replay_selection_list;
    unsigned char completion_prompt_menu[148];
    short completion_prompt_selection;
    short save_entry_list_selection;
    short replay_entry_selection;
    TitleProgressMeter meter;
    int card_present;
    TitleSlotItem slot_items[40];
    short slot_items_reserved;
    short selected_slot;
    unsigned char card_slot_a[0x68c - 0x48c];
    char destination_save_count;
    short destination_sector_capacity;
    char destination_sector_usage[0x1a18 - 0x690];
    short save_capacity_bar[2];
    TitleCardSlot card_slot_b;
    unsigned char card_slot_b_tail[0x2fa8 - 0x2f24];
    char save_selection_flags[33];
    unsigned char selection_flags_reserved[0x2fd0 - 0x2fc9];
    unsigned char copy_buf[0x20000];
    short copy_index;
    short copy_count;
    int copy_total;
    short copy_src[36];
    int copy_offsets[36];
    int copy_aligned[36];
    int copy_sizes[36];
    int copy_remaining[36];
    TitleSaveEntry copy_records[36];
    unsigned char copy_work[0x246d2 - 0x23f50];
    short write_index;
} TitleState;

int title_replay_transfer_delay(int phase, int unused_ot);
int title_confirm_replay_destination_setup(int phase, int unused_ot);
int title_confirm_replay_transfer(int phase, int ot);
int title_check_replay_transfer_cards(int phase, int unused_ot);
int title_replay_format_card(int phase, int unused_ot);
int title_select_replay_file_block_count(int phase, int unused_ot);
int title_replay_handle_insufficient_space(int phase, int unused_ot);
int title_create_replay_file(int phase, int unused_ot);
int title_write_initial_replay_directory(int phase, int arg);
int title_copy_read_destination_replay_directory(int phase, int arg);
int title_copy_read_source_replay_directory(int phase, int arg);
int title_copy_select_replay_entries(int, int);
int title_prepare_replay_copy_plan(int unused_phase, int unused_ot);
int title_copy_read_replay_entry(int phase, int arg);
int title_copy_advance_replay_read(int unused_phase, int unused_ot);
int title_copy_prepare_replay_writes(int unused_phase, int unused_ot);
int title_copy_write_replay_entry(int phase, int arg);
int title_copy_advance_replay_write(int unused_phase, int unused_ot);
int title_copy_write_replay_directory(int phase, int arg);
int title_copy_handle_replay_completion_prompt(int phase, int unused_ot);
int title_copy_handle_empty_replay_directory_prompt(int phase, int unused_ot);

extern struct TitleLabelStyle g_title_save_entry_label_style;
extern short g_title_save_entry_list[26];
extern struct TitleFade g_title_menu_slider;
extern unsigned char g_titleReplayAvailableBlockCount;
extern int g_cardTransferProgress;

extern char g_title_selected_save_count_format[];
extern char g_title_save_count_and_capacity_formats[];
extern char g_title_save_selection_label[];
extern char g_title_card2_status2_message;
extern char g_title_card2_status3_detail_message;
extern char g_title_card1_status4_message;
extern char g_title_card2_status4_message;
extern char g_title_card1_status1_message;
extern char g_title_card2_status1_message;
extern char g_title_card1_no_replay_message;
extern char g_title_card2_status3_prompt_line1[];
extern char g_title_card2_status3_prompt_line2[];
extern char g_title_card_ready_message_pair[];
extern char g_titleCardOperationSecondaryText;
extern char g_titleCardFormatProgressText;
extern char g_titleCardFormatErrorText;
extern char g_titleReplayBlockCountPrompt;
extern char g_titleReplayMenu0PromptText;
extern char g_titleReplayFileCreationProgressText;
extern char g_titleReplayFileCreationErrorText;
extern char g_titleReplayWriteErrorText[];
extern char g_titleReplayWriteProgressText;
extern char g_titleReplayDestinationReadErrorText;
extern char g_titleReplayDestinationDataErrorText;
extern char g_titleReplaySourceReadErrorText;
extern char g_titleReplaySourceDataErrorText;
extern char g_titleSaveSelectionActionLabels[];
extern char g_titleSaveSelectionStatusLabels[];
extern char g_titleReplayReadProgressText;
extern unsigned char g_titleReplayMenu1PromptTexts[];
extern char g_titleReplayMenu4PromptText;

unsigned int countUsedSectors(unsigned int sector_table_address);
int measureTextWithFixedWidthDigits(KeyText *, char *, int, int);
void menu_draw_range_bar(struct BarRange *range, unsigned long *ot, int x, int y, int fade, int start, int span);
void drawEventPanel(struct MenuDrawStyle *, unsigned long *, KeyText *, struct PanelInfo *, int, int, int, int);
unsigned int card_has_replay_file(unsigned char *unused, int port);
int card_poll_operation_status(void);
int card_begin_format(int port);
void InitializeReplayDirectory(unsigned char *directory, int block_count);
unsigned int card_start_replay_file_creation(unsigned char *header, int port);
struct ResidentSlots;
void menu_reset_meter_slots(struct ResidentSlots *meter);
void level_meter_update(struct LevelMeter *meter, int value);
void UpdateReplayDirectoryChecksum(unsigned int directory_address);
int card_start_replay_directory_write(unsigned char *directory_buffer, int port);
unsigned int card_start_replay_directory_read(unsigned int directory_address, int port);
unsigned int ValidateReplayDirectory(struct ReplayDirectory *directory);
unsigned int card_start_replay_entry_read(struct ReplayDirectory *directory_buffer, int port, int index, unsigned char *buffer, unsigned short *blocks);
unsigned int ReadReplayDirectoryEntryData(struct ReplayDirectory *directory_address, int entry_index, unsigned int data_address);
unsigned int WriteReplayDirectoryEntry(struct ReplayDirectory *directory, int index, struct ReplayEntry *entry, const unsigned char *data, unsigned int size, short *blocks);
unsigned int card_start_replay_entry_write(int unused, unsigned int port, unsigned int data_address, unsigned int data_size, unsigned int sector_list_address);

#endif
