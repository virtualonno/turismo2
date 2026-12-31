#ifndef GT_BATTLE_MENU_H
#define GT_BATTLE_MENU_H

#include "gtmenu/gt_loading_menu.h"
#include "gtmenu/battle_progress.h"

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
struct BattleResultList;

#ifdef __cplusplus
extern "C" {
#endif

extern unsigned char g_gtmenu_ot_mem[];
extern unsigned char g_battle_prim_mem[];
extern unsigned char g_gtmenu_work_buf[];
extern int g_battle_res_b[41];
extern unsigned char g_race_block_base[88672];
extern short g_battle_param_a;
extern short g_battle_param_b;
extern struct BattleCarStats g_battle_res_a;
void battle_work_init(BattleWork *work);
int battle_step_load(BattleWork *work);
void battle_step_prepare(BattleWork *work);
void battle_step_finalize(BattleWork *work, struct BattleCarStats *res_a, struct BattleResultList *res_b, int param_a, int param_b);

#ifdef __cplusplus
}
#endif

#endif
