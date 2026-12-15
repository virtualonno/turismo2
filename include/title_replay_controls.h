#ifndef TITLE_REPLAY_CONTROLS_H
#define TITLE_REPLAY_CONTROLS_H

struct TextureState;

typedef struct TitleSaveEntry {
    char metadata[82];
    short sector_count;
    int data_size;
    int reserved_entry_tail;
} TitleSaveEntry;

typedef struct TitleProgressMeter {
    short x, y, step, height;
    int segments;
    int mode;
    int total;
    char reserved_meter_work[32];
    short state;
    short reserved_after_state;
} TitleProgressMeter;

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

typedef struct TitleCardSlot {
    unsigned char data[512];
    signed char count;
    char reserved_before_entries[2440 - 513];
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
    unsigned char menu0[148];
    short selection0;
    short selection_list0;
    unsigned char menu1[148];
    short selection1;
    short selection_list1;
    unsigned char menu2[148];
    short selection2;
    short selection_list2;
    unsigned char menu[148];
    short selection;
    short selection_list3;
    unsigned char menu4[148];
    short selection4;
    short selection_list;
    short selection_slot;
    short reserved_after_selection_slot;
    TitleProgressMeter meter;
    int card_present;
    TitleSlotItem slot_items[40];
    short reserved_before_selected_slot;
    short selected_slot;
    unsigned char card_slot_a[0x68c - 0x48c];
    char destination_save_count;
    char reserved_after_dest_count;
    short destination_sector_capacity;
    char destination_sector_usage[0x1a18 - 0x690];
    short save_capacity_bar[2];
    TitleCardSlot card_slot_b;
    char reserved_before_selection_flags[0x2fa8 - 0x2f24];
    char save_selection_flags[33];
    char reserved_before_copy_buf[0x2fd0 - 0x2fc9];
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

#endif
