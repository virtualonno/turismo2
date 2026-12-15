/*
 * Arcade course unlock checks, lap-record/rank display rows, Bonus Items
 * movie menu (2 choices NTSC, 1 choice PAL), and text modal pages.
 */
#include "arcade_hooks_internal.h"

/* Cut 4th Arcade difficulty (A3S..A3C) stays disabled in all retail builds. */
unsigned int arcade_is_fourth_level_available(void)
{
    return 0;
}

int arcade_is_course_group_available(int kind)
{
    struct entry {
        signed char data[164];
    };
    struct {
        unsigned char pad[5144];
        struct entry groups[1][10];
    } *save;
    struct entry *p;
    int ret = 1;
    int i;

    if (kind < 0)
        return ret;
    i = 0;
    save = (void *)&g_race_block_base;
    p = save->groups[kind];
    for (;;) {
        if (i < 10) {
            if (p->data[1] == 0)
            ret = 0;
        p++;
        i++;
        } else { return ret; }
    }

    return ret;
}

extern int g_arcade_course_rank_flags;

static unsigned int arcade_all_courses_meet_rank_requirement(void)
{
    struct FlagBits {
        unsigned char b0 : 1;
        unsigned char b1 : 1;
        unsigned char b2 : 1;
    };
    struct {
        void *ptr;
        int pad[2];
        int idx;
    } *p = (void *)gArcadeCourseRecords;
    struct {
        unsigned char pad[184];
        struct FlagBits flags[1];
    } *save = (void *)&g_race_block_base;
    struct FlagBits *flags = save->flags;

next:
    if (p->ptr != 0) {
        if (p->idx >= 0) {
            struct FlagBits f = flags[p->idx];
            if ((f.b2 | f.b1) == 0)
                return 0;
        }
        p++;
        goto next;
    }
    return 1;
}

extern int g_arcade_second_record_option_enabled;

static unsigned int arcade_is_second_record_option_enabled(void)
{
    unsigned int var1;

    var1 = *(unsigned char *)&g_arcade_second_record_option_enabled != 0;
    return var1;
}

extern int gArcadeCourseRecordList[];
extern int g_arcade_course_record_dialog_config[];
extern unsigned char g_arcade_course_record_dialog[60];
extern short g_arcade_course_record_list_count;
int initMenuDialog(void *, void *);

extern void drawOpaqueGradientRect(void *, void *);
extern unsigned int g_arcade_record_indexed_row_sprite[];
extern unsigned int g_arcade_record_indexed_row_alternate_sprite[];
extern unsigned int gArcadeRecordUnindexedRowSprite[];
extern unsigned int gArcadeRecordUnindexedAlternateRowSprite[];
extern unsigned int gArcadeRecordRankSprites[];
extern unsigned int gArcadeRecordAlternateBadgeSprite[];
extern unsigned int gArcadeRecordRowMarkerSprite[];
extern unsigned char gArcadeRecordTextAndBoxFadeBase[];
extern unsigned char gArcadeRecordSpriteFadeBase[];
extern unsigned char gArcadeRecordRowLabelColor[];
extern unsigned char gArcadeRecordRowBackgroundColor[];
extern unsigned char gArcadeRecordRowHighlightColor[];
extern unsigned char gArcadeRecordMarkerDefaultColor[];
extern unsigned char gArcadeRecordMarkerUpperRankColor[];
extern unsigned int gArcadeRecordRowBoxColors[];

/* Draws one course completion row on the arcade records screen with difficulty
 * trophy sprites, gradient bar fill, and brightness-interpolated track name. */
static void arcade_draw_course_record_row(const unsigned int entry, unsigned int menu, unsigned int draw, int px, int py, int brightness)
{
    typedef struct { long vx, vy, vz; } Vec3;
    extern struct ArcadeFontTable g_arcade_ui_font_table;
    struct MenuSliderTextContext {
        Vec3 font;
        unsigned int flags;
        void *draw;
        unsigned int color;
    };
    struct Row {
        char *label;
        char alternate, highlight, marker;
        int color;
        int index;
    };
    struct FlagBits {
        unsigned char b0 : 1;
        unsigned char b1 : 1;
        unsigned char b2 : 1;
    };
    struct { short x, y, w, h; int dark, light; } box;
    unsigned int color;
    struct Row *row = (struct Row *)entry;
    int rank = -1;
    int x = px;
    int alternate, raw;
    int level;
    struct MenuSliderTextContext *text;
    int y;
    int index;
    char *label;
    int marker, left, show;
    struct FlagBits *flags;
    unsigned int *sprite, *icon;

    do { raw = row->alternate; } while (0);
    level = brightness;
    text = *(struct MenuSliderTextContext **)(menu + 452);
    y = py;
    index = row->index;
    do { alternate = raw != 0; } while (0);
    alternate &= 1;
    applyFontStyle(&text->font, &g_arcade_ui_font_table);
    flags = (struct FlagBits *)&g_arcade_course_rank_flags;
    text->flags = (text->flags & ~0x600000) | 0x200000;
    text->draw = (void *)draw;
    text->color = menu_interpolate_color(gArcadeRecordTextAndBoxFadeBase, gArcadeRecordRowLabelColor, level, 128);
    label = ((struct Row *)entry)->label;
    drawSpacedText(text, label, x - 72, y + 8, 1);
    color = gArcadeRecordRowBoxColors[6];
    if (((struct Row *)entry)->color >= 0)
        color = gArcadeRecordRowBoxColors[((struct Row *)entry)->color];
    box.x = x - 154;
    box.y = y - 12;
    box.w = 26;
    box.h = 24;
    box.dark = menu_interpolate_color(gArcadeRecordTextAndBoxFadeBase, (unsigned char *)&color, level, 512);
    box.light = menu_interpolate_color(gArcadeRecordTextAndBoxFadeBase, (unsigned char *)&color, level, 128);
    drawOpaqueGradientRect((void *)draw, &box);
    gpu_alloc_draw_mode(draw, 544);

    marker = ((struct Row *)entry)->marker != 0;
    show = 0;
    if (index >= 0)
        show = marker & 1;
    if (show) {
        struct FlagBits f;
        color = menu_interpolate_color(gArcadeRecordSpriteFadeBase, gArcadeRecordMarkerDefaultColor, level, 128);
        f = flags[index];
        if (f.b1 | f.b2)
            color = menu_interpolate_color(gArcadeRecordSpriteFadeBase, gArcadeRecordMarkerUpperRankColor, level, 128);
        icon = gArcadeRecordRowMarkerSprite;
        sprite = (unsigned int *)ot_alloc_sprite(draw, color);
        left = ((short)((unsigned short *)icon)[2] >> 1) - 144;
        sprite[0] = (x - left) + ((y - ((short)((unsigned short *)icon)[3] >> 1)) << 16);
        sprite[1] = gArcadeRecordRowMarkerSprite[0];
        sprite[2] = icon[1];
        gpu_alloc_draw_mode(draw, ((unsigned short *)icon)[4]);
    }
    if (index >= 0) {
        struct FlagBits f = flags[index];
        if (f.b2 & 1)
            rank = 2;
        else if (f.b1 & 1)
            rank = 1;
        else if (f.b0)
            rank = 0;
        if (rank >= 0) {
            icon = gArcadeRecordRankSprites + rank * 3;
            sprite = (unsigned int *)ot_alloc_sprite(draw, level | level << 8 | level << 16);
            left = ((short)((unsigned short *)icon)[2] >> 1) + 108;
            sprite[0] = (x - left) + ((y - ((short)((unsigned short *)icon)[3] >> 1)) << 16);
            sprite[1] = icon[0];
            sprite[2] = icon[1];
            gpu_alloc_draw_mode(draw, ((unsigned short *)icon)[4]);
        }
        icon = g_arcade_record_indexed_row_sprite;
        if (alternate) {
            if (rank == 2) {
                icon = gArcadeRecordAlternateBadgeSprite;
                sprite = (unsigned int *)ot_alloc_sprite(draw, level | level << 8 | level << 16);
                left = ((short)((unsigned short *)icon)[2] >> 1) + 93;
                sprite[0] = (x - left) + ((y - ((short)((unsigned short *)icon)[3] >> 1)) << 16);
                sprite[1] = gArcadeRecordAlternateBadgeSprite[0];
                sprite[2] = icon[1];
                gpu_alloc_draw_mode(draw, ((unsigned short *)icon)[4]);
            }
            icon = g_arcade_record_indexed_row_alternate_sprite;
        }
    } else {
        icon = gArcadeRecordUnindexedRowSprite;
        if (alternate) {
            icon = gArcadeRecordAlternateBadgeSprite;
            sprite = (unsigned int *)ot_alloc_sprite(draw, level | level << 8 | level << 16);
            left = ((short)((unsigned short *)icon)[2] >> 1) + 93;
            sprite[0] = (x - left) + ((y - ((short)((unsigned short *)icon)[3] >> 1)) << 16);
            sprite[1] = gArcadeRecordAlternateBadgeSprite[0];
            sprite[2] = icon[1];
            gpu_alloc_draw_mode(draw, ((unsigned short *)icon)[4]);
            icon = gArcadeRecordUnindexedAlternateRowSprite;
        }
    }
#if !GT2_HAS_RECORD_LIST_CAPTION
    color = menu_interpolate_color(gArcadeRecordSpriteFadeBase, gArcadeRecordRowLabelColor, level, 128);
#else
    color = menu_interpolate_color(gArcadeRecordSpriteFadeBase, gArcadeRecordRowBackgroundColor, level, 128);
#endif
    if (((struct Row *)entry)->highlight)
        color = menu_interpolate_color(gArcadeRecordSpriteFadeBase, gArcadeRecordRowHighlightColor, level, 128);
    sprite = (unsigned int *)ot_alloc_sprite(draw, color);
    left = ((short)((unsigned short *)icon)[2] >> 1);
    sprite[0] = (x - left) + ((y - ((short)((unsigned short *)icon)[3] >> 1)) << 16);
    sprite[1] = icon[0];
    sprite[2] = icon[1];
    gpu_alloc_draw_mode(draw, ((unsigned short *)icon)[4]);
#if GT2_HAS_RECORD_LIST_CAPTION
    gpu_alloc_draw_mode(draw, 32);
#endif
}

static int arcade_course_record_list_callback(int arg1, unsigned int arg2, unsigned int arg3)
{
    struct Inner {
        char pad0[20];
        short f14;
        char pad1[14];
        short f24;
        short f26;
        char pad2[4];
        unsigned int f2c;
    };
    struct Outer {
        struct Inner *f0;
        unsigned int f4;
        int pad;
        short f0c;
        short f0e;
        short f10;
    };
    int action = arg1;
    struct Outer *o = (struct Outer *)arg2;
    struct Inner *in = o->f0;
    unsigned int p4 = o->f4 + 4;
    int x = o->f0c;
    int y = o->f0e;
    unsigned int f2c = in->f2c;

    arg1 = 0;
    switch (action) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 5:
    case 6:
    case 7:
        break;
    case 4: {
        int v = (((in->f24 << 7) / in->f14) * o->f10) >> 7;
        if (v > 0) {
            int f26 = in->f26;
            int normal = f26 >= 0;
            int special = f26 < -1;
            if (normal | special) {
                arcade_draw_course_record_row((unsigned int)(gArcadeCourseRecords + arg3), f2c, p4, x, y, v);
            }
        }
        break;
    }
    case 8:
        arg1 = 1;
        break;
    }
    return arg1;
}

void arcade_init_course_record_menu(void *menu)
{
    struct {
        void *ptr;
        int pad;
        int kind, idx;
    } *p = (void *)gArcadeCourseRecords;
    int count;

    (*(int **)((char *)menu + 456))[5] = GT2_MENU_DELAY_FRAMES;
    initMenuDialog(&g_arcade_course_record_dialog, &g_arcade_course_record_dialog_config);
    count = 0;
    for (;;) {
        int ok;
        if (!p->ptr)
            break;
        ok = arcade_is_course_group_available(p->kind) == 1;
        if (!ok)
            break;
        p++;
        count++;
    }
    *(short *)&gArcadeCourseRecordList = count;
    initMenuList(&gArcadeCourseRecordList, arcade_course_record_list_callback, menu);
    g_arcade_course_record_list_count = count;
}

struct RecordChoice {
    unsigned char flags, mode;
    short value;
    void *state;
    unsigned int *style, *image;
    int index;
};
extern struct RecordChoice g_arcade_record_option_choices[];
extern int g_arcade_record_options_list[];

extern int g_arcade_record_options_menu_entry[];
extern void openMenuDialog(void *);
extern void menu_clamp_selection(void *, int, int);
extern int updateMenuDialog(void *, void *);
extern void startMenuDialogClose(void *);

int arcade_update_course_record_menu(struct ArcadeStack *menu, int active)
{
    struct ArcadeCountdown *p = *(struct ArcadeCountdown **)((char *)menu + 456);
    void *input = (char *)menu + 420;
    int result = 0;
    int action;

    if (p->timer > 0 && --p->timer == 0) {
        startMenuListOpen(&gArcadeCourseRecordList);
        openMenuDialog(&g_arcade_course_record_dialog);
    }
    if (!active)
        input = 0;
    action = handleMenuListInput(&gArcadeCourseRecordList, input);
    menu_clamp_selection(&gArcadeCourseRecordList, 5, g_arcade_course_record_list_count - 5);
    if (action == -3)
        play_menu_sfx(6);
    action = updateMenuDialog(&g_arcade_course_record_dialog, input);
    switch (action) {
    case -2:
        break;
    case -1:
        play_menu_sfx(4);
        startMenuListClose(&gArcadeCourseRecordList);
        startMenuDialogClose(&g_arcade_course_record_dialog);
        result = 2;
        break;
    case 0: {
        int enabled = 1;
#if GT2_LOCK_RECORD_OPTIONS
        enabled = arcade_all_courses_meet_rank_requirement();
        enabled |= arcade_is_second_record_option_enabled();
#endif
        if (enabled) {
            play_menu_sfx(3);
            startMenuListClose(&gArcadeCourseRecordList);
            startMenuDialogClose(&g_arcade_course_record_dialog);
            arcade_push_stack_entry(menu, (int)&g_arcade_record_options_menu_entry);
            result = 1;
        } else {
            play_menu_sfx(0);
        }
        break;
    }
    }
    return result;
}

extern void initKeyText(void *, int);
extern void slot_button_draw(void *, void *, void *);
extern unsigned int gArcadeRecordListPanelSprites[];
extern unsigned char gArcadeRecordListCaptionColor[];
extern char g_arcade_course_record_list_caption[];

void arcade_draw_course_record_menu(unsigned char *menu, unsigned char *context)
{
    typedef struct { long vx, vy, vz; } Vec3;
    extern struct ArcadeFontTable g_arcade_ui_font_table;
    struct KeyText {
        Vec3 font;
        unsigned int flags;
        void *orderingTable;
        unsigned int color;
    };
    unsigned char *state = *(unsigned char **)(8 + context);
    struct KeyText *text = *(struct KeyText **)(menu + 452);
    short *panel;
    unsigned short *data;
    unsigned int *sprite;
    int level, color, phase, visible;

#if GT2_HAS_RECORD_LIST_CAPTION
    initKeyText(text, 30);
    text->orderingTable = state;
    applyFontStyle(&text->font, &g_arcade_ui_font_table);
    text->flags = (text->flags & ~0x600000) | 0x200000;
#endif
    slot_button_draw(&g_arcade_course_record_dialog, state, text);
    panel = (short *)&gArcadeCourseRecordList;
    draw_ui_list(panel, state + 8);
    phase = panel[19];
    visible = phase >= 0;
    visible |= phase < -1;
    if (visible) {
        level = (panel[18] << 7) / panel[10];
        data = (unsigned short *)gArcadeRecordListPanelSprites;
        color = level | level << 8 | level << 16;
        sprite = (unsigned int *)ot_alloc_sprite(state, color);
        sprite[0] = ((102 - ((short)data[3] >> 1)) << 16) + (96 - ((short)data[2] >> 1));
        sprite[1] = gArcadeRecordListPanelSprites[0];
        sprite[2] = gArcadeRecordListPanelSprites[1];
        gpu_alloc_draw_mode(state, data[4]);
        data += 6;
        sprite = (unsigned int *)ot_alloc_sprite(state, color);
        sprite[0] = ((102 - ((short)data[3] >> 1)) << 16) + (250 - ((short)data[2] >> 1));
        sprite[1] = ((unsigned int *)data)[0];
        sprite[2] = ((unsigned int *)data)[1];
        gpu_alloc_draw_mode(state, data[4]);
#if GT2_HAS_RECORD_LIST_CAPTION
        text->color = menu_interpolate_color(gArcadeRecordTextAndBoxFadeBase, gArcadeRecordListCaptionColor, level, 128);
        drawSpacedTextCentered(text, g_arcade_course_record_list_caption, 176, 138, 1);
#endif
    }
}

void arcade_init_record_options_menu(unsigned int arg1)
{
    struct ArcadeCountdown *q = *(struct ArcadeCountdown **)((char *)arg1 + 456);
    struct ArcadeCountdown *p = q;

    q->timer = GT2_MENU_DELAY_FRAMES;
    g_arcade_record_option_choices[0].flags |= 0x80;
    if (arcade_all_courses_meet_rank_requirement() != 0) {
        g_arcade_record_option_choices[0].flags &= 0x7f;
    }
    g_arcade_record_option_choices[1].flags |= 0x80;
    if (arcade_is_second_record_option_enabled() != 0) {
        g_arcade_record_option_choices[1].flags &= 0x7f;
    }
    arcade_init_menu_list(g_arcade_record_options_list);
    ((char *)g_arcade_record_options_list)[20] = 0;
    p->mode = 1;
}

extern int g_arcade_record_option_countdown_entry[];
extern short g_arcade_selected_record_option;

int arcade_update_record_options_menu(struct ArcadeStack *menu, int active)
{
    struct ArcadeCountdown *p = *(struct ArcadeCountdown **)(456 + (char *)menu);
    void *input = (char *)menu + 420;
    int result = 0;
    int mode;
    int action;
    enum { transitionFrames = GT2_FADE_FRAMES };

    if (p->timer > 0 && --p->timer == 0) {
        arcade_open_menu_list(g_arcade_record_options_list);
    }
    mode = p->mode;
    if (mode > 0) {
        mode++;
        if (mode > transitionFrames)
            mode = transitionFrames;
    }
    if (mode < 0)
        mode++;
    p->mode = mode;
    if (!active)
        input = 0;
    action = arcade_update_menu_list(g_arcade_record_options_list, input);
    switch (action) {
    case -4:
        play_menu_sfx(0);
        break;
    case -3:
        play_menu_sfx(6);
        break;
    case -2:
        break;
    case -1:
        play_menu_sfx(4);
        p->mode = -transitionFrames;
        arcade_close_menu_list(g_arcade_record_options_list);
        result = 2;
        break;
    default:
        play_menu_sfx(3);
        arcade_close_menu_list(g_arcade_record_options_list);
        arcade_stop_default_sequence();
        *(unsigned short *)&g_arcade_selected_record_option = 0;
        if (action != 0)
            *(unsigned short *)&g_arcade_selected_record_option = 1;
        arcade_push_stack_entry(menu, (int)&g_arcade_record_option_countdown_entry);
        result = 1;
        break;
    }
    return result;
}

extern unsigned int g_arcade_record_menu_center_sprite[];

void arcade_draw_record_options_menu(unsigned char *menu, unsigned char *context)
{
    void *state = *(void **)(context + 8);
    int index = *(int *)(menu + 452);
    struct ArcadeCountdown *p = *(struct ArcadeCountdown **)(menu + 456);
    unsigned int *sprite;
    unsigned short *data;
    int level, xy;
    unsigned int color;

    arcade_draw_menu_list(g_arcade_record_options_list, state, index);
    level = p->mode;
    if (level < 0)
        level = -level;
    color = (level << 7) / GT2_FADE_FRAMES;
    sprite = (unsigned int *)ot_alloc_sprite(state, color | color << 8 | color << 16);
    data = (unsigned short *)g_arcade_record_menu_center_sprite;
    xy = (150 - ((short)data[3] >> 1)) << 16;
    xy += 176;
    sprite[0] = xy - ((short)data[2] >> 1);
    sprite[1] = g_arcade_record_menu_center_sprite[0];
    sprite[2] = g_arcade_record_menu_center_sprite[1];
    gpu_alloc_draw_mode(state, data[4]);
}

unsigned int arcade_init_record_option_countdown(unsigned int arg1)
{
    struct ArcadeCountdown *p = *(struct ArcadeCountdown **)(arg1 + 456);
    return p->timer = GT2_RECORD_MENU_TIMER;
}

int arcade_update_record_option_countdown(struct ArcadeStack *s)
{
    struct ArcadeCountdown *p = *(struct ArcadeCountdown **)(456 + (char *)s);
    int result = 0;

    if (p->timer > 0 && --p->timer == 0) {
        result = 5;
        if (*(short *)&g_arcade_selected_record_option)
            result = 6;
    }
    return result;
}

void arcade_draw_record_option_countdown_noop(void)
{
}

extern struct RecordView *g_record_view;
extern void texture_loader_rasterize_glyph_codes(void *, const unsigned char *);

extern char g_arcade_record_gauge_label_0[];
void resetTextureGlyphCache(void *);

void transition_reset_glyph_cache(void)
{
    void *state = *(void **)(8 + (unsigned char *)g_record_view);

    if (!g_race_block_base) {
        const unsigned char *entries;
        resetTextureGlyphCache(state);
        entries = (const unsigned char *)g_arcade_record_gauge_label_0;
        texture_loader_rasterize_glyph_codes(state, entries);
        texture_loader_rasterize_glyph_codes(state, entries + 17);
    }
}

void transition_cache_glyph_codes(unsigned int arg)
{
    const unsigned char *entries = (const unsigned char *)arg;
    void *state = *(void **)(8 + (unsigned char *)g_record_view);
    if (!g_race_block_base)
        texture_loader_rasterize_glyph_codes(state, entries);
}

struct TextureState;
struct GlyphQuad {
    unsigned int color;
    short x0, y0;
    unsigned char u0, v0;
    unsigned short clut;
    short x1, y1;
    unsigned char u1, v1;
    unsigned short tpage;
    short x2, y2;
    unsigned char u2, v2;
    unsigned short pad2;
    short x3, y3;
    unsigned char u3, v3;
    unsigned short pad3;
};

struct SpriteTile;
struct SpriteTile *findOrAllocateTextureGlyph(struct TextureState *state, int code);
unsigned long *enqueueTextureGlyphQuad(struct SpriteTile *glyph, unsigned long *ot, unsigned long color);

void ArcadeDrawAlignedText(unsigned long *ot, const unsigned char *text, int x, int y,
                   int centered, unsigned long color)
{
    struct TextureState *state = *(struct TextureState **)(8 + (unsigned char *)g_record_view);
    const unsigned char *p;
    int width = 0;

    if (g_race_block_base)
        return;
    if (centered) {
        const unsigned char *scan;
        for (scan = text; *scan; scan += 2)
            width += 12;
        x -= width >> 1;
    }
    for (p = text; ; p += 2) {
        struct SpriteTile *glyph;
        if (!p[0])
            break;
        glyph = findOrAllocateTextureGlyph(state, (p[0] << 8) | p[1]);
        if (glyph) {
            struct GlyphQuad *quad = (struct GlyphQuad *)enqueueTextureGlyphQuad(glyph, ot, color | 0x02000000);
            quad->x0 = x;
            quad->y0 = y;
            quad->x1 = x + 15;
            quad->y1 = y;
            quad->x2 = x;
            quad->y2 = y + 31;
            quad->x3 = x + 15;
            quad->y3 = y + 31;
            quad->tpage = (quad->tpage & ~0x60) | 0x20;
        }
        x += 12;
    }
}

extern char g_arcade_text_record_buffer[];
extern char g_arcade_page_heading_2[];
extern char g_arcade_page_heading_3[];
extern char g_arcade_page_heading_4[];
extern char g_arcade_page_heading_5[];
extern char g_arcade_page_heading_6[];
extern char g_arcade_pair_car_selection_heading[];
extern char g_arcade_record_view_heading[];
extern char g_arcade_page_heading_9[];
extern char g_arcade_course_record_dialog_label[];
extern char g_arcade_record_choice_0_icon[];
extern char g_arcade_record_choice_1_icon[];
extern char g_arcade_course_record_heading[];

/* Each page supplies enter, update and draw callbacks, then its heading

/* Texture, dimensions and page for the record selection sprites. */
unsigned int g_arcade_record_menu_center_sprite[] = { 0x7db00000, 0x003400d4, 28 };
unsigned int g_arcade_record_choice_0_sprite[] = { 0x7db13400, 0x00550100, 28 };
unsigned int g_arcade_record_choice_1_sprite[] = { 0x7db28900, 0x00550100, 28 };
unsigned int g_arcade_record_indexed_row_sprite[] = { 0x7db3de00, 0x001800fc, 28 };
unsigned int g_arcade_record_indexed_row_alternate_sprite[] = { 0x7db40000, 0x001800fc, 29 };
unsigned int gArcadeRecordUnindexedRowSprite[] = { 0x7db51800, 0x001800fc, 29 };
unsigned int gArcadeRecordUnindexedAlternateRowSprite[] = { 0x7db63000, 0x001800fc, 29 };
unsigned int gArcadeRecordListPanelSprites[] = {
    0x7db74800, 0x0016008c, 29,
    0x7df05e00, 0x00140090, 29,
    0x7df14890, 0x0021004c, 29
};
unsigned int gArcadeRecordRankSprites[] = {
    0x7df200d4, 0x0010000c, 28,
    0x7df300e0, 0x0010000c, 28,
    0x7df400ec, 0x0010000c, 28
};
unsigned int gArcadeRecordAlternateBadgeSprite[] = { 0x7df510d4, 0x0010000c, 28 };
unsigned int gArcadeRecordRowMarkerSprite[] = { 0x7df620d4, 0x00140024, 28 };
unsigned char gArcadeRecordTextAndBoxFadeBase[] = { 0, 0, 0, 2 };
unsigned char gArcadeRecordSpriteFadeBase[] = { 0, 0, 0, 0 };
unsigned char gArcadeRecordRowLabelColor[] = { 64, 64, 64, 2 };
#if !GT2_HAS_RECORD_LIST_CAPTION
unsigned char gArcadeRecordRowHighlightColor[] = { 64, 64, 12, 2 };
#else
static unsigned char record_highlight[] = { 64, 64, 12, 2 };
unsigned char gArcadeRecordRowBackgroundColor[] = { 32, 32, 32, 2 };
unsigned char gArcadeRecordRowHighlightColor[] = { 32, 32, 6, 2 };
unsigned char gArcadeRecordListCaptionColor[] = { 0, 48, 96, 0 };
#endif
unsigned char gArcadeRecordMarkerDefaultColor[] = { 32, 32, 32, 0 };
unsigned char gArcadeRecordMarkerUpperRankColor[] = { 120, 75, 0, 0 };
unsigned int gArcadeRecordRowBoxColors[] = {
    0x0078dc, 0x0000d4, 0x502878, 0x8c1450, 0xb40000, 0x8c640a, 0x0a9000
};
int gArcadeCourseRecordList[13] = {
    0, 10, 0x00180100, 0x0a060002, GT2_RECORD_DIALOG_POSITION,
    GT2_RECORD_PANEL_TIMING
};
int g_arcade_course_record_dialog_config[] = {
    GT2_RECORD_DIALOG_LABEL_POSITION, (int)g_arcade_course_record_dialog_label,
    0x020c82aa, 0x0280400c, 0x02785028, 0x00100104, (int)&g_arcade_ui_font_table
};
static unsigned int record_choice_style[] = {
    GT2_RECORD_OPTION_TIMING, GT2_RECORD_OPTION_FADE, 0x00800040
};
struct RecordChoice g_arcade_record_option_choices[] = {
    { 1, 0, -1, g_arcade_record_choice_0_icon, record_choice_style, g_arcade_record_choice_0_sprite, 0 },
    { 1, 0, -1, g_arcade_record_choice_1_icon, record_choice_style, g_arcade_record_choice_1_sprite, 1 }
};
/* PAL trims the list to 1 entry (GT Mode Ending only) via GT2_RECORD_OPTION_STEPS/FIRST. */
int g_arcade_record_options_list[8] = {
    GT2_RECORD_OPTION_STEPS, 0x00550100, 8, (int)(g_arcade_record_option_choices + GT2_RECORD_OPTION_FIRST), 0x00c800b0
};
int g_arcade_course_record_menu_entry[21] = {
    (int)arcade_init_course_record_menu, (int)arcade_update_course_record_menu,
    (int)arcade_draw_course_record_menu,
    0x000a16c0, (int)g_arcade_course_record_heading
};
int g_arcade_record_options_menu_entry[21] = {
    (int)arcade_init_record_options_menu, (int)arcade_update_record_options_menu, (int)arcade_draw_record_options_menu,
};
int g_arcade_record_option_countdown_entry[21] = {
    (int)arcade_init_record_option_countdown, (int)arcade_update_record_option_countdown, (int)arcade_draw_record_option_countdown_noop,
};
