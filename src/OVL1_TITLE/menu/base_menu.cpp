/*
 * Title overlay BaseMenu page stack, ordering-table lifecycle, VSync draw loop,
 * and CD stream teardown helper (backing buffers live in title_buffers_data.c).
 */
#include "cd/cd_stream.h"
#include "movie/movie_pad_table.h"
#include "menu/menu_assets.h"
#include "render/view_clip.h"
#include "menu/menu_draw.h"
#include "../title_storage.h"
#include "../title_context.h"
#include "gt2_config.h"
#include "gt2_volume_ids.h"
#include "base_menu.h"
#include "compiler.h"

TitleOverlayHead g_title_overlay_head TITLE_BSS;
unsigned char g_title_ctx_state[4] TITLE_BSS;
BaseMenu *g_title_menu_ptr TITLE_BSS;
unsigned char *g_title_font_end TITLE_BSS;

void BaseMenu::draw_page(BaseMenuPage *page, MenuOtLayer *layer, int alpha)
{
    TitleTextCtx *ctx;
    unsigned int *ot;
    ctx = &g_title_text_ctx;
    ot = layer->ot + 4;

    if (page == 0) {
        return;
    }
    if (page->title != 0) {
        int scale;
        int width;
        int x;
        int gray;
        ViewRect *clip;
        unsigned int col;
        int r;
        int b;
        MenuGradQuad *quad;

        title_text_set_font(ctx, &g_title_font_0);
        ctx->ot = ot;
        scale = 34 - (alpha >> 2);
        width = title_text_width(ctx, page->title, scale);
        x = (352 - width) >> 1;
        clip = (ViewRect *)menu_alloc_clip(ot, (alpha * 242) >> 7);
        gray = (alpha * 102) >> 7;
        clip->x = x + 1;
        clip->y = 92;
        clip->w = width;
        clip->h = 2;
        ctx->color = gray | (gray << 8) | (gray << 16);
        title_text_draw(ctx, page->title, x, 90, scale);
        ctx->color = 0;
        title_text_draw(ctx, page->title, x + 3, 93, scale);

        col = page->banner_color;
        r = ((int)(col & 0xff) * alpha) >> 7;
        gray = ((int)((col >> 8) & 0xff) * alpha) >> 7;
        b = ((int)((col >> 16) & 0xff) * alpha) >> 7;
        width = (alpha * 48) >> 7;
        quad = menu_alloc_grad_quad(ot);
        quad->top_left_color = quad->top_right_color = r | (gray << 8) | (b << 16) | 0x3a000000;
        quad->bottom_left_color = quad->bottom_right_color = 0;
        quad->x0 = quad->x2 = 0;
        quad->x1 = quad->x3 = 352;
        quad->y0 = quad->y1 = 48 - width;
        quad->y2 = quad->y3 = width + 48;
        menu_add_tpage(ot, 544);
    }
    m_cur_page = page;
    if (page->on_draw != 0) {
        page->on_draw(layer);
    }
}

BaseMenu::BaseMenu()
{
}

BaseMenu::~BaseMenu()
{
}

void BaseMenu::set_root_page(BaseMenuPage *page)
{
    m_page_sp = 0;
    m_page_stack[0] = page;
}

void BaseMenu::on_start()
{
    int font_size;

    psxViewLoop::on_start();
    m_flag_21c = 0;
    setup_display(100);
#if GT2_VIDEO_PAL
    m_disp_rect.y = 16;
    m_disp_rect.h = 480;
#endif
    prim_buf_init(&m_prim_buf, g_title_prim_mem, 0x10000);
    ot_pool_init(&m_ot_pool, g_title_ot_mem, 0x10a40);
    m_ot_layer[0].id = 0;
    m_ot_layer[0].count = 4;
    m_ot_layer[2].id = 1;
    m_ot_layer[2].count = 32;
    m_ot_layer[3].id = 2;
    m_ot_layer[3].count = 32;
    m_ot_layer[4].id = 3;
    m_ot_layer[4].count = 4192;
    m_ot_layer[5].id = 4;
    m_ot_layer[5].count = 4192;
    m_ot_layer[1].id = 5;
    m_ot_layer[1].count = 4;
    ot_pool_reset(&m_ot_pool);
    ot_pool_add_layer(&m_ot_pool, &m_ot_layer[0]);
    ot_pool_add_layer(&m_ot_pool, &m_ot_layer[2]);
    ot_pool_add_layer(&m_ot_pool, &m_ot_layer[3]);
    ot_pool_add_layer(&m_ot_pool, &m_ot_layer[4]);
    ot_pool_add_layer(&m_ot_pool, &m_ot_layer[5]);
    ot_pool_add_layer(&m_ot_pool, &m_ot_layer[1]);
    m_cb_active = 0;
    font_size = arcade_load_asset_pack(g_title_font_pack, GT2_VOL_MENU_FONT);
    font_size = (font_size + 3) & ~3;
    g_title_font_end = (unsigned char *)g_title_font_pack + font_size;
    g_title_menu_ptr = this;
    title_text_init(&g_title_text_ctx, 30);
    g_title_text_ctx.flag = 1;
    g_title_font_0.attr0 = 12;
    g_title_font_0.attr1 = 0;
    g_title_font_1.attr0 = 7;
    g_title_font_1.attr1 = 0;
    g_title_font_2.attr0 = 5;
    g_title_font_2.attr1 = 0;
    g_title_font_3.attr0 = 3;
    g_title_font_3.attr1 = 0;
    g_title_font_0.ptr0 = (unsigned char *)g_title_font_pack + g_title_font_pack[1];
    g_title_font_0.ptr1 = (unsigned char *)g_title_font_pack + g_title_font_pack[2];
    g_title_font_1.ptr0 = (unsigned char *)g_title_font_pack + g_title_font_pack[3];
    g_title_font_1.ptr1 = (unsigned char *)g_title_font_pack + g_title_font_pack[4];
    g_title_font_2.ptr0 = (unsigned char *)g_title_font_pack + g_title_font_pack[5];
    g_title_font_2.ptr1 = (unsigned char *)g_title_font_pack + g_title_font_pack[6];
    g_title_font_3.ptr0 = (unsigned char *)g_title_font_pack + g_title_font_pack[7];
    g_title_font_3.ptr1 = (unsigned char *)g_title_font_pack + g_title_font_pack[8];
    movie_pad_init(&m_pad[0], 0, g_movie_pad_table);
    movie_pad_init(&m_pad[1], 1, g_movie_pad_table);
    pad_source_reset_buttons(GT2_ADDR(&m_pad[0]));
    pad_source_reset_buttons(GT2_ADDR(&m_pad[1]));
    title_ctx_init(g_title_ctx_state);
    g_title_overlay_head.work.textures = (TextureState *)g_title_ctx_buf;
    title_ctx_setup(g_title_ctx_buf, 352, 0, 128, 480, 352, 481);
    m_prev_page = 0;
    m_trans_timer = 0;
    m_cur_page = m_page_stack[m_page_sp];
    if (m_page_stack[m_page_sp]->on_enter != 0) {
        m_page_stack[m_page_sp]->on_enter(0);
    }
}

int BaseMenu::on_update()
{
    int ret = 1;
    int cmd;

    psxViewLoop::on_update();
    m_update_cnt++;
    movie_pad_poll((char *)m_pad[0].state, (unsigned int *)&m_pad_out[0]);
    movie_pad_poll((char *)m_pad[1].state, (unsigned int *)&m_pad_out[1]);
    title_ctx_tick(g_title_ctx_state);
    if (m_cb_active != 0) {
        m_cb_active = m_cb(m_cb_arg, 1, 1);
    }
    if (m_trans_timer > 0) {
        m_trans_timer--;
        if (m_trans_timer > 0) {
            BaseMenuPage *prev = m_prev_page;
            m_cur_page = prev;
            if (prev != 0 && prev->on_tick != 0) {
                prev->on_tick(0);
            }
        }
    }
    m_cur_page = m_page_stack[m_page_sp];
    cmd = 0;
    if (m_page_stack[m_page_sp]->on_tick != 0) {
        cmd = m_page_stack[m_page_sp]->on_tick(1);
    }
    switch (cmd) {
    case 0:
        break;
    case 1:
        m_cur_page = m_page_stack[m_page_sp];
        if (m_page_stack[m_page_sp]->on_enter != 0) {
            m_page_stack[m_page_sp]->on_enter(0);
        }
        m_trans_timer = MENU_TRANS_FRAMES;
        m_trans_dir = 0;
        break;
    case 2:
        if (pop_page() < 0) {
            return ret;
        }
        m_cur_page = m_page_stack[m_page_sp];
        if (m_page_stack[m_page_sp]->on_enter != 0) {
            m_page_stack[m_page_sp]->on_enter(1);
        }
        m_trans_timer = MENU_TRANS_FRAMES;
        m_trans_dir = 1;
        break;
    case 3:
    case 4:
        ret = 0;
        break;
    }
    return ret;
}

void BaseMenu::calc_page_rects(ViewRect *cur_rect, ViewRect *prev_rect)
{
    prev_rect->w = 352;
    cur_rect->w = 352;
    prev_rect->h = 480;
    cur_rect->h = 480;
    if (m_trans_dir == 0) {
        prev_rect->x = 0;
        cur_rect->x = 0;
        cur_rect->y = (m_trans_timer * 200) / MENU_TRANS_FRAMES;
        prev_rect->y = ((m_trans_timer - MENU_TRANS_FRAMES) * 80) / MENU_TRANS_FRAMES;
    } else {
        prev_rect->x = 0;
        cur_rect->x = 0;
        prev_rect->y = ((MENU_TRANS_FRAMES - m_trans_timer) * 80) / MENU_TRANS_FRAMES;
        cur_rect->y = (-m_trans_timer * 200) / MENU_TRANS_FRAMES;
    }
}

void BaseMenu::on_draw()
{
    ViewRect cur_rect;
    ViewRect prev_rect;
    int alpha;

    psxViewLoop::on_draw();
    calc_page_rects(&cur_rect, &prev_rect);
    alpha = (m_trans_timer << 7) / MENU_TRANS_FRAMES;
    if (m_trans_timer > 0) {
        draw_page(m_prev_page, &m_ot_layer[3], alpha);
        ot_layer_set_clip((ViewOtLayer *)&m_ot_layer[3], &prev_rect);
    }
    draw_page(m_page_stack[m_page_sp], &m_ot_layer[2], 128 - alpha);
    ot_layer_set_clip((ViewOtLayer *)&m_ot_layer[2], &cur_rect);
    {
        ViewRect *r = (ViewRect *)menu_alloc_clip(m_ot_layer[1].ot, 0);
        r->x = 0;
        r->y = 0;
        r->w = 352;
        r->h = 480;
    }
    m_last_frame_cnt = g_title_frame_cnt;
}

void BaseMenu::push_page(BaseMenuPage *page)
{
    m_prev_page = m_page_stack[m_page_sp];
    m_page_sp++;
    m_page_stack[m_page_sp] = page;
}

int BaseMenu::pop_page()
{
    if (m_page_sp <= 0) {
        return -1;
    }
    m_prev_page = m_page_stack[m_page_sp];
    return --m_page_sp;
}

void BaseMenu::on_end()
{
    psxViewLoopDoubleBuffer::on_end();
    movie_pad_close(&m_pad[0]);
    movie_pad_close(&m_pad[1]);
}

void BaseMenu::on_pre_update()
{
    psxViewLoop::on_pre_update();
    if (m_cb_active != 0) {
        m_cb_active = m_cb(m_cb_arg, 1, 0);
    }
    title_ctx_pre_update(g_title_overlay_head.work.textures);
}

int BaseMenu::set_callback(int (*cb)(void *, int, int), void *arg)
{
    if (m_cb_active != 0) {
        return 0;
    }
    m_cb_active = 1;
    m_cb = cb;
    m_cb_arg = arg;
    return 1;
}

void BaseMenu::cancel_callback()
{
    if (m_cb_active != 0) {
        m_cb(m_cb_arg, 0, 2);
        m_cb_active = 0;
    }
}

void BaseMenu::set_mode_flag()
{
    view_loop_set_flag(this, 1);
}

void base_menu_stop_cd_stream(int)
{
    cd_stream_stop();
}

TitleFontSlot g_title_font_3 PSX_COMMON;
