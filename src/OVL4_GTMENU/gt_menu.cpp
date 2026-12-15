#include "gt2_config.h"
#include "gt2_timing.h"
#include "gtmenu_actions.h"
#include "gtmenu_storage.h"
#include <string.h>
#include "gt_menu.h"
#include "gt_loading_menu.h"

/* The temporary packed tables and the drawing buffers share the arena. */
char g_gtmenu_shared_arena[0x2c4c0] = { 0 };
void *g_gtmenu_prim_pool = g_gtmenu_shared_arena;
void *g_gtmenu_buf_1 = g_gtmenu_shared_arena + 0x10000;
void *g_gtmenu_buf_2 = g_gtmenu_shared_arena + 0x18000;
void *g_gtmenu_buf_3 = g_gtmenu_shared_arena + 0x1e000;
void *g_gtmenu_buf_4 = g_gtmenu_shared_arena + 0x26c00;
unsigned short g_gtmenu_wheel_prefixes[10] = {
    0x6262, 0x7262, 0x7564, 0x6e65, 0x6166,
    0x7a6f, 0x6172, 0x7073, 0x6f79, 0
};
extern unsigned char g_gtmenu_ot_mem[];
extern GTMenu *g_current_gt_menu;

struct GTMenuTexHeader {
    unsigned int word0;
    unsigned short w;
    unsigned short h;
    unsigned short tpage;
};

GTMenuTexHeader g_gtmenu_tex_hdr = { 0x26240000, 0x0080, 0x0080, 9 };

struct GTMenuInitA {
    void *buf_a;
    void *buf_b;
    void *work_a;
};

struct GTMenuInitB {
    void *buf_c;
    void *work_b;
    void *buf_c_end;
    short param_0;
    short clut;
    short tpage;
};

struct GTGarageEntry {
    unsigned char pad[162];
    short washDirt;
};

struct GTGarage {
    short count;
    short pad2;
    GTGarageEntry entries[100];
    int credits;
    short selected;
};

struct GTGameState {
    unsigned char language;
    unsigned char pad[15475];
    GTGarage garage;
};

extern "C" {
extern GTGameState g_game_state;
extern GTMenuStateBox g_gtmenu_box_a;
extern GTMenuStateBox g_gtmenu_box_b;
extern unsigned char g_gtmenu_work_a[];
extern unsigned char g_gtmenu_work_b[];
extern unsigned char g_gtmenu_cursor_mem[];
#if GT2_LOCALE_EU
extern short g_gtmenu_lang_tim[];
#endif

void ot_pool_bind_layers(ViewOtPool *);
void arcade_load_asset_pack(void *, int);
void GTMenuUploadTexturePage(void *, int);
void gtmenu_init_lookup_tables(void);
void load_packed_text_table(void *, int);
void gtmenu_init_cursor(void *);
void gtmenu_clear_record_type_and_price(void *);
void gtmenu_init_garage_list(void *, int);
void GTMenuInitItemPanel(void *, int);
void GTMenuLoadGarageCarByRow(int, int);
void GTMenuInitMusicPlayback(void);
void GTMenuInitEventPanelState(void *, GTMenuInitA *, GTMenuInitB *);
void gtmenu_refresh_cursor_target(void *);
void GTMenuUpdatePanelAnimation(void *);
void gtmenu_update_cursor(void *, GTMenu *, int);
int GTMenuHandleEntryPanelInput(void *, void *, int);
int GTMenuHandleItemPanelInput(void *, void *, int);
unsigned int gtmenu_handle_panel_action(unsigned char *, unsigned int *, int);
void GTMenuStopActiveMusic(void);
void GTMenuUpdateMusicChange(void);
void gtmenu_draw_cursor(void *, void *);
void ot_layer_set_clip(ViewOtLayer *, ViewRect *);
void GTMenuDrawDynamicPanelContent(void *, void *, int, void *, ViewOtLayer *);
int PlayMenuSound(int);
}

GTMenu::GTMenu()
{
    setup_display(38);
#if GT2_VIDEO_PAL
    m_disp_rect.y = 4;
    m_disp_rect.h = 504;
#endif
    prim_buf_init(&m_prim_buf, g_gtmenu_prim_pool, 0x10000);
    ot_pool_init(&m_ot_pool, g_gtmenu_ot_mem, 9024);
    m_layers[0].min_ot = 1;
    m_layers[0].max_ot = 16;
    m_layers[2].min_ot = 3;
    m_layers[2].max_ot = 1088;
    m_layers[1].min_ot = 4;
    m_layers[1].max_ot = 4;
    ot_pool_reset(&m_ot_pool);
    ot_pool_add_layer(&m_ot_pool, &m_layers[0]);
    ot_pool_add_layer(&m_ot_pool, &m_layers[2]);
    ot_pool_add_layer(&m_ot_pool, &m_layers[1]);
    ot_pool_clear_half(&m_ot_pool);
    ot_pool_bind_layers(&m_ot_pool);
    gpu_frame_reset();
    m_phase = 0;
    g_current_gt_menu = this;
    m_async_draw = 1;
}

GTMenu::~GTMenu()
{
}

void GTMenu::on_start()
{
    GTMenuInitA init_a;
    GTMenuInitB init_b;

    psxViewLoop::on_start();
    m_cb_active = 0;
    m_fade_timer = 2;
#if GT2_LOCALE_EU
    arcade_load_asset_pack(g_gtmenu_prim_pool, g_gtmenu_lang_tim[g_game_state.language]);
    GTMenuUploadTexturePage(g_gtmenu_prim_pool, 9);
    arcade_load_asset_pack(g_gtmenu_prim_pool, 45);
    GTMenuUploadTexturePage(g_gtmenu_prim_pool, 24);
    arcade_load_asset_pack(g_gtmenu_prim_pool, 46);
#elif GT2_US_ARCADE
    arcade_load_asset_pack(g_gtmenu_prim_pool, 34);
    GTMenuUploadTexturePage(g_gtmenu_prim_pool, 9);
    arcade_load_asset_pack(g_gtmenu_prim_pool, 35);
    GTMenuUploadTexturePage(g_gtmenu_prim_pool, 24);
    arcade_load_asset_pack(g_gtmenu_prim_pool, 36);
#elif GT2_EARLY_JP_ARCADE_LAYOUT
    arcade_load_asset_pack(g_gtmenu_prim_pool, 27);
    GTMenuUploadTexturePage(g_gtmenu_prim_pool, 9);
    arcade_load_asset_pack(g_gtmenu_prim_pool, 28);
    GTMenuUploadTexturePage(g_gtmenu_prim_pool, 24);
    arcade_load_asset_pack(g_gtmenu_prim_pool, 29);
#else
    arcade_load_asset_pack(g_gtmenu_prim_pool, 44);
    GTMenuUploadTexturePage(g_gtmenu_prim_pool, 9);
    arcade_load_asset_pack(g_gtmenu_prim_pool, 45);
    GTMenuUploadTexturePage(g_gtmenu_prim_pool, 24);
    arcade_load_asset_pack(g_gtmenu_prim_pool, 46);
#endif
    GTMenuUploadTexturePage(g_gtmenu_prim_pool, 10);
    gtmenu_init_lookup_tables();
    load_packed_text_table(g_gtmenu_buf_2, 24576);
    gtmenu_init_cursor(m_cursor);
    m_flags = 1;
    m_sub_mode = 0;
    gtmenu_clear_record_type_and_price(g_gtmenu_cursor_mem);
    gtmenu_init_garage_list(&g_gtmenu_box_a, 0);
    GTMenuInitItemPanel(&g_gtmenu_box_b, 0);
    m_exit_flag = 0;
    m_busy_c = 0;
    m_busy_b = 0;
    m_busy_a = 0;
    m_input_delay = 0;
    g_current_gt_menu = this;
    if (g_game_state.garage.selected >= 0) {
        GTMenuLoadGarageCarByRow(g_game_state.garage.selected, 0);
    }
    GTMenuInitMusicPlayback();
    init_a.work_a = g_gtmenu_work_a;
    init_b.work_b = g_gtmenu_work_b;
    init_a.buf_a = g_gtmenu_buf_3;
    init_a.buf_b = g_gtmenu_buf_4;
    init_b.buf_c = g_gtmenu_buf_1;
    init_b.buf_c_end = (char *)g_gtmenu_buf_1 + 24576;
    init_b.param_0 = 8;
    init_b.clut = g_gtmenu_tex_hdr.word0 >> 16;
    init_b.tpage = g_gtmenu_tex_hdr.tpage;
    GTMenuInitEventPanelState(&m_scene, &init_a, &init_b);
    movie_pad_init(&m_pad[0], 0, g_title_pad_table);
    movie_pad_init(&m_pad[1], 1, g_title_pad_table);
    pad_source_reset_buttons(&m_pad[0]);
    pad_source_reset_buttons(&m_pad[1]);
    gtmenu_refresh_cursor_target(m_cursor);
    m_input_delay = GT2_REPLAY_TIMER_TICKS;
}

int GTMenu::on_update()
{
    int ret = 1;
    int allow_input = 1;
    BaseMenuPadOut *pad0 = &m_pad_out[0];

    psxViewLoop::on_update();
    if (m_fade_timer > 0) {
        m_fade_timer--;
    }
    m_phase = (m_phase + 1) & 1;
    movie_pad_poll(m_pad[0].state, pad0);
    movie_pad_poll(m_pad[1].state, &m_pad_out[1]);
    if (m_cb_active != 0) {
        m_cb_active = m_cb(m_cb_arg, 1, 1);
    }
    if (m_busy_b > 0) {
        m_busy_b--;
    }
    if (m_busy_c > 0) {
        m_busy_c--;
    }
    if ((m_busy_b == 0) & (m_busy_a == 0) & (m_busy_c == 0)) {
        GTMenuScene *scene = &m_scene;
        GTMenuUpdatePanelAnimation(scene);
        switch (m_sub_mode) {
        case 0:
            if (m_input_delay > 0) {
                allow_input = 0;
            }
            gtmenu_update_cursor(m_cursor, this, allow_input);
            GTMenuHandleEntryPanelInput(&g_gtmenu_box_a, 0, 0);
            GTMenuHandleItemPanelInput(&g_gtmenu_box_b, 0, 0);
            break;
        case 3:
            gtmenu_update_cursor(m_cursor, this, 0);
            if (scene->active == 0) {
                unsigned long base = (unsigned long)&g_game_state;
                GTGarage *garage = (GTGarage *)(base + 15476);
                garage->entries[garage->selected].washDirt = 0;
                m_sub_mode = 0;
                PlayMenuSound(3);
            }
            break;
        case 1:
            gtmenu_update_cursor(m_cursor, this, 0);
            if (m_input_delay > 0) {
                pad0 = 0;
            }
            {
                GTMenuStateBox *box = &g_gtmenu_box_a;
                switch (GTMenuHandleEntryPanelInput(box, pad0, 1)) {
                case -1:
                    break;
                case -2:
                    m_sub_mode = 0;
                    PlayMenuSound(2);
                    break;
                default:
                    gtmenu_handle_panel_action((unsigned char *)this, (unsigned int *)box->value, 0);
                    break;
                }
            }
            break;
        case 2:
            gtmenu_update_cursor(m_cursor, this, 0);
            if (m_input_delay > 0) {
                pad0 = 0;
            }
            {
                GTMenuStateBox *box = &g_gtmenu_box_b;
                switch (GTMenuHandleItemPanelInput(box, pad0, 1)) {
                case -1:
                    break;
                case -2:
                    m_sub_mode = 0;
                    PlayMenuSound(2);
                    break;
                default:
                    gtmenu_handle_panel_action((unsigned char *)this, (unsigned int *)box->value, 0);
                    break;
                }
            }
            break;
        }
        if (m_input_delay > 0) {
            m_input_delay--;
        }
    }
    if (m_exit_flag != 0) {
        GTMenuStopActiveMusic();
        ret = 0;
    }
    if (ret != 0) {
        GTMenuUpdateMusicChange();
    }
    m_update_tick = frame_timer_read();
    return ret;
}

void GTMenu::on_draw()
{
    ViewRect rect;
    void *ot0;
    int mode;

    psxViewLoop::on_draw();
    rect.x = 0;
    rect.y = 0;
    rect.w = 512;
    rect.h = 504;
    mode = m_sub_mode;
    ot0 = m_layers[0].ot;
    if (mode == 0) {
        gtmenu_draw_cursor(m_cursor, ot0);
    }
    ot_layer_set_clip(&m_layers[0], &rect);
    {
        void *ot1 = m_layers[1].ot;
        void *ot0b = m_layers[0].ot;
        GTMenuDrawDynamicPanelContent(&m_scene, ot1, m_phase, ot0b, &m_layers[2]);
    }
    ot_layer_set_clip(&m_layers[1], &rect);
    m_draw_tick = frame_timer_read();
}

void GTMenu::on_end()
{
    psxViewLoopDoubleBuffer::on_end();
    movie_pad_close(&m_pad[0]);
    movie_pad_close(&m_pad[1]);
}

extern "C" {
int GTMenuGetCursorReturnTarget(void *);
unsigned int GTMenuHasSetting16Upgrades(void);
unsigned int GTMenu_SelectFirstUpgradeValue(void);
unsigned int GTMenu_SelectNextUpgradeValue(void);
unsigned int GTMenu_HasAtLeast50RacePrizes(void);
unsigned int GTMenuHasLEventPrefix(unsigned int);
unsigned int GTMenuGetSelectedItemCarId(short *);
unsigned int GTMenuGetSelectedItemCarVariant(short *);
unsigned int GTMenuGetSelectedRecordValue24(short *);
unsigned int GTMenuGetCarTable29Value(unsigned int, unsigned int);
int GTMenuCheckEventEntryEligibility(char *, unsigned int *);

void gtmenu_action_noop(void)
{
}

unsigned int gtmenu_handle_panel_cancel(unsigned char *menu)
{
    int index;
    unsigned int flags, result;
    int active, valid;
    valid = (index = GTMenuGetCursorReturnTarget(menu + 764)) >= 0;
    flags = *(unsigned int *)(menu + 504);
    active = valid ? flags & 1 : 0;

    if (active) {
        *(unsigned int *)(menu + 448) = 1;
        *(int *)(menu + 444) = index;
        menu[452] = 3;
        *(unsigned short *)(menu + 412) = GT2_REPLAY_TIMER_TICKS;
        result = PlayMenuSound(2);
        *(unsigned short *)(menu + 412) = GT2_REPLAY_TIMER_TICKS;
    } else {
        result = PlayMenuSound(0);
    }
    return result;
}

typedef struct {
    unsigned char pad_0x0[416];
    unsigned int paintCarId;
    unsigned int baseCarId;
    unsigned int colorIndex;
    unsigned int garageIndex;
    unsigned char previewMode;
    unsigned char hasModifications;
    unsigned char pad_0x1b2[2];
    unsigned int modificationFlags;
    unsigned int garageCarValue;
} GTMenuCarPreviewView;

static void gtmenu_queue_car_preview(GTMenuCarPreviewView *arg1, unsigned int arg2, unsigned int arg3, unsigned int arg4, unsigned int arg5, unsigned int arg6, unsigned int arg7, unsigned int a8, unsigned int a9)
{
    unsigned int var1;
    unsigned int var2;
    unsigned int var3;
    unsigned int var4;
    unsigned int var5;

    var1 = a9;
    var2 = a8;
    var3 = arg7;
    var4 = arg6;
    var5 = arg5;
    arg1->previewMode = arg2;
    arg1->paintCarId = arg3;
    arg1->baseCarId = arg4;
    arg1->colorIndex = var5;
    arg1->garageIndex = var4;
    arg1->hasModifications = var3;
    arg1->modificationFlags = var2;
    arg1->garageCarValue = var1;
}

extern RowGarage g_gtmenu_garage;
extern int g_gtmenu_panel_flags;
extern unsigned char g_gtmenu_action_record[], g_overlay_transition_state[];
extern char g_gtmenu_selected_event_name[];
typedef struct GtMenuRecord GtMenuRecord;
extern unsigned int GTMenuGetWheelFilenameKey(char *);
extern unsigned int GetCarPartOwnershipStatus(unsigned int, int);
extern void gtmenu_clear_record_type(GtMenuRecord *), gtmenu_reset_transaction_stage(GtMenuRecord *);
extern void gtmenu_set_garage_car_record(GtMenuRecord *, int), gtmenu_set_type7_record(GtMenuRecord *, int);
extern void gtmenu_set_fixed_price_purchase_record(GtMenuRecord *, int), gtmenu_set_current_car_part_record(void *, int);
extern void gtmenu_set_car_purchase_record(GtMenuRecord *, unsigned int, unsigned int);
extern int gtmenu_get_record_car_id(GtMenuRecord *), gtmenu_evaluate_transaction_action(GtMenuRecord *);
extern unsigned int gtmenu_lookup_active_record_value(GtMenuRecord *);
extern int gtmenu_reset_transaction_stage_and_check_sale(GtMenuRecord *), gtmenu_execute_transaction_stage(GtMenuRecord *);
#define MENU_TRANSITION_FRAMES GT2_REPLAY_TIMER_TICKS

unsigned int gtmenu_handle_panel_action(unsigned char *menu, unsigned int *box, int direction)
{
    RowCar *entry;
    int result = 1;
    unsigned int bits = box[2];
    int sound = result;
    int active = (bits >> 24) & 1;
    int action = bits & 0xffff;
    RowGarage *garage = &g_gtmenu_garage;
    int selected = garage->current;
    int target, id, index, base, color, ok, value;
    unsigned int message;
    char *name;
    struct Cursor {
        int field0, id;
        char pad[1352];
        short index;
    };
    struct SavedCursor {
        char pad[5];
        unsigned char mode;
        int id;
        short index;
    };

    if (active) {
        switch (action) {
        case 80:
            switch (*(short *)(menu + 462)) {
            case 0:
                if (g_gtmenu_box_b.count > 0) {
                    *(short *)(menu + 462) = 2;
                    PlayMenuSound(1);
                } else
                    PlayMenuSound(0);
                goto check;
            case 2: {
                GtMenuRecord *record;
                *(short *)(menu + 462) = 0;
                target = box[3];
                id = GTMenuGetSelectedItemCarId(&g_gtmenu_box_b.count);
                color = GTMenuFindCarVariantIndex(id, GTMenuGetSelectedItemCarVariant(&g_gtmenu_box_b.count));
                gtmenu_queue_car_preview((GTMenuCarPreviewView *)menu, 1, id, id, color, -1, 0, 0, -1);
                record = (GtMenuRecord *)g_gtmenu_action_record;
                gtmenu_set_car_purchase_record(record, id, GTMenuGetSelectedRecordValue24(&g_gtmenu_box_b.count));
            }
                break;
            }
            break;
        case 9:
            switch (*(short *)(menu + 462)) {
            case 0:
                if (g_gtmenu_box_a.count > 0) {
                    *(short *)(menu + 462) = 1;
                    PlayMenuSound(1);
                } else
                    PlayMenuSound(0);
                goto check;
            case 1: {
                int sell_idx, flags;
                RowCar *sell_car;
                *(short *)(menu + 462) = 0;
                target = box[3];
                sell_idx = g_gtmenu_box_a.selected;
                sell_car = &garage->cars[sell_idx];
                id = sell_car->paint;
                base = sell_car->id;
                flags = sell_car->mods;
                color = GTMenuFindCarVariantIndex(id, sell_car->variant);
                value = sell_car->value;
                gtmenu_queue_car_preview((GTMenuCarPreviewView *)menu, 1, id, base, color, sell_idx, (flags & ~0x1f00) != 0, flags, value);
                GTMenuLoadGarageCarIntoRaceBlock(sell_idx);
            }
                break;
            }
            break;
        case 156:
            if (selected < 0)
                target = 0x80000002;
            else if ((ok = GetCarPartOwnershipStatus((unsigned)&garage->cars[selected], 34) != 1)) {
                if (GTMenuHasSetting16Upgrades()) {
                    target = box[3];
                    id = GTMenu_SelectFirstUpgradeValue();
                    gtmenu_queue_car_preview((GTMenuCarPreviewView *)menu, 1, id, id, 0, -1, 0, 0, -1);
                } else
                    target = 0x80000019;
            } else
                target = 0x8000001a;
            break;
        case 152:
            if (selected < 0)
                goto missing;
            if (garage->cars[selected].type == *(unsigned char *)&g_gtmenu_panel_flags)
                goto normal;
            gtmenu_clear_record_type((GtMenuRecord *)g_gtmenu_action_record);
            target = 0x8000001d;
            break;
        case 173: {
            int flags;
            RowCar *preview_car;
            if (selected < 0)
                goto missing;
            preview_car = &garage->cars[selected];
            id = preview_car->paint;
            base = preview_car->id;
            flags = preview_car->mods;
            color = GTMenuFindCarVariantIndex(id, preview_car->variant);
            value = preview_car->value;
            gtmenu_queue_car_preview((GTMenuCarPreviewView *)menu, 1, id, base, color, selected, (flags & ~0x1f00) != 0, flags, value);
            goto normal;
        }
        case 174:
            if (selected >= 0) {
                if (GTMenu_IsCarOutsideExclusionList(garage->cars[selected].id))
                    goto normal;
                gtmenu_clear_record_type((GtMenuRecord *)g_gtmenu_action_record);
                target = 0x8000001e;
            } else {
missing:
                gtmenu_clear_record_type((GtMenuRecord *)g_gtmenu_action_record);
                target = 0x80000002;
            }
            break;
        case 187:
            goto check;
        default:
normal:
            target = box[3];
        }
        PlayMenuSound(1);
        *(int *)(menu + 444) = target;
        *(int *)(menu + 448) = 0;
        menu[452] = 3;
        *(short *)(menu + 412) = MENU_TRANSITION_FRAMES;
        sound = 0;
    }
check:
    if ((box[2] >> 27) & 1) {
        name = (char *)(box + 3);
        if (!((box[2] >> 23) & 1) &&
            !((box[2] >> 22) & 1) && !((box[2] >> 21) & 1) && !((box[2] >> 20) & 1)) {
            if ((box[2] >> 30) & 1) {
                PlayMenuSound(1);
                strcpy(g_gtmenu_selected_event_name, name);
                {
                    struct Cursor *cursor;
                    struct SavedCursor *state = (struct SavedCursor *)g_overlay_transition_state;

                    state->mode = 3;
                    sound = 0;
                    cursor = (struct Cursor *)(menu + 764);
                    state->id = cursor->id;
                    { int saved = cursor->index; state->index = saved; }
                    menu[113] = 1;
                }
            } else {
                int expected;
                if (GTMenuHasLEventPrefix((unsigned)name)) {
                    ok = GTMenuCheckGroupPrerequisite((unsigned)name, &message);
                    expected = 1;
                } else {
                    ok = GTMenuCheckEventEntryEligibility(name, &message);
                    expected = 1;
                }
                if (ok != expected) {
                    PlayMenuSound(0);
                    sound = 0;
                    *(int *)(menu + 448) = 0;
                    *(int *)(menu + 444) = message;
                    menu[452] = 3;
                    *(short *)(menu + 412) = MENU_TRANSITION_FRAMES;
                } else {
                    PlayMenuSound(1);
                    strcpy(g_gtmenu_selected_event_name, name);
                    {
                        struct Cursor *cursor;
                        struct SavedCursor *state = (struct SavedCursor *)g_overlay_transition_state;

                        state->mode = 2;
                        sound = 0;
                        cursor = (struct Cursor *)(menu + 764);
                        state->id = cursor->id;
                        { int saved = cursor->index; state->index = saved; }
                        menu[113] = 1;
                    }
                }
            }
        }
    }
    if ((box[2] >> 28) & 1) {
        index = GTMenuGetWheelFilenameKey((char *)(box + 3));
        entry = &garage->cars[selected];
        color = GTMenuGetCarTable29Value(index, entry->id != entry->paint);
        PlayMenuSound(1);
        gtmenu_set_fixed_price_purchase_record((GtMenuRecord *)g_gtmenu_action_record, index);
        *(int *)(menu + 456) = index;
        menu[460] = 3;
        menu[461] = color;
        *(short *)(menu + 412) = MENU_TRANSITION_FRAMES;
        sound = 0;
    }
    switch (action) {
    case 3:
        gtmenu_reset_transaction_stage((GtMenuRecord *)g_gtmenu_action_record);
        *(int *)(menu + 504) = 1;
        *(int *)(menu + 444) = GTMenuGetCursorReturnTarget((menu + 764));
        *(int *)(menu + 448) = 0;
        menu[452] = 3;
        *(short *)(menu + 412) = MENU_TRANSITION_FRAMES;
        PlayMenuSound(1);
        break;
    case 2: {
        int *record = (int *)g_gtmenu_action_record;
        unsigned char *current = menu + 764;
        record[4] = GTMenuGetPreviewCarVariantCode((CarPaletteState *)(current + 40));
        target = gtmenu_execute_transaction_stage((GtMenuRecord *)record);
        if (!target) {
            *(int *)(menu + 504) = 1;
            target = GTMenuGetCursorReturnTarget(current);
        }
        *(int *)(menu + 444) = target;
        *(int *)(menu + 448) = 0;
        menu[452] = 3;
        *(short *)(menu + 412) = MENU_TRANSITION_FRAMES;
        PlayMenuSound(1);
        break;
    }
    case 16:
        *(int *)(menu + 504) = 1;
        if (gtmenu_reset_transaction_stage_and_check_sale((GtMenuRecord *)g_gtmenu_action_record)) {
            *(int *)(menu + 444) = gtmenu_get_record_car_id((GtMenuRecord *)(menu + 764));
        *(int *)(menu + 448) = 1;
        menu[452] = 3;
        *(short *)(menu + 412) = MENU_TRANSITION_FRAMES;
        } else {
            *(int *)(menu + 444) = GTMenuGetCursorReturnTarget((menu + 764));
        *(int *)(menu + 448) = 0;
        menu[452] = 3;
        *(short *)(menu + 412) = MENU_TRANSITION_FRAMES;
        }
        PlayMenuSound(1);
        break;
    case 18:
        *(int *)(menu + 444) = GTMenuGetCursorReturnTarget((menu + 764));
        *(int *)(menu + 448) = 1;
        menu[452] = 3;
        *(short *)(menu + 412) = MENU_TRANSITION_FRAMES;
        PlayMenuSound(1);
        break;
    case 157:
        id = GTMenu_SelectNextUpgradeValue();
        gtmenu_queue_car_preview((GTMenuCarPreviewView *)menu, 3, id, id, 0, -1, 0, 0, -1);
        *(short *)(menu + 412) = 4;
        PlayMenuSound(1);
        break;
    case 6:
        id = box[4];
        gtmenu_set_car_purchase_record((GtMenuRecord *)g_gtmenu_action_record, id, 0);
        gtmenu_queue_car_preview((GTMenuCarPreviewView *)menu, 1, id, id, 0, -1, 0, 0, -1);
        break;
    case 170:
        gtmenu_set_garage_car_record((GtMenuRecord *)g_gtmenu_action_record, g_gtmenu_box_a.selected);
        *(int *)(menu + 444) = gtmenu_evaluate_transaction_action((GtMenuRecord *)g_gtmenu_action_record);
        *(int *)(menu + 504) = 0;
        *(int *)(menu + 448) = 0;
        menu[452] = 3;
        *(short *)(menu + 412) = MENU_TRANSITION_FRAMES;
        PlayMenuSound(1);
        break;
    case 171:
        gtmenu_set_type7_record((GtMenuRecord *)g_gtmenu_action_record, g_gtmenu_box_a.selected);
        *(int *)(menu + 444) = gtmenu_evaluate_transaction_action((GtMenuRecord *)g_gtmenu_action_record);
        *(int *)(menu + 504) = 0;
        *(int *)(menu + 448) = 0;
        menu[452] = 3;
        *(short *)(menu + 412) = MENU_TRANSITION_FRAMES;
        PlayMenuSound(1);
        break;
    case 13:
        if (GTMenu_HasAtLeast50RacePrizes() && (selected + garage->cars)->value) {
            garage->extra -= 50;
            *(short *)(menu + 462) = 3;
            GTMenuStartFastPanelAnimation((GTMenuActionByteShortView *)(menu + 764));
            PlayMenuSound(1);
        } else
            PlayMenuSound(0);
        break;
    case 5:
        target = gtmenu_lookup_active_record_value((GtMenuRecord *)(menu + 764));
        if (target) {
            *(int *)(menu + 444) = target;
        *(int *)(menu + 448) = 0;
        menu[452] = 3;
        *(short *)(menu + 412) = MENU_TRANSITION_FRAMES;
            PlayMenuSound(1);
        } else
            PlayMenuSound(0);
        break;
    case 11:
        {
            struct Cursor *cursor;
            struct SavedCursor *state = (struct SavedCursor *)g_overlay_transition_state;

            state->mode = 0;
            cursor = (struct Cursor *)(menu + 764);
            state->id = cursor->id;
            { int saved = cursor->index; state->index = saved; }
            menu[113] = 1;
        }
        break;
    case 4:
        target = gtmenu_evaluate_transaction_action((GtMenuRecord *)g_gtmenu_action_record);
        if (target) {
            *(int *)(menu + 504) = 0;
            *(int *)(menu + 444) = target;
        *(int *)(menu + 448) = 0;
        menu[452] = 3;
        *(short *)(menu + 412) = MENU_TRANSITION_FRAMES;
            PlayMenuSound(1);
        } else
            PlayMenuSound(0);
        break;
    case 19:
        target = 0x8000002e;
        *(int *)(menu + 444) = target;
        *(int *)(menu + 448) = 0;
        menu[452] = 3;
        *(short *)(menu + 412) = MENU_TRANSITION_FRAMES;
        PlayMenuSound(1);
        break;
    case 149:
    case 150:
        if (direction)
            GTMenuCyclePreviewCarColor(menu + 804, 1);
        else
            GTMenuCyclePreviewCarColor(menu + 804, -1);
        PlayMenuSound(1);
        break;
    case 9:
    case 80:
        break;
    default:
        if ((unsigned)(action - 20) <= 50) {
            gtmenu_set_current_car_part_record((GtMenuRecord *)g_gtmenu_action_record, action - 20);
            *(int *)(menu + 444) = gtmenu_evaluate_transaction_action((GtMenuRecord *)g_gtmenu_action_record);
        *(int *)(menu + 504) = 0;
        *(int *)(menu + 448) = 0;
        menu[452] = 3;
        *(short *)(menu + 412) = MENU_TRANSITION_FRAMES;
                PlayMenuSound(1);
        } else {
            result = 0;
            if (sound)
                PlayMenuSound(0);
        }
    }
    return result;
}

}

GTLoadingMenu::GTLoadingMenu()
{
    m_async_draw = 1;
}

GTLoadingMenu::~GTLoadingMenu()
{
}

void GTLoadingMenu::on_start()
{
    psxViewLoop::on_start();
    setup_display(38);
#if GT2_VIDEO_PAL
    m_disp_rect.y = 4;
    m_disp_rect.h = 504;
#endif
    prim_buf_init(&m_prim_buf, g_gtmenu_prim_pool, 0x10000);
    ot_pool_init(&m_ot_pool, g_gtmenu_ot_mem, 9024);
    m_ot_layer.min_ot = 0;
    m_ot_layer.max_ot = 32;
    ot_pool_reset(&m_ot_pool);
    ot_pool_add_layer(&m_ot_pool, &m_ot_layer);
    m_countdown = 12;
}

int GTLoadingMenu::on_update()
{
    psxViewLoop::on_update();
    return --m_countdown >= 0;
}

void GTLoadingMenu::on_draw()
{
    ViewRect *r;

    psxViewLoop::on_draw();
    r = ot_add_fill_tile(m_ot_layer.ot, 0x02202020);
    r->w = 512;
    r->x = 0;
    r->y = 0;
    r->h = 480;
    gpu_alloc_draw_mode(m_ot_layer.ot, 64);
}

struct CursorImage {
    unsigned uv, size;
    unsigned short page;
};

struct CursorImage g_gtmenu_cursor_images[2] = {
    { 0x26250080, 0x00200018, 0x00000009 },
    { 0x26260098, 0x00200018, 0x00000009 },
};

unsigned g_gtmenu_icons_40x72[5][3] = {
    { 0x262700b0, 0x00480028, 0x00000009 },
    { 0x266400d8, 0x00480028, 0x00000009 },
    { 0x26652080, 0x00480028, 0x00000009 },
    { 0x266648a8, 0x00480028, 0x00000009 },
    { 0x266748d0, 0x00480028, 0x00000009 },
};
unsigned g_gtmenu_icons_24x24[5][3] = {
    { 0x26a46880, 0x00180018, 0x00000009 },
    { 0x26a58000, 0x00180018, 0x00000009 },
    { 0x26a68018, 0x00180018, 0x00000009 },
    { 0x26a78030, 0x00180018, 0x00000009 },
    { 0x26e48048, 0x00180018, 0x00000009 },
};
unsigned g_gtmenu_wide_icons_84px[6][3] = {
    { 0x66600000, 0x00330054, 0x00000018 },
    { 0x66610054, 0x00330054, 0x00000018 },
    { 0x666200a8, 0x00330054, 0x00000018 },
    { 0x66633300, 0x00330054, 0x00000018 },
    { 0x66a03354, 0x00320054, 0x00000018 },
    { 0x66a133a8, 0x00330054, 0x00000018 },
};
unsigned g_gtmenu_icons_40x26[7][3] = {
    { 0x66a26554, 0x001a0028, 0x00000018 },
    { 0x66a3657c, 0x001a0028, 0x00000018 },
    { 0x66e06600, 0x001a0028, 0x00000018 },
    { 0x66e16628, 0x001a0028, 0x00000018 },
    { 0x66e266a4, 0x001a0028, 0x00000018 },
    { 0x66e366cc, 0x001a0028, 0x00000018 },
    { 0x67207f50, 0x001a0028, 0x00000018 },
};
unsigned g_gtmenu_icon_40x24[3] = { 1730248568, 1572904, 24 };
#if GT2_US_GT_MODE || GT2_JP_GT_MODE
unsigned g_gtmenu_icon_16x20[7] = {
    0x67228000, 0x00140010, 0x00000018, 0x002c002c, 0x0027002b, 0x00290028, 0x0000002a,
};
#else
unsigned g_gtmenu_icon_16x20[3] = { 0x67228000, 0x00140010, 0x00000018 };
#endif
#if GT2_LOCALE_EU
short g_gtmenu_lang_tim[8] = { 44, 44, 43, 39, 40, 41, 42, 0 };
#endif

/* The retail linker rounds this unit's read-only contribution to eight
 * bytes relative to its start.  Subsection 1 follows even deferred RTTI. */
