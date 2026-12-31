#ifndef MENU_LIST_API_H
#define MENU_LIST_API_H

/* List events pass the row's drawing/input context and its index. */
struct UiAnimState;
struct UiAnimEvent;
struct UiList;
typedef int (*MenuListCallback)(int event, struct UiAnimEvent *context, int index);
void initMenuList(struct UiAnimState *list, int (*callback)(int, struct UiAnimEvent *, int), int arg);
void startMenuListOpen(struct UiAnimState *list);
void startMenuListClose(struct UiAnimState *list);
int handleMenuListInput(struct UiAnimState *list, unsigned int *input);
void draw_ui_list(struct UiList *list, unsigned long *ot);

#endif
