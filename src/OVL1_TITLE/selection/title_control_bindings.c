#include "gt2_config.h"
#include "race/race_game_state.h"
#include "title/title_key_helpers.h"
#include <string.h>
#include "title/title_bytes.h"
#include "title_ui/title_selection_types.h"
#include "title_ui/title_page_data.h"
#include "../title_internal.h"
#include "../title_bss_externs.h"

enum { TITLE_SELECTION_KIND_PRIMARY=0,TITLE_SELECTION_KIND_SECONDARY=1,TITLE_SELECTION_KIND_TERTIARY=2,TITLE_SELECTION_KIND_NONE=3,TITLE_BINDING_STATE_SELECT=2,TITLE_BINDING_STATE_ASSIGN=4,TITLE_BINDING_STATE_RESET=5,TITLE_BINDING_STATE_COMPLETE=7,TITLE_BINDING_MODE_NORMAL=0,TITLE_BINDING_MODE_ASSIGN=1,TITLE_BINDING_MODE_RESET=2,TITLE_BINDING_SLOT_PRIMARY=0,TITLE_BINDING_SLOT_SECONDARY=1,TITLE_BINDING_SLOT_TERTIARY=2,TITLE_BINDING_INPUT_CANCEL=-2,TITLE_BINDING_INPUT_IDLE=-1,TITLE_BINDING_INPUT_ACCEPT=0,TITLE_BINDING_ROW_MODE_LABEL=0,TITLE_BINDING_ROW_MODE_VALUE=1,TITLE_BINDING_ROW_MODE_ACTIVE=2,TITLE_BINDING_ROW_MODE_DISABLED=3,TITLE_BINDING_ROW_FIRST=0,TITLE_BINDING_ROW_SECOND=1,TITLE_BINDING_ROW_THIRD=2,TITLE_BINDING_ROW_FOURTH=3,TITLE_BINDING_ROW_FIFTH=4,TITLE_BINDING_ROW_SIXTH=5,TITLE_BINDING_ROW_SEVENTH=6,TITLE_BINDING_ROW_EIGHTH=7,TITLE_BINDING_ROW_NINTH=8,TITLE_BINDING_ROW_TENTH=9,TITLE_BINDING_ROW_ELEVENTH=10 };

static int title_decode_binding_key(int bindingCode)
{
    if (bindingCode == 129) return 9;
    if (bindingCode == 130) return 10;
    if (bindingCode == 131) return 4;
    return bindingCode;
}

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
static TitleBindingSprite g_title_binding_button_sprites[12] = {
    { 0x5e340000, { 0x00180020 }, 29, { 0, 0 } },
    { 0x5e350020, { 0x00180020 }, 29, { 0, 0 } },
    { 0x5e360040, { 0x00180020 }, 29, { 0, 0 } },
    { 0x5e370060, { 0x00180020 }, 29, { 0, 0 } },
    { 0x5e740080, { 0x00180020 }, 29, { 0, 0 } },
    { 0x5e7500a0, { 0x00180020 }, 29, { 0, 0 } },
    { 0x5e7600c0, { 0x00180020 }, 29, { 0, 0 } },
    { 0x5e7700e0, { 0x00180020 }, 29, { 0, 0 } },
    { 0x5eb41800, { 0x00180020 }, 29, { 0, 0 } },
    { 0x5eb51820, { 0x00180020 }, 29, { 0, 0 } },
    { 0x5eb61840, { 0x00180020 }, 29, { 0, 0 } },
    { 0x5eb71860, { 0x00180020 }, 29, { 0, 0 } },
};
static struct TitleBindingIcon title_binding_icons[10] = {
    { 0x5ef41880, 0x20, 0x18, 29, { 0, 0 } },
    { 0x5ef518a0, 0x20, 0x18, 29, { 0, 0 } },
    { 0x5ef618c0, 0x20, 0x18, 29, { 0, 0 } },
    { 0x5ef718e0, 0x20, 0x18, 29, { 0, 0 } },
    { 0x5f343000, 0x20, 0x18, 29, { 0, 0 } },
    { 0x5f353020, 0x20, 0x18, 29, { 0, 0 } },
    { 0x5f363040, 0x20, 0x18, 29, { 0, 0 } },
    { 0x5f373060, 0x20, 0x18, 29, { 0, 0 } },
    { 0x5f743080, 0x20, 0x18, 29, { 0, 0 } },
    { 0x5f7530a0, 0x20, 0x18, 29, { 0, 0 } },
};
static TitleBindingSprite g_title_binding_extended_code_sprites[8] = {
    { 0x5f7630c0, { 0x00180020 }, 29, { 0, 0 } },
    { 0x5f7730e0, { 0x00180020 }, 29, { 0, 0 } },
    { 0x5fb44800, { 0x00180020 }, 29, { 0, 0 } },
    { 0x5fb54820, { 0x00180020 }, 29, { 0, 0 } },
    { 0x5fb64840, { 0x00180020 }, 29, { 0, 0 } },
    { 0x5fb74860, { 0x00180020 }, 29, { 0, 0 } },
    { 0x5ff44880, { 0x00180020 }, 29, { 0, 0 } },
    { 0x5ff548a0, { 0x00180020 }, 29, { 0, 0 } },
};
static TitleBindingSprite g_title_binding_default_row_zero_sprite = { 0x5ff648c0, { 0x00180020 }, 29, { 0, 0 } };
static TitleBindingSprite g_title_binding_kind1_code0_sprite = { 0x5ff748e0, { 0x00180020 }, 29, { 0, 0 } };
static TitleBindingSprite g_title_binding_kind1_code1_sprite = { 0x60346000, { 0x00180020 }, 29, { 0, 0 } };
static TitleBindingSprite g_title_binding_kind2_code0_sprite = { 0x60356020, { 0x00180020 }, 29, { 0, 0 } };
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

struct TitleBindingIcon *title_lookup_binding_icon(int id)
{
    int valid;
    id = title_decode_binding_key(id);
    valid = (id == 9 || id == 10) | (id == 4);
    if (valid)
        return &title_binding_icons[g_title_binding_kind2_icon_indices[id]];
    return 0;
}

void title_mark_selection_inactive(struct TitleSelection *selection)
{
    selection->kind = TITLE_SELECTION_KIND_NONE;
}

void title_build_selection_from_input(struct TitleSelection *out, struct TitleInput *input, int settingsIndex)
{
    int kind = TITLE_SELECTION_KIND_NONE;
    int slot = 0;
    int state;
    unsigned char *base = (unsigned char *)&g_game_state;
    
    unsigned char *settingsBase = base + (settingsIndex * 82 + 10);
    switch (state = input->state) {
    case TITLE_BINDING_STATE_ASSIGN: kind = TITLE_SELECTION_KIND_PRIMARY; break;
    case TITLE_BINDING_STATE_SELECT: kind = TITLE_SELECTION_KIND_TERTIARY; slot = 2; break;
    case TITLE_BINDING_STATE_RESET: case TITLE_BINDING_STATE_COMPLETE: kind = TITLE_SELECTION_KIND_SECONDARY; slot = 1; break;
    }
    out->kind = kind;
    if (kind != TITLE_SELECTION_KIND_NONE) {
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
    case TITLE_SELECTION_KIND_PRIMARY: kind = 0; break;
    case TITLE_SELECTION_KIND_TERTIARY: kind = 2; slot = kind; break;
    case TITLE_SELECTION_KIND_SECONDARY: kind = 1; slot = kind; break;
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
    case TITLE_SELECTION_KIND_PRIMARY:
        if ((unsigned char)sel->info.data[2] == key) return 2;
        if ((unsigned char)sel->info.data[3] == key) return 3;
        break;
    case TITLE_SELECTION_KIND_TERTIARY:
        if ((unsigned char)sel->info.data[2] == key) return 2;
        if ((unsigned char)sel->info.data[3] == key) return 3;
        key = title_encode_binding_key(key);
        if ((unsigned char)sel->info.data[2] == key) return 2;
        if ((unsigned char)sel->info.data[3] == key) return 3;
        break;
    case TITLE_SELECTION_KIND_SECONDARY: {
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

/* If the requested key is already bound, give its previous slot the displaced key. Slots 2 and 3 may use encoded keys or a saved pair depending on the binding kind. */
static void title_assign_button_binding(struct TitleSelection *sel, int slot, int key)
{
    int other = title_find_bound_key_slot(sel, key);

    switch (sel->kind) {
    case TITLE_SELECTION_KIND_PRIMARY:
        if (other >= 0) {
            char *data = sel->info.data;
            data[other] = data[slot];
        }
        sel->info.data[slot] = key;
        break;
    case TITLE_SELECTION_KIND_TERTIARY:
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
    case TITLE_SELECTION_KIND_SECONDARY:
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

static int title_update_binding_mode(TitleBindingMode *menu, unsigned int *input)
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
    case TITLE_BINDING_MODE_NORMAL:
        if (keys & ~3) {
            play_menu_sfx(0);
            result = 0;
        }
        break;
    case TITLE_BINDING_MODE_RESET:
        if (keys & ~15) {
            play_menu_sfx(0);
            return 0;
        }
        i = menu->index;
        if ((keys & 4) && --i < 0)
            i = TITLE_BINDING_SLOT_SECONDARY;
        if ((keys & 8) && ++i >= 2)
            i = TITLE_BINDING_SLOT_PRIMARY;
        if (i != menu->index) {
            result = 0;
            play_menu_sfx(5);
            menu->index = i;
            if (i == TITLE_BINDING_SLOT_PRIMARY) {
                menu->code = 128;
                menu->value = 128;
            } else {
                menu->code = 2;
                menu->value = 3;
            }
        }
        break;
    case TITLE_BINDING_MODE_ASSIGN:
        if (keys & ~15) {
            play_menu_sfx(0);
            return 0;
        }
        i = menu->index;
        if ((keys & 4) && --i < 0)
            i = TITLE_BINDING_SLOT_TERTIARY;
        if ((keys & 8) && ++i >= 3)
            i = TITLE_BINDING_SLOT_PRIMARY;
        if (i != menu->index) {
            result = 0;
            play_menu_sfx(5);
            menu->index = i;
            switch (i) {
            case TITLE_BINDING_SLOT_PRIMARY:
                menu->code = 130;
                menu->value = 130;
                break;
            case TITLE_BINDING_SLOT_SECONDARY:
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
        if (sel->kind != TITLE_SELECTION_KIND_SECONDARY)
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

static void title_restore_default_bindings(struct TitleSelection *sel)
{
    int kind;

    switch (kind = sel->kind) {
    case TITLE_SELECTION_KIND_PRIMARY:
        sel->info = g_title_default_bindings_kind0;
        break;
    case TITLE_SELECTION_KIND_TERTIARY:
        sel->info = g_title_default_bindings_kind2;
        sel->code.data[0] = 0;
        break;
    case TITLE_SELECTION_KIND_SECONDARY:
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
    case TITLE_BINDING_INPUT_CANCEL:
        if (pressed & 0xa00)
            return 2;
        break;
    case TITLE_BINDING_INPUT_IDLE:
        if (pressed & 0xa00) {
            title_restore_default_bindings(sel);
            play_menu_sfx(1);
            return 1;
        }
        break;
    case TITLE_BINDING_INPUT_ACCEPT:
        if (!title_update_binding_mode((void *)sel, (unsigned int *)buttons))
            result = 1;
        break;
    default:
        if (sel->kind == TITLE_SELECTION_KIND_SECONDARY && (slot < 4 ? slot >= 2 : 0)) {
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

/* Renders one controller button-binding row with decoded key icons, centered
 * action label, cursor highlight tint, and left/right option arrows.
 * Unselected rows dim to 48/128; negative cursor keeps full brightness. */
static void title_draw_binding_row(struct TitleSelection *sel, unsigned long *ot, int x, int y, int alpha, int row, int cursor, int arrow)
{
    TitleText text, *style;
    int button;
    TitleBindingSprite *s;
    TitleSpritePrim *p;
    int level, id, align, kind, mode;

    initKeyText(&text, 30);
    style = &text;
    style->draw = ot;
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
    if (mode == TITLE_BINDING_ROW_MODE_DISABLED) return;
    switch (row) {
    case TITLE_BINDING_ROW_ELEVENTH:
        if (cursor >= 0) {
            applyFontStyle(style, &g_title_font_3);
            style->color = menu_interpolate_color(&g_title_binding_fade_color, &g_title_binding_action_color, alpha, 128);
            drawSpacedTextCentered(style, g_title_binding_exit_label, x, y, align);
        }
        break;
    case TITLE_BINDING_ROW_TENTH:
        if (cursor >= 0) {
            applyFontStyle(style, &g_title_font_3);
            style->color = menu_interpolate_color(&g_title_binding_fade_color, &g_title_binding_action_color, alpha, 128);
            drawSpacedTextCentered(style, g_title_binding_defaults_label, x, y + 6, align);
        }
        break;
    case TITLE_BINDING_ROW_FIRST:
        switch (mode) {
        case TITLE_BINDING_ROW_MODE_LABEL:
            p = ot_alloc_sprite(ot, alpha | (alpha << 8) | (alpha << 16));
            p->xy = x - ((short)s->extent.parts.w >> 1) + ((y - ((short)s->extent.parts.h >> 1)) << 16);
            p->uv_clut = s->uv;
            p->wh = s->extent.size;
            gpu_alloc_draw_mode(ot, s->page | 32);
            break;
        case TITLE_BINDING_ROW_MODE_ACTIVE:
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
        case TITLE_BINDING_ROW_MODE_VALUE:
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
        case TITLE_BINDING_ROW_SECOND: id = (unsigned char)sel->info.data[2]; break;
        case TITLE_BINDING_ROW_THIRD: id = (unsigned char)sel->info.data[3]; break;
        case TITLE_BINDING_ROW_FOURTH: id = (unsigned char)sel->info.data[5]; break;
        case TITLE_BINDING_ROW_FIFTH: id = (unsigned char)sel->info.data[4]; break;
        case TITLE_BINDING_ROW_SIXTH: id = (unsigned char)sel->info.data[6]; break;
        case TITLE_BINDING_ROW_SEVENTH: id = (unsigned char)sel->info.data[7]; break;
        case TITLE_BINDING_ROW_EIGHTH: id = (unsigned char)sel->info.data[9]; break;
        case TITLE_BINDING_ROW_NINTH: id = (unsigned char)sel->info.data[8]; break;
        }
        switch (kind = sel->kind) {
        case TITLE_SELECTION_KIND_PRIMARY:
            s = &g_title_binding_button_sprites[g_title_binding_button_sprite_indices[id]];
            break;
        case TITLE_SELECTION_KIND_SECONDARY:
            if (id >= 128) s = &g_title_binding_extended_code_sprites[title_binding_code_to_index(id)];
            else s = &g_title_binding_button_sprites[g_title_binding_button_sprite_indices[id]];
            if ((cursor == TITLE_BINDING_ROW_SECOND || cursor == TITLE_BINDING_ROW_THIRD) & (row == TITLE_BINDING_ROW_SECOND)) {
                menu_draw_fading_horizontal_arrow(&button, ot, x + 16, y + 13, 6, 10, arrow);
                menu_draw_fading_horizontal_arrow(&button, ot, x - 16, y + 13, -6, 10, arrow);
                gpu_alloc_draw_mode(ot, 32);
            }
            break;
        case TITLE_SELECTION_KIND_TERTIARY:
            {
                short *map = g_title_binding_kind2_icon_indices;
                s = (TitleBindingSprite *)&title_binding_icons[map[title_decode_binding_key(id)]];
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
    TitleText text, *style, *footer, *row;
    int i, rowY = y, x = x0;

    initKeyText(&text, 30);
    style = &text;
    style->draw = ot;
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
        applyFontStyle(&text, &g_title_font_3);
        footer = &text;
        footer->color = 0xb3060;
        drawSpacedTextCentered(footer, g_title_binding_header_text, x, y - 24, 1);
    }
}

