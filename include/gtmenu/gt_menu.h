#ifndef GT_MENU_H
#define GT_MENU_H

#include "render/psx_view_loop_double_buffer.h"
#include "base_menu.h"
#include "gtmenu/gtmenu_panel_cursor.h"
#include "gtmenu/gtmenu_hooks.h"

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
    int m_panel_pad_state;
    short m_input_delay;
    unsigned int m_pending_model_id;
    unsigned int m_pending_base_car_id;
    unsigned int m_pending_color;
    unsigned int m_pending_garage_index;
    signed char m_busy_a;
    unsigned char m_pending_has_mods;
    unsigned int m_pending_mod_flags;
    unsigned int m_pending_garage_value;
    int m_panel_target;
    int m_panel_return;
    signed char m_busy_b;
    int m_wheel_key;
    signed char m_busy_c;
    unsigned char m_wheel_color;
    short m_sub_mode;
    MenuCursor m_cursor;
    int m_flags;
    /* opaque-witness: 256-byte retail object workspace preserved between m_flags and m_scene in GTMenu. */
    unsigned char m_panel_workspace[256];
    GTMenuScene m_scene;
    unsigned int m_pre_update_start_tick;
    unsigned int m_pre_update_end_tick;
    unsigned int m_update_tick;
    unsigned int m_draw_tick;
};

#endif
