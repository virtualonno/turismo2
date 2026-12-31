#include "menu/menu_draw.h"
#include "gt2_crt.h"
#include "../title_storage.h"
#include "../title_context.h"
#include "race/race_game_state.h"
#include "gt2_config.h"
#include "gt2_text_layout.h"
#include "gt2_units.h"
#include "render/vector_copy.h"
#include "title_ui/title_text.h"
#include "title_ui/title_menu_display.h"
#include "title_ui/title_glyph_quad.h"
#include "title_ui/title_menu_controller.h"
#include "menu/screen_transition.h"
#include "title_ui/title_card_prompts.h"
#include "title_ui/title_texture.h"
#include "title_ui/title_page_data.h"
#include "gt2_timing.h"
#include "title_ui/title_fade.h"
#include "../title_internal.h"
#include "../title_bss_externs.h"

enum {
    TITLE_LOAD_UPDATE_READY = 0,
    TITLE_LOAD_UPDATE_ACTIVE = 1,
    TITLE_LOAD_UPDATE_DONE = 2,
    TITLE_LIST_EVENT_INIT = 0,
    TITLE_LIST_EVENT_REVEAL = 1,
    TITLE_LIST_EVENT_FADE = 2,
    TITLE_LIST_EVENT_UPDATE = 3,
    TITLE_LIST_EVENT_DRAW = 4,
    TITLE_LIST_EVENT_DIM = 5,
    TITLE_LIST_EVENT_SHOW = 6,
    TITLE_LIST_EVENT_HIGHLIGHT = 7,
    TITLE_LIST_EVENT_QUERY = 8,
    TITLE_PURCHASE_AVAILABLE = 0,
    TITLE_PURCHASE_UNAVAILABLE = 1,
    TITLE_PURCHASE_LOCKED = 2,
    TITLE_PAGE_MAIN = 0,
    TITLE_PAGE_CONFIRM = 1,
    TITLE_MENU_CHOICE_NONE = -2,
    TITLE_MENU_CHOICE_CONFIRM = 0,
    TITLE_MENU_CHOICE_ACCEPT = 1,
    TITLE_MENU_CHOICE_BACK = -3,
    TITLE_MENU_CHOICE_EXIT = -4,
    TITLE_MENU_CHOICE_CANCEL = -1
};

static __inline__ void enable_records(struct TitleFlagRecord *p, int count)
{
    int i;
    for (i = 0; ; ++i) {
        if (i >= count) return;
        if (!p[i].flag) p[i].flag = 1;
    }
}

static TitleMenuSetup s_title_menu_setup = {
    0,
    0,
    0,
    { (TitleMenuRecord *)&g_title_font_3, (TitleMenuRecord *)&g_title_font_2, (TitleMenuRecord *)&g_title_font_1 },
    30,
};

TitleMenuStyle g_title_car_list_credits_gauge = {
    0x00180080, GT2_REFRESH_HZ / 15, 0, { 0x3490, 0x10140 }
};
static TitleMenuStyle g_title_car_list_capacity_gauge = {
    0x00180080, GT2_REFRESH_HZ / 15, 1, { 0x90480b, 0x400101 }
};
static TitleList g_title_car_purchase_list = {
    0, 12, 9, 0, 256, 24, 3, 0xa06, 176, 120, GT2_FADE_FRAMES, 9
};
static int g_title_car_purchase_confirm_config[12] = {
    0x01a400b0, (int)TITLE_LABEL(0x8ba, 0x8e0, 0x8e7),
    (int)TITLE_LABEL(0x8d0, 0x8f6, 0x8fd), (int)TITLE_LABEL(0x8d4, 0x8fa, 0x901),
    0x020a6e96, 0x02c8c8c8, 0x020a6e96, 0x023c3228, 0x1000c, 16, (int)&g_title_font_2, 5
};
#if GT2_QUIRK_TIMER_DRAW_IN_PAGE
#define TITLE_TIMER_DRAW title_choice5_root_draw
#else
#define TITLE_TIMER_DRAW title_noop_stub_c
#endif
struct TitlePageData g_title_menu_page_pair[2] = {
    { title_init_timer_task, title_choice5_root_update, TITLE_TIMER_DRAW },
    { title_task_sound_transition_enter, title_task_sound_transition_update, title_menu_noop_callback }
};
struct TitlePageData g_title_menu_labeled_page = {
    title_init_row_menu, title_update_row_menu, title_draw_row_menu, 0xd6142c, TITLE_LABEL(0x69f, 0x6c3, 0x6c7)
};
struct TitlePageData g_title_menu_page_data_a = {
    title_menu_init_setup, title_update_car_purchase_entry_menu, title_draw_car_purchase_entry_menu, 0xd68c9a, TITLE_LABEL(0x6b0, 0x6d5, 0x6d9)
};
#define TITLE_LIST_DRAW title_draw_garage_list_menu
static struct TitlePageData g_title_car_purchase_list_page = {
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

int title_update_car_purchase_entry_menu(int active)
{
    int result = 0;
    unsigned int *input = (unsigned int *)((char *)g_title_menu_ptr + 420);

    if (!active)
        input = 0;
    switch (title_load_update_menu(input)) {
    case TITLE_LOAD_UPDATE_READY:
        break;
    case TITLE_LOAD_UPDATE_DONE:
        play_menu_sfx(3);
        push_page__8BaseMenuP12BaseMenuPage(g_title_menu_ptr, &g_title_car_purchase_list_page);
        result = 1;
        break;
    case TITLE_LOAD_UPDATE_ACTIVE:
        play_menu_sfx(4);
        result = 2;
        break;
    }
    return result;
}


struct TitleMenuDrawEntry {
    unsigned int header[2];
    unsigned int ot_base;
};

unsigned int title_draw_car_purchase_entry_menu(unsigned int entry, unsigned int draw_mode, unsigned int flags)
{
    unsigned int ot;
    unsigned int result;

    ot = ((struct TitleMenuDrawEntry *)entry)->ot_base + 16;
    result = title_load_draw_menu((unsigned long *)ot, draw_mode, flags);
    return result;
}

/* Merge 128 corresponding time records into the game state. An all-ones time denotes an empty entry; equal times retain the existing record. */
static void title_merge_best_times(void)
{
    TitleBestTimeRecord *src = (TitleBestTimeRecord *)title_load_get_saved_records();
    int i;

    for (i = 0; ; src++, i++) {
        TitleBestTimeRecord *dst;
        TitleBestTimeState *state = (TitleBestTimeState *)(unsigned char *)&g_game_state;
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
static int title_find_record_insert_index(TitleRankedRecord *rec, const char *name, TitleRankedRecordTable *table)
{
    int i, j, len;
    const unsigned char *p, *q;

    if (!~rec->time)
        return -1;
    for (i = 0; ; i++) {
        TitleRankedRecord *entry;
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

static void title_merge_ranked_record_tables(void)
{
    TitleRankedRecordTable *src = (TitleRankedRecordTable *)title_load_get_saved_record_table();
    unsigned int data = (unsigned int)(unsigned char *)&g_game_state;
    TitleRankedRecordTable *dst;
    int i, j, k, offset;

    for (i = 0, offset = 0x1418; ; i++, offset += 10 * sizeof(TitleRankedRecordTable)) {
        if (i >= 6) return;
        for (j = 0; ; src++, j++) {
            if (j >= 10) goto next_group;
            dst = (TitleRankedRecordTable *)(offset + data) + j;
            for (k = 0; ; k++) {
                if (k >= 5) goto next_table;
                if (title_find_record_insert_index(&src->records[k], src->names[k], dst) >= 0)
                    insert_named_rank_entry((struct RankTable *)dst, (struct SlotSet *)&src->records[k], src->names[k]);
            }
        next_table: ;
        }
    next_group: ;
    }
}

static void title_merge_record_list_1(void)
{
    TitleRankedRecordList *list = title_load_get_saved_record_list_a();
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
    TitleRankedRecordList *list = title_load_get_saved_record_list_b();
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
    TitleRankedRecordList *list = title_load_get_saved_record_list_c();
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
    unsigned int *input = (unsigned int *)((char *)g_title_menu_ptr + 420);

    if (!active)
        input = 0;
    switch (title_load_update_menu(input)) {
    case TITLE_LOAD_UPDATE_READY:
        break;
    case TITLE_LOAD_UPDATE_DONE:
        play_menu_sfx(3);
        title_merge_best_times();
        title_merge_ranked_record_tables();
        title_merge_record_list_1();
        title_merge_record_list_2();
        title_merge_record_list_3();
        break;
    case TITLE_LOAD_UPDATE_ACTIVE:
        play_menu_sfx(4);
        result = 2;
        break;
    }
    return result;
}

unsigned int title_draw_record_merge_menu(unsigned int entry, unsigned int draw_mode, unsigned int flags)
{
    unsigned int ot;
    unsigned int result;

    ot = ((struct TitleMenuDrawEntry *)entry)->ot_base + 16;
    result = title_load_draw_menu((unsigned long *)ot, draw_mode, flags);
    return result;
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
    unsigned int *input = (unsigned int *)((char *)g_title_menu_ptr + 420);

    if (!active)
        input = 0;
    switch (title_load_update_menu(input)) {
    case TITLE_LOAD_UPDATE_READY:
        break;
    case TITLE_LOAD_UPDATE_DONE:
        play_menu_sfx(3);
        title_enable_records_from_completion_flags(title_load_get_completion_flags());
        break;
    case TITLE_LOAD_UPDATE_ACTIVE:
        play_menu_sfx(4);
        result = 2;
        break;
    }
    return result;
}


unsigned int title_draw_record_unlock_menu(unsigned int entry, unsigned int draw_mode, unsigned int flags)
{
    unsigned int ot;
    unsigned int result;

    ot = ((struct TitleMenuDrawEntry *)entry)->ot_base + 16;
    result = title_load_draw_menu((unsigned long *)ot, draw_mode, flags);
    return result;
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
    GT2_FINISH_CREDIT_DIGITS(digits, i);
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
    if (!g_game_state.language_id) {
        resetTextureGlyphCache(state);
        texture_loader_rasterize_glyph_codes(state, g_title_car_purchase_messages);
        texture_loader_rasterize_glyph_codes(state, g_title_car_purchase_messages + 20);
        texture_loader_rasterize_glyph_codes(state, g_title_car_purchase_messages + 48);
        texture_loader_rasterize_glyph_codes(state, g_title_car_purchase_messages + 79);
    }
}


struct TextureGlyph;

static void title_draw_car_purchase_message_glyphs(unsigned int *ot, const unsigned char *text, int x, int y,
                   int centered, unsigned int color)
{
    struct TextureState *state = g_title_overlay_head.work.textures;
    const unsigned char *p;
    int width = 0;

    if (g_game_state.language_id)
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
            struct TitleGlyphQuad *quad = (struct TitleGlyphQuad *)enqueueTextureGlyphQuad(glyph, ot, color | 0x02000000);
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
    unsigned char *state = (unsigned char *)&g_game_state;
    TitleGarage *garage = (TitleGarage *)(0x3c74 + state);
    TitleCarList *list = (TitleCarList *)title_load_get_saved_car_list();
    int result = 1;

    if (garage->count < 100) {
        TitleCar *car = &list->cars[index];
        result = (car->price > garage->money) << result;
    }
    return result;
}

static void title_purchase_listed_car(int index)
{
    unsigned char *state = (unsigned char *)&g_game_state;
    TitleGarage *garage = (TitleGarage *)(state + 0x3c74);
    TitleCar *car = &((TitleCarList *)title_load_get_saved_car_list())->cars[index];

    append_ranking_table((struct RankingList *)garage, (struct RankingTable *)car);
    garage->money -= car->price;
}

static void title_draw_car_purchase_row(unsigned long *ot, int index, int x, int y, int level, int fade)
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
    ((TitleTextFlagBits *)&text.flags)->mode = 1;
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
    case TITLE_LIST_EVENT_INIT:
    case TITLE_LIST_EVENT_REVEAL:
    case TITLE_LIST_EVENT_FADE:
    case TITLE_LIST_EVENT_UPDATE:
        break;
    case TITLE_LIST_EVENT_DRAW:
        if (index < 0)
            break;
        fade = (list->fade_timer << 7) / list->fade_duration;
        if (index == list->cursor)
            fade = -getMenuListFadeLevel(list);
        if (fade == 0)
            break;
        visible = list->fade_state >= 0;
        draw = visible | (list->fade_state < -1);
        if (draw)
            title_draw_car_purchase_row((unsigned long *)(ot + 1), index, ctx->x, ctx->y, ctx->level, fade);
        if (index != list->cursor)
            break;
        color = 0x606060;
        switch ((int)title_check_car_purchase(index)) {
        case TITLE_PURCHASE_AVAILABLE:
            str = g_title_car_purchase_messages;
            break;
        case TITLE_PURCHASE_UNAVAILABLE:
            str = g_title_car_purchase_messages + 48;
            color = 0x142864;
            break;
        case TITLE_PURCHASE_LOCKED:
            str = g_title_car_purchase_messages + 20;
            color = 0x142864;
            break;
        }
        if (view->busy)
            break;
        enabled = list->fade_state >= 0;
        show = str ? (enabled & 1) : 0;
        if (show) {
            if (!g_game_state.language_id) {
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
    case TITLE_LIST_EVENT_DIM:
    case TITLE_LIST_EVENT_SHOW:
    case TITLE_LIST_EVENT_HIGHLIGHT:
        break;
    case TITLE_LIST_EVENT_QUERY:
        ret = index >= 0 && title_check_car_purchase(index) == 0;
        break;
    }
    return ret;
}

void title_setup_car_purchase_list(void)
{
    short *count = (short *)title_load_get_saved_car_list();
    struct TitleTask *page = ((struct TitleEntryContext *)g_title_menu_ptr)->task;
    int n;

    title_prepare_car_purchase_message_glyphs();
    g_title_car_list_credits_gauge.index = -1;
    g_title_car_list_capacity_gauge.index = -1;
    n = *count;
    g_title_car_purchase_list.count = n;
    initMenuList(&g_title_car_purchase_list.count, (MenuListCallback)title_handle_car_purchase_list_item, (int)page);
    slot_menu_init(&g_title_car_purchase_confirm_dialog, &g_title_car_purchase_confirm_config[0], 0);
    page->state = TITLE_PAGE_MAIN;
    page->param = GT2_FADE_FRAMES;
}

int title_update_garage_list_menu(int active)
{
    struct TitleEntryContext *owner = (struct TitleEntryContext *)g_title_menu_ptr;
    struct TitleTask *page = owner->task;
    unsigned int *input = (unsigned int *)owner->input;
    int result = 0;

    if (!active)
        input = 0;
    menu_advance_gauge_transition(&g_title_car_list_credits_gauge);
    menu_advance_gauge_transition(&g_title_car_list_capacity_gauge);
    if (page->param > 0 && --page->param == 0) {
        startMenuListOpen(&g_title_car_purchase_list.count);
        g_title_car_list_credits_gauge.index = 0;
        g_title_car_list_capacity_gauge.index = 0;
    }
    switch (page->state) {
    case TITLE_PAGE_MAIN:
        slot_menu_update(&g_title_car_purchase_confirm_dialog, 0);
        switch (handleMenuListInput(&g_title_car_purchase_list.count, input)) {
        case TITLE_MENU_CHOICE_NONE:
            break;
        case TITLE_MENU_CHOICE_BACK:
            play_menu_sfx(6);
            break;
        case TITLE_MENU_CHOICE_EXIT:
            play_menu_sfx(0);
            break;
        case TITLE_MENU_CHOICE_CANCEL:
            startMenuListClose(&g_title_car_purchase_list.count);
            g_title_car_list_credits_gauge.index = ~g_title_car_list_credits_gauge.code;
            g_title_car_list_capacity_gauge.index = ~g_title_car_list_capacity_gauge.code;
            play_menu_sfx(4);
            result = 2;
            break;
        default:
            play_menu_sfx(1);
            slot_menu_open(&g_title_car_purchase_confirm_dialog);
            {
                int enabled = 1;
                g_title_car_purchase_confirm_dialog.active = enabled;
                page->state = enabled;
            }
            break;
        }
        break;
    case TITLE_PAGE_CONFIRM:
        handleMenuListInput(&g_title_car_purchase_list.count, 0);
        switch (slot_menu_update(&g_title_car_purchase_confirm_dialog, input)) {
        case TITLE_MENU_CHOICE_BACK:
        case TITLE_MENU_CHOICE_NONE:
            break;
        case TITLE_MENU_CHOICE_CANCEL:
            play_menu_sfx(2);
            slot_menu_begin_close(&g_title_car_purchase_confirm_dialog);
            page->state = TITLE_PAGE_MAIN;
            break;
        case TITLE_MENU_CHOICE_CONFIRM:
            title_purchase_listed_car(g_title_car_purchase_list.cursor);
        case TITLE_MENU_CHOICE_ACCEPT:
            play_menu_sfx(1);
            slot_menu_begin_close(&g_title_car_purchase_confirm_dialog);
            page->state = TITLE_PAGE_MAIN;
            break;
        }
        break;
    }
    return result;
}

void title_draw_garage_list_menu(char **arg)
{
    TitleText storage;
    char buf[256];
    char *ot = arg[2];
    unsigned char *state = (unsigned char *)&g_game_state;
    TitleGarage *garage = (TitleGarage *)(0x3c74 + state);
    struct TitleTask *page = ((struct TitleEntryContext *)g_title_menu_ptr)->task;
    TitleText *text;
    int enabled;

    initKeyText(&storage, 30);
    applyFontStyle(&storage.font, &g_title_font_2);
    text = &storage;
    text->draw = ot + 16;
    ((TitleTextFlagBits *)&text->flags)->mode = 1;
    enabled = 1;
    *(char *)&text->rest[1] = enabled;
    slot_menu_draw(&g_title_car_purchase_confirm_dialog, (unsigned long *)(ot + 16), text);
    draw_ui_list(&g_title_car_purchase_list, (unsigned long *)(ot + 24));
    if (page->state != enabled) {
        text->draw = ot + 24;
        title_format_credit_amount(buf, garage->money);
        text->color = 0x02604214;
        drawSpacedTextRightAligned(text, g_title_car_list_footer_strings, 64, 440, enabled);
        drawTextWithFixedWidthDigitsRightAligned(text, buf, 144, 440, enabled, -2, 0);
        menu_draw_transition_gauge(&g_title_car_list_credits_gauge, (unsigned long *)(ot + 24), 32, 420);
        crt_sprintf_gtos_alias(buf, g_title_car_list_footer_strings + 4, garage->count, 100);
        drawTextWithFixedWidthDigitsRightAligned(text, buf, 310, 440, enabled, -2, 0);
        menu_draw_transition_gauge(&g_title_car_list_capacity_gauge, (unsigned long *)(ot + 24), 326, 420);
    }
}

void transition_reset_glyph_cache(void)
{
    TitleMenuHeader *menu = (TitleMenuHeader *)(unsigned char *)g_screen_transition_state;
    struct TextureState *state = menu->data;
    if (!g_game_state.language_id) {
        resetTextureGlyphCache(state);
        texture_loader_rasterize_glyph_codes(state, g_arcade_record_gauge_label_0);
        texture_loader_rasterize_glyph_codes(state, g_arcade_record_gauge_label_0 + 17);
    }
}

void transition_cache_glyph_codes(unsigned int arg)
{
    TitleMenuHeader *menu = (TitleMenuHeader *)(unsigned char *)g_screen_transition_state;
    struct TextureState *state = menu->data;
    if (!g_game_state.language_id)
        texture_loader_rasterize_glyph_codes(state, (const unsigned char *)arg);
}

void title_draw_texture_glyph_text(unsigned int *ot, const unsigned char *text, int x, int y,
                   int centered, unsigned int color)
{
    struct TextureState *state = ((TitleMenuHeader *)(unsigned char *)g_screen_transition_state)->data;
    const unsigned char *p;
    int width = 0;

    if (g_game_state.language_id)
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
            struct TitleGlyphQuad *quad = (struct TitleGlyphQuad *)enqueueTextureGlyphQuad(glyph, ot, color | 0x02000000);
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

char g_title_gt1_save_filename[16] = GT2_GT1_SAVE_FILENAME;
