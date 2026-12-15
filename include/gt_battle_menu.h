#ifndef GT_BATTLE_MENU_H
#define GT_BATTLE_MENU_H

#include "gt_loading_menu.h"

class GTBattleMenu : public psxViewLoopDoubleBuffer {
public:
    GTBattleMenu();
    virtual ~GTBattleMenu();
    virtual void on_start();
    virtual int on_update();
    virtual void on_draw();

    short m_phase;
    short m_pad_72;
    ViewOtLayer m_ot_layer;
};

#endif
