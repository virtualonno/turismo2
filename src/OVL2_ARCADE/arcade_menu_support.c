#include "gt2_config.h"
#include <string.h>
#include "arcade_slot_data.h"
#include "arcade_record_flags.h"
#include "arcade_car_info.h"
#include "arcade_entry.h"
#include "arcade_menu_support.h"

void arcade_clear_state_halfword(unsigned int stateAddress)
{
    *(unsigned short *)(void *)stateAddress = 0;
}

extern unsigned char g_arcade_racing_prim_buffer[];
extern unsigned int g_volume_base_lba;
struct ArcadeLoader;
int get_asset_pack_size();
unsigned int volume_file_sector();

int arcade_update_menu_asset_pack_read(short *state, char *owner)
{
    struct ArcadeLoader *loader = (struct ArcadeLoader *)(owner + 548);
    char *dst = (char *)g_arcade_racing_prim_buffer;
#if GT2_EARLY_JP_ARCADE_LAYOUT
    unsigned int sector = g_volume_base_lba + volume_file_sector(8);
    unsigned int size = get_asset_pack_size(8);
#else
    unsigned int sector = g_volume_base_lba + volume_file_sector(12);
    unsigned int size = get_asset_pack_size(12);
#endif
    int ret = 1;
    int remaining;

    switch (*state) {
    case 0:
        if (owner[550]) {
            ret = 0;
            break;
        }
        owner[550] = 1;
        (*state)++;
    case 1:
        if (!arcade_start_buffer_read_if_idle(loader, dst, sector, size))
            break;
        (*state)++;
        break;
    case 2:
        switch (arcade_poll_loader(loader, &remaining)) {
        case 0:
            *state = 1;
            break;
        case 2:
            owner[550] = 0;
            (*state)++;
            break;
        }
        break;
    }
    return ret;
}

extern unsigned long *allocGradientQuad(unsigned long *ot);

void arcade_draw_menu_page(const int ownerAddress, int pageAddress, int drawContextAddress, int titleAnimationProgress)
{
    extern struct ArcadeFontTable g_arcade_title_font_table;
    extern void applyFontStyle(void *, void *);
    extern int measureSpacedText(void *, char *, int);
    extern void *menu_alloc_clip(void *, unsigned int);
    extern int drawSpacedText(void *, char *, int, int, int);
    extern unsigned long *gpu_alloc_draw_mode(unsigned long *, int);
    struct MenuSliderTextContext {
        int font[4];
        void *draw;
        unsigned int color;
    };
    struct Page {
        int pad0[2];
        void (*callback)(void *, void *);
        unsigned int color;
        char *title;
    };
    struct Owner {
        char pad[452];
        struct MenuSliderTextContext *text;
        struct Page *page;
    };
    struct Rect {
        short x, y, w, h;
    };
    struct GradientQuad {
        unsigned long color0;
        short x0, y0;
        unsigned long color1;
        short x1, y1;
        unsigned long color2;
        short x2, y2;
        unsigned long color3;
        short x3, y3;
    };
    struct Owner *const self = (struct Owner *)ownerAddress;
    struct Page *page = (struct Page *)pageAddress;
    char *ot = *(char **)(drawContextAddress + 8);
    struct MenuSliderTextContext *text = self->text;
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
        w = measureSpacedText(text, page->title, scale);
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
        quad->color0 = quad->color1 = r | (g << 8) | (b << 16) | 0x3a000000;
        quad->color2 = quad->color3 = 0;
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

extern struct ArcadeFlags g_arcade_movie_player_state;

void arcade_menu_forward_movie_command(unsigned int movieCommand, int commandParameter)
{
    ((void (*)(void *, unsigned int, int))arcade_send_movie_command)(&g_arcade_movie_player_state, movieCommand, commandParameter);
}

void arcade_menu_request_movie_stop(int arg)
{
    arcade_request_movie_stop(&g_arcade_movie_player_state, arg);
}

void arcade_menu_draw_movie_sprite(int unusedReceiver, int arg2, int arg3, int arg4, int arg5)
{
    ((void (*)(void *, int, int, int, int))arcade_draw_movie_sprite)(&g_arcade_movie_player_state, arg2, arg3, arg4, arg5);
}

extern int __vt_10ArcadeMenu;
int __23psxViewLoopDoubleBuffer();

void *arcade_construct_menu(void *menu)
{
    __23psxViewLoopDoubleBuffer(menu);
    *(unsigned int *)menu = (unsigned int)&__vt_10ArcadeMenu;
    return menu;
}

/* Per-player car and auxiliary models, file index and menu rendering work area. */
char g_arcade_car_load_buffers_0[2][0x6000] = { 0 };
#if GT2_STANDARD_LAYOUT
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
struct ArcadeStrip g_arcade_car_list_row_strip = { 0x377dc000, 256 | (24 << 16), 15 };
char g_arcade_title_context_buffer[0xa000] = { 0 };

#if GT2_US_ARCADE
short g_arcade_page6_pack_by_language[8] = { 23, 26, 25, 20, 21, 22, 24 };
short g_arcade_page28_pack_by_language[8] = { 15, 16, 15, 15, 15, 15, 15 };
#elif GT2_EARLY_JP_ARCADE_LAYOUT
short g_arcade_page6_pack_by_language[8] = { 18, 21, 20, 15, 16, 17, 19 };
short g_arcade_page28_pack_by_language[8] = { 11, 11, 11, 11, 11, 11, 11 };
#else
short g_arcade_page6_pack_by_language[8] = { 28, 31, 30, 25, 26, 27, 29 };
short g_arcade_page28_pack_by_language[8] = { 18, 21, 20, 15, 16, 17, 19 };
#endif
