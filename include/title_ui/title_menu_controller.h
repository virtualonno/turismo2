#ifndef TITLE_MENU_CONTROLLER_H
#define TITLE_MENU_CONTROLLER_H

struct TitleListItem;
extern int title_option_row_event(int event, struct TitleListItem *item, int index);

int title_menu_select_handler(int index);

#endif
