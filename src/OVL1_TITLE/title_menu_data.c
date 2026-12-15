#include "title_storage.h"
#include "title_context.h"
#include "race_game_state.h"
#include "gt2_config.h"
#include "vector_copy.h"
#include "title_text.h"
#include "title_menu_display.h"
#include "title_glyph_quad.h"
#include "title_menu_select.h"
#include "screen_transition.h"
#include "title_card_prompts.h"
#include "title_texture.h"

extern unsigned char *g_title_load_state_ptr;

struct TextureState;
extern void texture_loader_rasterize_glyph_codes(struct TextureState *state, const unsigned char *entries);

extern unsigned char g_arcade_record_gauge_label_0[];
void resetTextureGlyphCache(struct TextureState *state);

extern unsigned char g_title_car_purchase_messages[];

struct TitleFlagRecord {
    char reserved;
    char flag;
    char rest[162];
};
extern struct TitleFlagRecord g_title_first_unlock_records[], g_title_second_unlock_records[];

static __inline__ void enable_records(struct TitleFlagRecord *p, int count)
{
    int i;
    for (i = 0; ; ++i) {
        if (i >= count) return;
        if (!p[i].flag) p[i].flag = 1;
    }
}


extern char g_title_font_3[];
extern Vec3 g_title_font_2;
extern Vec3 g_title_font_1;
static TitleMenuSetup s_title_menu_setup = {
    0,
    0,
    0,
    { (void *)&g_title_font_3, (void *)&g_title_font_2, (void *)&g_title_font_1 },
    30,
};
#include "title_page_data.h"
#include "gt2_timing.h"
typedef struct {
    unsigned char reserved[20];
    int busy;
} TitleListView;

typedef struct {
    short count;
    short reserved_02;
    short reserved_04;
    short cursor;
    short width, height, spacing, flags, x, y;
    short field_14;
    short visible;
    unsigned char reserved_18[12];
    short field_24;
    short field_26;
    unsigned char reserved_28[4];
    TitleListView *view;
    void *layout;
} TitleList;

TitleMenuStyle g_title_car_list_credits_gauge = {
    0x00180080, GT2_REFRESH_HZ / 15, 0, { 0x3490, 0x10140 }
};
TitleMenuStyle g_title_car_list_capacity_gauge = {
    0x00180080, GT2_REFRESH_HZ / 15, 1, { 0x90480b, 0x400101 }
};
TitleList g_title_car_purchase_list = {
    0, 12, 9, 0, 256, 24, 3, 0xa06, 176, 120, GT2_FADE_FRAMES, 9
};
int g_title_car_purchase_confirm_config[12] = {
    0x01a400b0, (int)TITLE_LABEL(0x8ba, 0x8e0, 0x8e7),
    (int)TITLE_LABEL(0x8d0, 0x8f6, 0x8fd), (int)TITLE_LABEL(0x8d4, 0x8fa, 0x901),
    0x020a6e96, 0x02c8c8c8, 0x020a6e96, 0x023c3228, 0x1000c, 16, (int)&g_title_font_2, 5
};
#if GT2_US_ARCADE
#define TITLE_TIMER_DRAW title_choice5_root_draw
#else
#define TITLE_TIMER_DRAW title_noop_stub_c
#endif
extern void title_init_timer_task(int), TITLE_TIMER_DRAW(void), title_task_sound_transition_enter(int), title_menu_noop_callback(void);
extern int title_choice5_root_update(int), title_task_sound_transition_update(void);
struct TitlePageData g_title_menu_page_pair[2] = {
    { title_init_timer_task, title_choice5_root_update, TITLE_TIMER_DRAW },
    { title_task_sound_transition_enter, title_task_sound_transition_update, title_menu_noop_callback }
};
extern void title_init_row_menu(int), title_draw_row_menu(void *);
extern int title_update_row_menu(int);
struct TitlePageData g_title_menu_labeled_page = {
    title_init_row_menu, title_update_row_menu, title_draw_row_menu, 0xd6142c, TITLE_LABEL(0x69f, 0x6c3, 0x6c7)
};
extern void title_menu_init_setup(void), title_setup_car_purchase_list(void), title_setup_record_merge_menu(void), title_setup_record_unlock_menu(void);
extern int title_update_car_purchase_entry_menu(int), title_update_garage_list_menu(int), title_update_record_merge_menu(int), title_update_record_unlock_menu(int);
extern unsigned int title_draw_car_purchase_entry_menu(unsigned int, unsigned int, unsigned int);
extern unsigned int title_draw_record_merge_menu(unsigned int, unsigned int, unsigned int);
extern unsigned int title_draw_record_unlock_menu(unsigned int, unsigned int, unsigned int);
struct TitlePageData g_title_menu_page_data_a = {
    title_menu_init_setup, title_update_car_purchase_entry_menu, title_draw_car_purchase_entry_menu, 0xd68c9a, TITLE_LABEL(0x6b0, 0x6d5, 0x6d9)
};
extern void title_draw_garage_list_menu(char **);
#define TITLE_LIST_DRAW title_draw_garage_list_menu
struct TitlePageData g_title_car_purchase_list_page = {
    title_setup_car_purchase_list, title_update_garage_list_menu, TITLE_LIST_DRAW, 0xd68c9a, TITLE_LABEL(0x6b0, 0x6d5, 0x6d9)
};
struct TitlePageData g_title_menu_page_data_b = {
    title_setup_record_merge_menu, title_update_record_merge_menu, title_draw_record_merge_menu, 0x90b4d6, TITLE_LABEL(0x6ba, 0x6df, 0x6e3)
};
struct TitlePageData g_title_menu_page_data_c = {
    title_setup_record_unlock_menu, title_update_record_unlock_menu, title_draw_record_unlock_menu, 0x7878d6, TITLE_LABEL(0x6cb, 0x6f1, 0x6f5)
};


void title_menu_init_setup(void)
{
    TitleMenuSetup *setup = &s_title_menu_setup;
    setup->menu = (TitleMenuHeader *)g_title_font_end;
    setup->data = g_title_overlay_head.work.textures;
    setup->state = g_title_ctx_state;
    title_load_bind_menu_setup(setup);
    title_load_start_menu(0);
}


void push_page__8BaseMenuP12BaseMenuPage();
void set_sound_mode(int index);

int title_update_car_purchase_entry_menu(int active)
{
    int result = 0;
    void *input = (char *)g_title_menu_ptr + 420;

    if (!active)
        input = 0;
    switch (title_load_update_menu(input)) {
    case 0:
        break;
    case 2:
        set_sound_mode(3);
        push_page__8BaseMenuP12BaseMenuPage(g_title_menu_ptr, &g_title_car_purchase_list_page);
        result = 1;
        break;
    case 1:
        set_sound_mode(4);
        result = 2;
        break;
    }
    return result;
}


unsigned int title_draw_car_purchase_entry_menu(unsigned int arg1, unsigned int arg2, unsigned int arg3)
{
    unsigned int var1;
    unsigned int var2;

    var1 = *(unsigned int *)(void *)(8 + arg1) + 16;
    var2 = title_load_draw_menu((unsigned long *)var1, arg2, arg3);
    return var2;
}


typedef struct {
    unsigned int time;
    unsigned char body[16];
} TitleRecord;

typedef struct {
    int reserved;
    TitleRecord records[5];
    char names[5][12];
} TitleRecordTable;

extern int crt_strlen(const char *);


/* Merge 128 corresponding time records into the game state. An all-ones time denotes an empty entry; equal times retain the existing record. */
static void title_merge_best_times(void)
{
    typedef struct {
        unsigned int time;
        unsigned char body[32];
    } Record;
    struct Records {
        unsigned char reserved[536];
        Record entries[128];
    };
    Record *src = (Record *)title_load_get_saved_records();
    int i;

    for (i = 0; ; src++, i++) {
        Record *dst;
        struct Records *state = (struct Records *)(unsigned char *)&g_game_state;
        if (i >= 128)
            return;
        dst = &state->entries[i];
        if (~src->time) {
            if (~dst->time) {
                if (src->time < dst->time)
                    *dst = *src;
            } else {
                *dst = *src;
            }
        }
    }
}

/* Return the first eligible slot in the five-entry ranking, or -1 for an empty candidate, an exact record and name duplicate, or a candidate that does not rank. Equal times alone do not establish a duplicate. */
static int title_find_record_insert_index(TitleRecord *rec, const char *name, TitleRecordTable *table)
{
    int i, j, len;
    const unsigned char *p, *q;

    if (!~rec->time)
        return -1;
    for (i = 0; ; i++) {
        TitleRecord *entry;
        if (i >= 5)
            break;
        entry = &table->records[i];
        if (!~entry->time)
            return i;
        if (rec->time < entry->time)
            return i;
        if (entry->time != rec->time)
            continue;
        q = (const unsigned char *)entry;
        p = (const unsigned char *)rec;
        for (j = 0; j < 20; j++) {
            unsigned char a = *p++;
            unsigned char b = *q++;
            if (a != b)
                goto next;
        }
        q = (const unsigned char *)table->names[i];
        p = (const unsigned char *)name;
        len = crt_strlen((const char *)q);
        if (len != crt_strlen((const char *)p))
            continue;
        for (j = 0; j <= len; j++) {
            unsigned char a = *p++;
            unsigned char b = *q++;
            if (a != b)
                goto next;
        }
        break;
    next:
        ;
    }
    return -1;
}

int insert_named_rank_entry();

static void title_merge_ranked_record_tables(void)
{
    TitleRecordTable *src = (TitleRecordTable *)title_load_get_saved_record_table();
    unsigned int data = (unsigned int)(unsigned char *)&g_game_state;
    TitleRecordTable *dst;
    int i, j, k, offset;

    for (i = 0, offset = 0x1418; ; i++, offset += 10 * sizeof(TitleRecordTable)) {
        if (i >= 6) return;
        for (j = 0; ; src++, j++) {
            if (j >= 10) goto next_group;
            dst = (TitleRecordTable *)(offset + data) + j;
            for (k = 0; ; k++) {
                if (k >= 5) goto next_table;
                if (title_find_record_insert_index(&src->records[k], src->names[k], dst) >= 0)
                    insert_named_rank_entry(dst, &src->records[k], src->names[k]);
            }
        next_table: ;
        }
    next_group: ;
    }
}

int insert_ranked_record_if_better();

static void title_merge_record_list_1(void)
{
    typedef struct {
        signed char count;
        TitleRecord records[1];
    } TitleRecordList;
    TitleRecordList *list = (TitleRecordList *)title_load_get_saved_record_list_a();
    unsigned char *base = (unsigned char *)&g_game_state;
    unsigned char *dst = base + 14984;
    int i;

    for (i = 0; ; i++) {
        if (i >= list->count)
            return;
        insert_ranked_record_if_better(dst, &list->records[i], 0);
    }
}


static void title_merge_record_list_2(void)
{
    typedef struct {
        signed char count;
        TitleRecord records[1];
    } TitleRecordList;
    TitleRecordList *list = (TitleRecordList *)title_load_get_saved_record_list_b();
    unsigned char *base = (unsigned char *)&g_game_state;
    unsigned char *dst = base + 15148;
    int i;

    for (i = 0; ; i++) {
        if (i >= list->count)
            return;
        insert_ranked_record_if_better(dst, &list->records[i], 0);
    }
}


static void title_merge_record_list_3(void)
{
    typedef struct {
        signed char count;
        TitleRecord records[1];
    } TitleRecordList;
    TitleRecordList *list = (TitleRecordList *)title_load_get_saved_record_list_c();
    unsigned char *base = (unsigned char *)&g_game_state;
    unsigned char *dst = base + 15312;
    int i;

    for (i = 0; ; i++) {
        if (i >= list->count)
            return;
        insert_ranked_record_if_better(dst, &list->records[i], 1);
    }
}

void title_setup_record_merge_menu(void)
{
    TitleMenuSetup *setup = &s_title_menu_setup;
    setup->menu = (TitleMenuHeader *)g_title_font_end;
    setup->data = g_title_overlay_head.work.textures;
    setup->state = g_title_ctx_state;
    title_load_bind_menu_setup(setup);
    title_load_start_menu(1);
}

/* Pass no input while inactive. Menu status 2 merges the incoming records and returns 0; status 1 returns 2 without merging. */
int title_update_record_merge_menu(int active)
{
    int result = 0;
    void *input = (char *)g_title_menu_ptr + 420;

    if (!active)
        input = 0;
    switch (title_load_update_menu(input)) {
    case 0:
        break;
    case 2:
        set_sound_mode(3);
        title_merge_best_times();
        title_merge_ranked_record_tables();
        title_merge_record_list_1();
        title_merge_record_list_2();
        title_merge_record_list_3();
        break;
    case 1:
        set_sound_mode(4);
        result = 2;
        break;
    }
    return result;
}

unsigned int title_draw_record_merge_menu(unsigned int arg1, unsigned int arg2, unsigned int arg3)
{
    unsigned int var1;
    unsigned int var2;

    var1 = *(unsigned int *)(void *)(8 + arg1) + 16;
    var2 = title_load_draw_menu((unsigned long *)var1, arg2, arg3);
    return var2;
}

static void title_enable_records_from_completion_flags(unsigned char *state)
{
    int i, ready;

    ready = 1;
    for (i = 0; i < 8; i++)
        if (!(state + i)[11100])
            ready = 0;
    if (!ready)
        return;
    enable_records(g_title_first_unlock_records, 10);

    ready = 1;
    for (i = 0; i < 8; i++)
        if (!(state + i)[11108])
            ready = 0;
    if (!ready)
        return;
    enable_records(g_title_second_unlock_records, 10);
}

void title_setup_record_unlock_menu(void)
{
    TitleMenuSetup *setup = &s_title_menu_setup;
    setup->menu = (TitleMenuHeader *)g_title_font_end;
    setup->data = g_title_overlay_head.work.textures;
    setup->state = g_title_ctx_state;
    title_load_bind_menu_setup(setup);
    title_load_start_menu(2);
}


int title_update_record_unlock_menu(int active)
{
    int result = 0;
    void *input = (char *)g_title_menu_ptr + 420;

    if (!active)
        input = 0;
    switch (title_load_update_menu(input)) {
    case 0:
        break;
    case 2:
        set_sound_mode(3);
        title_enable_records_from_completion_flags(title_load_get_completion_flags());
        break;
    case 1:
        set_sound_mode(4);
        result = 2;
        break;
    }
    return result;
}


unsigned int title_draw_record_unlock_menu(unsigned int arg1, unsigned int arg2, unsigned int arg3)
{
    unsigned int var1;
    unsigned int var2;

    var1 = *(unsigned int *)(void *)(8 + arg1) + 16;
    var2 = title_load_draw_menu((unsigned long *)var1, arg2, arg3);
    return var2;
}

static void title_format_credit_amount(char *out, unsigned int price)
{
    char digits[64];
    int divisor = 10000000;
    int started = 0;
    int i, group, digit, emit, lookahead;

    if (!price) {
        *out = '0';
        out[1] = 0;
        return;
    }
    i = 0;
    for (;;) {
        digit = price / divisor;
        emit = digit != 0;
        emit |= started;
        if (emit) {
            digits[i] = digit + '0';
            price -= digit * divisor;
            started = 1;
            ++i;
        }
        if (divisor == 1) break;
        divisor /= 10;
    }
#if GT2_LOCALE_JP
    digits[i] = '0';
    digits[i + 1] = '0';
    digits[i + 2] = 0;
    i += 2;
#else
    digits[i] = 0;
#endif
    group = i % 3;
    if (!group) group = 3;
    i = 0;
    *out = digits[i];
    lookahead = (unsigned char)digits[1];
    goto test;
do {
    if (--group == 0) {
        *out++ = ',';
        group = 3;
    }
    *out = digits[++i];
    lookahead = digits[i + 1];
    test:
    ++out;
} while (lookahead);
    *out = 0;
}

static void title_prepare_car_purchase_message_glyphs(void)
{
    struct TextureState *state = g_title_overlay_head.work.textures;
    if (!g_game_state.pad_00) {
        resetTextureGlyphCache(state);
        texture_loader_rasterize_glyph_codes(state, g_title_car_purchase_messages);
        texture_loader_rasterize_glyph_codes(state, g_title_car_purchase_messages + 20);
        texture_loader_rasterize_glyph_codes(state, g_title_car_purchase_messages + 48);
        texture_loader_rasterize_glyph_codes(state, g_title_car_purchase_messages + 79);
    }
}


struct TextureGlyph;
struct TextureGlyph *findOrAllocateTextureGlyph(struct TextureState *state, int code);
struct TitleGlyphQuad *enqueueTextureGlyphQuad(struct TextureGlyph *glyph, unsigned int *ot, unsigned int color);

static void title_draw_car_purchase_message_glyphs(unsigned int *ot, const unsigned char *text, int x, int y,
                   int centered, unsigned int color)
{
    struct TextureState *state = g_title_overlay_head.work.textures;
    const unsigned char *p;
    int width = 0;

    if (g_game_state.pad_00)
        return;
    if (centered) {
        const unsigned char *scan;
        for (scan = text; *scan; scan += 2)
            width += 12;
        x -= width >> 1;
    }
    for (p = text; ; p += 2) {
        struct TextureGlyph *glyph;
        if (!p[0])
            break;
        glyph = findOrAllocateTextureGlyph(state, (p[0] << 8) | p[1]);
        if (glyph) {
            struct TitleGlyphQuad *quad = enqueueTextureGlyphQuad(glyph, ot, color | 0x02000000);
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

static unsigned int title_check_car_purchase(int index)
{
    struct Car { int code, color; unsigned char r[132]; int model, price; unsigned char r2[16]; };
    struct CarList { int count; struct Car cars[1]; };
    struct Garage { short count; struct Car cars[100]; int money; };
    unsigned char *state = (unsigned char *)&g_game_state;
    struct Garage *garage = (struct Garage *)(0x3c74 + state);
    struct CarList *list = (struct CarList *)title_load_get_saved_car_list();
    int result = 1;

    if (garage->count < 100) {
        struct Car *car = &list->cars[index];
        result = (car->price > garage->money) << result;
    }
    return result;
}

extern TitleList g_title_car_purchase_list;
extern int g_title_car_purchase_confirm_config[12];
TitleMenuItem g_title_car_purchase_confirm_dialog TITLE_BSS8;
typedef struct {
    TitleList *list;
    void *ot;
    int reserved_08;
    short x;
    short y;
    short level;
} TitleListItemCtx;

void initMenuList();

typedef struct {
    int code;
    int color;
    unsigned char reserved_08[132];
    int model;
    int price;
    unsigned char reserved_94[16];
} TitleCar;

typedef struct {
    int count;
    TitleCar cars[1];
} TitleCarList;

typedef struct {
    short count;
    TitleCar cars[100];
    int money;
} TitleGarage;

extern void append_ranking_table(TitleGarage *garage, TitleCar *car);

static void title_purchase_listed_car(int index)
{
    unsigned char *state = (unsigned char *)&g_game_state;
    TitleGarage *garage = (TitleGarage *)(state + 0x3c74);
    TitleCar *car = &((TitleCarList *)title_load_get_saved_car_list())->cars[index];

    append_ranking_table(garage, car);
    garage->money -= car->price;
}

typedef struct {
    short x, y, w, h;
    unsigned int color;
} TitleCarSwatch;

#include "title_fade.h"

typedef struct {
    unsigned int xy;
    unsigned int uv_clut;
    unsigned int wh;
} TitleSpritePrim;

extern TitleSpriteDef g_title_menu_wide_sprite;
extern void initKeyText(TitleText *, int);
extern void applyFontStyle(Vec3 *d, Vec3 *s);
extern int drawSpacedText(TitleText *, char *, int, int, int);
extern void drawTextWithFixedWidthDigitsRightAligned(TitleText *, char *, int, int, int, int, int);
extern unsigned long *gpu_alloc_draw_mode(unsigned long *ot, int mode);
extern int get_car_variant_value_by_code(int, int);
extern char *get_car_variant_trailing_data(int model);
extern void menu_draw_gradient_box(void *ot, TitleCarSwatch *swatch, int level);
extern TitleSpritePrim *ot_alloc_sprite(void *ot, unsigned int color);

static void title_draw_car_purchase_row(void *ot, int index, int x, int y, int level, int fade)
{
    TitleCarSwatch swatch;
    TitleText text;
    char buf[64];
    TitleCar *car;
    TitleSpritePrim *prim;
    unsigned short *size;
    TitleSpriteDef *sprite;
    int b;
    int textY = y + 8;

    car = &((TitleCarList *)title_load_get_saved_car_list())->cars[index];
    initKeyText(&text, 30);
    applyFontStyle(&text.font, &g_title_font_2);
    text.draw = ot;
    ((struct Flags { unsigned int pad : 21, mode : 2; } *)&text.flags)->mode = 1;
    b = level;
    if (fade < 0)
        b = b + (128 + fade);
    else
        b = (b * fade) >> 7;
    if (b > 255)
        b = 255;
    text.color = (b / 2) | ((b / 2) << 8) | ((b / 3) << 16) | 0x02000000;
    drawSpacedText(&text, get_car_variant_trailing_data(car->model), x - 110, textY, 1);
    swatch.x = x - 124;
    swatch.y = y - 8;
    swatch.w = 9;
    swatch.h = 16;
    swatch.color = get_car_variant_value_by_code(car->model, car->color);
    menu_draw_gradient_box(ot, &swatch, b);
    title_format_credit_amount(buf, car->price);
    drawTextWithFixedWidthDigitsRightAligned(&text, buf, x + 120, textY, 1, -2, 0);
    prim = ot_alloc_sprite(ot, b | (b << 8) | (b << 16));
    size = &g_title_menu_wide_sprite.w;
    prim->xy = (x - ((short)size[0] >> 1)) + ((y - ((short)size[1] >> 1)) << 16);
    sprite = &g_title_menu_wide_sprite;
    prim->uv_clut = sprite->uv_clut;
    prim->wh = ((unsigned int *)sprite)[1];
    gpu_alloc_draw_mode(ot, sprite->tpage);
}

extern int getMenuListFadeLevel(TitleList *list);
extern void drawSpacedTextCentered(void *font, char *s, int x, int y, int spacing);

static int title_handle_car_purchase_list_item(int event, TitleListItemCtx *ctx, int index)
{
    TitleList *list = ctx->list;
    unsigned int *ot = ctx->ot;
    TitleListView *view = list->view;
    int ret = 0;
    unsigned char *str = 0;
    unsigned int color;
    int fade;
    int visible, draw, show, enabled;

    switch (event) {
    case 0:
    case 1:
    case 2:
    case 3:
        break;
    case 4:
        if (index < 0)
            break;
        fade = (list->field_24 << 7) / list->field_14;
        if (index == list->cursor)
            fade = -getMenuListFadeLevel(list);
        if (fade == 0)
            break;
        visible = list->field_26 >= 0;
        draw = visible | (list->field_26 < -1);
        if (draw)
            title_draw_car_purchase_row(ot + 1, index, ctx->x, ctx->y, ctx->level, fade);
        if (index != list->cursor)
            break;
        color = 0x606060;
        switch ((int)title_check_car_purchase(index)) {
        case 0:
            str = g_title_car_purchase_messages;
            break;
        case 1:
            str = g_title_car_purchase_messages + 48;
            color = 0x142864;
            break;
        case 2:
            str = g_title_car_purchase_messages + 20;
            color = 0x142864;
            break;
        }
        if (view->busy)
            break;
        enabled = list->field_26 >= 0;
        show = str ? (enabled & 1) : 0;
        if (show) {
            if (!g_game_state.pad_00) {
                title_draw_car_purchase_message_glyphs(ot, str, 176, 386, 1, color);
            } else {
                TitleText storage;
                TitleText *text;
                initKeyText(&storage, 30);
                applyFontStyle(&storage.font, &g_title_font_2);
                text = &storage;
                text->draw = ot;
                text->color = color;
                text->flags = (text->flags & ~0x600000) | 0x200000;
                drawSpacedTextCentered(text, (char *)str, 176, 410, 1);
            }
        }
        break;
    case 5:
    case 6:
    case 7:
        break;
    case 8:
        ret = index >= 0 && title_check_car_purchase(index) == 0;
        break;
    }
    return ret;
}

extern void slot_menu_init(void *, void *, int);

void title_setup_car_purchase_list(void)
{
    struct Page {
        unsigned char reserved[20];
        int state;
        int timer;
    };
    short *count = (short *)title_load_get_saved_car_list();
    struct Page *page = *(struct Page **)((char *)g_title_menu_ptr + 452);
    int n;

    title_prepare_car_purchase_message_glyphs();
    g_title_car_list_credits_gauge.index = -1;
    g_title_car_list_capacity_gauge.index = -1;
    n = *count;
    g_title_car_purchase_list.count = n;
    initMenuList(&g_title_car_purchase_list.count, title_handle_car_purchase_list_item, page);
    slot_menu_init(&g_title_car_purchase_confirm_dialog, &g_title_car_purchase_confirm_config[0], 0);
    page->state = 0;
    page->timer = GT2_FADE_FRAMES;
}

typedef struct {
    unsigned char reserved[20];
    int state;
    int timer;
} TitlePageState;

typedef struct {
    unsigned char reserved[420];
    unsigned char input[32];
    TitlePageState *page;
} TitleOwner;

extern TitleMenuStyle g_title_car_list_credits_gauge, g_title_car_list_capacity_gauge;
extern void menu_advance_gauge_transition(void *);
extern void startMenuListOpen(short *list);
extern int handleMenuListInput(short *list, void *input);
extern void startMenuListClose(short *list);
extern int slot_menu_update(TitleMenuItem *item, void *input);
extern void slot_menu_open(TitleMenuItem *item);
extern void slot_menu_begin_close(TitleMenuItem *item);

int title_update_garage_list_menu(int active)
{
    TitleOwner *owner = (TitleOwner *)g_title_menu_ptr;
    TitlePageState *page = owner->page;
    void *input = owner->input;
    int result = 0;

    if (!active)
        input = 0;
    menu_advance_gauge_transition(&g_title_car_list_credits_gauge);
    menu_advance_gauge_transition(&g_title_car_list_capacity_gauge);
    if (page->timer > 0 && --page->timer == 0) {
        startMenuListOpen(&g_title_car_purchase_list.count);
        g_title_car_list_credits_gauge.index = 0;
        g_title_car_list_capacity_gauge.index = 0;
    }
    switch (page->state) {
    case 0:
        slot_menu_update(&g_title_car_purchase_confirm_dialog, 0);
        switch (handleMenuListInput(&g_title_car_purchase_list.count, input)) {
        case -2:
            break;
        case -3:
            set_sound_mode(6);
            break;
        case -4:
            set_sound_mode(0);
            break;
        case -1:
            startMenuListClose(&g_title_car_purchase_list.count);
            g_title_car_list_credits_gauge.index = ~g_title_car_list_credits_gauge.code;
            g_title_car_list_capacity_gauge.index = ~g_title_car_list_capacity_gauge.code;
            set_sound_mode(4);
            result = 2;
            break;
        default:
            set_sound_mode(1);
            slot_menu_open(&g_title_car_purchase_confirm_dialog);
            {
                int enabled = 1;
                g_title_car_purchase_confirm_dialog.active = enabled;
                page->state = enabled;
            }
            break;
        }
        break;
    case 1:
        handleMenuListInput(&g_title_car_purchase_list.count, 0);
        switch (slot_menu_update(&g_title_car_purchase_confirm_dialog, input)) {
        case -3:
        case -2:
            break;
        case -1:
            set_sound_mode(2);
            slot_menu_begin_close(&g_title_car_purchase_confirm_dialog);
            page->state = 0;
            break;
        case 0:
            title_purchase_listed_car(g_title_car_purchase_list.cursor);
        case 1:
            set_sound_mode(1);
            slot_menu_begin_close(&g_title_car_purchase_confirm_dialog);
            page->state = 0;
            break;
        }
        break;
    }
    return result;
}

extern void slot_menu_draw(TitleMenuItem *, void *, TitleText *);
extern void draw_ui_list(TitleList *, void *);
extern void drawSpacedTextRightAligned(TitleText *, char *, int, int, int);
extern void menu_draw_transition_gauge(TitleMenuStyle *, void *, int, int);
extern int crt_sprintf_gtos_alias(char *, const char *, ...);
extern char g_title_car_list_footer_strings[];

void title_draw_garage_list_menu(char **arg)
{
    struct Garage { short count; char reserved[16402]; int money; };
    TitleText storage;
    char buf[256];
    char *ot = arg[2];
    unsigned char *state = (unsigned char *)&g_game_state;
    struct Garage *garage = (struct Garage *)(0x3c74 + state);
    TitlePageState *page = ((TitleOwner *)g_title_menu_ptr)->page;
    TitleText *text;
    int enabled;

    initKeyText(&storage, 30);
    applyFontStyle(&storage.font, &g_title_font_2);
    text = &storage;
    text->draw = ot + 16;
    ((struct Flags { unsigned int pad : 21, mode : 2; } *)&text->flags)->mode = 1;
    enabled = 1;
    *(char *)&text->rest[1] = enabled;
    slot_menu_draw(&g_title_car_purchase_confirm_dialog, ot + 16, text);
    draw_ui_list(&g_title_car_purchase_list, ot + 24);
    if (page->state != enabled) {
        text->draw = ot + 24;
        title_format_credit_amount(buf, garage->money);
        text->color = 0x02604214;
        drawSpacedTextRightAligned(text, g_title_car_list_footer_strings, 64, 440, enabled);
        drawTextWithFixedWidthDigitsRightAligned(text, buf, 144, 440, enabled, -2, 0);
        menu_draw_transition_gauge(&g_title_car_list_credits_gauge, ot + 24, 32, 420);
        crt_sprintf_gtos_alias(buf, g_title_car_list_footer_strings + 4, garage->count, 100);
        drawTextWithFixedWidthDigitsRightAligned(text, buf, 310, 440, enabled, -2, 0);
        menu_draw_transition_gauge(&g_title_car_list_capacity_gauge, ot + 24, 326, 420);
    }
}

void transition_reset_glyph_cache(void)
{
    TitleMenuHeader *menu = (TitleMenuHeader *)g_title_load_state_ptr;
    struct TextureState *state = menu->data;
    if (!g_game_state.pad_00) {
        resetTextureGlyphCache(state);
        texture_loader_rasterize_glyph_codes(state, g_arcade_record_gauge_label_0);
        texture_loader_rasterize_glyph_codes(state, g_arcade_record_gauge_label_0 + 17);
    }
}

void transition_cache_glyph_codes(unsigned int arg)
{
    TitleMenuHeader *menu = (TitleMenuHeader *)g_title_load_state_ptr;
    struct TextureState *state = menu->data;
    if (!g_game_state.pad_00)
        texture_loader_rasterize_glyph_codes(state, (const unsigned char *)arg);
}

void title_draw_texture_glyph_text(unsigned int *ot, const unsigned char *text, int x, int y,
                   int centered, unsigned int color)
{
    struct TextureState *state = ((TitleMenuHeader *)g_title_load_state_ptr)->data;
    const unsigned char *p;
    int width = 0;

    if (g_game_state.pad_00)
        return;
    if (centered) {
        const unsigned char *scan;
        for (scan = text; *scan; scan += 2)
            width += 12;
        x -= width >> 1;
    }
    for (p = text; ; p += 2) {
        struct TextureGlyph *glyph;
        if (!p[0])
            break;
        glyph = findOrAllocateTextureGlyph(state, (p[0] << 8) | p[1]);
        if (glyph) {
            struct TitleGlyphQuad *quad = enqueueTextureGlyphQuad(glyph, ot, color | 0x02000000);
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

#if GT2_LOCALE_EU
char g_title_gt1_save_filename[16] = "BESCES-00984GT";
#elif GT2_LOCALE_JP
char g_title_gt1_save_filename[16] = "BISCPS-10045GT";
#else
char g_title_gt1_save_filename[16] = "BASCUS-94194GT";
#endif

/* Round the read-only contribution after the compiler's switch tables. */
