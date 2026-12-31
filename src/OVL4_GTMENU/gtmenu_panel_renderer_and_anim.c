/*
 * GT Mode dynamic panel widgets, dealership/event icon overlays, cursor
 * eligibility tinting, and menu transition animations.
 */
#include "gtmenu_hooks_internal.h"
#include "gtmenu/gtmenu_garage_parts_and_shop.h"
#include "gtmenu/gtmenu_panel_renderer_and_anim.h"

struct GTMenuRecordSlot {
    int count;
    int car_id;
    int value;
};

struct GTMenuSaveRecordTable {
    unsigned int header_words[3746];
    struct GTMenuRecordSlot best_lap;
    unsigned int mid_words[79];
    struct GTMenuRecordSlot max_speed;
};

struct GTMenuArcadeStats {
    unsigned int course_flags[16];
    int total_days;
};

struct GTMenuDealerCarName {
    unsigned int header;
    unsigned int car_id;
};

struct GTMenuPanelEntryId {
    short x, y, right, bottom;
    unsigned short id;
    unsigned short flags_hi;
};

enum {
    GT_MENU_PANEL_ITEM_KIND_LICENSE_GATE = 0,
    GT_MENU_PANEL_ITEM_KIND_EVENT_1 = 1,
    GT_MENU_PANEL_ITEM_KIND_EVENT_2 = 2,
    GT_MENU_PANEL_ITEM_KIND_EVENT_3 = 3,
    GT_MENU_PANEL_ITEM_KIND_EVENT_4 = 4,
    GT_MENU_PANEL_ITEM_KIND_EVENT_5 = 5,
    GT_MENU_PANEL_ITEM_KIND_EVENT_6 = 6,
    GT_MENU_PANEL_ITEM_KIND_SHOP_ENTRY = 7,
    GT_MENU_PANEL_ITEM_KIND_EVENT_8 = 8,
    GT_MENU_PANEL_ITEM_KIND_EVENT_9 = 9,
    GT_MENU_PANEL_ITEM_KIND_CAR_ENTRY = 10,
    GT_MENU_PANEL_ITEM_KIND_EVENT_11 = 11,
    GT_MENU_PANEL_ITEM_KIND_EVENT_12 = 12,
    GT_MENU_PANEL_ITEM_KIND_EVENT_13 = 13,
    GT_MENU_PANEL_ITEM_KIND_PART_ENTRY = 14,
    GT_MENU_PANEL_ITEM_KIND_GARAGE_ENTRY = 15,
    GT_MENU_PANEL_ITEM_KIND_EVENT_16 = 16,
    GT_MENU_PANEL_ITEM_KIND_EVENT_ENTRY = 17,
    GT_MENU_PANEL_ITEM_KIND_EVENT_18 = 18,
    GT_MENU_PANEL_ITEM_KIND_EVENT_19 = 19,
    GT_MENU_PANEL_ITEM_KIND_EVENT_20 = 20,
    GT_MENU_PANEL_ITEM_KIND_EVENT_21 = 21,
    GT_MENU_PANEL_ITEM_KIND_EVENT_22 = 22,
    GT_MENU_PANEL_ITEM_KIND_EVENT_23 = 23,
    GT_MENU_PANEL_ITEM_KIND_EVENT_24 = 24,
    GT_MENU_PANEL_ITEM_KIND_EVENT_25 = 25,
    GT_MENU_PANEL_ITEM_KIND_EVENT_26 = 26,
    GT_MENU_PANEL_ITEM_KIND_EVENT_27 = 27,
    GT_MENU_PANEL_ITEM_KIND_EVENT_28 = 28,
    GT_MENU_PANEL_ITEM_KIND_EVENT_29 = 29,
    GT_MENU_PANEL_ITEM_KIND_EVENT_30 = 30,
    GT_MENU_PANEL_ITEM_KIND_EVENT_31 = 31,
    GT_MENU_PANEL_ITEM_KIND_EVENT_32 = 32,
    GT_MENU_PANEL_ITEM_KIND_EVENT_33 = 33,
    GT_MENU_PANEL_ITEM_KIND_EVENT_34 = 34,
    GT_MENU_PANEL_ITEM_KIND_EVENT_35 = 35,
    GT_MENU_PANEL_ITEM_KIND_EVENT_36 = 36,
    GT_MENU_PANEL_ITEM_KIND_EVENT_37 = 37,
    GT_MENU_PANEL_ITEM_KIND_EVENT_38 = 38,
    GT_MENU_PANEL_ITEM_KIND_EVENT_39 = 39,
    GT_MENU_PANEL_ITEM_KIND_EVENT_40 = 40,
    GT_MENU_PANEL_ITEM_KIND_EVENT_41 = 41,
    GT_MENU_PANEL_ITEM_KIND_EVENT_42 = 42,
    GT_MENU_PANEL_ITEM_KIND_EVENT_43 = 43,
    GT_MENU_PANEL_ITEM_KIND_EVENT_44 = 44,
    GT_MENU_PANEL_ITEM_KIND_EVENT_45 = 45,
    GT_MENU_PANEL_ITEM_KIND_EVENT_46 = 46,
    GT_MENU_PANEL_ITEM_KIND_EVENT_47 = 47,
    GT_MENU_PANEL_ITEM_KIND_EVENT_48 = 48,
    GT_MENU_PANEL_ITEM_KIND_EVENT_49 = 49,
    GT_MENU_PANEL_ITEM_KIND_EVENT_50 = 50,
    GT_MENU_PANEL_ITEM_KIND_EVENT_51 = 51,
    GT_MENU_PANEL_ITEM_KIND_EVENT_52 = 52,
    GT_MENU_PANEL_ITEM_KIND_EVENT_53 = 53,
    GT_MENU_PANEL_ITEM_KIND_EVENT_54 = 54,
    GT_MENU_PANEL_ITEM_KIND_EVENT_55 = 55,
    GT_MENU_PANEL_ITEM_KIND_EVENT_56 = 56,
    GT_MENU_PANEL_ITEM_KIND_EVENT_57 = 57,
    GT_MENU_PANEL_ITEM_KIND_EVENT_58 = 58,
    GT_MENU_PANEL_ITEM_KIND_EVENT_59 = 59,
    GT_MENU_PANEL_ITEM_KIND_EVENT_60 = 60,
    GT_MENU_PANEL_ITEM_KIND_EVENT_61 = 61,
    GT_MENU_PANEL_ITEM_KIND_EVENT_62 = 62,
    GT_MENU_PANEL_ITEM_KIND_EVENT_63 = 63,
    GT_MENU_PANEL_ITEM_KIND_EVENT_64 = 64,
    GT_MENU_PANEL_ITEM_KIND_EVENT_65 = 65,
    GT_MENU_PANEL_ITEM_KIND_EVENT_66 = 66,
    GT_MENU_PANEL_ITEM_KIND_EVENT_67 = 67,
    GT_MENU_PANEL_ITEM_KIND_EVENT_68 = 68,
    GT_MENU_PANEL_ITEM_KIND_EVENT_69 = 69,
    GT_MENU_PANEL_ITEM_KIND_EVENT_70 = 70,
    GT_MENU_PANEL_ITEM_KIND_EVENT_80 = 80,
    GT_MENU_PANEL_ITEM_KIND_EVENT_149 = 149,
    GT_MENU_PANEL_ITEM_KIND_EVENT_150 = 150,
    GT_MENU_PANEL_ITEM_KIND_SETTING16_UPGRADE_GATE = 157,
    GT_MENU_PANEL_ITEM_KIND_EVENT_170 = 170,
    GT_MENU_PANEL_ITEM_KIND_EVENT_171 = 171,
    GT_MENU_PANEL_ITEM_KIND_EVENT_187 = 187
};

unsigned int GTMenuCheckPanelCursorEligibility(struct GTMenuPanelCursorItem *state)
{
    unsigned int result = 1;
    unsigned int flags = state->flags;

    if ((flags & 0xffff) == 0 && ((flags >> 18) & 1)) {
        result = 0;
        switch (state->group) {
        case 0:
            result = GTMenuIsLicenseGroupComplete(1);
            break;
        case 1:
            result = GTMenuIsLicenseGroupComplete(0);
            break;
        }
    }
    return result;
}

/* Evaluates event, license, and shop visibility bitflags against garage state,
 * installed upgrades, and completed license groups to gate GT Mode menu items. */
unsigned int GTMenu_IsPanelItemEligible(unsigned int item_addr)
{
    struct GTMenuPanelCursorItem *state = (struct GTMenuPanelCursorItem *)item_addr;
    unsigned int flags = state->flags;
    unsigned int result = 0;

    if ((flags >> 27) & 1) {
        if (!((flags >> 19) & 1)) {
            if (((flags >> 23) & 1) || ((flags >> 22) & 1)) {
            blocked:
                return 0;
            }
            if ((flags >> 21) & 1)
                goto blocked;
            return ((flags >> 20) & 1) ^ 1;
        }
    } else {
        switch (flags & 0xffff) {
        case GT_MENU_PANEL_ITEM_KIND_SHOP_ENTRY:
        case GT_MENU_PANEL_ITEM_KIND_CAR_ENTRY:
        case GT_MENU_PANEL_ITEM_KIND_PART_ENTRY:
        case GT_MENU_PANEL_ITEM_KIND_GARAGE_ENTRY:
        case GT_MENU_PANEL_ITEM_KIND_EVENT_ENTRY:
            break;
        case GT_MENU_PANEL_ITEM_KIND_SETTING16_UPGRADE_GATE:
            if ((int)GTMenuCountSetting16Upgrades() >= 2)
                return 1;
            break;
        case GT_MENU_PANEL_ITEM_KIND_LICENSE_GATE:
            if ((state->flags >> 18) & 1) {
                switch (state->group) {
                case 0:
                    result = GTMenuIsLicenseGroupComplete(1);
                    break;
                case 1:
                    result = GTMenuIsLicenseGroupComplete(0);
                    break;
                }
            } else {
                return 1;
            }
            break;
        case GT_MENU_PANEL_ITEM_KIND_EVENT_1:
        case GT_MENU_PANEL_ITEM_KIND_EVENT_2:
        case GT_MENU_PANEL_ITEM_KIND_EVENT_3:
        case GT_MENU_PANEL_ITEM_KIND_EVENT_4:
        case GT_MENU_PANEL_ITEM_KIND_EVENT_5:
        case GT_MENU_PANEL_ITEM_KIND_EVENT_6:
        case GT_MENU_PANEL_ITEM_KIND_EVENT_8:
        case GT_MENU_PANEL_ITEM_KIND_EVENT_9:
        case GT_MENU_PANEL_ITEM_KIND_EVENT_11:
        case GT_MENU_PANEL_ITEM_KIND_EVENT_12:
        case GT_MENU_PANEL_ITEM_KIND_EVENT_13:
        case GT_MENU_PANEL_ITEM_KIND_EVENT_16:
        case GT_MENU_PANEL_ITEM_KIND_EVENT_18:
        case GT_MENU_PANEL_ITEM_KIND_EVENT_19:
        case GT_MENU_PANEL_ITEM_KIND_EVENT_20:
        case GT_MENU_PANEL_ITEM_KIND_EVENT_21:
        case GT_MENU_PANEL_ITEM_KIND_EVENT_22:
        case GT_MENU_PANEL_ITEM_KIND_EVENT_23:
        case GT_MENU_PANEL_ITEM_KIND_EVENT_24:
        case GT_MENU_PANEL_ITEM_KIND_EVENT_25:
        case GT_MENU_PANEL_ITEM_KIND_EVENT_26:
        case GT_MENU_PANEL_ITEM_KIND_EVENT_27:
        case GT_MENU_PANEL_ITEM_KIND_EVENT_28:
        case GT_MENU_PANEL_ITEM_KIND_EVENT_29:
        case GT_MENU_PANEL_ITEM_KIND_EVENT_30:
        case GT_MENU_PANEL_ITEM_KIND_EVENT_31:
        case GT_MENU_PANEL_ITEM_KIND_EVENT_32:
        case GT_MENU_PANEL_ITEM_KIND_EVENT_33:
        case GT_MENU_PANEL_ITEM_KIND_EVENT_34:
        case GT_MENU_PANEL_ITEM_KIND_EVENT_35:
        case GT_MENU_PANEL_ITEM_KIND_EVENT_36:
        case GT_MENU_PANEL_ITEM_KIND_EVENT_37:
        case GT_MENU_PANEL_ITEM_KIND_EVENT_38:
        case GT_MENU_PANEL_ITEM_KIND_EVENT_39:
        case GT_MENU_PANEL_ITEM_KIND_EVENT_40:
        case GT_MENU_PANEL_ITEM_KIND_EVENT_41:
        case GT_MENU_PANEL_ITEM_KIND_EVENT_42:
        case GT_MENU_PANEL_ITEM_KIND_EVENT_43:
        case GT_MENU_PANEL_ITEM_KIND_EVENT_44:
        case GT_MENU_PANEL_ITEM_KIND_EVENT_45:
        case GT_MENU_PANEL_ITEM_KIND_EVENT_46:
        case GT_MENU_PANEL_ITEM_KIND_EVENT_47:
        case GT_MENU_PANEL_ITEM_KIND_EVENT_48:
        case GT_MENU_PANEL_ITEM_KIND_EVENT_49:
        case GT_MENU_PANEL_ITEM_KIND_EVENT_50:
        case GT_MENU_PANEL_ITEM_KIND_EVENT_51:
        case GT_MENU_PANEL_ITEM_KIND_EVENT_52:
        case GT_MENU_PANEL_ITEM_KIND_EVENT_53:
        case GT_MENU_PANEL_ITEM_KIND_EVENT_54:
        case GT_MENU_PANEL_ITEM_KIND_EVENT_55:
        case GT_MENU_PANEL_ITEM_KIND_EVENT_56:
        case GT_MENU_PANEL_ITEM_KIND_EVENT_57:
        case GT_MENU_PANEL_ITEM_KIND_EVENT_58:
        case GT_MENU_PANEL_ITEM_KIND_EVENT_59:
        case GT_MENU_PANEL_ITEM_KIND_EVENT_60:
        case GT_MENU_PANEL_ITEM_KIND_EVENT_61:
        case GT_MENU_PANEL_ITEM_KIND_EVENT_62:
        case GT_MENU_PANEL_ITEM_KIND_EVENT_63:
        case GT_MENU_PANEL_ITEM_KIND_EVENT_64:
        case GT_MENU_PANEL_ITEM_KIND_EVENT_65:
        case GT_MENU_PANEL_ITEM_KIND_EVENT_66:
        case GT_MENU_PANEL_ITEM_KIND_EVENT_67:
        case GT_MENU_PANEL_ITEM_KIND_EVENT_68:
        case GT_MENU_PANEL_ITEM_KIND_EVENT_69:
        case GT_MENU_PANEL_ITEM_KIND_EVENT_70:
        case GT_MENU_PANEL_ITEM_KIND_EVENT_80:
        case GT_MENU_PANEL_ITEM_KIND_EVENT_149:
        case GT_MENU_PANEL_ITEM_KIND_EVENT_150:
        case GT_MENU_PANEL_ITEM_KIND_EVENT_170:
        case GT_MENU_PANEL_ITEM_KIND_EVENT_171:
        case GT_MENU_PANEL_ITEM_KIND_EVENT_187:
            result = 1;
            break;
        }
    }
    return result;
}

static void GTMenuDrawAlignedCarName(unsigned long *draw, int index, int x, int y, int style,
                   int right, int prefix, int suffix, unsigned int color)
{
    int tx = x, ty = y;
    int name = GTMenu_GetPrimaryCarText(index);
    int extra = GTMenu_GetSecondaryCarText(index);

    if (right) {
        if (suffix) {
            int width = gtmenu_draw_wtext_right(draw, (const unsigned short *)extra, tx, ty, color, style);
            width += 8;
            tx -= width;
        }
        tx -= gtmenu_draw_wtext_right(draw, (const unsigned short *)name, tx, ty, color, style);
        if (prefix)
            gtmenu_draw_wtext_right(draw, (const unsigned short *)GTMenu_GetCarFlagText(1), tx, ty, color, style);
    } else {
        if (prefix)
            tx += gtmenu_draw_wtext_left(draw, GTMenu_GetCarFlagText(1), tx, ty, color, style);
        tx += gtmenu_draw_wtext_left(draw, name, tx, ty, color, style) + 8;
        if (suffix)
            gtmenu_draw_wtext_left(draw, extra, tx, ty, color, style);
    }
}

static char *g_gtmenu_car_spec_panel_labels[5] = {
    (char *)&g_gtmenu_car_spec_label_0, (char *)&g_gtmenu_car_spec_label_1, (char *)&g_gtmenu_car_spec_label_2, (char *)&g_gtmenu_car_spec_label_3,
    (char *)&g_gtmenu_car_spec_label_4,
};
/* Populates dynamic GT Mode panel widgets per frame: credits, power/weight
 * limits, license trophies, completion percentage, and dealer/event text rows. */
void GTMenuDrawDynamicPanelContent(char *scene, char *ot, int phase, unsigned long *back, ViewOtLayer *layer)
{
    struct GTMenuDynamicPanelItem *p;
    unsigned short wide[256];
    char text[256];
    short rect[4];
    unsigned a, b, d, e;
    int i = 0;
    unsigned char *stats = g_arcade_course_rank_flags;
    GarageSlot *garage = &g_gtmenu_garage;
    RowGarage *save = (RowGarage *)((char *)g_race_block_base);
    int index, alt, x, y, bottom, right;
    unsigned id, *icon, *sprite;
    signed char *rank;
    do {
        signed char (*ranksB)[164] = g_title_first_unlock_records;
        signed char (*ranksA)[164] = g_title_second_unlock_records;
        signed char (*ranksIC)[164] = g_license_ic_rank_records;
        signed char (*ranksIB)[164] = g_license_ib_rank_records;
        signed char (*ranksIA)[164] = g_license_ia_rank_records;
        signed char (*ranksS)[164] = (signed char (*)[164])&g_license_s_rank_records;
        unsigned char *record = g_gtmenu_action_record;
        int marked;
        int count = g_gtmenu_panel_entry_count;
        if (i >= count) break;
        p = GTMenuGetPanelEntry(i);
        id = p->flags & 65535;
        marked = p->flags >> 27 & 1;
        alt = (p->flags & -2147483648LL) != 0;
        if (marked) {
            int n;
            index = GTMenuFindEventIndexByName(p->name);
            if (id == 207) {
                gtmenu_format_credits(wide, GTMenuGetEventCreditValue(index));
                gtmenu_draw_wtext_right(ot, wide, p->right, p->bottom, 0x6e6e6e, alt);
            }
            if (p->flags >> 19 & 1) {
                n = get_packed_record_nibble(&save->cars[1].rest[4], index);
                if (n) {
                    if (n < 0) goto draw_number;
                    if (n < 4) {
                        icon = g_gtmenu_icons_24x24[4 - n];
                        sprite = (unsigned *)ot_alloc_sprite(ot, 0x808080);
                        x = p->x;
                        right = p->right;
                        y = p->y;
                        bottom = p->bottom;
                        x += right;
                        x >>= 1;
                        y += bottom;
                        y >>= 1;
                        x -= ((short *)icon)[2] >> 1;
                        y -= ((short *)icon)[3] >> 1;
                        y <<= 16;
                        x += y;
                        sprite[0] = x;
                        sprite[1] = icon[0];
                        sprite[2] = icon[1];
                        gpu_alloc_draw_mode(ot, ((unsigned short *)icon)[4]);
                    } else {
draw_number:
                        crt_sprintf_gtos_alias(text, "%d", n);
                        gtmenu_draw_text_left(ot, text, ((p->x + p->right) >> 1) - 4, ((p->y + p->bottom) >> 1) + 4, 0x6e6e6e, alt);
                    }
                }
            }
            if (p->flags >> 23 & 1) {
                int n = get_packed_record_nibble(&save->cars[1].rest[4], index);
                if (n) {
                    if (n == 1) {
                        icon = g_gtmenu_icon_16x20;
                        sprite = (unsigned *)ot_alloc_sprite(ot, 0x808080);
                        x = p->x;
                        right = p->right;
                        y = p->y;
                        bottom = p->bottom;
                        x += right;
                        x >>= 1;
                        y += bottom;
                        y >>= 1;
                        {
                            int dx = (((short *)icon)[2] >> 1) + 2;
                            int dy = (((short *)icon)[3] >> 1) - 6;
                            x -= dx;
                            y -= dy;
                        }
                        y <<= 16;
                        x += y;
                        sprite[0] = x;
                        sprite[1] = icon[0];
                        sprite[2] = icon[1];
                        gpu_alloc_draw_mode(ot, ((unsigned short *)icon)[4]);
                    } else {
                        crt_sprintf_gtos_alias(text, "%d", n);
                        gtmenu_draw_text_left(ot, text, p->x, p->bottom, 0x6e6e6e, alt);
                    }
                }
            }
            if (p->flags >> 22 & 1) {
                int n = p->slot - 1;
                if (n >= 0) {
                    gtmenu_format_credits(wide, GTMenuGetEventPrizeCredits(index, n));
                    gtmenu_draw_wtext_right(ot, wide, p->right, p->bottom, 0x6e6e6e, alt);
                }
            }
            if (p->flags >> 21 & 1) {
                int n = GTMenuGetEventPowerLimitByIndex(index);
                strcpy(text, g_gtmenu_event_power_limit_format + GT2_EVENT_POWER_FORMAT_OFFSET);
                if (n > 0) crt_sprintf_gtos_alias(text, g_gtmenu_event_power_limit_format, GT2_PS_TO_DISPLAY_POWER(n));
                gtmenu_draw_text_left(ot, text, p->x, p->bottom, 0x6e6e6e, alt);
            }
            if (p->flags >> 20 & 1) {
                int n = GTMenuGetEventLicenseIndex(index) + 1;
                if (n >= 0) {
                    icon = g_gtmenu_icons_40x26[n];
                    sprite = (unsigned *)ot_alloc_sprite(ot, 0x808080);
                    x = p->x;
                    right = p->right;
                    y = p->y;
                    bottom = p->bottom;
                    x += right;
                    x >>= 1;
                    y += bottom;
                    y >>= 1;
                    x -= ((short *)icon)[2] >> 1;
                    y -= ((short *)icon)[3] >> 1;
                    y <<= 16;
                    x += y;
                    sprite[0] = x;
                    sprite[1] = icon[0];
                    sprite[2] = icon[1];
                    gpu_alloc_draw_mode(ot, ((unsigned short *)icon)[4]);
                }
            }
        }
        switch (id) {
        case 0: {
            int n;
            if (p->flags >> 18 & 1) {
                n = 0;
                switch (p->type) {
                case 0: n = GTMenuIsLicenseGroupComplete(1); break;
                case 1: n = GTMenuIsLicenseGroupComplete(0); break;
                }
                if (n) {
                    icon = g_gtmenu_icon_40x24;
                    sprite = (unsigned *)ot_alloc_sprite(ot, 0x808080);
                    x = p->x;
                    right = p->right;
                    y = p->y;
                    bottom = p->bottom;
                    x += right;
                    x >>= 1;
                    y += bottom;
                    y >>= 1;
                    x -= ((short *)icon)[2] >> 1;
                    y -= ((short *)icon)[3] >> 1;
                    y <<= 16;
                    x += y;
                    sprite[0] = x;
                    sprite[1] = icon[0];
                    sprite[2] = icon[1];
                    gpu_alloc_draw_mode(ot, ((unsigned short *)icon)[4]);
                }
            }
            break;
        }
        case 188: {
            int n;
            n = GTMenuGetCompletionPercentHundredths();
            crt_sprintf_gtos_alias(text, "%d.%02d", n/100, n%100);
            gtmenu_draw_text_right(ot, text, p->right, p->bottom, 0x6e6e6e, alt);
            break;
        }
        case 189:
            GTMenuGetSavedSplitCredits(&a, &b);
            gtmenu_format_split_credits(wide, a, b);
            gtmenu_draw_wtext_right(ot, wide, p->right, p->bottom, 0x6e6e6e, alt);
            break;
        case 190: {
            int n;
            n = GTMenuGetRaceCount();
            crt_sprintf_gtos_alias(text, "%d", n);
            gtmenu_draw_text_right(ot, text, p->right, p->bottom, 0x6e6e6e, alt);
            break;
        }
        case 191: {
            int n;
            n = GTMenuGetWinCount();
            crt_sprintf_gtos_alias(text, "%d", n);
            gtmenu_draw_text_right(ot, text, p->right, p->bottom, 0x6e6e6e, alt);
            break;
        }
        case 192: {
            int n;
            n = GTMenuGetWinPercentageHundredths();
            crt_sprintf_gtos_alias(text, "%d.%02d", n/100, n%100);
            gtmenu_draw_text_right(ot, text, p->right, p->bottom, 0x6e6e6e, alt);
            break;
        }
        case 193: {
            int n;
            n = GTMenuGetRaceStatRatioHundredths();
            crt_sprintf_gtos_alias(text, "%d.%02d", n/100, n%100);
            gtmenu_draw_text_right(ot, text, p->right, p->bottom, 0x6e6e6e, alt);
            break;
        }
        case 194: {
            int n;
            n = GTMenuGetGarageCarCount();
            crt_sprintf_gtos_alias(text, "%d", n);
            gtmenu_draw_text_right(ot, text, p->right, p->bottom, 0x6e6e6e, alt);
            break;
        }
        case 195:
            GTMenuSumGarageCarCredits(&d, &e);
            gtmenu_format_split_credits(wide, d, e);
            gtmenu_draw_wtext_right(ot, wide, p->right, p->bottom, 0x6e6e6e, alt);
            break;
        case 196: {
            int n;
            if (save->cars[93].rest[44] > 0) {
                int key = ((struct GTMenuSaveRecordTable *)save)->max_speed.car_id;
                int showSuffix = 1;
                int x = p->right;
                gtmenu_format_hundredths_wide(wide, ((struct GTMenuSaveRecordTable *)save)->max_speed.value);
                n = gtmenu_draw_wtext_right(ot, wide, x, p->bottom, 0x6e6e6e, alt) + 12;
                GTMenuDrawAlignedCarName(ot, key, x - n, p->bottom, alt, 1, 0, showSuffix, 0x6e6e6e);
            }
            break;
        }
        case 197: {
            int n;
            {
                int x = p->right;
                n = GTMenuFindMostPowerfulGarageCarIndex();
                if (n >= 0) {
                    GarageEntry *car = (GarageEntry *)(n * sizeof(GarageEntry) + (unsigned)garage->entries);
                    int key = car->car_id, w;
                    gtmenu_format_value_wide(wide, GT2_PS_TO_DISPLAY_POWER(car->power & 0x3fff));
                    w = gtmenu_draw_wtext_right(ot, wide, x, p->bottom, 0x6e6e6e, alt) + 12;
                    {
                        int bottom = p->bottom;
                        int showSuffix = 1;
                        int flag = car->power >> 15;
                        GTMenuDrawAlignedCarName(ot, key, x - w, bottom, alt, 1, flag, showSuffix, 0x6e6e6e);
                    }
                }
            }
            break;
        }
        case 198: {
            int n;
            if (save->cars[91].rest[44] > 0) {
                int key = ((struct GTMenuSaveRecordTable *)save)->best_lap.car_id;
                int showSuffix = 1;
                int x = p->right;
                format_lap_record_time(text, ((struct GTMenuSaveRecordTable *)save)->best_lap.value);
                n = gtmenu_draw_text_right(ot, text, x, p->bottom, 0x6e6e6e, alt) + 12;
                GTMenuDrawAlignedCarName(ot, key, x - n, p->bottom, alt, 1, 0, showSuffix, 0x6e6e6e);
            }
            break;
        }
        case 200 ... 203:
            switch ((int)id) {
            case 200: id = 4; break;
            case 201: id = 3; break;
            case 202: id = 2; break;
            case 203: id = 1; break;
            }
            crt_sprintf_gtos_alias(text, "%d", GTMenuCountLicenseTestsByGrade(id));
            gtmenu_draw_text_right(ot, text, p->right, p->bottom, 0x6e6e6e, alt);
            break;
        case 204: {
            int n;
            n = GTMenuGetHighestCompletedLicenseGroup();
            if (n < 6) {
                icon = g_gtmenu_wide_icons_84px[n];
                sprite = (unsigned *)ot_alloc_sprite(ot, 0x808080);
                x = p->x;
                right = p->right;
                y = p->y;
                bottom = p->bottom;
                x += right;
                x >>= 1;
                y += bottom;
                y >>= 1;
                x -= ((short *)icon)[2] >> 1;
                y -= ((short *)icon)[3] >> 1;
                y <<= 16;
                x += y;
                sprite[0] = x;
                sprite[1] = icon[0];
                sprite[2] = icon[1];
                gpu_alloc_draw_mode(ot, ((unsigned short *)icon)[4]);
            }
            break;
        }
        case 157:
            if ((int)GTMenuCountSetting16Upgrades() < 2) {
                int left, top, w, h, w2, h2;
                short *r = menu_alloc_clip(ot, 0);
                left = p->x;
                r[0] = left;
                top = p->y;
                r[1] = top;
                w = p->right-p->x;
                r[2] = w;
                h = p->bottom-p->y;
                r[3] = h;
            }
            break;
        case 9:
            GTMenuSetEntryPanelPosition(&g_title_ctx_ptr, 256, 176);
            GTMenuDrawEntryPanel(&g_title_ctx_ptr, ot);
            break;
        case 80:
            GTMenuSetItemPanelPosition(&g_gtmenu_box_b, 256, 156);
            GTMenuDrawItemPanel(&g_gtmenu_box_b, ot);
            break;
        case 79:
            gtmenu_format_signed_decimal_wide(wide, ((struct GTMenuArcadeStats *)stats)->total_days);
            gtmenu_draw_wtext_right(ot, wide, p->right, p->bottom, 0x6e6e6e, alt);
            break;
        case 77:
            gtmenu_format_credits(wide, garage->credits);
            gtmenu_draw_wtext_right(ot, wide, p->right, p->bottom, 0x6e6e6e, alt);
            break;
        case 208: {
            CarPaletteState *data = (CarPaletteState *)(scene + 40);
            gtmenu_format_credits(wide, data->info.panel_id >> 2);
            gtmenu_draw_wtext_right(ot, wide, p->right, p->bottom, 0x6e6e6e, alt);
            break;
        }
        case 205:
            GTMenuDrawInstalledPartLabels((unsigned long *)ot, 32, 160);
            break;
        case 178: {
            CarPaletteState *data = (CarPaletteState *)(scene + 40);
            crt_sprintf_gtos_alias(text, g_gtmenu_car_dimension_format, data->info.length_mm);
            gtmenu_draw_text_left(ot, text, p->x, p->bottom, 0x6e6e6e, alt);
            break;
        }
        case 179: {
            CarPaletteState *data = (CarPaletteState *)(scene + 40);
            crt_sprintf_gtos_alias(text, g_gtmenu_car_dimension_format, data->info.width_mm);
            gtmenu_draw_text_left(ot, text, p->x, p->bottom, 0x6e6e6e, alt);
            break;
        }
        case 180: {
            CarPaletteState *data = (CarPaletteState *)(scene + 40);
            crt_sprintf_gtos_alias(text, g_gtmenu_car_dimension_format, data->info.height_mm);
            gtmenu_draw_text_left(ot, text, p->x, p->bottom, 0x6e6e6e, alt);
            break;
        }
        case 181: {
            CarPaletteState *data = (CarPaletteState *)(scene + 40);
            crt_sprintf_gtos_alias(text, g_gtmenu_display_weight_format, GT2_KG_TO_DISPLAY_WEIGHT(data->info.weight_kg));
            gtmenu_draw_text_left(ot, text, p->x, p->bottom, 0x6e6e6e, alt);
            break;
        }
        case 182: {
            CarPaletteState *data = (CarPaletteState *)(scene + 40);
            int n;
            int value = data->info.displacement_cc;
            n = value;
            if (value <= 0) crt_sprintf_gtos_alias(text, "----");
            else if ((n & 0xe000) >> 13) crt_sprintf_gtos_alias(text, g_gtmenu_multiplied_displacement_format, n & ~0xe000, (n & 0xe000)>>13);
            else crt_sprintf_gtos_alias(text, g_gtmenu_displacement_format, n);
            gtmenu_draw_text_left(ot, text, p->x, p->bottom, 0x6e6e6e, alt);
            break;
        }
        case 183: {
            CarPaletteState *data = (CarPaletteState *)(scene + 40);
            gtmenu_draw_text_left(ot, g_gtmenu_car_spec_panel_labels[data->info.drivetrain_code], p->x, p->bottom, 0x6e6e6e, alt);
            break;
        }
        case 184: {
            CarPaletteState *data = (CarPaletteState *)(scene + 40);
            int n;
            n = gtmenu_draw_wtext_left(ot, gtmenu_get_preview_engine_text_first(data), p->x, p->bottom, 0x6e6e6e, alt);
            gtmenu_draw_wtext_left(ot, gtmenu_get_preview_engine_text_third(data), p->x+n+12, p->bottom, 0x6e6e6e, alt);
            break;
        }
        case 185: {
            CarPaletteState *data = (CarPaletteState *)(scene + 40);
            {
                int value, rpm, raw, speed;
                raw = data->info.max_power;
                value = raw;
                speed = data->info.power_rpm;
                rpm = speed;
                if (raw <= 0) crt_sprintf_gtos_alias(text, "----");
                else if (speed <= 0) crt_sprintf_gtos_alias(text, g_gtmenu_power_ps_format, GT2_PS_TO_DISPLAY_POWER(value));
                else crt_sprintf_gtos_alias(text, g_gtmenu_power_rpm_format, GT2_PS_TO_DISPLAY_POWER(value), rpm);
                gtmenu_draw_text_left(ot, text, p->x, p->bottom, 0x6e6e6e, alt);
            }
            break;
        }
        case 186: {
            CarPaletteState *data = (CarPaletteState *)(scene + 40);
            int value = data->info.max_torque;
            int n = value;
            if (value <= 0) {
                crt_sprintf_gtos_alias(text, "----");
                gtmenu_draw_text_left(ot, text, p->x, p->bottom, 0x6e6e6e, alt);
            } else {
                int width;
                n = GT2_KGFM_TO_DISPLAY_TORQUE(n);
                crt_sprintf_gtos_alias(text, g_gtmenu_torque_format, n/10, n%10);
                width = gtmenu_draw_text_left(ot, text, p->x, p->bottom, 0x6e6e6e, alt);
                gtmenu_draw_wtext_left(ot, gtmenu_get_preview_torque_rpm_text(data), p->x+width, p->bottom, 0x6e6e6e, alt);
            }
            break;
        }
        case 154: {
            CarPaletteState *data = (CarPaletteState *)(scene + 40);
            int n;
            int value = data->info.car_type;
            n = value;
            if (value <= 0) crt_sprintf_gtos_alias(text, "----");
            else crt_sprintf_gtos_alias(text, "'%d", n);
            gtmenu_draw_text_left(ot, text, p->x, p->bottom, 0x6e6e6e, alt);
            break;
        }
        case 151: {
            CarPaletteState *data = (CarPaletteState *)(scene + 40);
            icon = g_gtmenu_icons_40x72[data->info.drivetrain_code];
            sprite = (unsigned *)ot_alloc_sprite(ot, 0x808080);
            x = p->x;
            right = p->right;
            y = p->y;
            bottom = p->bottom;
            x += right;
            x >>= 1;
            y += bottom;
            y >>= 1;
            x -= ((short *)icon)[2] >> 1;
            y -= ((short *)icon)[3] >> 1;
            y <<= 16;
            x += y;
            sprite[0] = x;
            sprite[1] = icon[0];
            sprite[2] = icon[1];
            gpu_alloc_draw_mode(ot, ((unsigned short *)icon)[4]);
            break;
        }
        case 76: {
            CarPaletteState *data = (CarPaletteState *)(scene + 40);
            crt_sprintf_gtos_alias(text, g_gtmenu_display_weight_format, GT2_KG_TO_DISPLAY_WEIGHT(data->info.weight_kg));
            gtmenu_draw_text_left(ot, text, p->x, p->bottom, 0x6e6e6e, alt);
            break;
        }
        case 74: {
            CarPaletteState *data = (CarPaletteState *)(scene + 40);
            crt_sprintf_gtos_alias(text, g_gtmenu_display_power_format, GT2_PS_TO_DISPLAY_POWER(data->info.max_power));
            gtmenu_draw_text_left(ot, text, p->x, p->bottom, 0x6e6e6e, alt);
            break;
        }
        case 71: {
            int n;
            int x = p->x;
            n = garage->selected;
            if (n >= 0) {
                GarageEntry *car = (GarageEntry *)(n * sizeof(GarageEntry) + (unsigned)garage->entries);
                int key = car->car_id;
                int bottom = p->bottom;
                int flag = car->power >> 15;
                GTMenuDrawAlignedCarName(ot, key, x, bottom, alt, 0, flag, 0, 0x6e6e6e);
            }
            break;
        }
        case 73: {
            int n;
            int value = ((GtMenuRecord *)record)->preview_power;
            n = value;
            if (value < 0) gtmenu_draw_text_left(ot, "----", p->x, p->bottom, 0x145a78, alt);
            else {
                gtmenu_format_value_wide(wide, GT2_PS_TO_DISPLAY_POWER(n));
                gtmenu_draw_wtext_right(ot, wide, p->right, p->bottom, 0x145a78, alt);
            }
            break;
        }
        case 72:
            gtmenu_format_value_wide(wide, GT2_PS_TO_DISPLAY_POWER(((GtMenuRecord *)record)->current_power));
            gtmenu_draw_wtext_right(ot, wide, p->right, p->bottom, 0x145a78, alt);
            break;
        case 155:
            if ((unsigned)(*(unsigned short *)g_gtmenu_action_record - 3) < 2) {
                int name = GTMenuGetIndexedDisplayText(((GtMenuRecord *)record)->part_id);
                int x = (p->x+p->right)>>1;
                gtmenu_draw_wtext_left((unsigned long *)ot, name, x-(gtmenu_measure_wtext((const unsigned short *)name)>>1), p->bottom, 0x646464, alt);
            }
            break;
        case 6:
            if ((p->flags >> 29 ^ 1) & 1) {
                gtmenu_format_credits(wide, GTMenu_GetCarPurchasePrice(((struct GTMenuDealerCarName *)p->name)->car_id));
                gtmenu_draw_wtext_right(ot, wide, p->right-80, p->bottom+20, 0x2808080, alt);
            }
            break;
        case 78: {
            int n;
            int type = *(short *)g_gtmenu_action_record;
            int typeDiff = type ^ 1;
            if (!typeDiff) {
                gtmenu_format_credits(wide, ((GtMenuRecord *)record)->price);
                gtmenu_draw_wtext_right(ot, wide, p->right, p->bottom, 0x6e6e6e, alt);
            } else if (!(typeDiff = type ^ 5)) {
                n = ((GtMenuRecord *)record)->price;
                if (n > 0) {
                    gtmenu_format_credits(wide, n);
                    gtmenu_draw_wtext_right(ot, wide, p->right, p->bottom, 0x6e6e6e, alt);
                }
            } else if (((GtMenuRecord *)record)->ownership) {
                gtmenu_draw_text_left(ot, (const char *)g_gtmenu_panel_text_record.bytes + 16, p->x, p->bottom, 0xf05028, alt);
            } else if ((n = ((GtMenuRecord *)record)->price) >= 0) {
                gtmenu_format_credits(wide, n);
                gtmenu_draw_wtext_right(ot, wide, p->right, p->bottom, 0x6e6e6e, alt);
            } else gtmenu_draw_text_left(ot, (const char *)g_gtmenu_panel_text_record.bytes, p->x, p->bottom, 0x2850f0, alt);
            break;
        }
        case 17:
            gtmenu_draw_centered_car_preview_sprite((CarPaletteState *)(scene + 40), (unsigned)back, (p->x+p->right)>>1, (p->y+p->bottom)>>1);
            break;
        case 148:
            gtmenu_draw_car_color_swatches(scene + 40, (unsigned)back, p->right, p->y);
            break;
        case 7:
            GTMenuCopyPreviewCarVariantText((CarPaletteState *)(scene + 40), (unsigned)wide);
            gtmenu_draw_wtext_right(back, wide, p->right, p->bottom, 0x6e6e6e, alt);
            break;
        case 10: {
            int n;
            {
                int left, top, w, h, w2, h2;
                short *view = (short *)(scene+1144);
                int width = p->right - p->x;
                int height = p->bottom - p->y;
                view[94] = 0;
                view[95] = 0;
                view[96] = width;
                view[97] = height;
                w2 = p->right - p->x;
                h2 = p->bottom - p->y;
                n = ((w2 << 8) / h2) >> 1;
                view[98] = -n;
                view[99] = n;
                view[100] = 179;
                view[101] = -50;
                view[102] = 800;
                view[103] = 32767;
                gtmenu_render_car_preview((CarPaletteState *)(scene + 40), (struct GTMenuPreviewDrawCtx *)layer, (GTMenuPreviewCamera *)view);
                left = p->x;
                rect[0] = left;
                w = p->right-p->x;
                rect[2] = w;
                top = p->y;
                rect[1] = top;
                h = p->bottom-p->y;
                rect[3] = h;
                ot_layer_set_clip(layer, rect);
            }
            break;
        }
        case 94 ... 103: {
            int n;
            int rankIndex = id - 94;
            rank = (signed char *)(rankIndex * sizeof(*ranksB) + (unsigned)ranksB);
            n = rank[1] - 1;
            if (n >= 0) {
                icon = g_gtmenu_icons_24x24[n];
                sprite = (unsigned *)ot_alloc_sprite(ot, 0x808080);
                x = p->x;
                right = p->right;
                y = p->y;
                bottom = p->bottom;
                x += right;
                x >>= 1;
                y += bottom;
                y >>= 1;
                x -= ((short *)icon)[2] >> 1;
                y -= ((short *)icon)[3] >> 1;
                y <<= 16;
                x += y;
                sprite[0] = x;
                sprite[1] = icon[0];
                sprite[2] = icon[1];
                gpu_alloc_draw_mode(ot, ((unsigned short *)icon)[4]);
            }
            break;
        }
        case 105 ... 114: {
            int n;
            int rankIndex = id - 105;
            rank = (signed char *)(rankIndex * sizeof(*ranksA) + (unsigned)ranksA);
            n = rank[1] - 1;
            if (n >= 0) {
                icon = g_gtmenu_icons_24x24[n];
                sprite = (unsigned *)ot_alloc_sprite(ot, 0x808080);
                x = p->x;
                right = p->right;
                y = p->y;
                bottom = p->bottom;
                x += right;
                x >>= 1;
                y += bottom;
                y >>= 1;
                x -= ((short *)icon)[2] >> 1;
                y -= ((short *)icon)[3] >> 1;
                y <<= 16;
                x += y;
                sprite[0] = x;
                sprite[1] = icon[0];
                sprite[2] = icon[1];
                gpu_alloc_draw_mode(ot, ((unsigned short *)icon)[4]);
            }
            break;
        }
        case 83 ... 92: {
            int n;
            int rankIndex = id - 83;
            rank = (signed char *)(rankIndex * sizeof(*ranksIC) + (unsigned)ranksIC);
            n = rank[1] - 1;
            if (n >= 0) {
                icon = g_gtmenu_icons_24x24[n];
                sprite = (unsigned *)ot_alloc_sprite(ot, 0x808080);
                x = p->x;
                right = p->right;
                y = p->y;
                bottom = p->bottom;
                x += right;
                x >>= 1;
                y += bottom;
                y >>= 1;
                x -= ((short *)icon)[2] >> 1;
                y -= ((short *)icon)[3] >> 1;
                y <<= 16;
                x += y;
                sprite[0] = x;
                sprite[1] = icon[0];
                sprite[2] = icon[1];
                gpu_alloc_draw_mode(ot, ((unsigned short *)icon)[4]);
            }
            break;
        }
        case 116 ... 125: {
            int n;
            int rankIndex = id - 116;
            rank = (signed char *)(rankIndex * sizeof(*ranksIB) + (unsigned)ranksIB);
            n = rank[1] - 1;
            if (n >= 0) {
                icon = g_gtmenu_icons_24x24[n];
                sprite = (unsigned *)ot_alloc_sprite(ot, 0x808080);
                x = p->x;
                right = p->right;
                y = p->y;
                bottom = p->bottom;
                x += right;
                x >>= 1;
                y += bottom;
                y >>= 1;
                x -= ((short *)icon)[2] >> 1;
                y -= ((short *)icon)[3] >> 1;
                y <<= 16;
                x += y;
                sprite[0] = x;
                sprite[1] = icon[0];
                sprite[2] = icon[1];
                gpu_alloc_draw_mode(ot, ((unsigned short *)icon)[4]);
            }
            break;
        }
        case 127 ... 136: {
            int n;
            int rankIndex = id - 127;
            rank = (signed char *)(rankIndex * sizeof(*ranksIA) + (unsigned)ranksIA);
            n = rank[1] - 1;
            if (n >= 0) {
                icon = g_gtmenu_icons_24x24[n];
                sprite = (unsigned *)ot_alloc_sprite(ot, 0x808080);
                x = p->x;
                right = p->right;
                y = p->y;
                bottom = p->bottom;
                x += right;
                x >>= 1;
                y += bottom;
                y >>= 1;
                x -= ((short *)icon)[2] >> 1;
                y -= ((short *)icon)[3] >> 1;
                y <<= 16;
                x += y;
                sprite[0] = x;
                sprite[1] = icon[0];
                sprite[2] = icon[1];
                gpu_alloc_draw_mode(ot, ((unsigned short *)icon)[4]);
            }
            break;
        }
        case 138 ... 147: {
            int n;
            int rankIndex = id - 138;
            rank = (signed char *)(rankIndex * sizeof(*ranksS) + (unsigned)ranksS);
            n = rank[1] - 1;
            if (n >= 0) {
                icon = g_gtmenu_icons_24x24[n];
                sprite = (unsigned *)ot_alloc_sprite(ot, 0x808080);
                x = p->x;
                right = p->right;
                y = p->y;
                bottom = p->bottom;
                x += right;
                x >>= 1;
                y += bottom;
                y >>= 1;
                x -= ((short *)icon)[2] >> 1;
                y -= ((short *)icon)[3] >> 1;
                y <<= 16;
                x += y;
                sprite[0] = x;
                sprite[1] = icon[0];
                sprite[2] = icon[1];
                gpu_alloc_draw_mode(ot, ((unsigned short *)icon)[4]);
            }
            break;
        }
        }
        i++;
    } while (1);
    if (*scene && ((unsigned)g_gtmenu_panel_flags >> 9 & 1)) {
        short *rect = menu_alloc_clip(ot + 12, 0);
        rect[0] = rect[1] = 0;
        rect[2] = 512;
        rect[3] = 504;
    }
}

void GTMenuInitPanelAnimationStyle(GTMenuPreviewCamera *part)
{
    GTMenuPreviewCamera *style = part;

    style->show_ring = 1;
    style->pitch = 160;
    style->yaw = 0x1500;
    style->blend = 0;
    style->color = 0x525252;
    style->roll = 0;
    style->target_x = 0;
    style->target_y = 0;
    style->target_z = 0;
    style->pos_y = 0;
    style->pos_x = 0;
    style->pos_z = 0x94ccc;
    style->distance = 400;
}

static void GTMenuAdvancePanelAnimationAngle(unsigned int anim_addr, unsigned int step)
{
    GTMenuPreviewCamera *style = (GTMenuPreviewCamera *)anim_addr;
    unsigned int current_yaw = (unsigned short)style->yaw;

    style->pitch = 110;
    style->yaw = (current_yaw + step) & 0x3fff;
}


void GTMenuStartFastPanelAnimation(GTMenuScene *panel_anim)
{
    panel_anim->fast_anim_active = 1;
    panel_anim->fast_anim_countdown = 64;
}

void GTMenuInitEventPanelState(GTMenuScene *menu, GTMenuPanelInitBuffers *init, const GTMenuCarPreviewConfig *config)
{
    RowContext *state = (RowContext *)(g_overlay_transition_state);
    *(GTMenuPanelInitBuffers *)&menu->event = *init;
    menu->previous = -1;
    menu->older = -1;
    menu->active = 0;
    menu->index = state->entry_state;
    menu->selection = state->x;
    menu->model_id = 0;
    menu->base_car_id = 0;
    menu->fast_anim_active = 0;
    menu->fast_anim_countdown = 0;
    gtmenu_init_car_preview(&menu->preview, config);
    GTMenuInitPanelAnimationStyle(&menu->camera);
    GTMenuLoadPanelResourceTables((unsigned int)init->buf_b, 22720);
    GTMenuLoadRaceBlockTexturePage(init->buf_a);
    GTMenuSetPanelResourceBuffers((int)init->work_a, (int)init->buf_a);
    GTMenuSwitchPanelEvent(menu, menu->index, 0);
    if (menu->selection >= 0)
        GTMenuQueueMusicChange(menu->selection);
    menu->previous = g_gtmenu_active_panel_ptr;
}

void GTMenuDrawCurrentEventPanels(GTMenuScene *menu, unsigned int ot)
{
    CarPaletteState *panel;
    GTMenuDrawEventPanels(ot + 4, (unsigned int)menu->packet, (unsigned int)menu->result);
    panel = &menu->preview;
    if (panel->refresh) {
        GTMenuApplyPendingPreviewColor(panel);
    }
}

void GTMenuUpdatePanelAnimation(unsigned int panel_addr)
{
    unsigned int anim_addr;
    unsigned int fast_flag_addr;
    unsigned char is_idle;
    unsigned int countdown_addr;
    unsigned int remaining;

    anim_addr = panel_addr + 1144;
    GTMenuAdvancePanelAnimationAngle(anim_addr, 12);
    fast_flag_addr = panel_addr + 1362;
    is_idle = *(signed char *)fast_flag_addr == 0;
    if (!is_idle) {
        countdown_addr = panel_addr + 1364;
        remaining = (unsigned int)*(unsigned short *)countdown_addr - 1;
        *(unsigned short *)countdown_addr = remaining;
        if ((int)(remaining << 16) <= 0) {
            *(unsigned char *)fast_flag_addr = 0;
            ((GTMenuScene *)panel_addr)->preview.anim_timer = 0;
        }
        GTMenuAdvancePanelAnimationAngle(anim_addr, 113);
    }
}

void GTMenuSwitchPanelEvent(GTMenuScene *panel, int index, unsigned int keep)
{
    int old = panel->index;
    unsigned int flags = g_gtmenu_panel_flags;
    int selection, valid;
    panel->index = index;
    GTMenuSetPanelEvent(index, panel->event);
    panel->result = GTMenuEvaluatePanelEvent(panel->event, panel->packet);
    panel->active = 1;
    if (((unsigned int)g_gtmenu_panel_flags >> 8) & 1) {
        int changed = ((flags >> 8) & 1) ^ 1;
        if (changed) {
            panel->older = panel->previous;
            panel->previous = old;
        }
    } else if (index & 0x80000000u) {
        if (!(old & 0x80000000u)) {
            panel->older = panel->previous;
            panel->previous = old;
        }
    } else {
        panel->older = panel->previous;
        panel->previous = g_gtmenu_active_panel_ptr;
    }
    for (index = 0;; index++) {
        unsigned int *entry, *item;
        int id;
        if (index >= g_gtmenu_panel_entry_count) break;
        entry = GTMenuGetPanelEntry(index);
        item = entry;
        id = entry[2] & 0xffff;
        if ((entry[2] >> 28) & 1) {
            gtmenu_ensure_current_garage_car_preview(&panel->preview);
            gtmenu_set_type5_record((GtMenuRecord *)g_gtmenu_action_record);
        }
        if ((unsigned)(id - 20) <= 50) {
            id -= 20;
            gtmenu_compute_part_power_preview((GtMenuRecord *)g_gtmenu_action_record, id);
            gtmenu_set_current_car_part_record((GtMenuRecord *)g_gtmenu_action_record, id);
        }
        if (id == 9) GTMenuSetEntryPanelEntry(&g_title_ctx_ptr, (int)entry);
        if (id == 80) {
            if (!keep) GTMenuInitItemPanel(&g_gtmenu_box_b, 0);
            GTMenuSetItemPanelItem(&g_gtmenu_box_b, (unsigned int)item, *(unsigned char *)&g_gtmenu_panel_flags);
        }
    }
    selection = g_gtmenu_panel_music_selection;
    valid = selection ^ 255;
    if (valid && selection != panel->selection) {
        GTMenuQueueMusicChange(selection);
        panel->selection = selection;
    }
}

unsigned int GTMenuFindEntryPanelCursorTarget(GTMenuScene *panel)
{
    int index;
    unsigned int entry_addr;

    index = 0;
    for (;;) {
        if (index >= *(int *)&g_gtmenu_panel_entry_count) {
            return 0;
        }
        entry_addr = (unsigned int)GTMenuGetPanelEntry(index);
        if (((struct GTMenuPanelEntryId *)entry_addr)->id != 9) {
            index = index + 1;
        } else {
            return entry_addr;
        }
    }
}

unsigned int GTMenuFindItemPanelCursorTarget(GTMenuScene *panel)
{
    int index;
    unsigned int entry_addr;

    index = 0;
    for (;;) {
        if (index >= *(int *)&g_gtmenu_panel_entry_count) {
            return 0;
        }
        entry_addr = (unsigned int)GTMenuGetPanelEntry(index);
        if (((struct GTMenuPanelEntryId *)entry_addr)->id != 80) {
            index = index + 1;
        } else {
            return entry_addr;
        }
    }
}

void gtmenu_panel_noop(void)
{
}
