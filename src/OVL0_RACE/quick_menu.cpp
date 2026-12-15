#include "gt2_config.h"
#include "arcade_race_loop.h"

#include <sys/types.h>
#include <libgte.h>
#include <libgpu.h>

extern "C" {
void gpu_upload_tim_block_to_rect(u_long *p, RECT *r);
void cd_stream_play_track(int arg, int flag);
void cd_stream_stop(void);
int race_uses_first_quick_menu_image(void);
int race_uses_second_quick_menu_image(void);
}

extern RaceGameState g_game_state;
extern unsigned char g_movie_pad_table[];
extern void *g_race_ctx_ptr;
extern QuickMenu *g_race_tail_menu;
extern unsigned char g_race_message_auxiliary_state[];
extern unsigned char g_quick_menu_ot_pool_buffer[];
extern u_long g_car_resource_workspace[];
extern unsigned char g_race_title_ctx_buffer[];
extern unsigned int g_arcade_frame_counter;

extern unsigned int g_volume_base_lba;
extern unsigned char g_pre_quick_menu_prim_buffer[];
extern "C" unsigned int get_asset_pack_size(unsigned int id);
extern "C" unsigned int volume_file_sector(int id);
extern "C" void race_request_reset(PreQuickMenuReq *req);
extern "C" void race_request_issue(PreQuickMenuReq *req, void *buf, unsigned int sector, unsigned int size);
extern "C" int race_request_poll_cd_stream(PreQuickMenuReq *);
extern unsigned char g_race_menu_asset_buffer[];
extern unsigned char *g_race_result_state;
struct MenuDataPair { unsigned char *first, *second; unsigned char count, index; };
extern "C" {
struct MenuDataPair g_race_font_large __attribute__((common));
struct MenuDataPair g_race_font_body __attribute__((common));
struct MenuDataPair g_race_font_medium __attribute__((common));
struct MenuDataPair g_race_font_small __attribute__((common));
}

void gpu_upload_tim_pixels_to_texture_page(u_long *tim, int tpage)
{
    u_long *p = tim + 2;
    RECT rect;

    if ((tim[1] >> 3) & 1) {
        p = (u_long *)((char *)p + *p);
    }
    rect.x = (tpage & 0xf) << 6;
    rect.y = (tpage & 0x10) << 4;
    rect.w = ((u_short *)p)[4];
    rect.h = ((u_short *)p)[5];
    gpu_upload_tim_block_to_rect(p, &rect);
}

void QuickMenu::draw_page(BaseMenuPage *page, MenuOtLayer *layer, int alpha, int zoom)
{
    TitleTextCtx *ctx;
    unsigned int *ot;
    ot = layer->ot + 4;
    TitleTextCtx text;

    if (page == 0) {
        return;
    }

    int scale;
    int width;
    int gray;
    ViewRect *clip;
    unsigned int col;
    MenuGradQuad *quad;

    if (page->title != 0) {
        title_text_init(&text, 6);
        title_text_set_font(&text, (TitleFontSlot *)&g_race_font_large);
        ctx = &text;
        ctx->ot = ot;
        scale = 2;
        if (zoom) {
            scale = 34 - (alpha >> scale);
        }
        width = title_text_width(ctx, page->title, scale);
        int x = (352 - width) >> 1;
        clip = menu_alloc_clip(ot, (alpha * 255) >> 7);
        gray = (alpha * 102) >> 7;
        clip->x = x + 1;
        clip->y = 78;
        clip->w = width;
        clip->h = 2;
        ctx->color = gray | (gray << 8) | (gray << 16);
        title_text_draw(ctx, page->title, x, 76, scale);
        ctx->color = 0;
        title_text_draw(ctx, page->title, x + 2, 79, scale);
    }
    {
        col = page->banner_color;
        scale = ((int)(col & 0xff) * alpha) >> 7;
        gray = ((int)((col >> 8) & 0xff) * alpha) >> 7;
        int blue = ((int)((col >> 16) & 0xff) * alpha) >> 7;
        width = (alpha * 45) >> 7;
        quad = menu_alloc_grad_quad(ot);
        int rgb = scale | (gray << 8);
        quad->col0 = quad->col1 = rgb | (blue << 16) | 0x3a000000;
        quad->x1 = quad->x3 = 352;
        quad->y0 = quad->y1 = 45 - width;
        quad->col2 = quad->col3 = 0;
        quad->x0 = quad->x2 = 0;
        quad->y2 = quad->y3 = width + 45;
        menu_add_tpage(ot, 544);
    }
    m_cur_page = page;
    if (page->on_draw != 0) {
        page->on_draw(layer);
    }

}

QuickMenu::QuickMenu()
{
}

QuickMenu::~QuickMenu()
{
}

void QuickMenu::set_menu(void *desc)
{
    m_page_sp = 0;
    m_page_stack[0] = (BaseMenuPage *)desc;
}

static inline void quick_menu_set_choice(QuickMenu *m, int c)
{
    m->m_choice = c;
}

void QuickMenu::on_start()
{
    TitleTextCtx *ctx;

    psxViewLoop::on_start();
    g_race_tail_menu = this;
    quick_menu_set_choice(this, 2);
    setup_display(100);
#if GT2_VIDEO_PAL
    m_disp_rect.y = 16;
    m_disp_rect.h = 480;
#endif
    prim_buf_init(&m_prim_buf, g_car_resource_workspace, 0x10000);
    ot_pool_init(&m_ot_pool, g_quick_menu_ot_pool_buffer, 0x13b0);
    m_ot_layer[0].id = 0;
    m_ot_layer[0].count = 2;
    m_ot_layer[1].id = 1;
    m_ot_layer[1].count = 32;
    m_ot_layer[2].id = 2;
    m_ot_layer[2].count = 32;
    m_ot_layer[4].id = 3;
    m_ot_layer[4].count = 280;
    m_ot_layer[5].id = 4;
    m_ot_layer[5].count = 280;
    m_ot_layer[3].id = 5;
    m_ot_layer[3].count = 4;
    ot_pool_reset(&m_ot_pool);
    ot_pool_add_layer(&m_ot_pool, &m_ot_layer[0]);
    ot_pool_add_layer(&m_ot_pool, &m_ot_layer[1]);
    ot_pool_add_layer(&m_ot_pool, &m_ot_layer[2]);
    ot_pool_add_layer(&m_ot_pool, &m_ot_layer[4]);
    ot_pool_add_layer(&m_ot_pool, &m_ot_layer[5]);
    ot_pool_add_layer(&m_ot_pool, &m_ot_layer[3]);
    m_cb_active = 0;
    movie_pad_init(&m_pad[0], 0, g_movie_pad_table);
    movie_pad_init(&m_pad[1], 1, g_movie_pad_table);
    pad_source_reset_buttons(&m_pad[0]);
    pad_source_reset_buttons(&m_pad[1]);
    title_ctx_init(g_race_message_auxiliary_state);
    ctx = &m_text_ctx;
    title_text_init(ctx, 6);
    ctx->flag = 1;
    g_race_ctx_ptr = g_race_title_ctx_buffer;
    title_ctx_setup(g_race_title_ctx_buffer, 352, 0, 128, 480, 352, 481);
    m_prev_page = 0;
    m_trans_timer = 0;
    m_cur_page = m_page_stack[m_page_sp];
    if (m_page_stack[m_page_sp]->on_enter != 0) {
        m_page_stack[m_page_sp]->on_enter(0);
    }
    m_frame_cnt_23c = 0;
    m_last_frame_cnt = 0;
}

extern "C" void update_input_slot_codes(short *);
int QuickMenu::on_update()
{
    int running = 1;
    int action;
    psxViewLoop::on_update();
    m_update_cnt++;
    movie_pad_poll(m_pad[0].state, &m_pad_out[0]);
    movie_pad_poll(m_pad[1].state, &m_pad_out[1]);
    update_input_slot_codes((short *)g_race_message_auxiliary_state);
    m_frame_cnt_23c++;
    if (m_cb_active)
        m_cb_active = m_cb(m_cb_arg, 1, 1);
    if (m_trans_timer > 0) {
        m_trans_timer--;
        if (m_trans_timer > 0) {
            BaseMenuPage *prev = m_prev_page;
            m_cur_page = prev;
            if (prev && prev->on_tick)
                prev->on_tick(0);
        }
    }
    m_cur_page = m_page_stack[m_page_sp];
    action = 0;
    if (m_page_stack[m_page_sp]->on_tick)
        action = m_page_stack[m_page_sp]->on_tick(1);
    switch (action) {
    case 0:
        break;
    case 6:
        m_cur_page = m_page_stack[m_page_sp];
        if (m_page_stack[m_page_sp]->on_enter)
            m_page_stack[m_page_sp]->on_enter(0);
        m_trans_timer = MENU_TRANS_FRAMES;
        m_trans_dir = 2;
        break;
    case 5:
        m_cur_page = m_page_stack[m_page_sp];
        if (m_page_stack[m_page_sp]->on_enter)
            m_page_stack[m_page_sp]->on_enter(0);
        m_trans_timer = MENU_TRANS_FRAMES;
        m_trans_dir = 3;
        break;
    case 1:
        m_cur_page = m_page_stack[m_page_sp];
        if (m_page_stack[m_page_sp]->on_enter)
            m_page_stack[m_page_sp]->on_enter(0);
        m_trans_timer = MENU_TRANS_FRAMES;
        m_trans_dir = 0;
        break;
    case 2:
        if (pop_page() < 0) return running;
        m_cur_page = m_page_stack[m_page_sp];
        if (m_page_stack[m_page_sp]->on_enter)
            m_page_stack[m_page_sp]->on_enter(1);
        m_trans_timer = MENU_TRANS_FRAMES;
        m_trans_dir = 1;
        break;
    case 3:
    case 4:
        running = 0;
        break;
    }
    return running;
}

void QuickMenu::calc_page_rects(ViewRect *cur_rect, ViewRect *prev_rect)
{
    prev_rect->w = 352;
    cur_rect->w = 352;
    prev_rect->h = 480;
    cur_rect->h = 480;
    switch (m_trans_dir) {
    case 2:
        prev_rect->y = 0;
        cur_rect->y = 0;
        cur_rect->x = (m_trans_timer * 200) / MENU_TRANS_FRAMES;
        prev_rect->x = ((m_trans_timer - MENU_TRANS_FRAMES) * 100) / MENU_TRANS_FRAMES;
        break;
    case 3:
        prev_rect->y = 0;
        cur_rect->y = 0;
        prev_rect->x = ((MENU_TRANS_FRAMES - m_trans_timer) * 100) / MENU_TRANS_FRAMES;
        cur_rect->x = (-m_trans_timer * 200) / MENU_TRANS_FRAMES;
        break;
    case 0:
        prev_rect->x = 0;
        cur_rect->x = 0;
        cur_rect->y = (m_trans_timer * 200) / MENU_TRANS_FRAMES;
        prev_rect->y = ((m_trans_timer - MENU_TRANS_FRAMES) * 80) / MENU_TRANS_FRAMES;
        break;
    case 1:
    default:
        prev_rect->x = 0;
        cur_rect->x = 0;
        prev_rect->y = ((MENU_TRANS_FRAMES - m_trans_timer) * 80) / MENU_TRANS_FRAMES;
        cur_rect->y = (-m_trans_timer * 200) / MENU_TRANS_FRAMES;
        break;
    }
}

void QuickMenu::on_draw()
{
    ViewRect cur_rect;
    ViewRect prev_rect;
    int alpha;

    psxViewLoop::on_draw();
    calc_page_rects(&cur_rect, &prev_rect);
    alpha = (m_trans_timer << 7) / MENU_TRANS_FRAMES;
    if (m_trans_timer > 0) {
        BaseMenuPage *prev = m_prev_page;
        draw_page(prev, &m_ot_layer[2], alpha, 0);
        ot_layer_set_rect(&m_ot_layer[2], &prev_rect);
    }
    {
        BaseMenuPage *cur = m_page_stack[m_page_sp];
        draw_page(cur, &m_ot_layer[1], 128 - alpha, 1);
    }
    ot_layer_set_rect(&m_ot_layer[1], &cur_rect);
    {
        ViewRect *r = menu_alloc_clip(m_ot_layer[3].ot, 0);
        r->x = 0;
        r->y = 0;
        r->w = 352;
        r->h = 480;
    }
    m_last_frame_cnt = g_arcade_frame_counter;
}

void QuickMenu::on_end()
{
    psxViewLoopDoubleBuffer::on_end();
    movie_pad_close(&m_pad[0]);
    movie_pad_close(&m_pad[1]);
}

PreQuickMenuIO::PreQuickMenuIO()
{
}

PreQuickMenuIO::~PreQuickMenuIO()
{
}

void PreQuickMenuIO::on_start()
{
#if GT2_EARLY_JP_ARCADE_LAYOUT
    const int image = 9;
#else
    const int image = 13;
#endif
    psxViewLoop::on_start();
    get_asset_pack_size(image);
    u_long *buf = g_car_resource_workspace;
#if GT2_US_ARCADE
    get_asset_pack_size(42);
#elif GT2_EARLY_JP_ARCADE_LAYOUT
    get_asset_pack_size(32);
#else
    get_asset_pack_size(57);
#endif
    setup_display(1);
    prim_buf_init(&m_prim_buf, g_pre_quick_menu_prim_buffer, 0x1002);
    ot_pool_init(&m_ot_pool, g_quick_menu_ot_pool_buffer, 0x13b0);
    m_ot_layer.id = 0;
    m_ot_layer.count = 2;
    ot_pool_reset(&m_ot_pool);
    ot_pool_add_layer(&m_ot_pool, &m_ot_layer);
    if (!m_flag_87) {
        race_request_reset(&m_req);
        unsigned int sector = g_volume_base_lba + volume_file_sector(image);
        race_request_issue(&m_req, buf, sector, get_asset_pack_size(image));
    }
    m_step = 0;
    m_flag_85 = 0;
    m_flag_86 = 0;
    m_frame_cnt = 0;
}

extern "C" int race_uses_first_quick_menu_image(void)
{
    int ret = 0;

    switch (g_game_state.get_config()->race_type) {
    case 1:
    case 6:
    case 7:
    case 8:
    case 9:
    case 10:
        ret = 1;
        break;
    }
    return ret;
}

extern "C" int race_uses_second_quick_menu_image(void)
{
    return g_game_state.get_config()->race_type == 3;
}

extern "C" void loadFontTexturePage(int);
extern "C" void gpu_submit_vram_move(void *);
extern "C" void gpu_dma_sync(void);
void PreQuickMenuIO::on_pre_update()
{
    struct Move { u_long tag; short x, y; RECT src; } move;
    switch (m_flag_87) {
    case 1:
        loadFontTexturePage(6);
        move.x = 512;
        move.y = 0;
        move.src.x = 320;
        move.src.y = 256;
        move.src.w = 64;
        move.src.h = 256;
        gpu_submit_vram_move(&move);
        gpu_dma_sync();
        break;
    case 0:
        if (!m_frame_cnt) {
            move.x = 0;
            move.y = 0;
            move.src.x = 0;
            move.src.y = VIEW_SCREEN_HEIGHT_240;
            move.src.w = 320;
            move.src.h = VIEW_SCREEN_HEIGHT_240;
            gpu_submit_vram_move(&move);
            gpu_dma_sync();
            move.x = 320;
            move.y = 256;
            move.src.x = 512;
            move.src.y = 0;
            move.src.w = 64;
            move.src.h = 256;
            gpu_submit_vram_move(&move);
            gpu_dma_sync();
        }
        if ((!*(signed char *)&m_flag_85 & (m_step > 0))) {
            u_long *tim = g_car_resource_workspace;
            u_long *p = tim + 2;
            RECT rect;
            if ((tim[1] >> 3) & 1)
                p = (u_long *)((char *)p + *p);
            rect.x = 384;
            rect.y = 0;
            rect.w = ((u_short *)p)[4];
            rect.h = ((u_short *)p)[5];
            gpu_upload_tim_block_to_rect(p, &rect);
            m_flag_85 = 1;
        }
        if (race_uses_first_quick_menu_image() && (!*(signed char *)&m_flag_86 & (m_step >= 4))) {
            gpu_upload_tim_pixels_to_texture_page(g_car_resource_workspace, 22);
            m_flag_86 = 1;
        }
        if (race_uses_second_quick_menu_image() && (!*(signed char *)&m_flag_86 & (m_step >= 4))) {
            gpu_upload_tim_pixels_to_texture_page(g_car_resource_workspace, 22);
            m_flag_86 = 1;
        }
        break;
    }
}

int PreQuickMenuIO::on_update()
{
#if GT2_EARLY_JP_ARCADE_LAYOUT
    const int menuFile = 10, firstImage = 32, secondImage = 31;
#elif GT2_US_ARCADE
    const int menuFile = 14, firstImage = 42, secondImage = 41;
#else
    const int menuFile = 14, firstImage = 57, secondImage = 56;
#endif
    int ret = 1;
    unsigned char *buf = g_race_menu_asset_buffer;
    psxViewLoop::on_update();
    ++m_frame_cnt;
    switch (m_flag_87) {
    case 1:
        return 0;
    case 0:
        if (!race_request_poll_cd_stream(&m_req)) {
            switch (m_step) {
            case 0: {
                unsigned sector = g_volume_base_lba + volume_file_sector(menuFile);
                race_request_issue(&m_req, g_race_menu_asset_buffer, sector, get_asset_pack_size(menuFile));
                break;
            }
            case 1: {
                g_race_font_large.count = 12;
                g_race_font_large.index = 0;
                g_race_font_body.count = 7;
                g_race_font_body.index = 0;
                g_race_font_medium.count = 5;
                g_race_font_medium.index = 0;
                g_race_font_small.count = 4;
                g_race_font_small.index = 0;
                g_race_font_large.first = buf + ((unsigned *)buf)[1];
                g_race_font_large.second = buf + ((unsigned *)buf)[2];
                g_race_font_body.first = buf + ((unsigned *)buf)[3];
                g_race_font_body.second = buf + ((unsigned *)buf)[4];
                g_race_font_medium.first = buf + ((unsigned *)buf)[5];
                g_race_font_medium.second = buf + ((unsigned *)buf)[6];
                g_race_font_small.first = buf + ((unsigned *)buf)[7];
                g_race_font_small.second = buf + ((unsigned *)buf)[8];
                g_race_result_state = (unsigned char *)(((unsigned)g_race_menu_asset_buffer + get_asset_pack_size(menuFile) + 3) & ~3);
                break;
            }
            case 2:
                if (!*(signed char *)&m_flag_85)
                    goto wait;
                if (race_uses_first_quick_menu_image()) {
                    unsigned sector = g_volume_base_lba + volume_file_sector(firstImage);
                    race_request_issue(&m_req, g_car_resource_workspace, sector, get_asset_pack_size(firstImage));
                } else if (race_uses_second_quick_menu_image()) {
                    unsigned sector = g_volume_base_lba + volume_file_sector(secondImage);
                    race_request_issue(&m_req, g_car_resource_workspace, sector, get_asset_pack_size(secondImage));
                }
                break;
            case 3:
                break;
            case 4:
                if (!(race_uses_first_quick_menu_image())) {
                    if (!race_uses_second_quick_menu_image())
                        break;
                }
                if (!*(signed char *)&m_flag_86)
                    goto wait;
                break;
            default:
                goto wait;
            }
            ++m_step;
        }
wait:
        if (m_frame_cnt > 66) {
            m_frame_cnt = 66;
            if (m_step == 5)
                ret = 0;
        }
        break;
    }
    return ret;
}

void PreQuickMenuIO::on_draw()
{
    psxViewLoop::on_draw();
    if (m_flag_87 == 0) {
        ViewRect *r = menu_alloc_clip(m_ot_layer.ot, 0x02080810);
        r->w = 320;
        r->x = 0;
        r->y = 0;
        r->h = VIEW_SCREEN_HEIGHT_240;
        menu_add_tpage(m_ot_layer.ot, 64);
    }
}

void PreQuickMenuIO::on_end()
{
    psxViewLoopDoubleBuffer::on_end();
}

extern "C" void call_cd_stream_play_track(int arg)
{
    cd_stream_play_track(arg, 1);
}

extern "C" void call_cd_stream_stop(void)
{
    cd_stream_stop();
}
