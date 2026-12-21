#ifndef TITLE_SELECT_LIST_H
#define TITLE_SELECT_LIST_H

struct TitleSelectList {
    short fields[24];
    void *layout;
};

struct TitleSelectEntry {
    short fields[12];
    short index;
    unsigned char _unk_0x1a[2];
};


extern struct TitleSelectList g_title_select_list_a;
extern char g_title_select_list_a_data[36];
extern struct TitleSelectEntry g_title_select_list_a_entry_0;
extern struct TitleSelectEntry g_title_select_list_a_entry_1;
extern struct TitleSelectEntry g_title_select_list_a_entry_2;
extern struct TitleSelectList g_title_select_list_b;
extern char g_title_select_list_b_data[36];
extern struct TitleSelectEntry g_title_select_list_b_entry_0, g_title_select_list_b_entry_1;
#endif
