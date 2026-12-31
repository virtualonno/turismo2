#include "menu/menu_draw.h"
#include "gt2_config.h"
#include "gt2_volume_ids.h"
#include <string.h>
#include "arcade/arcade_slot_data.h"
#include "arcade/arcade_record_flags.h"
#include "arcade/arcade_car_info.h"
#include "arcade/arcade_entry.h"
#include "arcade/arcade_menu_support.h"
#include "render/gradient_quad.h"
#include "rect.h"
#include "../arcade_internal.h"

enum {
    ARCADE_ASSET_READ_START = 0,
    ARCADE_ASSET_READ_WAIT = 1,
    ARCADE_ASSET_READ_POLL = 2,
    ARCADE_ASSET_POLL_WAITING = 0,
    ARCADE_ASSET_POLL_COMPLETE = 2
};

void arcade_clear_state_halfword(unsigned int stateAddress)
{
    *(unsigned short *)stateAddress = 0;
}

int arcade_update_menu_asset_pack_read(short *state, char *owner)
{
    struct ArcadeLoader *loader = (struct ArcadeLoader *)(owner + 548);
    char *dst = (char *)g_arcade_racing_prim_buffer;
    unsigned int sector = g_volume_base_lba + volume_file_sector(GT2_VOL_ARCADE_STREAM);
    unsigned int size = get_asset_pack_size(GT2_VOL_ARCADE_STREAM);
    int ret = 1;
    int remaining;

    switch (*state) {
    case ARCADE_ASSET_READ_START:
        if (owner[550]) {
            ret = 0;
            break;
        }
        owner[550] = 1;
        (*state)++;
    case ARCADE_ASSET_READ_WAIT:
        if (!arcade_start_buffer_read_if_idle(loader, dst, sector, size))
            break;
        (*state)++;
        break;
    case ARCADE_ASSET_READ_POLL:
        switch (arcade_poll_loader(loader, &remaining)) {
        case ARCADE_ASSET_POLL_WAITING:
            *state = ARCADE_ASSET_READ_WAIT;
            break;
        case ARCADE_ASSET_POLL_COMPLETE:
            owner[550] = 0;
            (*state)++;
            break;
        }
        break;
    }
    return ret;
}

void arcade_draw_menu_page(const int ownerAddress, int pageAddress, int drawContextAddress, int titleAnimationProgress)
{
    struct ArcadeMenuPageOwner *const self = (struct ArcadeMenuPageOwner *)ownerAddress;
    struct ArcadeMenuPageHeader *page = (struct ArcadeMenuPageHeader *)pageAddress;
    struct ArcadeDrawContextView { unsigned char before_ot[8]; char *ot; };
    char *ot = ((struct ArcadeDrawContextView *)drawContextAddress)->ot;
    struct ArcadeMenuTextStyle *text = self->text;
    char *ot_text = ot + 16;

    if (page == NULL)
        return;

    if (page->title != NULL) {
        int scale;
        int w;
        int x;
        int r, g, b;
        struct Rect *rect;
        unsigned int bg_color;
        char *ot_bg;
        struct GradientQuad *quad;

        applyFontStyle(text, &g_arcade_title_font_table);
        text->draw = ot_text;
        scale = 34 - (titleAnimationProgress >> 2);
        w = measureSpacedText((KeyText *)text, page->title, scale);
        r = (titleAnimationProgress * 245) >> 7;
        g = (titleAnimationProgress * 92) >> 7;
        b = (titleAnimationProgress * 25) >> 7;
        x = (352 - w) >> 1;
        rect = (struct Rect *)menu_alloc_clip(ot_text, r | (g << 8) | (b << 16));
        rect->x = x + 1;
        rect->y = 78;
        rect->w = w;
        rect->h = 2;
        r = (titleAnimationProgress * 245) >> 8;
        g = (titleAnimationProgress * 92) >> 8;
        b = (titleAnimationProgress * 25) >> 8;
        text->color = r | (g << 8) | (b << 16);
        drawSpacedText(text, page->title, x, 76, scale);
        text->color = 0;
        drawSpacedText(text, page->title, x + 3, 79, scale);

        bg_color = page->color;
        r = ((int)(bg_color & 0xff) * titleAnimationProgress) >> 7;
        g = ((int)((bg_color >> 8) & 0xff) * titleAnimationProgress) >> 7;
        b = ((int)((bg_color >> 16) & 0xff) * titleAnimationProgress) >> 7;
        w = (titleAnimationProgress * 45) >> 7;
        ot_bg = ot + 24;
        quad = (struct GradientQuad *)allocGradientQuad((unsigned long *)ot_bg);
        quad->top_left_color = quad->top_right_color = r | (g << 8) | (b << 16) | 0x3a000000;
        quad->bottom_left_color = quad->bottom_right_color = 0;
        quad->x0 = quad->x2 = 0;
        quad->x1 = quad->x3 = 352;
        quad->y0 = quad->y1 = 45 - w;
        quad->y2 = quad->y3 = 45 + w;
        gpu_alloc_draw_mode((unsigned long *)ot_bg, 544);
    }

    self->page = page;
    if (page->callback != NULL) {
        page->callback(self, (void *)drawContextAddress);
    }
}

void arcade_menu_forward_movie_command(unsigned int movieCommand, int commandParameter)
{
    arcade_send_movie_command((ArcadeSlot *)&g_arcade_movie_player_state, (int)movieCommand, commandParameter);
}

void arcade_menu_request_movie_stop(int arg)
{
    arcade_request_movie_stop(&g_arcade_movie_player_state, arg);
}

void arcade_menu_draw_movie_sprite(int unusedReceiver, int ot, int x, int y, int alpha)
{
    arcade_draw_movie_sprite((unsigned int)&g_arcade_movie_player_state, (unsigned int)ot, x, (unsigned int)y, alpha);
}

int *arcade_construct_menu(int *menu)
{
    __23psxViewLoopDoubleBuffer(menu);
    *(unsigned int *)menu = (unsigned int)&__vt_10ArcadeMenu;
    return menu;
}

/* Per-player car and auxiliary models, file index and menu rendering work area. */
char g_arcade_car_load_buffers_0[2][0x6000] = { 0 };
#if !GT2_QUIRK_CAR_BUFFERS_IN_BSS
char g_arcade_car_load_buffers_4[2][0x1000] = { 0 };
#endif
char g_arcade_regional_car_table_buffer[0x10000] = { 0 };

unsigned short g_arcade_car_load_parameters = 0;
unsigned short g_arcade_car_load_parameter_1 = 0x363c;
unsigned short arcade_model_size[2] = { 128, 128 };
unsigned short arcade_model_page = 15;
struct PanelImage g_arcade_car_icon_images[] = {
    { 0x363d0080, 36, 32, 15 },
    { 0x363e00a4, 36, 32, 15 },
    { 0x363f00c8, 36, 32, 15 },
    { 0x367c2080, 36, 32, 15 },
    { 0x367d20a4, 36, 32, 15 },
    { 0x367e20c8, 36, 32, 15 },
    { 0x367f4080, 36, 32, 15 },
    { 0x36bc40a4, 36, 32, 15 },
    { 0x36bd40c8, 36, 32, 15 },
    { 0x36be6080, 36, 32, 15 },
    { 0x36bf60a4, 36, 32, 15 },
    { 0x36fc60c8, 36, 32, 15 },
    { 0x36fd8000, 36, 32, 15 },
    { 0x36fe8024, 36, 32, 15 },
    { 0x36ff8048, 36, 32, 15 },
    { 0x373c806c, 36, 32, 15 },
    { 0x373d8090, 36, 32, 15 },
    { 0x373e80b4, 36, 32, 15 },
    { 0x373f80d8, 36, 32, 15 },
    { 0x377ca000, 36, 32, 15 },
};
struct CursorImage g_arcade_car_list_row_strip = { 0x377dc000, 256 | (24 << 16), 15 };
char g_arcade_title_context_buffer[0xa000] = { 0 };

short g_arcade_page6_pack_by_language[8] = GT2_VOL_ARCADE_PAGE6;
short g_arcade_page28_pack_by_language[8] = GT2_VOL_ARCADE_PAGE28;
