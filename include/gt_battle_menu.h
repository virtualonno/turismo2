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
    ViewOtLayer m_ot_layer;
};

struct BattleWork;
struct BattleProgress;

#ifdef __cplusplus
extern "C" {
#endif

extern unsigned char g_gtmenu_ot_mem[];
extern unsigned char g_battle_prim_mem[];
extern unsigned char g_gtmenu_work_buf[];
extern int g_battle_res_b[41];
extern unsigned char g_race_block_base;
extern short g_battle_param_a;
extern short g_battle_param_b;
extern struct BattleCarStats g_battle_res_a;
void battle_work_init(BattleWork *work);
int battle_step_load(BattleWork *work);
void battle_step_prepare(BattleWork *work);
void battle_step_finalize(BattleWork *work, void *res_a, void *res_b, int param_a, int param_b);
void battle_progress_init(BattleProgress *prog);
void battle_progress_update(BattleProgress *prog, int remaining);
void battle_progress_draw(BattleProgress *prog, void *ot);

#ifdef __cplusplus
}
#endif

#endif
