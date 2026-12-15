#ifndef MENU_LIST_API_H
#define MENU_LIST_API_H

/* List events pass the row's drawing/input context and its index. */
typedef int (*MenuListCallback)(int event, void *context, int index);
void initMenuList(void *list, MenuListCallback callback, int arg);
void startMenuListOpen(void *list);
void startMenuListClose(void *list);
int handleMenuListInput(void *list, void *input);
void draw_ui_list(void *list, unsigned long *ot);

#endif
