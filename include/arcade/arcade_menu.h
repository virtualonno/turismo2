#ifndef ARCADE_MENU_H
#define ARCADE_MENU_H

#include "render/psx_view_loop_double_buffer.h"
#include "arcade/arcade_pair_state.h"

class ArcadeMenu;
struct ArcadeLoadState;

struct ArcadeMenuPage {
    int (*init)(ArcadeMenu *, int);
    int (*update)(ArcadeMenu *, int);
};

struct ArcadeMenuPad {
    unsigned char header[12];
    unsigned char state[88];
};

class ArcadeMenu : public psxViewLoopDoubleBuffer {
public:
    virtual ~ArcadeMenu();
    virtual void on_start();
    virtual void on_end();
    virtual void on_pre_update();
    virtual int on_update();
    virtual void on_draw();

    char busy;
    int (*callback)(void *, int, int);
    void *callback_arg;
    ViewOtLayer layers[6];
    ArcadeMenuPad pads[2];
    unsigned char input[2][16];
    char *text;
    ArcadeMenuPage *current, *previous, *pages[16];
    signed char index;
    short timer;
    char reverse;
    unsigned int frame;
    int update_count;
    int page_frames;
    char loader[4];
    ArcadeLoadState *players[2];
    int car_load_slots[2];
    int asset_pack_ready;
    ArcadePairState pairs[2];
    int list_storage[137];
};

#endif
