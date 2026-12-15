#ifndef TITLE_STATE_H
#define TITLE_STATE_H

struct TextureState;

typedef struct TitleSaveEntry {
    char unk0[82];
    short sector_count;
    int data_size;
    int unk58;
} TitleSaveEntry;

typedef struct TitleProgressMeter {
    int pad0[3];
    int mode;
    int total;
    char pad14[32];
    short state;
    short pad36;
} TitleProgressMeter;

typedef struct TitleSlotItem {
    short kind;
    short ok;
    short status;
} TitleSlotItem;

typedef struct TitleToggleA {
    short pad0[2];
    unsigned short cur;
    char pad6[18];
    short mask;
    short pad1a;
} TitleToggleA;

typedef struct TitleToggleB {
    char pad0[16];
    unsigned short cur;
    short mask;
} TitleToggleB;

typedef struct TitleCardSlot {
    unsigned char data[512];
    signed char count;
    char pad201[2440 - 513];
    TitleSaveEntry entries[32];
} TitleCardSlot;

typedef struct TitleState {
    char pad0[8];
    struct TextureState *texture;
    short *status;
    short countdown;
    char pad12[14];
    char *error_text;
    char *message_line1;
    char *message_line2;
    short key_text_init_value;
    short timer;
    TitleToggleA toggle_a;
    TitleToggleB toggle_b;
    unsigned char menu0[148];
    short selection0;
    short pad_f6;
    unsigned char menu1[148];
    short selection1;
    char pad_18e[0x228 - 0x18e];
    unsigned char menu[148];
    short selection;
    short pad_2be;
    unsigned char menu4[148];
    short selection4;
    short selection_list;
    short selection_slot;
    short pad_35a;
    TitleProgressMeter meter;
    int card_present;
    TitleSlotItem slot_items[40];
    short pad_488;
    short selected_slot;
    unsigned char card_slot_a[0x68c - 0x48c];
    char destination_save_count;
    char pad68D;
    short destination_sector_capacity;
    char destination_sector_usage[0x1a18 - 0x690];
    short save_capacity_bar[2];
    TitleCardSlot card_slot_b;
    char pad2F24[0x2fa8 - 0x2f24];
    char save_selection_flags[33];
    char pad2FC9[0x2fd0 - 0x2fc9];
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

extern TitleState *g_title_state;

#endif
