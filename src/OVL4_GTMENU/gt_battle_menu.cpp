#include "gt2_config.h"
#include "gt_battle_menu.h"
#include "gtmenu_storage.h"

struct BattleWork {
    unsigned char reserved[9000];
    short cur_step;
    short total_steps;
};

struct BattleProgress {
    short x, y, width, height;
    short step, pad;
    unsigned char color[4];
    int total;
    signed char bar[32];
    short hidden;
};

extern unsigned char g_gtmenu_ot_mem[];
extern unsigned char g_battle_prim_mem[];
extern unsigned char g_gtmenu_work_buf[];
BattleProgress g_battle_progress = {
    96, 280, 4, 24, 5, 0, { 12, 80, 144, 0 }, 0, { 0 }, 0,
};
extern int g_battle_res_b[];
extern short g_battle_param_a;
extern short g_battle_param_b;

extern "C" {
extern int g_battle_res_b[41];

unsigned int GTMenuGetBattleModelList(void)
{
    return (unsigned int)g_battle_res_b;
}

extern unsigned char g_race_block_base;
extern short g_battle_param_a;
extern short g_battle_param_b;
extern struct BattleCarStats g_battle_res_a;

void GTMenuConfigureBattleMenu(short arg1, short arg2)
{
    struct GarageEntry {
        unsigned char pad[148];
        unsigned short field_94;
        unsigned short field_96;
        unsigned short power;
        unsigned char pad_9a[10];
    };
    struct Garage {
        short count;
        short pad2;
        struct GarageEntry entries[100];
        int credits;
        short selected;
    };
    unsigned char *base = &g_race_block_base;
    struct Garage *garage = (struct Garage *)(15476 + base);
    int index = garage->selected;

    if (index >= 0) {
        unsigned short power;
        struct GarageEntry *entry = &garage->entries[index];

        g_battle_param_a = arg1;
        power = entry->power & 0x3fff;
        g_battle_param_b = arg2;
        g_battle_res_a.power = power;
        g_battle_res_a.field_2 = entry->field_94 & 0x1fff;
        g_battle_res_a.field_4 = 0;
    }
}


void battle_work_init(BattleWork *work);
int battle_step_load(BattleWork *work);
void battle_step_prepare(BattleWork *work);
void battle_step_finalize(BattleWork *work, void *res_a, void *res_b, int param_a, int param_b);
void battle_progress_init(BattleProgress *prog);
void battle_progress_update(BattleProgress *prog, int remaining);
void battle_progress_draw(BattleProgress *prog, void *ot);
}

static inline BattleWork *battle_work_ptr()
{
    unsigned int base = (unsigned int)g_gtmenu_work_buf;
    return (BattleWork *)((base + 0xc6c0u) & ~3u);
}

GTBattleMenu::GTBattleMenu()
{
    m_async_draw = 1;
}

GTBattleMenu::~GTBattleMenu()
{
}

void GTBattleMenu::on_start()
{
    BattleWork *work;

    psxViewLoop::on_start();
    setup_display(100);
#if GT2_VIDEO_PAL
    m_disp_rect.y = 4;
    m_disp_rect.h = 504;
#endif
    prim_buf_init(&m_prim_buf, g_battle_prim_mem, 0x8c00);
    ot_pool_init(&m_ot_pool, g_gtmenu_ot_mem, 9024);
    m_ot_layer.min_ot = 0;
    m_ot_layer.max_ot = 16;
    ot_pool_reset(&m_ot_pool);
    ot_pool_add_layer(&m_ot_pool, &m_ot_layer);
    work = battle_work_ptr();
    battle_work_init(work);
    g_battle_progress.total = work->total_steps;
    battle_progress_init(&g_battle_progress);
    m_phase = 0;
}

int GTBattleMenu::on_update()
{
    psxViewLoop::on_update();
    switch (m_phase) {
    case 0: {
        BattleWork *work = battle_work_ptr();
        if (battle_step_load(work) != 0) {
            m_phase++;
        }
        battle_progress_update(&g_battle_progress, work->total_steps - work->cur_step);
        return 1;
    }
    case 1:
        battle_step_prepare(battle_work_ptr());
        m_phase++;
        break;
    case 2:
        battle_step_finalize(
            battle_work_ptr(),
            &g_battle_res_a,
            g_battle_res_b,
            g_battle_param_a,
            g_battle_param_b);
        return 0;
    default:
        return 1;
    }
    return 1;
}

void GTBattleMenu::on_draw()
{
    void *ot = m_ot_layer.ot;
    ViewRect *r;

    psxViewLoop::on_draw();
    battle_progress_draw(&g_battle_progress, ot);
    r = ot_add_fill_tile(ot, 0);
    r->w = 512;
    r->x = 0;
    r->y = 0;
    r->h = 480;
}

/* The retail linker rounds this unit's read-only contribution to eight
 * bytes relative to its start.  Subsection 1 follows even deferred RTTI. */
