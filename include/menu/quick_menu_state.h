#ifndef QUICK_MENU_STATE_H
#define QUICK_MENU_STATE_H

struct QuickMenuState {
    void (*start)();
    int (*update)();
    void (*draw)();
    unsigned int color;
    char *title;
    short countdown;
};

#endif
