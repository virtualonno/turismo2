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
    unsigned char cursor_reserved[2];
    unsigned int color;
    void *font;
    short height, spacing, style, changeSoundMode, state;
    unsigned char state_reserved[2];
};

extern const unsigned char g_empty_menu_text[8];
extern struct CursorData g_menu_cursor_data;
extern struct McDialogDesc g_mc_dialog_desc_0, g_mc_dialog_desc_1, g_mc_dialog_desc_2, g_mc_dialog_desc_3;
extern struct MenuGridBox g_menu_grid_box;

int handle_replay_block_count_selection(int phase);
int handle_replay_discard_changes_prompt(int phase);

typedef struct ReplayMenuRow { char slot, mode, enabled, spaceError; } ReplayMenuRow;

typedef struct ReplayMatchContext { char name[64]; int id; } ReplayMatchContext;

typedef struct ReplayMatchRecord {
    char name[64];
    unsigned char race_mode;
    unsigned char race_subtype;
    unsigned char type;
    int id;
    char tail[20];
} ReplayMatchRecord;

typedef struct ReplaySelectionDirectory {
    /* opaque-witness: 512-byte PlayStation memory-card directory header block preceding the replay entry table. */
    unsigned char card_header[512];
    char count;
    char rest[1927];
    struct ReplayMatchRecord records[40];
} ReplaySelectionDirectory;

typedef ReplayMatchContext ReplayCurrentIdentifier;

typedef ReplayMatchRecord ReplaySelectionRecord;

extern unsigned int handle_race_replay_load(int phase, unsigned int *ot);
extern int handle_race_replay_selection(int phase, unsigned long *ot);
extern unsigned int handle_replay_directory_read(int phase, unsigned int *ot);
extern int handle_replay_directory_write(int phase, unsigned int *ot);
extern int handle_replay_entry_write(int phase, unsigned int *ot);
extern int handle_replay_file_creation(int phase);
extern unsigned int handle_replay_save_and_edit_list(int phase, unsigned long *ot);
extern int handle_replay_save_complete_prompt(int phase);
extern unsigned int handle_replay_save_retry_prompt(int phase);
extern unsigned int handle_replay_title_entry(int phase, unsigned int draw);
extern unsigned int handle_single_car_replay_load(int phase, unsigned int *ot);
extern unsigned int handle_single_car_replay_selection(int phase);
extern int handle_start_saving_prompt(int phase);

#endif
