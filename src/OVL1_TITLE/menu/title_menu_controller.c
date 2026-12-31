#include "save/save_block.h"
#include "menu/menu_draw.h"
#include "../title_storage.h"
#include "render/vector_copy.h"
#include "../title_context.h"
#include "title_ui/title_page_data.h"
#include "race/race_game_state.h"
#include "gt2_config.h"
#include "menu/global_text.h"
#include "gt2_text_layout.h"
#include "gt2_timing.h"
#include "title_ui/title_fade.h"
#include "title_ui/title_text_draw.h"
#include "title/title_replay_controls.h"
#include "title_ui/title_menu_controls.h"
#include "race_ui/race_hud_display.h"
#include "menu/menu_list_api.h"
#include "title_ui/title_glyph_quad.h"
#include "audio/sound_driver.h"
#include <string.h>
#include <sys/types.h>
#include <libgte.h>
#include <libgpu.h>
#include "title_ui/title_row_state.h"
#include "title/title_entry_callbacks.h"
#include "title_ui/title_menu_controller.h"
#define TITLE_FPS GT2_REFRESH_HZ

enum {
 TITLE_LANGUAGE_EVENT_OPEN=0,TITLE_LANGUAGE_EVENT_MOVE_LEFT=2,TITLE_LANGUAGE_EVENT_MOVE_RIGHT=4,TITLE_LANGUAGE_EVENT_CONFIRM=6,TITLE_LANGUAGE_EVENT_CANCEL=8,TITLE_LANGUAGE_SELECTION_CANCEL=-1,TITLE_LANGUAGE_SELECTION_IDLE=-2,TITLE_LANGUAGE_SELECTION_CHANGED=-3,TITLE_LANGUAGE_SELECTION_COMMITTED=-4,
 TITLE_LANGUAGE_SPRITE_OPEN=0,TITLE_LANGUAGE_SPRITE_IDLE=1,TITLE_LANGUAGE_SPRITE_LEFT=2,TITLE_LANGUAGE_SPRITE_RIGHT=3,TITLE_LANGUAGE_SPRITE_CONFIRM=4,TITLE_LANGUAGE_SPRITE_CANCEL=5,TITLE_LANGUAGE_SPRITE_PREV=6,TITLE_LANGUAGE_SPRITE_NEXT=7,TITLE_LANGUAGE_SPRITE_CLOSE=8,
 TITLE_MAIN_MENU_EVENT_OPEN=0,TITLE_MAIN_MENU_EVENT_SELECT=1,TITLE_MAIN_MENU_EVENT_CONFIRM=3,TITLE_MAIN_MENU_EVENT_CANCEL=4,TITLE_MAIN_MENU_EVENT_MOVE=6,TITLE_MAIN_MENU_EVENT_CLOSE=8,TITLE_MAIN_MENU_PHASE_INIT=0,TITLE_MAIN_MENU_PHASE_UPDATE=1,TITLE_MAIN_MENU_PHASE_CLOSE=2,
 TITLE_OPTION_ARCADE_SINGLE_DAMAGE=0,TITLE_OPTION_ARCADE_SINGLE_LAPS=1,TITLE_OPTION_BATTLE_TIRE_DAMAGE=2,TITLE_OPTION_BATTLE_CAR_DAMAGE=3,TITLE_OPTION_BATTLE_LAPS=4,TITLE_OPTION_BATTLE_HANDICAP=5,TITLE_OPTION_BATTLE_SLOW_CAR_BOOST=6,TITLE_OPTION_REPLAY_INFO_LEVEL=7,TITLE_OPTION_CAMERA_POSITION=8,TITLE_OPTION_CHASE_VIEW=9,TITLE_OPTION_COURSE_MAP=10,TITLE_OPTION_VIEW_ANGLE=11,TITLE_OPTION_MUSIC_VOLUME=12,TITLE_OPTION_SFX_VOLUME=13,TITLE_OPTION_CONTROLLER_VIBRATION=14,
 TITLE_OPTION_MODE_STEP=0,TITLE_OPTION_MODE_FINE=1,TITLE_OPTION_MODE_COARSE=2,TITLE_OPTION_MODE_OFFSET=3,TITLE_OPTION_EVENT_CHANGED=3,TITLE_OPTION_EVENT_CONFIRM=4,TITLE_OPTION_EVENT_CANCEL=5
};

unsigned char *g_title_transition_mode1_state TITLE_BSS;
unsigned char *g_title_transition_mode2_state TITLE_BSS;
int g_title_third_hook_controls_state TITLE_BSS;
int g_title_selected_option_index TITLE_BSS;
short g_title_options_open_delay TITLE_BSS;
TitleState *g_title_state TITLE_BSS8;
TitleVec3 g_title_small_font_style TITLE_BSS8;
TitleVec3 g_title_large_font_style TITLE_BSS8;
TitleVec3 g_title_primary_font_style TITLE_BSS8;
unsigned char g_title_save_transfer_buffer[0x8400] TITLE_BSS8;
int g_title_save_load_state TITLE_BSS;
int g_title_save_load_timer TITLE_BSS;
int g_title_save_load_slot TITLE_BSS;
int g_title_save_load_prompt_line1 TITLE_BSS;
int g_title_save_load_prompt_line2 TITLE_BSS;
short g_title_language_selected_flag TITLE_BSS;
short g_title_wait_page_timer TITLE_BSS;
int g_title_main_menu_idle_timer TITLE_BSS;
short g_title_main_menu_phase TITLE_BSS;
short g_title_main_menu_open_delay TITLE_BSS;
struct TitleRowState g_title_main_menu_row_states[8] TITLE_BSS;

static int title_inactive_menu_handler(int phase, int ot)
{
    return -1;
}

static unsigned int title_set_menu_handler(int);

static TitleReplayHandler s_title_menu_handlers[21];

static unsigned int title_set_menu_handler(int index)
{
    TitleState *view = g_title_state;
    if (index < 0)
        view->handler = title_inactive_menu_handler;
    else
        view->handler = s_title_menu_handlers[index];
    view->handler_index = index;
    return view->handler(0, 0);
}

static TitleFourColorToggle g_title_transition_gauge_template = {
    156, 16, GT2_GAUGE_FRAMES, 0, { 0x020a2278, 0x02000000, 0x02dedede, 0x02000000 }, 0, 0,
};
static TitleTwoColorToggle g_title_transition_rect_template = {
    { 0x020e427e, 0x02151515 }, 176, 198, 352, 2, GT2_FADE_FRAMES, 0,
};
static int g_title_slot_menu_config_0[12] = {
    26214576,
    (int)g_global_text_table.error,
    (int)TITLE_LABEL(0x3e2, 0x3e3, 0x3e1),
    (int)g_global_text_table.exit_2,
    33554624, 46713032, 33554624,
    44076152, 65548, 16, (int)&g_title_small_font_style, 5,
};
static int g_title_slot_menu_config_1[12] = {
    26214576,
    (int)g_global_text_table.error,
    (int)TITLE_LABEL(0x3e2, 0x3e3, 0x3e1),
    (int)g_global_text_table.exit_2,
    34374314, 46713032, 41959436,
    44076152, 65548, 16, (int)&g_title_small_font_style, 5,
};
static int g_title_slot_menu_config_2[12] = {
    26214576,
    (int)TITLE_LABEL(0x3ee, 0x3ef, 0x3ed),
    (int)TITLE_LABEL(0x3d8, 0x3d9, 0x3d7),
    (int)g_global_text_table.exit_2,
    34374314, 46713032, 41959436,
    44076152, 65540, 16, (int)&g_title_small_font_style, 5,
};
static int g_title_slot_menu_config_3[12] = {
    26214576,
    (int)g_global_text_table.do_you_want_to_format_2,
    (int)g_global_text_table.yes,
    (int)g_global_text_table.no,
    33554624, 46713032, 33554624,
    44076152, 65548, 16, (int)&g_title_small_font_style, 5,
};
struct TitleFade g_title_menu_slider = {
    { 176, 310 }, 0, 2, 15, 0, 0x78a0be, &g_title_large_font_style, 24, 2, -4, 5, 0
};
short g_title_save_entry_list[26] = {
    2, 8, 2, 0, 288, 84, 4, 2566, 176, 236, TITLE_FPS / 5, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
};

static int g_title_fifth_slot_menu_config[12] = {
    26214576,
    (int)g_global_text_table.ok,
    (int)TITLE_LABEL(0x3e2, 0x3e3, 0x3e1),
    (int)g_global_text_table.exit_2,
    34374314, 46713032, 41959436,
    44076152, 65548, 16, (int)&g_title_small_font_style, 5,
};
static TitleProgressMeter s_title_progress_meter_template = { 96, 330, 4, 24, 5, 0x90500c };
struct TitleLabelStyle g_title_save_entry_label_style = { &g_title_large_font_style, 24, 1, &g_title_small_font_style, 16, 1, 0x50362a, 6, 5 };

static TitleReplayHandler s_title_menu_handlers[21] = {
    title_replay_transfer_delay,
    title_confirm_replay_transfer,
    title_check_replay_transfer_cards,
    title_confirm_replay_destination_setup,
    title_replay_format_card,
    title_select_replay_file_block_count,
    title_replay_handle_insufficient_space,
    title_create_replay_file,
    title_write_initial_replay_directory,
    title_copy_read_destination_replay_directory,
    title_copy_read_source_replay_directory,
    title_copy_select_replay_entries,
    title_prepare_replay_copy_plan,
    title_copy_read_replay_entry,
    title_copy_advance_replay_read,
    title_copy_prepare_replay_writes,
    title_copy_write_replay_entry,
    title_copy_advance_replay_write,
    title_copy_write_replay_directory,
    title_copy_handle_replay_completion_prompt,
    title_copy_handle_empty_replay_directory_prompt,
};

static void title_init_menu_controls(void)
{
    TitleState *state = g_title_state;

    state->toggle_a = g_title_transition_gauge_template;
    state->toggle_a.mask = -1;
    state->toggle_b = g_title_transition_rect_template;
    state->toggle_b.mask = -1;
    slot_menu_init(state->transfer_prompt_menu, &g_title_slot_menu_config_0[0], 0);
    slot_menu_init(state->empty_directory_menu, &g_title_slot_menu_config_1[0], 0);
    slot_menu_init(state->card_check_menu, &g_title_slot_menu_config_2[0], 0);
    slot_menu_init(state->save_entry_menu, &g_title_slot_menu_config_3[0], 0);
    resetMenuSlider(&g_title_menu_slider);
    initMenuList(g_title_save_entry_list, (MenuListCallback)title_save_entry_list_callback, 0);
    slot_menu_init(state->completion_prompt_menu, &g_title_fifth_slot_menu_config[0], 0);
    state->meter = s_title_progress_meter_template;
    state->message_line1 = &g_title_empty_message;
    state->message_line2 = &g_title_empty_message;
    title_prepare_message_pair_glyphs();
}

unsigned int title_setup_menu_controls(struct TitleSetup *config)
{
    TitleState *view = (TitleState *)config->data;
    g_title_primary_font_style = *(TitleVec3 *)config->fonts[0];
    g_title_small_font_style = *(TitleVec3 *)config->fonts[1];
    g_title_large_font_style = *(TitleVec3 *)config->fonts[2];
    view->texture = config->textures;
    view->status = config->state;
    g_title_state = view;
    view->key_text_init_value = config->size;
    return (unsigned int)(view + 1);
}

void title_start_menu_controls(void)
{
    title_init_menu_controls();
    title_set_menu_handler(0);
}


unsigned int title_update_menu_controls(unsigned int *input)
{
    TitleState *s = g_title_state;
    unsigned done = 0;
    int next;

    s->repeat = 0;
    s->pressed = 0;
    s->held = 0;
    if (input) {
        s->held = input[0];
        s->pressed = input[1];
        s->repeat = input[3];
    }
    menu_advance_gauge_transition(&s->toggle_a);
    menu_advance_rect_transition(&s->toggle_b);
    s->transfer_prompt_selection = slot_menu_update(s->transfer_prompt_menu, input);
    s->empty_directory_selection = slot_menu_update(s->empty_directory_menu, input);
    s->card_check_selection = slot_menu_update(s->card_check_menu, input);
    s->save_entry_selection = slot_menu_update(s->save_entry_menu, input);
    s->save_entry_list_selection = updateMenuSlider((short *)&g_title_menu_slider, input);
    s->replay_entry_selection = handleMenuListInput(g_title_save_entry_list, input);
    s->completion_prompt_selection = slot_menu_update(s->completion_prompt_menu, input);
    next = s->handler(1, 0);
dispatch:
    if (next != -1) {
        if (next == 22) {
            TitleFourColorToggle *gauge = &s->toggle_a;
            if (gauge->mask >= 0) {
                TitleTwoColorToggle *panel;
                gauge->mask = ~gauge->cur;
                panel = &s->toggle_b;
                panel->mask = ~panel->cur;
            }
            s->message_line1 = &g_title_empty_message;
            s->message_line2 = &g_title_empty_message;
            title_prepare_message_pair_glyphs();
            title_set_menu_handler(-1);
            done = 1;
            goto out;
        }
        next = title_set_menu_handler(next);
        goto dispatch;
    }
out:
    return done;
}

void title_draw_menu_controls(unsigned long *p)
{
    TitleState *s = g_title_state;
    TitleLabelText text, *t;
    struct MenuGradientRect rect;
    unsigned int black = 0x02000000;
    unsigned int color = 0x0242362a;
    unsigned int top, bottom;
    unsigned long *layer = (unsigned long *)p + 4;
    int shade, mode;
    unsigned char *flag;

    initKeyText(&text, s->key_text_init_value);
    applyFontStyle(&text.font, &g_title_large_font_style);
    t = &text;
    t->shadow = 1;
    t->flags = (t->flags & ~0x600000) | 0x200000;
    t->draw = p;
    t->color = 0x025c5248;
    flag = (unsigned char *)&g_game_state;
    do { mode = 1; } while (0);
    if (!*flag) {
        title_draw_centered_wtext((int)p, s->message_line1, 176, 258, 0x02606060);
        title_draw_centered_wtext((int)p, s->message_line2, 176, 294, 0x02606060);
    } else {
        drawSpacedTextCentered(t, s->message_line1, 176, 274, mode);
        drawSpacedTextCentered(t, s->message_line2, 176, 310, mode);
    }
    shade = menu_get_gauge_transition_level(&s->toggle_a);
    if (shade) {
        TitleTwoColorToggle *panel = &s->toggle_b;
        unsigned int shadeColor = menu_interpolate_color(&black, &color, shade, 128);
        TitleLabelText *label = &text;
        label->color = shadeColor;
        drawSpacedText(label, g_title_transition_gauge_label, 20, 138, 0);
        menu_draw_transition_gauge(&s->toggle_a, p, 16, 122);
        gpu_alloc_draw_mode(p, 544);
        panel->x = 176;
        panel->y = 198;
        menu_draw_centered_transition_rect(panel, p);
        panel->x = 176;
        panel->y = 110;
        menu_draw_centered_transition_rect(panel, p);
        gpu_alloc_draw_mode(p, 544);
        top = 0x025a5a5a;
        bottom = 0x02141414;
        rect.w = 352;
        {
            int y = 110;
            rect.y = y;
        }
        rect.x = 0;
        rect.h = 88;
        rect.start_color = menu_interpolate_color(&black, &top, shade, 128);
        rect.end_color = menu_interpolate_color(&black, &bottom, shade, 128);
        drawSemiTransparentGradientRect(layer, &rect);
        gpu_alloc_draw_mode(layer, 512);
    }
    slot_menu_draw(s->transfer_prompt_menu, p, &text);
    slot_menu_draw(s->empty_directory_menu, p, &text);
    slot_menu_draw(s->card_check_menu, p, &text);
    slot_menu_draw(s->save_entry_menu, p, &text);
    drawMenuSlider(&g_title_menu_slider, p, &text);
    gpu_alloc_draw_mode(p, 32);
    draw_ui_list(g_title_save_entry_list, layer);
    slot_menu_draw(s->completion_prompt_menu, p, &text);
    s->handler(2, (int)p);
}

struct TitleGlobalTextRecord {
    char data[GT2_TITLE_TEXT_RECORD_BYTES];
};
struct TitleGlobalTextRecord g_title_text_table;

#define TITLE_LOAD_OVERLAY_RECORD_BODY() \
    { \
        struct TitleGlobalTextRecord records[8]; \
        load_overlay_with_callback(g_titleTextResource, records); \
        g_title_text_table = records[g_game_state.language_id]; \
    }

#if !GT2_INLINE_TITLE_RECORD_LOAD
static void title_load_selected_overlay_record(void)
{
    TITLE_LOAD_OVERLAY_RECORD_BODY();
}
#endif

void title_load_active_record(void)
{
#if GT2_INLINE_TITLE_RECORD_LOAD
    TITLE_LOAD_OVERLAY_RECORD_BODY();
#else
    title_load_selected_overlay_record();
#endif
    title_load_selected_global_text();
}

void title_init_row_from_style(struct TitleRowState *row, struct TitleRowStyle *style)
{
    enum { TITLE_ROW_TIMER_INACTIVE = -1 };
    row->flags = style->flags;
    row->slide_offset = style->slide_offset;
    row->brightness = style->brightness;
    row->timer = TITLE_ROW_TIMER_INACTIVE;
    row->brightness_scale = 128;
}

void title_advance_row_animation(struct TitleRowState *row)
{
    if (row->timer >= 0) {
        if (++row->timer >= TITLE_FPS / 5)
            row->timer = TITLE_FPS / 5;
    } else if (row->timer < -1) {
        row->timer++;
    }
}

void title_draw_animated_row(struct TitleRowState *row, unsigned long *draw, int arg)
{
    enum { TITLE_ROW_DRAW_TIMER_INACTIVE = -1 };
    struct RaceHudSpriteDimImage *sprite = (struct RaceHudSpriteDimImage *)row->entry;
    struct GradientRect rect;
    int x, y, half, level;
    int offset = 1, split = 0, fade = 0;
    int t;
    unsigned short mode;
    int product;
    TitleSpritePrim *p;

    if (row->timer == TITLE_ROW_DRAW_TIMER_INACTIVE)
        return;
    x = row->x;
    y = row->y;
    half = (short)sprite->w >> 1;
    switch (row->flags & 0x60) {
    case 0x20: x += half; break;
    case 0x40: x -= half; break;
    }
    t = row->timer;
    if (t < 0) {
        if (t < -1) {
            int shift, height, brightness;
            int elapsed = t + TITLE_FPS / 5 + 1;
            offset = (short)sprite->w * elapsed / (TITLE_FPS / 5);
            shift = row->slide_offset * elapsed / (TITLE_FPS / 5);
            level = (short)((struct RaceHudSpriteDimImage *)row->entry)->h >> 1;
            height = level - level * elapsed / (TITLE_FPS / 5);
            brightness = row->brightness;
            level = (brightness + (-brightness) * elapsed / (TITLE_FPS / 5)) << 1;
            if (level > 192)
                level = 192;
            rect.w = (half << 1) + shift - offset;
            rect.y = y - height;
            rect.h = height << 1;
            rect.x = x - half + offset;
            rect.left = 0;
            rect.right = level;
            drawSemiTransparentGrayscaleGradientRect(draw, &rect);
            rect.x = x - half - shift;
            rect.left = level;
            rect.right = 0;
            drawSemiTransparentGrayscaleGradientRect(draw, &rect);
            gpu_alloc_draw_mode(draw, 32);
        }
        return;
    }
    level = row->brightness;
    if (t < TITLE_FPS / 5) {
        int scaled;
        split = 1;
        scaled = level * t / (TITLE_FPS / 5);
        offset = row->slide_offset * (TITLE_FPS / 5 - t) / (TITLE_FPS / 5);
        t = level;
        level = scaled;
        fade = t - level;
    }
    if (!(row->flags & 4))
        split = 0;
    product = level * row->brightness_scale;
    mode = (row->flags & 24) << 2;
    level = product >> 7;
    if (split) {
        p = ot_alloc_sprite(draw, fade | (fade << 8) | (fade << 16) | 0x2000000);
        p->xy = x - offset - ((short)sprite->w >> 1) + ((y - ((short)sprite->h >> 1)) << 16);
        p->uv_clut = sprite->uv;
        p->wh = *(unsigned int *)&sprite->w;
        p = ot_alloc_sprite(draw, fade | (fade << 8) | (fade << 16) | 0x2000000);
        p->xy = x + offset - ((short)sprite->w >> 1) + ((y - ((short)sprite->h >> 1)) << 16);
        p->uv_clut = sprite->uv;
        p->wh = *(unsigned int *)&sprite->w;
        gpu_alloc_draw_mode(draw, mode | sprite->page);
    }
    if (row->flags & 2) {
        p = ot_alloc_sprite(draw, level | (level << 8) | (level << 16) | 0x2000000);
        p->xy = x - ((short)sprite->w >> 1) + ((y - ((short)sprite->h >> 1)) << 16);
        p->uv_clut = sprite->uv;
        p->wh = *(unsigned int *)&sprite->w;
        gpu_alloc_draw_mode(draw, mode | sprite->page);
        if (row->flags & 1) {
            if (arg) {
                p = ot_alloc_sprite(draw, 0x2000000);
                p->xy = x - ((short)sprite->w >> 1) + ((y - ((short)sprite->h >> 1)) << 16);
                p->uv_clut = sprite->uv;
                p->wh = *(unsigned int *)&sprite->w;
                gpu_alloc_draw_mode(draw, sprite->page);
            } else {
                level = product >> 8;
            }
            p = ot_alloc_sprite(draw, level | (level << 8) | (level << 16) | 0x2000000);
            p->xy = x - ((short)sprite->w >> 1) + ((y - ((short)sprite->h >> 1)) << 16);
            p->uv_clut = sprite->uv;
            p->wh = *(unsigned int *)&sprite->w;
            gpu_alloc_draw_mode(draw, sprite->page | 64);
        }
    } else {
        p = ot_alloc_sprite(draw, level | (level << 8) | (level << 16));
        p->xy = x - ((short)sprite->w >> 1) + ((y - ((short)sprite->h >> 1)) << 16);
        p->uv_clut = sprite->uv;
        p->wh = *(unsigned int *)&sprite->w;
    }
    gpu_alloc_draw_mode(draw, mode | sprite->page);
}

static void title_load_reset_slot_label_glyphs(void)
{
    struct TextureState *state = g_title_overlay_head.work.textures;
    if (!g_game_state.language_id) {
        resetTextureGlyphCache(state);
        texture_loader_rasterize_glyph_codes(state, g_arcade_record_gauge_label_0);
        texture_loader_rasterize_glyph_codes(state, g_arcade_record_gauge_label_0 + 17);
    }
}

static void title_load_rasterize_text_glyphs(unsigned int entries)
{
    struct TextureState *state = g_title_overlay_head.work.textures;
    if (!g_game_state.language_id)
        texture_loader_rasterize_glyph_codes(state, (const unsigned char *)entries);
}

static const int g_title_empty_prompt_text = 0;

void title_load_refresh_prompt_glyphs(void)
{
    if (g_game_state.language_id == 0) {
        title_load_reset_slot_label_glyphs();
        title_load_rasterize_text_glyphs(g_title_save_load_prompt_line1);
        title_load_rasterize_text_glyphs(g_title_save_load_prompt_line2);
    }
}

static void title_load_draw_glyph_text(unsigned int draw, unsigned char *text, int x, int y, int center, unsigned int color)
{
    struct TextureState *state = g_title_overlay_head.work.textures;
    unsigned char *p;
    int width = 0;
    if (g_game_state.language_id)
        return;
    if (center) {
        unsigned char *scan;
        for (scan = text; *scan; scan += 2)
            width += 12;
        x -= width >> 1;
    }
    for (p = text; ; p += 2) {
        struct TextureGlyph *glyph;
        if (!*p)
            break;
        glyph = findOrAllocateTextureGlyph(state, (p[0] << 8) | p[1]);
        if (glyph) {
            struct TitleGlyphQuad *q = (struct TitleGlyphQuad *)enqueueTextureGlyphQuad(glyph, (unsigned int *)draw, color | 0x2000000);
            q->x0 = x;
            q->y0 = y;
            q->x1 = x + 15;
            q->y1 = y;
            q->x2 = x;
            q->y2 = y + 31;
            q->x3 = x + 15;
            q->y3 = y + 31;
            q->tpage = (q->tpage & 0xff9f) | 32;
        }
        x += 12;
    }
    gpu_alloc_draw_mode(draw, 544);
}

static void title_save_load_start(void)
{

    *(unsigned int *)&g_title_save_load_state = 0;
    *(unsigned int *)&g_title_save_load_slot = 0;
    *(unsigned int *)&g_title_save_load_prompt_line1 = (unsigned int)&g_title_empty_prompt_text;
    *(unsigned int *)&g_title_save_load_prompt_line2 = (unsigned int)&g_title_empty_prompt_text;
    title_load_refresh_prompt_glyphs();
    card_init_game_save_header(g_title_save_transfer_buffer);
}

struct Progress {
    short x, y, step, height;
    int mode, color, total;
    int state[8];
};
static struct Progress g_title_card_read_progress = { 96, 320, 4, 24, 5, 0x90500c };
static short g_title_card_read_end_marker[2] = { 0, 0 };
#if !GT2_HAS_LANGUAGE_SPRITES
char *g_title_language_labels[7] = {
    (char *)g_title_locale_label_japanese, (char *)g_title_locale_label_america, (char *)g_title_locale_label_english, (char *)g_title_locale_label_france,
    (char *)g_title_locale_label_german, (char *)g_title_locale_label_italic, (char *)g_title_locale_label_spain
};
int g_title_language_list[13] = { 262151, 7, 1572992, 168165380, 9175200, 16, 0, 0, 0, 0, 0, 0, 0 };
#endif

static unsigned int title_save_load_tick(void)
{
    short *slots = (short *)g_title_ctx_state;
    int slot = g_title_save_load_slot;
    int status = slots[slot];
    int *input = (int *)((char *)g_title_menu_ptr + 420);
    int result = 0;
    switch (g_title_save_load_state) {
    case 0:
        switch (status) {
        case 0:
            if (card_has_save_block(g_title_save_transfer_buffer, g_title_save_load_slot))
                g_title_save_load_state = 2;
            else {
                g_title_save_load_state = 1;
                g_title_save_load_slot++;
            }
            break;
        case 1:
            break;
        default:
            g_title_save_load_state = 1;
            g_title_save_load_slot++;
        }
        break;
    case 2:
        if (status) g_title_save_load_state = 7;
        else {
            if (card_start_block_read(g_title_save_transfer_buffer, g_title_save_load_slot, g_title_save_transfer_buffer)) g_title_save_load_state = 7;
            else {
                g_title_save_load_prompt_line1 = (int)g_arcadeRecordLoadingPromptText;
                g_title_save_load_prompt_line2 = (int)(g_arcadeRecordLoadingPromptText - 337);
                title_load_refresh_prompt_glyphs();
                g_title_card_read_progress.total = GetCardTransferTotal(g_title_save_transfer_buffer);
                battle_progress_init(&g_title_card_read_progress);
            }
            g_title_save_load_state = 3;
        }
        break;
    case 3:
        switch (card_poll_operation_status()) {
        case 1: battle_progress_update(&g_title_card_read_progress, g_cardTransferProgress); break;
        case 0: g_title_card_read_end_marker[0] = -1; g_title_save_load_state = 4; break;
        default: g_title_card_read_end_marker[0] = -1; g_title_save_load_state = 7;
        }
        break;
    case 4:
        if (card_validate_read_block(g_title_save_transfer_buffer, g_title_save_transfer_buffer)) {
            card_restore_game_save(g_title_save_transfer_buffer, g_title_save_transfer_buffer);
            g_title_save_load_timer = 180;
            g_title_save_load_state = 5;
            g_title_save_load_prompt_line1 = (int)&g_title_empty_prompt_text;
            g_title_save_load_prompt_line2 = (int)g_arcadeRecordLoadedRecordsPromptText;
        } else {
            g_title_save_load_timer = 240;
            g_title_save_load_state = 6;
            g_title_save_load_prompt_line1 = (int)&g_title_empty_prompt_text;
            g_title_save_load_prompt_line2 = (int)g_arcadeRecordInvalidBlockErrorText;
        }
        title_load_refresh_prompt_glyphs();
        break;
    case 7:
        play_menu_sfx(0);
        g_title_save_load_timer = 240;
        g_title_save_load_state = 8;
        g_title_save_load_prompt_line1 = (int)&g_title_empty_prompt_text;
        g_title_save_load_prompt_line2 = (int)g_arcadeRecordCardReadErrorText;
        title_load_refresh_prompt_glyphs();
        break;
    case 5: case 6: case 8:
        g_title_save_load_timer--;
        if (input[1] & 0xf00) {
            g_title_save_load_timer = 0;
            play_menu_sfx(1);
        }
        if (g_title_save_load_timer) break;
    case 1:
        g_title_save_load_state = 9;
        break;
    case 9:
        g_title_save_load_timer = 6;
        g_title_save_load_state = 10;
        break;
    case 10:
        if (!--g_title_save_load_timer) {
#if GT2_LOCALE_EU
            push_page__8BaseMenuP12BaseMenuPage(g_title_menu_ptr, &g_title_load_and_language_pages[1]);
            result = 1;
#else
            result = 4;
#endif
        }
        break;
    }
    return result;
}

static void title_save_load_draw(unsigned int *state)
{
    TitleLabelText text, *ctx;
    unsigned int color = 0x604610;
    int active = 0;
    unsigned int draw = state[2];
    unsigned char *label;

    initKeyText(&text, 30);
    ctx = &text;
    ctx->color = color;
    ctx->draw = (unsigned long *)draw;
    applyFontStyle(&ctx->font, &g_title_font_1);
    switch (g_title_save_load_state) {
    case 3:
        if (!g_game_state.language_id) {
            color = 0x26e5a50;
            title_load_draw_glyph_text(draw, (unsigned char *)g_title_save_load_prompt_line1, 176, 208, 1, color);
            title_load_draw_glyph_text(draw, (unsigned char *)g_title_save_load_prompt_line2, 176, 240, 1, color);
            gpu_alloc_draw_mode((unsigned long *)draw, 544);
        } else {
            drawSpacedTextCentered(ctx, g_title_save_loading_text, 176, 240, 1);
        }
        level_meter_draw(&g_title_card_read_progress, draw);
        active = 1;
        break;
    case 5:
        if (!g_game_state.language_id) {
            color = 0x26e5a50;
            title_load_draw_glyph_text(draw, (unsigned char *)g_title_save_load_prompt_line1, 176, 208, 1, color);
            title_load_draw_glyph_text(draw, (unsigned char *)g_title_save_load_prompt_line2, 176, 240, 1, color);
        } else {
            drawSpacedTextCentered(ctx, g_title_save_loaded_text, 176, 240, 1);
        }
        active = 1;
        break;
    case 8:
        color = 0x20a50f0;
        if (!g_game_state.language_id) {
            title_load_draw_glyph_text(draw, (unsigned char *)g_title_save_load_prompt_line1, 176, 208, 1, color);
            title_load_draw_glyph_text(draw, (unsigned char *)g_title_save_load_prompt_line2, 176, 240, 1, color);
        } else {
            ctx->color = color;
            drawSpacedTextCentered(ctx, g_title_record_state_8_message, 176, 240, 1);
        }
        active = 1;
        break;
    case 6:
        color = 0x20a50f0;
        if (!g_game_state.language_id) {
            title_load_draw_glyph_text(draw, (unsigned char *)g_title_save_load_prompt_line1, 176, 208, 1, color);
            title_load_draw_glyph_text(draw, (unsigned char *)g_title_save_load_prompt_line2, 176, 240, 1, color);
        } else {
            ctx->color = color;
            drawSpacedTextCentered(ctx, g_title_record_state_6_message, 176, 240, 1);
        }
        active = 1;
        break;
    }
    if (active) {
        color = 0x26e6460;
        label = g_arcade_record_gauge_label_0;
        if (g_title_save_load_slot == 1)
            label += 17;
        if (!g_game_state.language_id)
            title_load_draw_glyph_text(draw, label, 176, 148, 1, color);
        else
            drawSpacedTextCentered(&text, (char *)label, 176, 180, 1);
    }
}

#if !GT2_HAS_LANGUAGE_SPRITES
const char g_title_locale_label_japanese[12] = "JAPANESE";
const char g_title_locale_label_america[8] = "AMERICA";
const char g_title_locale_label_english[8] = "ENGLISH";
const char g_title_locale_label_france[8] = "FRANCE";
const char g_title_locale_label_german[8] = "GERMAN";
const char g_title_locale_label_italic[8] = "ITALIC";
const char g_title_locale_label_spain[8] = "SPAIN";

static int title_language_text_item_event(int event, short *ctx, int index)
{
    TitleLabelText text, *t;
    int result = 0;
    short *list;
    unsigned long *draw;

    list = ((short **)ctx)[0];
    draw = ((unsigned long **)ctx)[1];

    initKeyText(&text, 30);
    t = &text;
    t->color = 0x02604610;
    t->draw = draw;
    applyFontStyle(&t->font, &g_title_font_1);
    switch (event) {
    case TITLE_LANGUAGE_EVENT_OPEN:
    case TITLE_LANGUAGE_EVENT_MOVE_LEFT:
        break;
    case TITLE_LANGUAGE_EVENT_MOVE_RIGHT:
        if (index == list[3])
            text.color = 0x02006478;
        else
            text.color = 0x02282828;
        drawSpacedText(&text, g_title_language_labels[index], ctx[6], ctx[7], 1);
        break;
    case TITLE_LANGUAGE_EVENT_CONFIRM:
        break;
    case TITLE_LANGUAGE_EVENT_CANCEL:
        result = 1;
        break;
    }
    return result;
}

const char title_language_caption[] = "TEST LANGUAGE SEL";

void title_language_text_start(void)
{
    short *list = (short *)&g_title_language_list[0];
    initMenuList(list, (MenuListCallback)title_language_text_item_event, 0);
    startMenuListOpen(list);
}

unsigned int title_language_text_tick(void)
{
    int result = 0;
    unsigned int *input = (unsigned int *)((char *)g_title_menu_ptr + 420);
    int selection = handleMenuListInput((short *)&g_title_language_list[0], input);

    switch (selection) {
    case TITLE_LANGUAGE_SELECTION_CANCEL:
    case TITLE_LANGUAGE_SELECTION_IDLE:
        break;
    case TITLE_LANGUAGE_SELECTION_CHANGED:
        play_menu_sfx(6);
        break;
    default:
        play_menu_sfx(3);
        *(unsigned char *)&g_title_confirmed_list_selection = selection;
        result = 4;
        break;
    case TITLE_LANGUAGE_SELECTION_COMMITTED:
        break;
    }
    return result;
}

void title_language_draw(unsigned long **layer)
{
    unsigned long *ot = layer[2];
    draw_ui_list(&g_title_language_list[0], ot);
}
#else
struct TitleListContext {
    short *list;
    unsigned long *draw;
    unsigned int *input;
    short x, y;
};

short g_title_language_fade_timer[2] = { 0, 0 };
TitleSpriteDef g_title_language_sprites[5] = {
    { 0x4cb00000, 0x0000002c, 0x00000032, 0x0000001c },
    { 0x4cb1002c, 0x0000002c, 0x00000032, 0x0000001c },
    { 0x4cb20058, 0x0000002c, 0x00000032, 0x0000001c },
    { 0x4cb30084, 0x0000002c, 0x00000032, 0x0000001c },
    { 0x4cf000b0, 0x0000002c, 0x00000032, 0x0000001c },
};
short g_title_language_sprite_order[6] = { 4, 0, 2, 1, 3, 0 };

int title_language_sprite_item_event(int event, struct TitleListContext *ctx, int index)
{
    short *list = ctx->list;
    unsigned long *draw = ctx->draw;
    int x = ctx->x;
    int y = ctx->y;
    int result = 0;
    int level;
    TitleSpriteDef *sprite;
    TitleSpritePrim *prim;

    switch (event) {
    case TITLE_LANGUAGE_SPRITE_OPEN:
    case TITLE_LANGUAGE_SPRITE_IDLE:
    case TITLE_LANGUAGE_SPRITE_LEFT:
    case TITLE_LANGUAGE_SPRITE_RIGHT:
        break;
    case TITLE_LANGUAGE_SPRITE_CONFIRM:
        sprite = &g_title_language_sprites[g_title_language_sprite_order[index]];
        level = (g_title_language_fade_timer[0] << 7) / (TITLE_FPS / 3);
        if (index != list[3])
            level >>= 1;
        prim = ot_alloc_sprite(draw, level | (level << 8) | (level << 16));
        prim->xy = (x - ((short)sprite->w >> 1)) + ((y - ((short)sprite->h >> 1)) << 16);
        prim->uv_clut = sprite->uv_clut;
        prim->wh = *(unsigned int *)&sprite->w;
        gpu_alloc_draw_mode(draw, sprite->tpage);
        break;
    case TITLE_LANGUAGE_SPRITE_CANCEL:
    case TITLE_LANGUAGE_SPRITE_PREV:
    case TITLE_LANGUAGE_SPRITE_NEXT:
        break;
    case TITLE_LANGUAGE_SPRITE_CLOSE:
        result = 1;
        break;
    }
    return result;
}

#if GT2_MAP_LANGUAGE_SELECTION
short g_title_language_id_by_selection[6] = { 2, 3, 5, 4, 6, 0 };
#endif
short g_title_language_selection_by_id[8] = { 0, 0, 0, 1, 3, 2, 4, 0 };
int g_title_language_menu_list[13] = { 786437, 5, 3276844, 168165391, 5505242, GT2_FADE_OUT_FRAMES, 0, 0, 0, 0, 0, 0, 0 };

#endif

#if GT2_HAS_LANGUAGE_SPRITES
void title_language_sprite_start(void);
unsigned int title_language_sprite_tick(unsigned int active, unsigned int unused);
unsigned int title_language_sprite_draw(unsigned int *layer);
#endif

#if !GT2_HAS_LANGUAGE_SPRITES
#define TITLE_LANGUAGE_PAGE_ENTRY \
    { title_language_text_start, title_language_text_tick, title_language_draw, 0x6e6e6e, title_language_caption }
#else
#define TITLE_LANGUAGE_PAGE_ENTRY \
    { title_language_sprite_start, title_language_sprite_tick, title_language_sprite_draw }
#endif

struct TitlePageData g_title_load_and_language_pages[2] = {
    { title_save_load_start, title_save_load_tick, title_save_load_draw },
    TITLE_LANGUAGE_PAGE_ENTRY
};

#if GT2_HAS_LANGUAGE_SPRITES

void title_language_sprite_start(void)
{
    short *list = (short *)&g_title_language_menu_list[0];
    int i, selection;

    initMenuList(list, (MenuListCallback)title_language_sprite_item_event, 0);
    startMenuListOpen(list);
    i = g_game_state.language_id;
    if (i < 0)
        i = 0;
    if (i >= 7)
        i = 0;
    g_title_language_fade_timer[0] = 0;
    selection = g_title_language_selection_by_id[i];
    list[3] = selection;
    g_title_language_selected_flag = 0;
}

void title_wait_start(void);
int title_wait_tick(void);
void title_wait_draw(void);
struct TitlePageData g_title_wait_page = { title_wait_start, title_wait_tick, title_wait_draw };
#endif

#if !GT2_HAS_LOCALIZED_TITLE_FILES
TitleSpriteDef g_title_menu_wide_sprite = { 0x12340000, 256, 24, 13 };
char g_title_menu_row_sprites[6][12] = {
    { 0, 24, 0x35, 0x12, 68, 0, 22, 0, 13 },
    { 68, 24, 0x36, 0x12, 88, 0, 24, 0, 13 },
    { 156, 24, 0x37, 0x12, 44, 0, 24, 0, 13 },
    { 0, 48, 0x74, 0x12, 72, 0, 24, 0, 13 },
    { 72, 48, 0x75, 0x12, 68, 0, 22, 0, 13 },
    { 140, 48, 0x76, 0x12, 92, 0, 22, 0, 13 }
};
#else
TitleSpriteDef g_title_menu_wide_sprite = { 0x3e300000, 256, 24, 12 };
unsigned char g_title_menu_row_sprites_mode_0[72] = {
    0x00, 0x18, 0x31, 0x3e, 0x44, 0x00, 0x16, 0x00, 0x0c, 0x00, 0x00, 0x00, 0x44, 0x18, 0x32, 0x3e,
    0x58, 0x00, 0x18, 0x00, 0x0c, 0x00, 0x00, 0x00, 0x9c, 0x18, 0x33, 0x3e, 0x2c, 0x00, 0x18, 0x00,
    0x0c, 0x00, 0x00, 0x00, 0x00, 0x30, 0x34, 0x3e, 0x48, 0x00, 0x18, 0x00, 0x0c, 0x00, 0x00, 0x00,
    0x48, 0x30, 0x35, 0x3e, 0x44, 0x00, 0x16, 0x00, 0x0c, 0x00, 0x00, 0x00, 0x8c, 0x30, 0x36, 0x3e,
    0x5c, 0x00, 0x16, 0x00, 0x0c, 0x00, 0x00, 0x00,
};

unsigned char g_title_menu_row_sprites_mode_1[72] = {
    72, 70, 55, 62, 72, 0, 21, 0, 12, 0, 0, 0, 144, 70, 112, 62, 92, 0, 23,
    0, 12, 0, 0, 0, 200, 24, 113, 62, 52, 0, 23, 0, 12, 0, 0, 0, 0, 72,
    114, 62, 72, 0, 21, 0, 12, 0, 0, 0, 72, 91, 115, 62, 72, 0, 20, 0, 12,
    0, 0, 0, 144, 93, 116, 62, 84, 0, 21, 0, 12, 0, 0, 0,
};

unsigned char g_title_menu_row_sprites_mode_2[72] = {
    0, 93, 117, 62, 72, 0, 21, 0, 12, 0, 0, 0, 0, 114, 118, 62, 88, 0, 23,
    0, 12, 0, 0, 0, 88, 111, 119, 62, 52, 0, 23, 0, 12, 0, 0, 0, 140, 114,
    176, 62, 72, 0, 21, 0, 12, 0, 0, 0, 88, 135, 177, 62, 72, 0, 20, 0, 12,
    0, 0, 0, 160, 135, 178, 62, 84, 0, 21, 0, 12, 0, 0, 0,
};

unsigned char g_title_menu_row_sprites_mode_3[72] = {
    0, 155, 179, 62, 132, 0, 23, 0, 12, 0, 0, 0, 132, 156, 180, 62, 92, 0, 24,
    0, 12, 0, 0, 0, 0, 178, 181, 62, 52, 0, 23, 0, 12, 0, 0, 0, 52, 180,
    182, 62, 124, 0, 23, 0, 12, 0, 0, 0, 0, 203, 183, 62, 108, 0, 27, 0, 12,
    0, 0, 0, 108, 203, 240, 62, 120, 0, 24, 0, 12, 0, 0, 0,
};

unsigned char g_title_menu_row_sprites_mode_4[72] = {
    0xb0, 0xb4, 0xf1, 0x3e, 0x50, 0x00, 0x17, 0x00, 0x0c, 0x00, 0x00, 0x00, 0x00, 0x00, 0xf2, 0x3e,
    0x80, 0x00, 0x17, 0x00, 0x0d, 0x00, 0x00, 0x00, 0x80, 0x00, 0xf3, 0x3e, 0x3c, 0x00, 0x17, 0x00,
    0x0d, 0x00, 0x00, 0x00, 0x00, 0x17, 0xf4, 0x3e, 0x5c, 0x00, 0x17, 0x00, 0x0d, 0x00, 0x00, 0x00,
    0x5c, 0x17, 0xf5, 0x3e, 0x48, 0x00, 0x17, 0x00, 0x0d, 0x00, 0x00, 0x00, 0x00, 0x2e, 0xf6, 0x3e,
    0x6c, 0x00, 0x17, 0x00, 0x0d, 0x00, 0x00, 0x00,
};

unsigned char g_title_menu_row_sprites_mode_5[72] = {
    0xa4, 0x17, 0xf7, 0x3e, 0x50, 0x00, 0x17, 0x00, 0x0d, 0x00, 0x00, 0x00, 0x6c, 0x2e, 0x30, 0x3f,
    0x50, 0x00, 0x17, 0x00, 0x0d, 0x00, 0x00, 0x00, 0xbc, 0x00, 0x31, 0x3f, 0x34, 0x00, 0x17, 0x00,
    0x0d, 0x00, 0x00, 0x00, 0x00, 0x45, 0x32, 0x3f, 0x50, 0x00, 0x17, 0x00, 0x0d, 0x00, 0x00, 0x00,
    0x50, 0x45, 0x33, 0x3f, 0x54, 0x00, 0x17, 0x00, 0x0d, 0x00, 0x00, 0x00, 0x6c, 0xe3, 0x34, 0x3f,
    0x70, 0x00, 0x15, 0x00, 0x0c, 0x00, 0x00, 0x00,
};

unsigned char g_title_menu_row_sprites_mode_6[72] = {
    0x00, 0x5c, 0x35, 0x3f, 0x60, 0x00, 0x17, 0x00, 0x0d, 0x00, 0x00, 0x00, 0x60, 0x5c, 0x36, 0x3f,
    0x6c, 0x00, 0x1a, 0x00, 0x0d, 0x00, 0x00, 0x00, 0xbc, 0x2e, 0x37, 0x3f, 0x3c, 0x00, 0x17, 0x00,
    0x0d, 0x00, 0x00, 0x00, 0xa4, 0x45, 0x70, 0x3f, 0x58, 0x00, 0x17, 0x00, 0x0d, 0x00, 0x00, 0x00,
    0x00, 0x73, 0x71, 0x3f, 0x50, 0x00, 0x17, 0x00, 0x0d, 0x00, 0x00, 0x00, 0x50, 0x76, 0x72, 0x3f,
    0x58, 0x00, 0x15, 0x00, 0x0d, 0x00, 0x00, 0x00,
};

#endif

#if GT2_HAS_LANGUAGE_SPRITES

unsigned int title_language_sprite_tick(unsigned int active, unsigned int unused)
{
    unsigned int *input = (unsigned int *)((char *)g_title_menu_ptr + 420);
    int result = 0;
    int selection, index;

    if (!g_title_language_selected_flag) {
        if (g_title_language_fade_timer[0] < TITLE_FPS / 3)
            ++g_title_language_fade_timer[0];
        if (g_title_language_fade_timer[0] >= TITLE_FPS / 3)
            g_title_language_fade_timer[0] = TITLE_FPS / 3;
    } else {
        if (g_title_language_fade_timer[0] > 0)
            --g_title_language_fade_timer[0];
    }
    if (g_title_language_fade_timer[0] < TITLE_FPS / 3)
        input = 0;
    if (!active)
        input = 0;
    selection = handleMenuListInput(&g_title_language_menu_list[0], input);
    switch (selection) {
    case -4:
    case -2:
    case -1:
        break;
    case -3:
        play_menu_sfx(6);
        break;
    default:
        g_title_language_selected_flag = 1;
        --g_title_language_fade_timer[0];
        play_menu_sfx(3);
        result = 1;
#if !GT2_MAP_LANGUAGE_SELECTION
        g_game_state.language_id = selection;
#else
        index = g_title_language_id_by_selection[selection];
        g_game_state.language_id = index;
#endif
        push_page__8BaseMenuP12BaseMenuPage(g_title_menu_ptr, &g_title_wait_page);
        break;
    }
    return result;
}

unsigned int title_language_sprite_draw(unsigned int *layer)
{
    unsigned int *ot;
    unsigned char fading;
    int scaled;
    unsigned int gray;
    unsigned int color;
    struct TexturedSpritePrim *sprite;
    unsigned int result;

    ot = (unsigned int *)layer[2];
    fading = (int)g_title_language_fade_timer[0] < TITLE_FPS / 3;
    if (fading) {
        result = fading;
    } else {
        draw_ui_list(&g_title_language_menu_list[0], (unsigned long *)ot);
        scaled = (int)g_title_language_fade_timer[0] << 7;
        gray = scaled / (TITLE_FPS / 3);
        color = gray | gray << 8 | gray << 16;
        sprite = (struct TexturedSpritePrim *)menu_alloc_textured_sprite(ot, color);
        sprite->tpage = 134;
        sprite->x = 0;
        sprite->y = 0;
        sprite->u = 0;
        sprite->v = 0;
        sprite->w = 256;
        sprite->h = 256;
        sprite->clut = 0x7fd8;
        sprite = (struct TexturedSpritePrim *)menu_alloc_textured_sprite(ot, color);
        sprite->tpage = 150;
        sprite->x = 0;
        sprite->y = 256;
        sprite->u = 0;
        sprite->v = 0;
        sprite->w = 256;
        sprite->h = 224;
        sprite->clut = 0x7fd8;
        sprite = (struct TexturedSpritePrim *)menu_alloc_textured_sprite(ot, color);
        sprite->tpage = 136;
        sprite->x = 256;
        sprite->y = 0;
        sprite->u = 0;
        sprite->v = 0;
        sprite->w = 96;
        sprite->h = 256;
        sprite->clut = 0x7fd8;
        sprite = (struct TexturedSpritePrim *)menu_alloc_textured_sprite(ot, color);
        sprite->tpage = 152;
        sprite->x = 256;
        sprite->y = 256;
        sprite->u = 0;
        sprite->v = 0;
        sprite->w = 96;
        sprite->h = 224;
        sprite->clut = 0x7fd8;
        result = (unsigned int)gpu_alloc_draw_mode((unsigned long *)ot, 640);
    }
    return result;
}

void title_wait_start(void)
{
    *(unsigned short *)&g_title_wait_page_timer = TITLE_FPS / 5;
}

int title_wait_tick(void)
{
    if (--*(short *)&g_title_wait_page_timer <= 0) {
        return 4;
    }
    return 0;
}

void title_wait_draw(void)
{
}
#endif

void title_upload_tim_image_to_texture_page(u_long *tim, int tpage)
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
    gpu_dma_sync();
}

static short g_title_menu_background_fade_frame = 0;
static short g_title_menu_close_timer = 0;
short g_title_menu_action_by_row[8] = { -1, 0, 1, 2, 3, 4, 5, -1 };
short g_title_menu_sprite_index_by_row[8] = { 0, 0, 1, 2, 3, 4, 5, 0 };

struct TitleRowStyle g_title_menu_row_style = { 15, 128, 32 };
static short g_title_menu_row_list[26] = {
    8, 36, 3, 0, 128, 24, 4, 2566, 176, 274, TITLE_FPS * 4 / 15, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
};
#if GT2_HAS_LOCALIZED_TITLE_FILES
char (*g_title_menu_row_sprites_by_mode[7])[12] = {
    (char (*)[12])g_title_menu_row_sprites_mode_0, (char (*)[12])g_title_menu_row_sprites_mode_1,
    (char (*)[12])g_title_menu_row_sprites_mode_2, (char (*)[12])g_title_menu_row_sprites_mode_3,
    (char (*)[12])g_title_menu_row_sprites_mode_4, (char (*)[12])g_title_menu_row_sprites_mode_5,
    (char (*)[12])g_title_menu_row_sprites_mode_6,
};
#endif
static void title_main_menu_start(void);
static unsigned int title_main_menu_tick(unsigned int active);
static unsigned int title_main_menu_draw(unsigned int *layer);
struct TitlePageData g_title_menu_list_page = { title_main_menu_start, title_main_menu_tick, title_main_menu_draw };

struct TitleRowItem { short *list; unsigned long *draw; unsigned int *input; short x, y, scale; };
#if GT2_HAS_LOCALIZED_TITLE_FILES
#define TITLE_MAIN_MENU_ROW_SET_ENTRY(row, idx) \
    { \
        int base = (int)g_title_menu_row_sprites_by_mode[mode]; \
        (row)->entry = (char *)(g_title_menu_sprite_index_by_row[idx] * 12 + base); \
    }
#else
#define TITLE_MAIN_MENU_ROW_SET_ENTRY(row, idx) \
    (row)->entry = g_title_menu_row_sprites[g_title_menu_sprite_index_by_row[idx]]
#endif

static int title_main_menu_row_event(int event, struct TitleRowItem *item, int index)
{
    struct TitleRowState *row = &g_title_main_menu_row_states[index];
    int scale = item->scale;
    short *list = item->list;
#if GT2_HAS_LOCALIZED_TITLE_FILES
    int mode = g_game_state.language_id;
#endif
    int result = 0;

    if (g_title_menu_action_by_row[index] < 0)
        return result;
    switch (event) {
    case TITLE_MAIN_MENU_EVENT_OPEN:
        title_init_row_from_style(row, &g_title_menu_row_style);
        TITLE_MAIN_MENU_ROW_SET_ENTRY(row, index);
        break;
    case TITLE_MAIN_MENU_EVENT_SELECT:
        row->timer = 0;
        break;
    case TITLE_MAIN_MENU_EVENT_CONFIRM:
        title_advance_row_animation(row);
        break;
    case TITLE_MAIN_MENU_EVENT_CANCEL: {
        int product = scale * ((list[18] << 7) / list[10]);
        int current = list[3];
        int selected = current == index;
        scale = product >> 7;
        if (!selected)
            scale = product >> 9;
        else
            scale = product >> 7;
        row->brightness_scale = scale;
        {
            int x = item->x, y = item->y;
            row->x = x;
            row->y = y;
        }
        title_draw_animated_row(row, item->draw, selected);
        break;
    }
    case TITLE_MAIN_MENU_EVENT_MOVE:
        row->timer = TITLE_FPS / 5;
        break;
    case TITLE_MAIN_MENU_EVENT_CLOSE:
        result = 1;
        break;
    }
    return result;
}

static void title_main_menu_start(void)
{
    g_title_menu_background_fade_frame = 0;
    g_title_menu_close_timer = 16;
    g_title_main_menu_phase = TITLE_MAIN_MENU_PHASE_INIT;
    g_title_main_menu_open_delay = 16 * TITLE_FPS / 60;
    initMenuList(g_title_menu_row_list, (MenuListCallback)title_main_menu_row_event, 0);
    g_title_main_menu_idle_timer = 0;
}

static unsigned int title_main_menu_tick(unsigned int active)
{
    int *input = (int *)((char *)g_title_menu_ptr + 420);
    int result = 0;
    short *list;
    int prev;
    int sel;

    switch (g_title_main_menu_phase) {
    case TITLE_MAIN_MENU_PHASE_INIT:
        if (--g_title_main_menu_open_delay == 0) {
            g_title_main_menu_phase = TITLE_MAIN_MENU_PHASE_UPDATE;
            startMenuListOpen(g_title_menu_row_list);
            g_title_menu_row_list[14] = -1;
        }
    case TITLE_MAIN_MENU_PHASE_UPDATE:
        if (++g_title_menu_background_fade_frame > TITLE_FPS / 5)
            g_title_menu_background_fade_frame = TITLE_FPS / 5;
        break;
    case TITLE_MAIN_MENU_PHASE_CLOSE:
        if (--g_title_menu_background_fade_frame < 0)
            g_title_menu_background_fade_frame = 0;
        if (--g_title_menu_close_timer < 0)
            result = 4;
        break;
    }

    if (*input) {
        g_title_main_menu_idle_timer = 0;
    } else {
        if (++g_title_main_menu_idle_timer > TITLE_FPS * 15) {
            startMenuListClose(g_title_menu_row_list);
            g_title_main_menu_phase = TITLE_MAIN_MENU_PHASE_CLOSE;
            g_overlay_transition_state[3] = 6;
        }
    }

    if (!active)
        input = 0;

    list = g_title_menu_row_list;
    prev = list[3];
    sel = handleMenuListInput(list, input);
    menu_clamp_selection(list, 1, 6);

    switch (sel) {
    case -4:
    case -2:
    case -1:
        break;
    case -3:
        if (prev != list[3])
            play_menu_sfx(6);
        break;
    default:
        play_menu_sfx(3);
        startMenuListClose(g_title_menu_row_list);
        g_title_main_menu_phase = TITLE_MAIN_MENU_PHASE_CLOSE;
        g_overlay_transition_state[17] = 0;
        if (*input & 0x10000)
            g_overlay_transition_state[17] = 1;
        g_overlay_transition_state[3] = g_title_menu_action_by_row[sel];
        break;
    }

    return result;
}

static unsigned int title_main_menu_draw(unsigned int *layer)
{
    unsigned int *ot;
    int scaled;
    unsigned int gray;
    unsigned int color;
    struct TexturedSpritePrim *sprite;
    unsigned int result;

    ot = (unsigned int *)layer[2];
    draw_ui_list(&g_title_menu_row_list, (unsigned long *)ot);
    scaled = (int)g_title_menu_background_fade_frame << 7;
    gray = scaled / (TITLE_FPS / 5);
    color = gray | gray << 8 | gray << 16;
    sprite = (struct TexturedSpritePrim *)menu_alloc_textured_sprite(ot, color);
    sprite->tpage = 134;
    sprite->x = 0;
    sprite->y = 0;
    sprite->u = 0;
    sprite->v = 0;
    sprite->w = 256;
    sprite->h = 256;
    sprite->clut = 0x7fd8;
    sprite = (struct TexturedSpritePrim *)menu_alloc_textured_sprite(ot, color);
    sprite->tpage = 150;
    sprite->x = 0;
    sprite->y = 256;
    sprite->u = 0;
    sprite->v = 0;
    sprite->w = 256;
    sprite->h = 224;
    sprite->clut = 0x7fd8;
    sprite = (struct TexturedSpritePrim *)menu_alloc_textured_sprite(ot, color);
    sprite->tpage = 136;
    sprite->x = 256;
    sprite->y = 0;
    sprite->u = 0;
    sprite->v = 0;
    sprite->w = 96;
    sprite->h = 256;
    sprite->clut = 0x7fd8;
    sprite = (struct TexturedSpritePrim *)menu_alloc_textured_sprite(ot, color);
    sprite->tpage = 152;
    sprite->x = 256;
    sprite->y = 256;
    sprite->u = 0;
    sprite->v = 0;
    sprite->w = 96;
    sprite->h = 224;
    sprite->clut = 0x7fd8;
    result = (unsigned int)gpu_alloc_draw_mode((unsigned long *)ot, 640);
    return result;
}

static int title_get_option_value(signed char *key)
{
    struct RaceGameState *state = &g_game_state;
    int value = 0;

    switch (*key) {
    case TITLE_OPTION_ARCADE_SINGLE_DAMAGE:
        value = state->seed.arcade_single_car_damage;
        break;
    case TITLE_OPTION_ARCADE_SINGLE_LAPS:
        value = state->seed.arcade_single_laps;
        break;
    case TITLE_OPTION_BATTLE_TIRE_DAMAGE:
        value = state->seed.battle_tire_damage;
        break;
    case TITLE_OPTION_BATTLE_CAR_DAMAGE:
        value = state->seed.battle_car_damage;
        break;
    case TITLE_OPTION_BATTLE_LAPS:
        value = state->seed.battle_laps;
        break;
    case TITLE_OPTION_BATTLE_HANDICAP:
        value = state->seed.battle_handicap_start;
        break;
    case TITLE_OPTION_BATTLE_SLOW_CAR_BOOST:
        value = state->seed.battle_slow_car_boost;
        break;
    case TITLE_OPTION_REPLAY_INFO_LEVEL:
        value = state->replay_info_level;
        break;
    case TITLE_OPTION_CAMERA_POSITION:
        value = state->camera_position;
        break;
    case TITLE_OPTION_CHASE_VIEW:
        value = state->chase_view_type;
        break;
    case TITLE_OPTION_COURSE_MAP:
        value = state->show_course_map;
        break;
    case TITLE_OPTION_VIEW_ANGLE:
        value = state->view_angle;
        break;
    case TITLE_OPTION_MUSIC_VOLUME:
        value = state->music_volume;
        break;
    case TITLE_OPTION_SFX_VOLUME:
        value = state->sfx_volume;
        break;
    case TITLE_OPTION_CONTROLLER_VIBRATION:
        value = state->player_controllers[0].vibration_disabled == 0;
        break;
    }
    return value;
}

static void title_set_option_value(signed char *key, int value)
{
    struct RaceGameState *state = &g_game_state;

    switch (*key) {
    case TITLE_OPTION_ARCADE_SINGLE_DAMAGE:
        state->seed.arcade_single_car_damage = value != 0;
        break;
    case TITLE_OPTION_ARCADE_SINGLE_LAPS:
        state->seed.arcade_single_laps = value;
        break;
    case TITLE_OPTION_BATTLE_TIRE_DAMAGE:
        state->seed.battle_tire_damage = value;
        break;
    case TITLE_OPTION_BATTLE_CAR_DAMAGE:
        state->seed.battle_car_damage = value != 0;
        break;
    case TITLE_OPTION_BATTLE_LAPS:
        state->seed.battle_laps = value;
        break;
    case TITLE_OPTION_BATTLE_HANDICAP:
        state->seed.battle_handicap_start = value;
        break;
    case TITLE_OPTION_BATTLE_SLOW_CAR_BOOST:
        state->seed.battle_slow_car_boost = value;
        break;
    case TITLE_OPTION_REPLAY_INFO_LEVEL:
        state->replay_info_level = value;
        break;
    case TITLE_OPTION_CAMERA_POSITION:
        state->camera_position = value;
        break;
    case TITLE_OPTION_CHASE_VIEW:
        state->chase_view_type = value;
        break;
    case TITLE_OPTION_COURSE_MAP:
        state->show_course_map = value;
        break;
    case TITLE_OPTION_VIEW_ANGLE:
        state->view_angle = value;
        break;
    case TITLE_OPTION_MUSIC_VOLUME:
        state->music_volume = value;
        break;
    case TITLE_OPTION_SFX_VOLUME:
        state->sfx_volume = value;
        break;
    case TITLE_OPTION_CONTROLLER_VIBRATION:
        state->player_controllers[1].vibration_disabled = state->player_controllers[0].vibration_disabled = value != 1;
        break;
    }
}

typedef struct {
    signed char key;
    signed char mode;
    short min;
    short limit;
    short label_x;
    short value_x;
    char *label;
    char **choices;
} TitleOption;

static int title_adjust_option_value(TitleOption *option, int step, int extra)
{
    int value, old, min;
    switch (option->mode) {
    case TITLE_OPTION_MODE_COARSE:
        value = title_get_option_value(&option->key);
        old = value;
        value += step + extra;
        min = option->min;
        break;
    case TITLE_OPTION_MODE_FINE: {
        int old = title_get_option_value(&option->key);
        step *= 16;
        value = ((title_get_option_value(&option->key) + 15) / 16) * 16;
        min = option->min;
        value += step;
        if (value < min)
            value = min;
        if (value >= option->limit)
            value = option->limit - 1;
        title_set_option_value(&option->key, value);
        return old != value;
    }
    case TITLE_OPTION_MODE_OFFSET:
        step += extra;
    default:
        value = title_get_option_value(&option->key);
        old = value;
        min = option->min;
        value += step;
    }

    if (value < min)
        value = min;
    if (value >= option->limit)
        value = option->limit - 1;
    title_set_option_value(&option->key, value);
    return old != value;
}

struct TitleListEntry {
    TitleOption option;
};
struct TitleListTable {
    int scale;
    short y[1];
};
struct TitleOptionList {
    short count;
    unsigned short wrap_flags;
    short page_step;
    short cur;
    short width;
    short height;
    short gap;
    signed char arrow_w;
    signed char arrow_h;
    short x;
    short y;
    short fade_frames;
    unsigned short flags;
    short scroll_work[3];
    signed char active;
    signed char state_flags;
    short step;
    short blink;
    short fade;
    short focus;
    int (*callback)(int, void *, int);
    struct TitleListEntry *entries;
    struct TitleListTable *table;
};
struct TitlePad {
    int press;
    int hold;
    int release;
    int repeat;
};
struct TitleListItem {
    struct TitleOptionList *list;
    int arg;
    struct TitlePad *input;
    short x;
    short y;
    short scale;
};

unsigned int g_title_menu_fade_base_color = 0x02000000;
static unsigned int g_title_option_label_color = 38815292;
static unsigned int g_title_selected_option_label_color = 39866428;
static unsigned int g_title_unselected_choice_color = 0x02404040;
static unsigned int g_title_option_current_choice_color = 34225272;
unsigned int g_title_choice_menu_text_color = 39870560;

static unsigned int g_title_option_empty_segment_color = 37494284;
static unsigned int g_title_option_value_color = 41434152;

static void title_draw_option_row(TitleOption *option, int draw, int x, int y, int shade, int selected)
{
    TitleLabelText text;
    char buf1[64];
    char buf2[64];
    unsigned int color;
    unsigned int item_color;
    TitleLabelText *ctx;
    int val;

    color = g_title_option_label_color;
    val = title_get_option_value(&option->key);
    if (selected)
        color = g_title_selected_option_label_color;

    initKeyText(&text, 30);
    ctx = &text;
    ctx->flags = (ctx->flags & ~0x600000) | 0x200000;
    ctx->draw = (unsigned long *)draw;
    applyFontStyle(&ctx->font, &g_title_font_2);
    ctx->color = menu_interpolate_color(&g_title_menu_fade_base_color, &color, shade, 128);
    drawTextWithFixedWidthDigits(ctx, option->label, x + option->label_x, y, 1, -2, 0);

    switch (option->mode) {
    case TITLE_OPTION_MODE_STEP: {
        int i = 0;
        TitleLabelText *line = ctx;
        for (; ; i++) {
            char *str;
            if (i >= option->limit) break;
            item_color = g_title_unselected_choice_color;
            str = option->choices[i];
            if (i == val)
                item_color = g_title_option_current_choice_color;
            line->color = menu_interpolate_color(&g_title_menu_fade_base_color, &item_color, shade, 128);
            drawTextWithFixedWidthDigits(line, str, x + option->value_x, y, 1, -2, 0);
            x += 60;
        }
        break;
    }
    case TITLE_OPTION_MODE_FINE: {
        int i;
        for (i = 0; i < 16; i++) {
            RECT *rect;
            color = g_title_option_value_color;
            if (i * 16 >= val)
                color = g_title_option_empty_segment_color;
            rect = menu_alloc_clip((unsigned long *)draw, menu_interpolate_color(&g_title_menu_fade_base_color, &color, shade, 128));
            rect->x = option->value_x + x;
            rect->y = y - 20;
            rect->w = 5;
            rect->h = 20;
            x += 6;
        }
        break;
    }
    case TITLE_OPTION_MODE_COARSE: {
        RECT *rect;
        int pos;
        int left, right;

        color = 0x02785030;
        rect = menu_alloc_clip((unsigned long *)draw, menu_interpolate_color(&g_title_menu_fade_base_color, &color, shade, 128));
        rect->x = option->value_x + x;
        rect->w = 140;
        rect->y = y - 10;
        rect->h = 4;

        pos = x + option->value_x;
        pos += (val - option->min) * 140 / (option->limit - option->min);
        left = 0;
        color = 0x02909090;
        rect = menu_alloc_clip((unsigned long *)draw, menu_interpolate_color(&g_title_menu_fade_base_color, &color, shade, 128));
        rect->x = pos - 1;
        rect->w = 2;
        rect->y = y - 13;
        rect->h = 10;

        right = 0;
        if (val < 0)
            left = -val * 10;
        else
            right = val * 10;

        drawSpacedTextRightAligned(&text, g_title_option_slider_labels_and_format, x + option->value_x + 16, y + 18, 1);
        crt_sprintf_gtos_alias(buf1, g_title_option_slider_labels_and_format + 10, right);
        drawTextWithFixedWidthDigitsRightAligned(&text, buf1, x + option->value_x + 56, y + 18, 1, -2, 0);
        drawSpacedTextRightAligned(&text, g_title_option_slider_labels_and_format + 5, x + option->value_x + 96, y + 18, 1);
        crt_sprintf_gtos_alias(buf1, g_title_option_slider_labels_and_format + 10, left);
        drawTextWithFixedWidthDigitsRightAligned(&text, buf1, x + option->value_x + 136, y + 18, 1, -2, 0);
        break;
    }
    case TITLE_OPTION_MODE_OFFSET:
        strcpy(buf2, g_title_option_default_and_value_format);
        if (val >= 2)
            crt_sprintf_gtos_alias(buf2, g_title_option_default_and_value_format + 9, val);
        color = g_title_option_value_color;
        ctx->color = menu_interpolate_color(&g_title_menu_fade_base_color, &color, shade, 128);
        drawTextWithFixedWidthDigits(ctx, buf2, x + option->value_x, y, 1, -2, 0);
        break;
    }
}

int title_option_row_event(int event, struct TitleListItem *item, int index)
{
    struct TitleOptionList *list = item->list;
    const int *scale = &list->table->scale;
    const struct TitleListTable *layout = list->table;
    TitleOption *option = &list->entries[index].option;
    int table_scale = *scale;
    int arg;
    int x, y;
    struct TitlePad *pad;
    int cur, shade;
    int result = 1;

    y = item->y;
    arg = item->arg;
    x = item->x;
    pad = item->input;
    cur = list->cur;
    shade = item->scale * table_scale >> 7;

    switch (event) {
    case TITLE_OPTION_EVENT_CHANGED:
        if (index == cur && pad) {
            int step = 0, extra = 0;
            int held = pad->hold | pad->repeat;
            if (held & 4)
                step = -1;
            if (held & 8)
                step = 1;
            held = pad->press;
            if (held & 0x10)
                extra = -1;
            if (held & 0x1000)
                extra = 1;
            if ((step != 0) | (extra != 0)) {
                if (title_adjust_option_value(option, step, extra) && step)
                    play_menu_sfx(5);
            }
        }
        break;
    case TITLE_OPTION_EVENT_CONFIRM:
        y += layout->y[index];
        if ((cur >= 0) & (index != cur))
            shade >>= 1;
        title_draw_option_row(option, arg, x, y, shade, index == cur);
        break;
    case TITLE_OPTION_EVENT_CANCEL:
        break;
    }
    return result;
}
