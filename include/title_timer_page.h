#ifndef TITLE_TIMER_PAGE_H
#define TITLE_TIMER_PAGE_H

struct TitleTimerPage : BaseMenuPage {
    int timer;
    int mode;
};

#ifdef __cplusplus
extern "C" {
#endif

struct TitleEntry;
void title_init_menu_buffer_handler(void);
unsigned int title_update_menu_buffer_handler(unsigned int, unsigned int, unsigned int, unsigned int);
void title_draw_entry_transition_items(struct TitleEntry *);
void title_start_timed_menu_task(int), title_noop_stub_b(void);
int title_choice4_root_update(int);
void title_start_card_menu_transition(void);
unsigned int title_update_card_menu(unsigned int, unsigned int, unsigned int, unsigned int);
void title_draw_entry_transition_labels_and_items(struct TitleEntry *);
extern struct TitlePageData g_title_menu_labeled_page;

#ifdef __cplusplus
}
#endif

#endif
