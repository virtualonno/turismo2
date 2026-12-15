#include "gt2_config.h"
#include "gt2_timing.h"
#include "race_game_state.h"
#include "title_state.h"
#include "title_glyph_quad.h"
#include "title_vec.h"
#include "title_common_glyphs.h"
#include "title_text_draw.h"

const char g_title_empty_message = 0;

void texture_loader_rasterize_glyph_codes(struct TextureState *state, const unsigned char *entries);
static void title_prepare_text_glyphs(const unsigned char *entries)
{
    struct TextureState *texture = g_title_state->texture;
    if (!g_game_state.pad_00)
        texture_loader_rasterize_glyph_codes(texture, entries);
}

struct TextureGlyph;
struct TextureGlyph *findOrAllocateTextureGlyph(struct TextureState *state, int code);
struct TitleGlyphQuad *enqueueTextureGlyphQuad(struct TextureGlyph *glyph, unsigned int *ot, unsigned int color);

/* Center the string using a 12-pixel advance per two-byte code. Missing glyphs still consume their advance. */
void title_draw_centered_wtext(int ot, unsigned char *text, int x, int y, int color)
{
    struct TextureState *state = g_title_state->texture;
    const unsigned char *p;
    int width = 0;

    if (g_game_state.pad_00)
        return;
    {
        const unsigned char *scan;
        for (scan = text; *scan; scan += 2)
            width += 12;
    }
    x -= width >> 1;
    for (p = text; ; p += 2) {
        struct TextureGlyph *glyph;
        if (!p[0])
            break;
        glyph = findOrAllocateTextureGlyph(state, (p[0] << 8) | p[1]);
        if (glyph) {
            struct TitleGlyphQuad *quad = enqueueTextureGlyphQuad(glyph, (unsigned int *)ot, color);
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

void title_prepare_message_pair_glyphs(void)
{
    TitleState *s = g_title_state;
    if (!g_game_state.pad_00) {
        title_prepare_common_glyphs();
        title_prepare_text_glyphs((const unsigned char *)s->message_line1);
        title_prepare_text_glyphs((const unsigned char *)s->message_line2);
    }
}

void title_prepare_error_glyphs(void)
{
    TitleState *s = g_title_state;
    if (!g_game_state.pad_00) {
        title_prepare_common_glyphs();
        title_prepare_text_glyphs((const unsigned char *)s->error_text);
    }
}

static int title_sum_selected_save_sizes(void)
{
    TitleState *s = g_title_state;
    char *dir = (char *)s + 6684;
    int total = 0;
    int i = 0;
    int off = 2440;

    for (;;) {
        char flag;
        if (i >= 32)
            break;
        flag = s->save_selection_flags[i];
        if (flag)
            total += ((TitleSaveEntry *)(dir + off))->sector_count;
        off += sizeof(TitleSaveEntry);
        i++;
    }
    return total;
}

int title_count_selected_saves(void)
{
    TitleState *s = g_title_state;
    int count = 0;
    int i;
    for (i = 0; i < 32; i++)
        if (s->save_selection_flags[i])
            count++;
    return count;
}

static int title_count_saves_with_selection(void)
{
    TitleState *s = g_title_state;
    int n = s->destination_save_count;

    return n + title_count_selected_saves();
}

int countUsedSectors(char *p);

static int title_remaining_save_space(void)
{
    TitleState *s = g_title_state;
    int n = s->destination_sector_capacity;
    (void)&n;

    n -= countUsedSectors(s->destination_sector_usage);
    return n - title_sum_selected_save_sizes();
}

static int title_get_save_capacity(void)
{
    return g_title_state->destination_sector_capacity;
}

/* An already selected entry can always be deselected. For a new selection, status is 1 for insufficient space, 2 for the 32-entry limit, or 0 on success. */
int title_can_toggle_save_selection(int index, int *status)
{
    TitleState *s = g_title_state;
    int remaining = title_remaining_save_space();

    *status = 0;
    if (s->save_selection_flags[index] == 1)
        return 1;
    *status = 1;
    remaining -= s->card_slot_b.entries[index].sector_count;
    if (remaining < 0)
        return 0;
    *status = 2;
    if (title_count_saves_with_selection() == 32)
        return 0;
    *status = 0;
    return 1;
}

void title_toggle_save_selection(int index)
{
    TitleState *s = g_title_state;
    if (s->save_selection_flags[index] == 1)
        s->save_selection_flags[index] = 0;
    else
        s->save_selection_flags[index] = 1;
}

/* Clear all 33 flag bytes, although the selection count and size scans only visit the first 32. */
static void title_clear_save_selection(void)
{
    TitleState *s = g_title_state;
    int i;

    for (i = 0; i < 33; i++)
        s->save_selection_flags[i] = 0;
}

void title_snapshot_save_capacity_and_usage(void)
{
    TitleState *s = g_title_state;
    short *p = s->save_capacity_bar;
    int v = s->destination_sector_capacity;

    p[0] = v;
    p[1] = countUsedSectors(s->destination_sector_usage);
}

extern TitleVec3 g_title_small_font_style;
extern char g_title_selected_save_count_format[], g_title_save_count_and_capacity_formats[];
void initKeyText(TitleLabelText *, int);
void applyFontStyle(TitleVec3 *, TitleVec3 *);
int measureTextWithFixedWidthDigits(TitleLabelText *, char *, int, int);
void drawTextWithFixedWidthDigits(TitleLabelText *, char *, int, int, int, int, int);
int crt_sprintf_gtos_alias(char *, const char *, ...);
void menu_draw_range_bar(short *range, int ot, int x, int y, int fade, int start, int span);

void title_draw_save_capacity_summary(int ot, int mode)
{
    TitleState *state = g_title_state;
    TitleLabelText text;
    char buf[256];
    TitleLabelText *p;
    int style;

    initKeyText(&text, state->key_text_init_value);
    p = &text;
    p->flags = (p->flags & ~0x600000) | 0x200000;
    p->draw = (void *)ot;
    applyFontStyle(&p->font, &g_title_small_font_style);
    style = 1;
    p->shadow = style;
    p->color = 0x024a4136;
    if (mode) {
        int width;
        char *slot = (char *)state + 1164;
        short *bar;
        int free_blocks;
        crt_sprintf_gtos_alias(buf, g_title_save_count_and_capacity_formats, slot[512]);
        width = measureTextWithFixedWidthDigits(p, buf, style, 0);
        drawTextWithFixedWidthDigits(p, buf, 320 - width, 138, style, -2, 0);
        free_blocks = *(short *)(514 + slot);
        free_blocks -= countUsedSectors(state->destination_sector_usage);
        crt_sprintf_gtos_alias(buf, g_title_save_count_and_capacity_formats + 25, free_blocks, title_get_save_capacity());
        width = measureTextWithFixedWidthDigits(p, buf, style, 0);
        drawTextWithFixedWidthDigits(p, buf, 320 - width, 158, style, -2, 0);
        bar = state->save_capacity_bar;
        bar[1] = countUsedSectors(state->destination_sector_usage);
        menu_draw_range_bar(bar, ot, 176, 170, 128, 0, 0);
    } else {
        int width;
        int free_blocks;
        crt_sprintf_gtos_alias(buf, g_title_save_count_and_capacity_formats, title_count_saves_with_selection());
        width = measureTextWithFixedWidthDigits(p, buf, 1, 0);
        drawTextWithFixedWidthDigits(p, buf, 320 - width, 138, style, -2, 0);
        free_blocks = title_remaining_save_space();
        crt_sprintf_gtos_alias(buf, g_title_save_count_and_capacity_formats + 25, free_blocks, title_get_save_capacity());
        width = measureTextWithFixedWidthDigits(p, buf, 1, 0);
        drawTextWithFixedWidthDigits(p, buf, 320 - width, 158, style, -2, 0);
        menu_draw_range_bar(state->save_capacity_bar, ot, 176, 170, 128, 0, title_sum_selected_save_sizes());
    }
}

void title_draw_selected_save_count(int ot)
{
    TitleLabelText text;
    char buf[256];
    TitleLabelText *p;
    int width;
    int style = 1;

    initKeyText(&text, g_title_state->key_text_init_value);
    p = &text;
    p->draw = (void *)ot;
    p->flags = (p->flags & ~0x600000) | 0x200000;
    applyFontStyle(&p->font, &g_title_small_font_style);
    p->shadow = style;
    p->color = 0x024a4136;
    crt_sprintf_gtos_alias(buf, g_title_selected_save_count_format, title_count_selected_saves());
    width = measureTextWithFixedWidthDigits(p, buf, style, 0);
    drawTextWithFixedWidthDigits(p, buf, 320 - width, 224, style, -2, 0);
}

extern TitleVec3 g_title_large_font_style;
extern char g_title_save_selection_label[];
#include "title_fade.h"
extern struct TitleLabelStyle g_title_save_entry_label_style;
extern int drawSpacedText(TitleLabelText *, char *, int, int, int);
extern unsigned int menu_interpolate_color(unsigned char *, unsigned char *, int, int);
extern void drawSemiTransparentGradientRect(unsigned long *, void *);
extern unsigned long *gpu_alloc_draw_mode(unsigned long *ot, int mode);
extern void drawEventPanel(void *, unsigned long *, TitleLabelText *, void *, int, int, int, int);

unsigned int title_save_entry_list_callback(int phase, struct InputStream *arg2, unsigned int arg3, unsigned int unused_callback_arg)
{
    struct TitleDrawArgs { short *menu; char *draw; int field8; short x, y, width; };
    struct TitleDrawArgs *args = (struct TitleDrawArgs *)arg2;
    int index = (int)arg3;
    TitleState *state = g_title_state;
    int flag = 1;
    int x;
    int result = 0;
    char *item = 0;
    TitleLabelText text;
    unsigned long *draw = (unsigned long *)(4 + args->draw);
    short *menu = args->menu;
    int y, width;
    int offset;
    short mode;
    TitleLabelText *style;

    x = args->x;
    y = args->y;
    width = args->width;
    initKeyText(&text, state->key_text_init_value);
    style = &text;
    style->shadow = flag;
    switch (phase) {
    case 2:
        break;
    case 4: {
        int active;
        {
            int off = index * 6 + 922;
            flag = *(short *)(off + (char *)state) == 1;
        }
        active = menu[19] >= 0;
        active |= menu[19] < -1;
        if (active) {
            int scaled = (menu[18] * 128 / menu[10] * width) >> 7;
            if (scaled) {
                int color = 0x5a4a3e;
                if (!flag)
                    color = 0x08082a;
                g_title_save_entry_label_style.color = color;
                offset = 128 - menu[18] * 128 / menu[10];
                if (offset < 0)
                    offset = 0;
                offset = (offset * 176) >> 7;
                if (state->save_selection_flags[index]) {
                    unsigned int c0 = 0;
                    unsigned int c1 = 0x5a8c32;
                    struct { short x, y, w, h; unsigned long left, right; } grad;
                    int text_x = x + offset;
                    int text_w;
                    applyFontStyle(&style->font, &g_title_large_font_style);
                    style->flags = (style->flags & ~0x600000) | 0x200000;
                    style->color = 0x020a5a5a;
                    style->draw = draw;
                    text_w = drawSpacedText(style, g_title_save_selection_label, text_x - 152, y + 24, 1);
                    grad.x = text_x - 156;
                    grad.w = text_w + 8;
                    grad.y = y - 4;
                    grad.h = 34;
                    c1 = menu_interpolate_color((unsigned char *)&c0, (unsigned char *)&c1, scaled, 128);
                    grad.left = c1;
                    grad.right = menu_interpolate_color((unsigned char *)&c1, (unsigned char *)&c0, 32, 128);
                    drawSemiTransparentGradientRect(draw, &grad);
                    gpu_alloc_draw_mode(draw, 544);
                    drawSemiTransparentGradientRect(draw, &grad);
                    gpu_alloc_draw_mode(draw, 576);
                }
                {
                    int off = index * 6 + 920;
                    mode = *(short *)(off + (char *)state);
                }
                if (!mode)
                    item = (char *)state + index * 92 + 9124;
                drawEventPanel(&g_title_save_entry_label_style, draw, style, item, x + offset, y, scaled, mode);
            }
        }
        break;
    }
    case 6:
        break;
    case 8:
        result = *(short *)(index * 6 + (char *)state + 922) == 1;
        break;
    }
    return result;
}

extern int card_has_replay_file(char *, int);

int title_are_replay_transfer_cards_ready(int arg1)
{
    TitleState *s = g_title_state;
    short *status = s->status;
    int ok = status[0] == 0;

    if (arg1)
        ok &= status[1] == 0;
    else
        ok &= (status[1] == 0) | (status[1] == 3);
    if (ok)
        ok &= card_has_replay_file((char *)s + 6684, 0) != 0;
    return ok;
}

struct TitleRecord {
    char data[3655];
};
extern struct TitleRecord g_title_text_table;
extern char g_title_card2_status2_message, g_title_card2_status3_detail_message, g_title_card1_status4_message, g_title_card2_status4_message, g_title_card1_status1_message, g_title_card2_status1_message, g_title_card1_no_replay_message;
int card_has_replay_file(char *, int);

static int title_get_replay_transfer_status_messages(char **line1, char **line2, int detail)
{
    TitleState *s = g_title_state;
    int result = 0;
    int changed = 0;

    *line1 = &g_title_empty_message;
    *line2 = &g_title_empty_message;
    switch (s->status[0]) {
    case 2:
        *line1 = g_title_text_table.data;
        changed = 1;
        break;
    case 3:
        *line1 = &g_title_card1_no_replay_message;
        changed = 1;
        break;
    case 4:
        *line1 = &g_title_card1_status4_message;
        changed = 1;
        break;
    case 0:
        if (card_has_replay_file((char *)s + 6684, 0))
            break;
        *line1 = &g_title_card1_no_replay_message;
        changed = 1;
        break;
    case 1:
        *line1 = &g_title_card1_status1_message;
        changed = 1;
        break;
    }
    {
        int status = s->status[1];
        int selector = status;
        switch (selector) {
        case 2:
            *line2 = &g_title_card2_status2_message;
            changed = 1;
            break;
        case 3:
            if (!detail)
                break;
            *line2 = &g_title_card2_status3_detail_message;
            changed = 1;
            break;
        case 4:
            *line2 = &g_title_card2_status4_message;
            changed = 1;
            break;
        case 1:
            *line2 = &g_title_card2_status1_message;
            changed = 1;
            break;
        }
    }
    if (!changed)
        result = 1;
    return result;
}

int title_replay_transfer_delay(int phase)
{
    TitleState *s = g_title_state;
    int next = -1;
    switch (phase) {
    case 0:
        s->timer = GT2_MENU_DELAY_FRAMES;
        break;
    case 1:
        if (--s->timer < 0)
            next = 2;
        break;
    case 2:
        break;
    }
    return next;
}

void set_sound_mode(int index);
void slot_menu_open(void *arg);
void slot_menu_begin_close(void *);
extern char g_title_card2_status3_prompt_line1[], g_title_card2_status3_prompt_line2[];
extern void drawSpacedTextCentered(TitleLabelText *, char *, int, int, int);

int title_confirm_replay_transfer(int phase, int ot)
{
    TitleState *state = g_title_state;
    int selection = state->selection0;
    int next = -1;

    switch (phase) {
    case 0: {
        unsigned char *menu = (unsigned char *)state + 96;
        set_sound_mode(0);
        slot_menu_open(menu);
        menu[125] = 0;
        state->message_line1 = &g_title_empty_message;
        state->message_line2 = &g_title_empty_message;
        title_prepare_message_pair_glyphs();
        break;
    }
    case 1:
        switch (selection) {
        case -1:
        case 1:
            next = 22;
            break;
        case 0:
            set_sound_mode(1);
            next = 2;
            break;
        }
        break;
    case 2: {
        TitleLabelText text;
        TitleLabelText *p;
        initKeyText(&text, state->key_text_init_value);
        applyFontStyle(&text.font, &g_title_large_font_style);
        p = &text;
        p->flags = (p->flags & ~0x600000) | 0x200000;
        p->color = 0x022a485c;
        p->shadow = 1;
        p->draw = (void *)ot;
        if (!g_game_state.pad_00) {
            title_draw_centered_wtext(ot, *(unsigned char **)((char *)state + 32), 176, 274, 0x02606060);
        } else {
            drawSpacedTextCentered(p, *(char **)((char *)state + 32), 176, 290, 1);
        }
        break;
    }
    }
    return next;
}

extern char g_title_card_ready_message_pair[];

int title_check_replay_transfer_cards(int phase)
{
    TitleState *state = g_title_state;
    int selection = *(short *)(548 + (char *)state);
    int next = -1;

    switch (phase) {
    case 0: {
        short *p = (short *)((char *)state + 48);
        if (p[12] >= 0) {
            short *q;
            p[12] = ~(unsigned short)p[2];
            q = (short *)((char *)state + 76);
            q[9] = ~(unsigned short)q[8];
        }
        if (state->status[1] == 3) {
            next = 3;
            break;
        }
        slot_menu_open((char *)state + 400);
    }
    case 1: {
        char *line1;
        char *line2;
        int ok = title_get_replay_transfer_status_messages(&line1, &line2, 1);

        if (!ok) {
            state->message_line1 = line1;
            state->message_line2 = line2;
        } else {
            state->message_line1 = g_title_card_ready_message_pair;
            state->message_line2 = g_title_card_ready_message_pair + 25;
        }
        title_prepare_message_pair_glyphs();
        {
            char *menu = (char *)state + 400;
            *(unsigned int *)(menu + 140) = 0x0280400c;
            if (!ok && !menu[125])
                *(unsigned int *)(menu + 140) = 0x02080830;
        }
        switch (state->status[1]) {
        case 3:
            set_sound_mode(7);
            slot_menu_begin_close((char *)state + 400);
            next = 3;
            break;
        case 0:
            if (!card_has_replay_file((char *)state + 1164, 1)) {
                slot_menu_begin_close((char *)state + 400);
                next = 5;
                break;
            }
        default:
            switch (selection) {
            case -1:
            case 1:
                slot_menu_begin_close((char *)state + 400);
                next = 22;
                break;
            case 0:
                if (title_are_replay_transfer_cards_ready(1)) {
                    set_sound_mode(1);
                    slot_menu_begin_close((char *)state + 400);
                    title_clear_save_selection();
                    next = 9;
                    if (!card_has_replay_file((char *)state + 1164, 1))
                        next = 5;
                } else {
                    set_sound_mode(0);
                }
                break;
            }
            break;
        }
        break;
    }
    case 2:
        break;
    }
    return next;
}

int title_confirm_replay_destination_setup(int phase)
{
    TitleState *state = g_title_state;
    int selection = state->selection;
    int next = -1;
    switch (phase) {
    case 0: {
        unsigned char *menu = state->menu;
        slot_menu_open(menu);
        menu[125] = 1;
        state->message_line1 = g_title_card2_status3_prompt_line1;
        state->message_line2 = g_title_card2_status3_prompt_line2;
        title_prepare_message_pair_glyphs();
        state->toggle_a.mask = 0;
        state->toggle_b.mask = 0;
    }
    case 1:
        if (state->status[1] != 3) {
            slot_menu_begin_close(state->menu);
            next = 2;
        } else {
            switch (selection) {
            case -1:
            case 1: next = 22; break;
            case 0: set_sound_mode(1); next = 4; break;
            }
        }
        break;
    case 2: break;
    }
    return next;
}

/* Round the read-only contribution after the compiler's switch tables. */
