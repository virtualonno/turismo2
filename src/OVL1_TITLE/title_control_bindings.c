#include "gt2_config.h"
#include "race_game_state.h"
#include "title_key_helpers.h"
#include <string.h>
#include "title_bytes.h"
#include "title_selection_types.h"
#include "title_page_data.h"

static int title_decode_binding_key(int bindingCode)
{
    if (bindingCode == 129) return 9;
    if (bindingCode == 130) return 10;
    if (bindingCode == 131) return 4;
    return bindingCode;
}

struct TitleRecord {
    unsigned char data[12];
};
typedef struct {
    unsigned int uv;
    union { unsigned int size; struct { unsigned short w, h; } parts; } extent;
    unsigned short page, pad;
} Sprite;

static unsigned int g_title_binding_fade_color = 0x02000000;
static unsigned int g_title_binding_label_color = 0x02606060;
static unsigned int g_title_binding_action_color = 0x02503c30;
static const char title_empty_button_name[] = "";
static short g_title_binding_row_slots[12] = { 0, 2, 3, 5, 4, 6, 7, 9, 8, -1, -2, 0 };
static char *g_title_binding_row_labels[11] = {
    TITLE_LABEL(0xad7, 0xafd, 0xae3),
    TITLE_LABEL(0xae1, 0xb07, 0xaec),
    TITLE_LABEL(0xaf0, 0xb16, 0xaf9),
    TITLE_LABEL(0xaf7, 0xb1d, 0xaff),
    TITLE_LABEL(0xb06, 0xb2c, 0xb07),
    TITLE_LABEL(0xb19, 0xb3f, 0xb17),
    TITLE_LABEL(0xb2b, 0xb51, 0xb20),
    TITLE_LABEL(0xb3e, 0xb64, 0xb2b),
    TITLE_LABEL(0xb4f, 0xb75, 0xb35),
    (char *)title_empty_button_name, (char *)title_empty_button_name
};
static unsigned char g_title_paired_binding_presets[9][4] = {
    { 0x00, 0x00, 0x00, 0x00 },
    { 0xc3, 0x00, 0xa3, 0x00 },
    { 0xa3, 0x00, 0xc3, 0x00 },
    { 0xc2, 0x00, 0xa2, 0x00 },
    { 0xa2, 0x00, 0xc2, 0x00 },
    { 0xc1, 0x00, 0xa1, 0x00 },
    { 0xa1, 0x00, 0xc1, 0x00 },
    { 0xc0, 0x00, 0xa0, 0x00 },
    { 0xa0, 0x00, 0xc0, 0x00 },
};
static Sprite g_title_binding_button_sprites[12] = {
    { 0x5e340000, { 0x00180020 }, 29, 0 },
    { 0x5e350020, { 0x00180020 }, 29, 0 },
    { 0x5e360040, { 0x00180020 }, 29, 0 },
    { 0x5e370060, { 0x00180020 }, 29, 0 },
    { 0x5e740080, { 0x00180020 }, 29, 0 },
    { 0x5e7500a0, { 0x00180020 }, 29, 0 },
    { 0x5e7600c0, { 0x00180020 }, 29, 0 },
    { 0x5e7700e0, { 0x00180020 }, 29, 0 },
    { 0x5eb41800, { 0x00180020 }, 29, 0 },
    { 0x5eb51820, { 0x00180020 }, 29, 0 },
    { 0x5eb61840, { 0x00180020 }, 29, 0 },
    { 0x5eb71860, { 0x00180020 }, 29, 0 },
};
static struct TitleRecord title_binding_icons[10] = {
    { { 0x80, 0x18, 0xf4, 0x5e, 0x20, 0x00, 0x18, 0x00, 0x1d, 0x00, 0x00, 0x00 } },
    { { 0xa0, 0x18, 0xf5, 0x5e, 0x20, 0x00, 0x18, 0x00, 0x1d, 0x00, 0x00, 0x00 } },
    { { 0xc0, 0x18, 0xf6, 0x5e, 0x20, 0x00, 0x18, 0x00, 0x1d, 0x00, 0x00, 0x00 } },
    { { 0xe0, 0x18, 0xf7, 0x5e, 0x20, 0x00, 0x18, 0x00, 0x1d, 0x00, 0x00, 0x00 } },
    { { 0x00, 0x30, 0x34, 0x5f, 0x20, 0x00, 0x18, 0x00, 0x1d, 0x00, 0x00, 0x00 } },
    { { 0x20, 0x30, 0x35, 0x5f, 0x20, 0x00, 0x18, 0x00, 0x1d, 0x00, 0x00, 0x00 } },
    { { 0x40, 0x30, 0x36, 0x5f, 0x20, 0x00, 0x18, 0x00, 0x1d, 0x00, 0x00, 0x00 } },
    { { 0x60, 0x30, 0x37, 0x5f, 0x20, 0x00, 0x18, 0x00, 0x1d, 0x00, 0x00, 0x00 } },
    { { 0x80, 0x30, 0x74, 0x5f, 0x20, 0x00, 0x18, 0x00, 0x1d, 0x00, 0x00, 0x00 } },
    { { 0xa0, 0x30, 0x75, 0x5f, 0x20, 0x00, 0x18, 0x00, 0x1d, 0x00, 0x00, 0x00 } },
};
static Sprite g_title_binding_extended_code_sprites[8] = {
    { 0x5f7630c0, { 0x00180020 }, 29, 0 },
    { 0x5f7730e0, { 0x00180020 }, 29, 0 },
    { 0x5fb44800, { 0x00180020 }, 29, 0 },
    { 0x5fb54820, { 0x00180020 }, 29, 0 },
    { 0x5fb64840, { 0x00180020 }, 29, 0 },
    { 0x5fb74860, { 0x00180020 }, 29, 0 },
    { 0x5ff44880, { 0x00180020 }, 29, 0 },
    { 0x5ff548a0, { 0x00180020 }, 29, 0 },
};
static Sprite g_title_binding_default_row_zero_sprite = { 0x5ff648c0, { 0x00180020 }, 29, 0 };
static Sprite g_title_binding_kind1_code0_sprite = { 0x5ff748e0, { 0x00180020 }, 29, 0 };
static Sprite g_title_binding_kind1_code1_sprite = { 0x60346000, { 0x00180020 }, 29, 0 };
static Sprite g_title_binding_kind2_code0_sprite = { 0x60356020, { 0x00180020 }, 29, 0 };
short g_title_binding_button_sprite_indices[16] = { 8, 9, 10, 11, 4, 5, -1, -1, 0, 3, 2, 1, 6, 7, -1, -1 };
static short g_title_binding_kind2_icon_indices[16] = { 6, 7, 8, 9, 4, -1, -1, -1, 3, 0, 1, 2, 5, -1, -1, -1 };

static unsigned int title_binding_code_to_index(unsigned int id)
{
    if (id == 0xc3) return 3;
    if (id == 0xa3) return 2;
    if (id == 0xc2) return 1;
    if (id == 0xa2) return 0;
    if (id == 0xc1) return 7;
    if (id == 0xa1) return 6;
    return (id == 0xc0) ? 5 : (id == 0xa0) << 2;
}

struct TitleRecord *title_lookup_binding_icon(int id)
{
    int valid;
    id = title_decode_binding_key(id);
    valid = (id == 9 || id == 10) | (id == 4);
    if (valid)
        return &title_binding_icons[g_title_binding_kind2_icon_indices[id]];
    return 0;
}

struct TitleInput { short first;
#if !GT2_PAD_TRACKS_CONNECTION
    short state;
#else
    unsigned char state;
#endif
};

void title_mark_selection_inactive(struct TitleSelection *selection)
{
    selection->kind = 3;
}

void title_build_selection_from_input(struct TitleSelection *out, struct TitleInput *input, int settingsIndex)
{
    int kind = 3;
    int slot = 0;
    int state;
    unsigned char *base = (unsigned char *)&g_game_state;
    
    unsigned char *settingsBase = base + (settingsIndex * 82 + 10);
    switch (state = input->state) {
    case 4: kind = 0; break;
    case 2: kind = 2; slot = 2; break;
    case 5: case 7: kind = 1; slot = 1; break;
    }
    out->kind = kind;
    if (kind != 3) {
        int info_offset = slot * 11;
        int code_offset = slot * 4 + 45;
        memcpy(&out->info, settingsBase + info_offset, sizeof(out->info));
        memcpy(&out->code, settingsBase + code_offset, sizeof(out->code));
    }
}

void title_store_selection_in_settings(struct TitleSelection *sel, int settingsIndex)
{
    int kind = 3;
    int slot = 0;
    int state;
    unsigned char *base = (unsigned char *)&g_game_state;
    unsigned char *settingsBase = base + (settingsIndex * 82 + 10);

    switch (state = sel->kind) {
    case 0: kind = 0; break;
    case 2: kind = 2; slot = kind; break;
    case 1: kind = 1; slot = kind; break;
    }
    if (kind != 3) {
        int info_offset = slot * 11;
        int code_offset = slot * 4 + 45;
        memcpy(settingsBase + info_offset, &sel->info, sizeof(sel->info));
        memcpy(settingsBase + code_offset, &sel->code, sizeof(sel->code));
    }
}

/* Search slots 4 through 9 first, then check slots 2 and 3 using the active kind's encoding or saved keys. Return -1 if the key is unbound. */
static int title_find_bound_key_slot(struct TitleSelection *sel, int key)
{
    int i;
    char *data;
    i = 4;
    data = sel->info.data;
scan:
    if (i < 10) {
        if ((unsigned char)data[i] == key)
            return i;
        i++;
        goto scan;
    }
    switch (sel->kind) {
    case 0:
        if ((unsigned char)sel->info.data[2] == key) return 2;
        if ((unsigned char)sel->info.data[3] == key) return 3;
        break;
    case 2:
        if ((unsigned char)sel->info.data[2] == key) return 2;
        if ((unsigned char)sel->info.data[3] == key) return 3;
        key = title_encode_binding_key(key);
        if ((unsigned char)sel->info.data[2] == key) return 2;
        if ((unsigned char)sel->info.data[3] == key) return 3;
        break;
    case 1: {
        char first = sel->info.data[2];
        if ((unsigned char)first == key) return 2;
        if ((unsigned char)sel->info.data[3] == key) return 3;
        if (first < 0 && (unsigned char)sel->code.data[2] == key) return 2;
        if (sel->info.data[3] < 0 && (unsigned char)sel->code.data[3] == key) return 3;
        break;
    }
    }
    return -1;
}

extern int title_decode_binding_key(int);

/* If the requested key is already bound, give its previous slot the displaced key. Slots 2 and 3 may use encoded keys or a saved pair depending on the binding kind. */
static void title_assign_button_binding(struct TitleSelection *sel, int slot, int key)
{
    int other = title_find_bound_key_slot(sel, key);

    switch (sel->kind) {
    case 0:
        if (other >= 0) {
            char *data = sel->info.data;
            data[other] = data[slot];
        }
        sel->info.data[slot] = key;
        break;
    case 2:
        if (other >= 0) {
            if (other < 4 ? other >= 2 : 0) {
                unsigned char *data = (unsigned char *)sel->info.data;
                unsigned char *dest = &data[other];
                *dest = title_encode_binding_key(data[slot]);
            } else if (other >= 0) {
                unsigned char *data = (unsigned char *)sel->info.data;
                unsigned char *dest = &data[other];
                *dest = title_decode_binding_key(data[slot]);
            }
        }
        if (slot < 4 ? slot >= 2 : 0) {
            char *data = sel->info.data;
            char *dest = &data[slot];
            *dest = title_encode_binding_key(key);
        } else
            sel->info.data[slot] = key;
        break;
    case 1:
        if (other >= 0) {
            unsigned char old = sel->info.data[slot];

            switch (slot) {
            case 2:
                if (sel->info.data[2] < 0)
                    old = sel->code.data[2];
                break;
            case 3:
                if (sel->info.data[3] < 0)
                    old = sel->code.data[3];
                break;
            }
            switch (other) {
            case 2:
                if (sel->info.data[2] < 0)
                    sel->code.data[2] = old;
                else
                    sel->info.data[2] = old;
                break;
            case 3:
                if (sel->info.data[3] < 0)
                    sel->code.data[3] = old;
                else
                    sel->info.data[3] = old;
                break;
            default:
                if (other >= 0)
                    sel->info.data[other] = old;
                break;
            }
        }
        switch (slot) {
        case 2:
            if (sel->info.data[3] < 0) {
                char *code = sel->code.data;
                sel->info.data[3] = code[3];
                code[1] = 0;
            }
            sel->info.data[2] = key;
            break;
        case 3:
            if (sel->info.data[2] < 0) {
                char *code = sel->code.data;
                sel->info.data[2] = code[2];
                code[1] = 0;
            }
            sel->info.data[3] = key;
            break;
        default:
            sel->info.data[slot] = key;
            break;
        }
        break;
    }
}

extern void play_menu_sfx(int index);

static int title_update_binding_mode(struct Menu {
    int mode;
    unsigned char index, pad[3], code, value;
} *menu, unsigned int *input)
{
    unsigned int flags = input[0];
    unsigned int keys = input[1];
    int i;
    int result = 1;

    if (flags & 0x10000) {
        if (keys & ~0x10000)
            play_menu_sfx(0);
        return 0;
    }
    switch (menu->mode) {
    case 0:
        if (keys & ~3) {
            play_menu_sfx(0);
            result = 0;
        }
        break;
    case 2:
        if (keys & ~15) {
            play_menu_sfx(0);
            return 0;
        }
        i = menu->index;
        if ((keys & 4) && --i < 0)
            i = 1;
        if ((keys & 8) && ++i >= 2)
            i = 0;
        if (i != menu->index) {
            result = 0;
            play_menu_sfx(5);
            menu->index = i;
            if (i == 0) {
                menu->code = 128;
                menu->value = 128;
            } else {
                menu->code = 2;
                menu->value = 3;
            }
        }
        break;
    case 1:
        if (keys & ~15) {
            play_menu_sfx(0);
            return 0;
        }
        i = menu->index;
        if ((keys & 4) && --i < 0)
            i = 2;
        if ((keys & 8) && ++i >= 3)
            i = 0;
        if (i != menu->index) {
            result = 0;
            play_menu_sfx(5);
            menu->index = i;
            switch (i) {
            case 0:
                menu->code = 130;
                menu->value = 130;
                break;
            case 1:
                menu->code = 128;
                menu->value = 128;
                break;
            default:
                menu->code = 2;
                menu->value = 3;
                break;
            }
        }
        break;
    }
    return result;
}

/* Preset zero uses the original keys. Save them when leaving zero and restore them when cycling back from a preset. */
static int title_update_paired_binding_preset(struct TitleSelection *sel, TitleSlotButtons *buttons)
{
    int held = buttons->held;
    int pressed = buttons->pressed;
    int result = 1;
    unsigned char *code;
    int index;

    if (!(held & 0x10000)) {
        if (sel->kind != 1)
            return result;
        if (pressed & 12) {
            index = (unsigned char)sel->code.data[1];
            if ((pressed & 4) && --index < 0)
                index = 8;
            if ((pressed & 8) && ++index >= 9)
                index = 0;
            code = (unsigned char *)&sel->code;
            if (index == code[1])
                return result;
            play_menu_sfx(5);
            result = 0;
            if (!code[1]) {
                code[2] = sel->info.data[2];
                code[3] = sel->info.data[3];
            }
            code[1] = index;
            if (!index) {
                sel->info.data[2] = code[2];
                sel->info.data[3] = code[3];
            } else {
                sel->info.data[2] = g_title_paired_binding_presets[index][0];
                sel->info.data[3] = g_title_paired_binding_presets[index][2];
            }
        }
    }
    return result;
}

extern struct TitleBytes g_title_default_bindings_kind0;
extern struct TitleBytes g_title_default_bindings_kind1;
extern struct TitleBytes g_title_default_bindings_kind2;

static void title_restore_default_bindings(struct TitleSelection *sel)
{
    int kind;

    switch (kind = sel->kind) {
    case 0:
        sel->info = g_title_default_bindings_kind0;
        break;
    case 2:
        sel->info = g_title_default_bindings_kind2;
        sel->code.data[0] = 0;
        break;
    case 1:
        sel->info = g_title_default_bindings_kind1;
        sel->code.data[0] = 0;
        sel->code.data[1] = 0;
        break;
    }
}

int title_handle_selection_buttons(struct TitleSelection *sel, TitleSlotButtons *buttons, int row)
{
    int key = -1;
    int slot = g_title_binding_row_slots[row];
    int pressed = buttons->pressed;
    int result = 0;

    switch (slot) {
    case -2:
        if (pressed & 0xa00)
            return 2;
        break;
    case -1:
        if (pressed & 0xa00) {
            title_restore_default_bindings(sel);
            play_menu_sfx(1);
            return 1;
        }
        break;
    case 0:
        if (!title_update_binding_mode((void *)sel, (unsigned int *)buttons))
            result = 1;
        break;
    default:
        if (sel->kind == 1 && (slot < 4 ? slot >= 2 : 0)) {
            if (!title_update_paired_binding_preset(sel, buttons))
                return 1;
        }
        if (buttons->held & 0x10000) {
            if (pressed & 1) key = 0;
            if (pressed & 2) key = 1;
            if (pressed & 4) key = 2;
            if (pressed & 8) key = 3;
        } else {
            if (pressed & 0x10) key = 4;
            if (pressed & 0x20) key = 5;
            if (pressed & 0x1000) key = 12;
            if (pressed & 0x2000) key = 13;
            if (pressed & 0x200) key = 9;
            if (pressed & 0x100) key = 8;
            if (pressed & 0x400) key = 10;
            if (pressed & 0x800) key = 11;
        }
        if (key >= 0) {
            play_menu_sfx(1);
            title_assign_button_binding(sel, slot, key);
            result = 1;
        }
        break;
    }
    return result;
}

extern void initKeyText(void *, int);
extern void applyFontStyle(void *, void *);
extern unsigned int menu_interpolate_color(void *, void *, int, int);
extern void drawSpacedTextCentered(void *font, char *s, int x, int y, int spacing);
extern unsigned long *gpu_alloc_draw_mode(unsigned long *ot, int mode);
extern void menu_draw_fading_horizontal_arrow(void *unused, void *ot, int x, int y, int w, int h, int t);
extern char g_title_font_3[];
extern char g_title_binding_exit_label[], g_title_binding_defaults_label[];
extern short g_title_binding_button_sprite_indices[16];
/* Dim unselected rows to 48/128 brightness. A negative cursor keeps rows at full brightness and suppresses the two action labels. */
typedef struct { long vx, vy, vz; } Vec3;
extern Vec3 g_title_font_2;

/* Renders one controller button-binding row with decoded key icons, centered
 * action label, cursor highlight tint, and left/right option arrows. */
static void title_draw_binding_row(struct TitleSelection *sel, unsigned long *ot, int x, int y, int alpha, int row, int cursor, int arrow)
{
    extern Sprite g_title_binding_default_row_zero_sprite, g_title_binding_kind1_code0_sprite, g_title_binding_kind1_code1_sprite, g_title_binding_kind2_code0_sprite;
    extern Sprite g_title_binding_button_sprites[], g_title_binding_extended_code_sprites[];
    struct { int font[3], flags; unsigned long *ot; unsigned int color; int pad[2]; } text, *style;
    int button;
    Sprite *s;
    typedef struct { unsigned int xy, uv_clut, wh; } TitleSpritePrim;
    extern TitleSpritePrim *ot_alloc_sprite(void *, unsigned int);
    TitleSpritePrim *p;
    int level, id, align, kind, mode;

    initKeyText(&text, 30);
    style = &text;
    style->ot = ot;
    style->flags = (style->flags & ~0x600000) | 0x200000;
    applyFontStyle(style, &g_title_font_2);
    s = &g_title_binding_default_row_zero_sprite;
    style->color = 0x142864;
    align = 1;
    level = 48;
    if (cursor == row) level = 128;
    if (cursor < 0) level = 128;
    alpha = alpha * level >> 7;
    mode = sel->kind;
    if (mode == 3) return;
    switch (row) {
    case 10:
        if (cursor >= 0) {
            applyFontStyle(style, &g_title_font_3);
            style->color = menu_interpolate_color(&g_title_binding_fade_color, &g_title_binding_action_color, alpha, 128);
            drawSpacedTextCentered(style, g_title_binding_exit_label, x, y, align);
        }
        break;
    case 9:
        if (cursor >= 0) {
            applyFontStyle(style, &g_title_font_3);
            style->color = menu_interpolate_color(&g_title_binding_fade_color, &g_title_binding_action_color, alpha, 128);
            drawSpacedTextCentered(style, g_title_binding_defaults_label, x, y + 6, align);
        }
        break;
    case 0:
        switch (mode) {
        case 0:
            p = ot_alloc_sprite(ot, alpha | (alpha << 8) | (alpha << 16));
            p->xy = x - ((short)s->extent.parts.w >> 1) + ((y - ((short)s->extent.parts.h >> 1)) << 16);
            p->uv_clut = s->uv;
            p->wh = s->extent.size;
            gpu_alloc_draw_mode(ot, s->page | 32);
            break;
        case 2:
            if (!*(unsigned char *)sel->code.data) s = &g_title_binding_kind2_code0_sprite;
            p = ot_alloc_sprite(ot, alpha | (alpha << 8) | (alpha << 16));
            p->xy = x - ((short)s->extent.parts.w >> 1) + ((y - ((short)s->extent.parts.h >> 1)) << 16);
            p->uv_clut = s->uv;
            p->wh = s->extent.size;
            gpu_alloc_draw_mode(ot, s->page | 32);
            if (!cursor) {
                menu_draw_fading_horizontal_arrow(&button, ot, x + 16, y, 6, 10, arrow);
                menu_draw_fading_horizontal_arrow(&button, ot, x - 16, y, -6, 10, arrow);
                gpu_alloc_draw_mode(ot, 32);
            }
            break;
        case 1:
            switch (*(unsigned char *)sel->code.data) {
            case 0: s = &g_title_binding_kind1_code0_sprite; break;
            case 1: s = &g_title_binding_kind1_code1_sprite; break;
            }
            p = ot_alloc_sprite(ot, alpha | (alpha << 8) | (alpha << 16));
            p->xy = x - ((short)s->extent.parts.w >> 1) + ((y - ((short)s->extent.parts.h >> 1)) << 16);
            p->uv_clut = s->uv;
            p->wh = s->extent.size;
            gpu_alloc_draw_mode(ot, s->page | 32);
            if (!cursor) {
                menu_draw_fading_horizontal_arrow(&button, ot, x + 16, y, 6, 10, arrow);
                menu_draw_fading_horizontal_arrow(&button, ot, x - 16, y, -6, 10, arrow);
                gpu_alloc_draw_mode(ot, 32);
            }
            break;
        }
        break;
    default:
        id = 0;
        switch (row) {
        case 1: id = (unsigned char)sel->info.data[2]; break;
        case 2: id = (unsigned char)sel->info.data[3]; break;
        case 3: id = (unsigned char)sel->info.data[5]; break;
        case 4: id = (unsigned char)sel->info.data[4]; break;
        case 5: id = (unsigned char)sel->info.data[6]; break;
        case 6: id = (unsigned char)sel->info.data[7]; break;
        case 7: id = (unsigned char)sel->info.data[9]; break;
        case 8: id = (unsigned char)sel->info.data[8]; break;
        }
        switch (kind = sel->kind) {
        case 0:
            s = &g_title_binding_button_sprites[g_title_binding_button_sprite_indices[id]];
            break;
        case 1:
            if (id >= 128) s = &g_title_binding_extended_code_sprites[title_binding_code_to_index(id)];
            else s = &g_title_binding_button_sprites[g_title_binding_button_sprite_indices[id]];
            if ((cursor == 1 || cursor == 2) & (row == 1)) {
                menu_draw_fading_horizontal_arrow(&button, ot, x + 16, y + 13, 6, 10, arrow);
                menu_draw_fading_horizontal_arrow(&button, ot, x - 16, y + 13, -6, 10, arrow);
                gpu_alloc_draw_mode(ot, 32);
            }
            break;
        case 2:
            {
                short *map = g_title_binding_kind2_icon_indices;
                s = (Sprite *)&title_binding_icons[map[title_decode_binding_key(id)]];
            }
            break;
        }
        p = ot_alloc_sprite(ot, alpha | (alpha << 8) | (alpha << 16));
        p->xy = x - ((short)s->extent.parts.w >> 1) + ((y - ((short)s->extent.parts.h >> 1)) << 16);
        p->uv_clut = s->uv;
        p->wh = s->extent.size;
        gpu_alloc_draw_mode(ot, s->page | 32);
        break;
    }
}

void title_draw_control_bindings(unsigned long *ot, int x0, int y, int alpha, int cursor0, int cursor1, int arrow)
{
    struct { int font[3], flags; unsigned long *ot; unsigned int color; int pad[2]; } text, *style, *footer, *row;
    extern char g_title_binding_header_text[];
    extern struct TitleSelection g_title_player1_selection, g_title_player2_selection;
    int i, rowY = y, x = x0;

    initKeyText(&text, 30);
    style = &text;
    style->ot = ot;
    style->flags = (style->flags & ~0x600000) | 0x200000;
    applyFontStyle(style, &g_title_font_2);
    for (i = 0;; i++) {
        if (i >= 11)
            goto done;
        row = &text;
        row->color = menu_interpolate_color(&g_title_binding_fade_color, &g_title_binding_label_color, alpha, 128);
        drawSpacedTextCentered(row, g_title_binding_row_labels[i], x, rowY, 1);
        title_draw_binding_row(&g_title_player1_selection, ot, x - 80, rowY - 10, alpha, i, cursor0, arrow);
        title_draw_binding_row(&g_title_player2_selection, ot, x + 80, rowY - 10, alpha, i, cursor1, arrow);
        rowY += 26;
    }
done:
    if (cursor0 >= 0) {
        applyFontStyle(&text, g_title_font_3);
        footer = &text;
        footer->color = 0xb3060;
        drawSpacedTextCentered(footer, g_title_binding_header_text, x, y - 24, 1);
    }
}

