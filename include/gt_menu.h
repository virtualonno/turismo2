#ifndef GT_MENU_H
#define GT_MENU_H

#include "psx_view_loop_double_buffer.h"
#include "base_menu.h"

struct GTMenuScene {
    unsigned char pad[1362];
    signed char active;
    unsigned char pad2[13];
};

class GTMenu : public psxViewLoopDoubleBuffer {
public:
    GTMenu();
    virtual ~GTMenu();
    virtual void on_start();
    virtual void on_end();
    virtual void on_pre_update();
    virtual int on_update();
    virtual void on_draw();

    signed char m_phase;
    signed char m_exit_flag;
    short m_fade_timer;
    signed char m_cb_active;
    int (*m_cb)(void *, int, int);
    void *m_cb_arg;
    ViewOtLayer m_layers[3];
    BaseMenuPad m_pad[2];
    BaseMenuPadOut m_pad_out[2];
    unsigned char m_pad_198[4];
    short m_input_delay;
    unsigned char m_pad_19e[18];
    signed char m_busy_a;
    unsigned char m_pad_1b1[19];
    signed char m_busy_b;
    unsigned char m_pad_1c5[7];
    signed char m_busy_c;
    short m_sub_mode;
    unsigned char m_cursor[40];
    int m_flags;
    unsigned char m_pad_1fc[256];
    GTMenuScene m_scene;
    unsigned int m_update_tick;
    unsigned int m_draw_tick;
};

#endif
