#ifndef GT_LOADING_MENU_H
#define GT_LOADING_MENU_H

#include "render/psx_view_loop_double_buffer.h"

class GTLoadingMenu : public psxViewLoopDoubleBuffer {
public:
    GTLoadingMenu();
    virtual ~GTLoadingMenu();
    virtual void on_start();
    virtual int on_update();
    virtual void on_draw();

    ViewOtLayer m_ot_layer;
    short m_countdown;
};

extern "C" {
ViewRect *ot_add_fill_tile(void *ot, int color_cmd);
unsigned long *gpu_alloc_draw_mode(unsigned long *ot, int mode);
}

#endif
