#ifndef MENU_HANDLERS_H
#define MENU_HANDLERS_H

struct CursorData {
    unsigned int words[7];
};

struct McDialogDesc {
    unsigned int header;
    char *title;
    char *opt0;
    char *opt1;
    unsigned int c0, c1, c2, c3;
    unsigned int flags;
    unsigned int size;
    void *font;
    unsigned int count;
};

struct MenuGridBox {
    short x, y, cur, count, total;
    unsigned char _unk_0x0a[2];
    unsigned int color;
    void *font;
    short height, spacing, style, changeSoundMode, state;
    unsigned char _unk_0x1e[2];
};

extern const unsigned char g_empty_menu_text[8];
extern struct CursorData g_menu_cursor_data;
extern struct McDialogDesc g_mc_dialog_desc_0, g_mc_dialog_desc_1, g_mc_dialog_desc_2, g_mc_dialog_desc_3;
extern struct MenuGridBox g_menu_grid_box;

int handle_replay_block_count_selection(int phase);
int handle_replay_discard_changes_prompt(int phase);

typedef struct ReplayMenuRow { char slot, mode, enabled, spaceError; } ReplayMenuRow;

typedef struct ReplayMatchContext { unsigned char _unk_0x00[64]; int id; } ReplayMatchContext;

typedef struct ReplayMatchRecord { unsigned char _unk_0x00[66]; unsigned char type; unsigned char _unk_0x43[1]; int id; char tail[20]; } ReplayMatchRecord;

typedef struct ReplaySelectionDirectory { unsigned char _unk_0x00[512]; char count; char rest[1927]; struct ReplayMatchRecord records[40]; } ReplaySelectionDirectory;

typedef struct ReplayCurrentIdentifier { unsigned char _unk_0x00[64]; int id; } ReplayCurrentIdentifier;

typedef struct ReplaySelectionRecord { unsigned char _unk_0x00[66]; unsigned char type; unsigned char _unk_0x43[1]; int id; char tail[20]; } ReplaySelectionRecord;

#endif
