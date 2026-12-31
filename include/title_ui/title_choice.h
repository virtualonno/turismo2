#ifndef TITLE_CHOICE_H
#define TITLE_CHOICE_H

struct TitleChoice { short group, index; char *text; };

struct TitleChoiceMenu;

void draw_title_choice_menu(struct TitleChoiceMenu *menu, unsigned long *draw, int x, int y, int level);

int title_handle_choice_menu_event(int event, void *data, int index);

extern unsigned int g_title_choice_label_color;

extern char *g_title_choice_headings[5];

#endif
