#ifndef ARCADE_RACING_MENU_H
#define ARCADE_RACING_MENU_H

#include "render/psx_view_loop_double_buffer.h"

class ArcadeRacingMenu : public psxViewLoopDoubleBuffer {
public:
    ArcadeRacingMenu();
    virtual ~ArcadeRacingMenu();
    virtual void on_start();
    virtual void on_end();
    virtual int on_update();
    virtual void on_draw();
};

#endif
