/*
 * GT Mode dynamic panel widgets, dealership/event icon overlays, cursor
 * eligibility tinting, and menu transition animations.
 */
#include "gtmenu_hooks_internal.h"

unsigned int GTMenuCheckPanelCursorEligibility(void *arg1)
{
    struct EventState {
        char pad[8];
        unsigned int flags;
        char pad2[62];
        unsigned char group;
    };
    struct EventState *state = arg1;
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
unsigned int GTMenu_IsPanelItemEligible(unsigned int arg1, unsigned int arg2, int *arg3)
{
    struct EventState {
        char pad[8];
        unsigned int flags;
        char pad2[62];
        unsigned char group;
    };
    struct EventState *state = (struct EventState *)arg1;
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
        case 7:
        case 10:
        case 14:
        case 15:
        case 17:
            break;
        case 157:
            if ((int)GTMenuCountSetting16Upgrades() >= 2)
                return 1;
            break;
        case 0:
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
        case 1:
        case 2:
        case 3:
        case 4:
        case 5:
        case 6:
        case 8:
        case 9:
        case 11:
        case 12:
        case 13:
        case 16:
        case 18:
        case 19:
        case 20:
        case 21:
        case 22:
        case 23:
        case 24:
        case 25:
        case 26:
        case 27:
        case 28:
        case 29:
        case 30:
        case 31:
        case 32:
        case 33:
        case 34:
        case 35:
        case 36:
        case 37:
        case 38:
        case 39:
        case 40:
        case 41:
        case 42:
        case 43:
        case 44:
        case 45:
        case 46:
        case 47:
        case 48:
        case 49:
        case 50:
        case 51:
        case 52:
        case 53:
        case 54:
        case 55:
        case 56:
        case 57:
        case 58:
        case 59:
        case 60:
        case 61:
        case 62:
        case 63:
        case 64:
        case 65:
        case 66:
        case 67:
        case 68:
        case 69:
        case 70:
        case 80:
        case 149:
        case 150:
        case 170:
        case 171:
        case 187:
            result = 1;
            break;
        }
    }
    return result;
}

static void GTMenuDrawAlignedCarName(void *draw, int index, int x, int y, int style,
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

extern void gtmenu_format_signed_decimal_wide(short *, int);
extern int format_lap_record_time(char *out, unsigned int time);
int ot_layer_set_clip(void *layer, void *rect);
extern unsigned g_gtmenu_icons_24x24[][3], g_gtmenu_icons_40x26[][3], g_gtmenu_icon_16x20[];
extern int g_gtmenu_panel_entry_count;
extern int g_gtmenu_panel_flags;
extern char g_gtmenu_event_power_limit_format[];
extern signed char g_title_first_unlock_records[][164];
extern signed char g_title_second_unlock_records[][164];
extern signed char g_license_ic_rank_records[][164];
extern signed char g_license_ib_rank_records[][164];
extern signed char g_license_ia_rank_records[][164];
extern unsigned g_gtmenu_icon_40x24[], g_gtmenu_wide_icons_84px[][3];
extern unsigned char g_gtmenu_action_record[];
extern char g_gtmenu_car_dimension_format[], g_gtmenu_display_weight_format[], g_gtmenu_multiplied_displacement_format[], g_gtmenu_displacement_format[], g_gtmenu_power_ps_format[], g_gtmenu_power_rpm_format[], g_gtmenu_torque_format[], g_gtmenu_display_power_format[];
extern unsigned g_gtmenu_icons_40x72[5][3];
extern char g_gtmenu_car_spec_label_0[];
extern char g_gtmenu_car_spec_label_1[];
extern char g_gtmenu_car_spec_label_2[];
extern char g_gtmenu_car_spec_label_3[];
extern char g_gtmenu_car_spec_label_4[];
static char *g_gtmenu_car_spec_panel_labels[5] = {
    (void *)&g_gtmenu_car_spec_label_0, (void *)&g_gtmenu_car_spec_label_1, (void *)&g_gtmenu_car_spec_label_2, (void *)&g_gtmenu_car_spec_label_3,
    (void *)&g_gtmenu_car_spec_label_4,
};
extern unsigned char g_arcade_course_rank_flags[];
/* Populates dynamic GT Mode panel widgets per frame: credits, power/weight
 * limits, license trophies, completion percentage, and dealer/event text rows. */
void GTMenuDrawDynamicPanelContent(char *scene, char *ot, int phase, void *back, void *layer)
{
    typedef struct { unsigned char bytes[GT2_GTMENU_RECORD_BYTES]; } Record;
    extern Record g_gtmenu_panel_text_record;
    struct Item {
        short x, y, right, bottom;
        unsigned flags;
        char name[62];
        unsigned char type, slot;
    } *p;
    unsigned short wide[256];
    char text[256];
    short rect[4];
    unsigned a, b, d, e;
    int i = 0;
    unsigned char *stats = g_arcade_course_rank_flags;
    GarageSlot *garage = &g_gtmenu_garage;
    char *save = (char *)&g_race_block_base;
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
                n = get_packed_record_nibble(save + 184, index);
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
                int n = get_packed_record_nibble(save + 184, index);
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
            if (save[15312] > 0) {
                int key = *(int *)(save+15316);
                int showSuffix = 1;
                int x = p->right;
                gtmenu_format_hundredths_wide(wide, *(int *)(save+15320));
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
            if (save[14984] > 0) {
                int key = *(int *)(save+14988);
                int showSuffix = 1;
                int x = p->right;
                format_lap_record_time(text, *(int *)(save+14992));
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
            gtmenu_format_signed_decimal_wide(wide, *(int *)(stats + 64));
            gtmenu_draw_wtext_right(ot, wide, p->right, p->bottom, 0x6e6e6e, alt);
            break;
        case 77:
            gtmenu_format_credits(wide, garage->credits);
            gtmenu_draw_wtext_right(ot, wide, p->right, p->bottom, 0x6e6e6e, alt);
            break;
        case 208: {
            char *data = scene + 40;
            gtmenu_format_credits(wide, *(unsigned *)(data+956)>>2);
            gtmenu_draw_wtext_right(ot, wide, p->right, p->bottom, 0x6e6e6e, alt);
            break;
        }
        case 205:
            GTMenuDrawInstalledPartLabels(ot, 32, 160);
            break;
        case 178: {
            char *data = scene + 40;
            crt_sprintf_gtos_alias(text, g_gtmenu_car_dimension_format, *(int *)(data+920));
            gtmenu_draw_text_left(ot, text, p->x, p->bottom, 0x6e6e6e, alt);
            break;
        }
        case 179: {
            char *data = scene + 40;
            crt_sprintf_gtos_alias(text, g_gtmenu_car_dimension_format, *(int *)(data+924));
            gtmenu_draw_text_left(ot, text, p->x, p->bottom, 0x6e6e6e, alt);
            break;
        }
        case 180: {
            char *data = scene + 40;
            crt_sprintf_gtos_alias(text, g_gtmenu_car_dimension_format, *(int *)(data+928));
            gtmenu_draw_text_left(ot, text, p->x, p->bottom, 0x6e6e6e, alt);
            break;
        }
        case 181: {
            char *data = scene + 40;
            crt_sprintf_gtos_alias(text, g_gtmenu_display_weight_format, GT2_KG_TO_DISPLAY_WEIGHT(*(int *)(data+932)));
            gtmenu_draw_text_left(ot, text, p->x, p->bottom, 0x6e6e6e, alt);
            break;
        }
        case 182: {
            char *data = scene + 40;
            int n;
            int value = *(int *)(data+936);
            n = value;
            if (value <= 0) crt_sprintf_gtos_alias(text, "----");
            else if ((n & 0xe000) >> 13) crt_sprintf_gtos_alias(text, g_gtmenu_multiplied_displacement_format, n & ~0xe000, (n & 0xe000)>>13);
            else crt_sprintf_gtos_alias(text, g_gtmenu_displacement_format, n);
            gtmenu_draw_text_left(ot, text, p->x, p->bottom, 0x6e6e6e, alt);
            break;
        }
        case 183: {
            char *data = scene + 40;
            gtmenu_draw_text_left(ot, g_gtmenu_car_spec_panel_labels[*(int *)(data+940)], p->x, p->bottom, 0x6e6e6e, alt);
            break;
        }
        case 184: {
            char *data = scene + 40;
            int n;
            n = gtmenu_draw_wtext_left(ot, gtmenu_get_preview_engine_text_first((void *)data), p->x, p->bottom, 0x6e6e6e, alt);
            gtmenu_draw_wtext_left(ot, gtmenu_get_preview_engine_text_third((void *)data), p->x+n+12, p->bottom, 0x6e6e6e, alt);
            break;
        }
        case 185: {
            char *data = scene + 40;
            {
                int value, rpm, raw, speed;
                raw = *(int *)(data+960);
                value = raw;
                speed = *(int *)(data+964);
                rpm = speed;
                if (raw <= 0) crt_sprintf_gtos_alias(text, "----");
                else if (speed <= 0) crt_sprintf_gtos_alias(text, g_gtmenu_power_ps_format, GT2_PS_TO_DISPLAY_POWER(value));
                else crt_sprintf_gtos_alias(text, g_gtmenu_power_rpm_format, GT2_PS_TO_DISPLAY_POWER(value), rpm);
                gtmenu_draw_text_left(ot, text, p->x, p->bottom, 0x6e6e6e, alt);
            }
            break;
        }
        case 186: {
            char *data = scene + 40;
            int value = *(int *)(data+968);
            int n = value;
            if (value <= 0) {
                crt_sprintf_gtos_alias(text, "----");
                gtmenu_draw_text_left(ot, text, p->x, p->bottom, 0x6e6e6e, alt);
            } else {
                int width;
                n = GT2_KGFM_TO_DISPLAY_TORQUE(n);
                crt_sprintf_gtos_alias(text, g_gtmenu_torque_format, n/10, n%10);
                width = gtmenu_draw_text_left(ot, text, p->x, p->bottom, 0x6e6e6e, alt);
                gtmenu_draw_wtext_left(ot, gtmenu_get_preview_torque_rpm_text((CarPaletteState *)data), p->x+width, p->bottom, 0x6e6e6e, alt);
            }
            break;
        }
        case 154: {
            char *data = scene + 40;
            int n;
            int value = *(short *)(data+916);
            n = value;
            if (value <= 0) crt_sprintf_gtos_alias(text, "----");
            else crt_sprintf_gtos_alias(text, "'%d", n);
            gtmenu_draw_text_left(ot, text, p->x, p->bottom, 0x6e6e6e, alt);
            break;
        }
        case 151: {
            char *data = scene + 40;
            icon = g_gtmenu_icons_40x72[*(int *)(data+940)];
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
            char *data = scene + 40;
            crt_sprintf_gtos_alias(text, g_gtmenu_display_weight_format, GT2_KG_TO_DISPLAY_WEIGHT(*(int *)(data+932)));
            gtmenu_draw_text_left(ot, text, p->x, p->bottom, 0x6e6e6e, alt);
            break;
        }
        case 74: {
            char *data = scene + 40;
            crt_sprintf_gtos_alias(text, g_gtmenu_display_power_format, GT2_PS_TO_DISPLAY_POWER(*(int *)(data+960)));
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
            int value = *(int *)(record+32);
            n = value;
            if (value < 0) gtmenu_draw_text_left(ot, "----", p->x, p->bottom, 0x145a78, alt);
            else {
                gtmenu_format_value_wide(wide, GT2_PS_TO_DISPLAY_POWER(n));
                gtmenu_draw_wtext_right(ot, wide, p->right, p->bottom, 0x145a78, alt);
            }
            break;
        }
        case 72:
            gtmenu_format_value_wide(wide, GT2_PS_TO_DISPLAY_POWER(*(int *)(record+28)));
            gtmenu_draw_wtext_right(ot, wide, p->right, p->bottom, 0x145a78, alt);
            break;
        case 155:
            if ((unsigned)(*(unsigned short *)g_gtmenu_action_record - 3) < 2) {
                int name = GTMenuGetIndexedDisplayText(*(int *)(record+24));
                int x = (p->x+p->right)>>1;
                gtmenu_draw_wtext_left(ot, name, x-(gtmenu_measure_wtext((void *)name)>>1), p->bottom, 0x646464, alt);
            }
            break;
        case 6:
            if ((p->flags >> 29 ^ 1) & 1) {
                gtmenu_format_credits(wide, ((int (*)(unsigned int))GTMenu_GetCarPurchasePrice)(*(unsigned *)(p->name + 4)));
                gtmenu_draw_wtext_right(ot, wide, p->right-80, p->bottom+20, 0x2808080, alt);
            }
            break;
        case 78: {
            int n;
            int type = *(short *)g_gtmenu_action_record;
            int typeDiff = type ^ 1;
            if (!typeDiff) {
                gtmenu_format_credits(wide, *(int *)(record+48));
                gtmenu_draw_wtext_right(ot, wide, p->right, p->bottom, 0x6e6e6e, alt);
            } else if (!(typeDiff = type ^ 5)) {
                n = *(int *)(record+48);
                if (n > 0) {
                    gtmenu_format_credits(wide, n);
                    gtmenu_draw_wtext_right(ot, wide, p->right, p->bottom, 0x6e6e6e, alt);
                }
            } else if (*(int *)(record+36)) {
                gtmenu_draw_text_left(ot, (const char *)g_gtmenu_panel_text_record.bytes + 16, p->x, p->bottom, 0xf05028, alt);
            } else if ((n = *(int *)(record+48)) >= 0) {
                gtmenu_format_credits(wide, n);
                gtmenu_draw_wtext_right(ot, wide, p->right, p->bottom, 0x6e6e6e, alt);
            } else gtmenu_draw_text_left(ot, (const char *)g_gtmenu_panel_text_record.bytes, p->x, p->bottom, 0x2850f0, alt);
            break;
        }
        case 17:
            gtmenu_draw_centered_car_preview_sprite((void *)(scene + 40), (unsigned)back, (p->x+p->right)>>1, (p->y+p->bottom)>>1);
            break;
        case 148:
            gtmenu_draw_car_color_swatches(scene + 40, (unsigned)back, p->right, p->y);
            break;
        case 7:
            GTMenuCopyPreviewCarVariantText((void *)(scene + 40), (unsigned)wide);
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
                gtmenu_render_car_preview(scene + 40, layer, view);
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

typedef struct {
    unsigned char pad_0x0[156];
    unsigned int field_0x9c;
    unsigned int field_0xa0;
    unsigned int field_0xa4;
    unsigned short field_0xa8;
    unsigned short field_0xaa;
    unsigned short field_0xac;
    unsigned char pad_0xae[2];
    unsigned int field_0xb0;
    unsigned int field_0xb4;
    unsigned int field_0xb8;
    unsigned char pad_0xbc[16];
    unsigned short field_0xcc;
    unsigned char pad_0xce[2];
    unsigned char field_0xd0;
    unsigned char field_0xd1;
    unsigned char pad_0xd2[2];
    unsigned int field_0xd4;
} GTMenuPartStyleView;

void GTMenuInitPanelAnimationStyle(char *part)
{
    GTMenuPartStyleView *style = (GTMenuPartStyleView *)part;

    style->field_0xd0 = 1;
    style->field_0xa8 = 160;
    style->field_0xaa = 0x1500;
    style->field_0xd1 = 0;
    style->field_0xd4 = 0x525252;
    style->field_0xac = 0;
    style->field_0xb0 = 0;
    style->field_0xb4 = 0;
    style->field_0xb8 = 0;
    style->field_0xa0 = 0;
    style->field_0x9c = 0;
    style->field_0xa4 = 0x94ccc;
    style->field_0xcc = 400;
}

static void GTMenuAdvancePanelAnimationAngle(unsigned int arg1, unsigned int arg2)
{
    unsigned int var1;
    unsigned int var2;

    var1 = arg1 + 170;
    var2 = *(unsigned short *)(void *)var1;
    *(unsigned short *)(void *)(arg1 + 168) = 110;
    *(unsigned short *)(void *)var1 = var2 + arg2 & 0x3fff;
}


void GTMenuStartFastPanelAnimation(GTMenuActionByteShortView *arg1)
{
    arg1->panel_animation_byte = 1;
    arg1->panel_animation_value = 64;
}

extern unsigned char g_overlay_transition_state[32];
extern int g_gtmenu_active_panel_ptr;
extern unsigned int GTMenuLoadPanelResourceTables(unsigned int, unsigned int);
void GTMenuInitEventPanelState(unsigned char *menu, int *init, const GTMenuCarPreviewConfig *config)
{
    struct Buffers { int a, b, c; };
    unsigned char *state = g_overlay_transition_state;
    *(struct Buffers *)(menu + 28) = *(struct Buffers *)init;
    *(int *)(menu + 8) = -1;
    *(int *)(menu + 12) = -1;
    menu[0] = 0;
    *(int *)(menu + 4) = *(int *)(state + 8);
    *(short *)(menu + 1360) = *(short *)(state + 12);
    *(int *)(menu + 16) = 0;
    *(int *)(menu + 20) = 0;
    menu[1362] = 0;
    *(short *)(menu + 1364) = 0;
    gtmenu_init_car_preview(menu + 40, config);
    GTMenuInitPanelAnimationStyle((char *)menu + 1144);
    GTMenuLoadPanelResourceTables(init[1], 22720);
    GTMenuLoadRaceBlockTexturePage((void *)init[0]);
    GTMenuSetPanelResourceBuffers(init[2], init[0]);
    GTMenuSwitchPanelEvent((struct GtMenuEventPanel *)menu, *(int *)(menu + 4), 0);
    if (*(short *)(menu + 1360) >= 0)
        GTMenuQueueMusicChange(*(short *)(menu + 1360));
    *(int *)(menu + 8) = g_gtmenu_active_panel_ptr;
}

void GTMenuDrawCurrentEventPanels(unsigned char *menu, unsigned int ot)
{
    unsigned char *panel;
    GTMenuDrawEventPanels(ot + 4, *(unsigned int *)(menu + 36), *(unsigned int *)(menu + 24));
    panel = menu + 40;
    if (*(signed char *)(panel + 356)) {
        GTMenuApplyPendingPreviewColor((CarPaletteState *)panel);
    }
}

void GTMenuUpdatePanelAnimation(unsigned int arg1)
{
    unsigned int var1;
    unsigned int var2;
    unsigned char var3;
    unsigned int var4;
    unsigned int var5;

    var1 = arg1 + 1144;
    GTMenuAdvancePanelAnimationAngle(var1, 12);
    var2 = arg1 + 1362;
    var3 = *(signed char *)(void *)var2 == 0;
    if (!var3) {
        var4 = arg1 + 1364;
        var5 = (unsigned int)*(unsigned short *)(void *)var4 - 1;
        *(unsigned short *)(void *)var4 = var5;
        if ((int)(var5 << 16) <= 0) {
            *(unsigned char *)(void *)var2 = 0;
            *(unsigned int *)(void *)(arg1 + 60) = 0;
        }
        GTMenuAdvancePanelAnimationAngle(var1, 113);
    }
}

extern int g_gtmenu_panel_entry_count, g_gtmenu_panel_flags;
extern unsigned char g_gtmenu_action_record[], g_gtmenu_panel_music_selection;
struct GtMenuEventPanel {
    char active;
    int index, previous, older, reserved[2];
    unsigned int *result;
    int event, unused, packet;
    char data[1320];
    short selection;
};

void GTMenuSwitchPanelEvent(struct GtMenuEventPanel *panel, int index, unsigned int keep)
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
            gtmenu_ensure_current_garage_car_preview(panel->data);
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

unsigned int GTMenuFindEntryPanelCursorTarget(void *panel)
{
    int var1;
    unsigned int var2;

    var1 = 0;
    for (;;) {
        if (var1 >= *(int *)&g_gtmenu_panel_entry_count) {
            return 0;
        }
        var2 = GTMenuGetPanelEntry(var1);
        if (*(unsigned short *)(void *)(var2 + 8) != 9) {
            var1 = var1 + 1;
        } else {
            return var2;
        }
    }
}

unsigned int GTMenuFindItemPanelCursorTarget(void *panel)
{
    int var1;
    unsigned int var2;

    var1 = 0;
    for (;;) {
        if (var1 >= *(int *)&g_gtmenu_panel_entry_count) {
            return 0;
        }
        var2 = GTMenuGetPanelEntry(var1);
        if (*(unsigned short *)(void *)(var2 + 8) != 80) {
            var1 = var1 + 1;
        } else {
            return var2;
        }
    }
}

void gtmenu_panel_noop(void)
{
}
