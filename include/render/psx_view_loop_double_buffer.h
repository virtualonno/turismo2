#ifndef PSX_VIEW_LOOP_DOUBLE_BUFFER_H
#define PSX_VIEW_LOOP_DOUBLE_BUFFER_H

#include "render/psx_view_loop.h"

class psxViewLoopDoubleBuffer : public psxViewLoop {
public:
    psxViewLoopDoubleBuffer();
    virtual ~psxViewLoopDoubleBuffer();
    virtual void on_end();
    virtual void begin_draw();
    virtual void apply_disp_offset();

    void setup_display(int mode);

    short m_buf_y[2];
};

#endif
