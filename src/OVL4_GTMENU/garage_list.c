#include "gtmenu_hooks_internal.h"
#include "gt2_hud_layout.h"
#include "gt2_timing.h"
#include "gtmenu/gtmenu_garage_parts_and_shop.h"

enum {
    GTMENU_GARAGE_ROW_EVENT_DRAW = 4
};

static unsigned char garage_row_fade_base_color[], garage_row_text_color[], garage_row_rect_color[], garage_current_car_icon_color[];

/* Format a split credit amount as comma-grouped 16-bit text. The low part occupies eight decimal digits when the high part is nonzero; the arguments are not binary halves of a 64-bit integer. */
void gtmenu_format_split_credits(unsigned short *out, unsigned int high, unsigned int low)
{
    char digits[128];
    int decimalDivisor = 10000000;
    int hasLeadingDigit = 0;
    int digitIndex;
    int nextDigit;
    int digit, digitsUntilComma;
    if ((!high) & (!low)) {
        out[0] = '0';
        out[1] = 0;
        return;
    }
    digitIndex = 0;
    if (!high) {
        gtmenu_format_credits(out, low);
        return;
    }
    for (;;) {
        digit = high / decimalDivisor;
        if ((digit != 0) | (hasLeadingDigit != 0)) {
            digits[digitIndex] = '0' + digit;
            hasLeadingDigit = 1;
            digitIndex++;
            high -= digit * decimalDivisor;
        }
        if (decimalDivisor == 1)
            break;
        decimalDivisor /= 10;
    }
    decimalDivisor = 10000000;
    do {
        digit = low / decimalDivisor;
        digits[digitIndex++] = '0' + digit;
        low -= digit * decimalDivisor;
        if (decimalDivisor != 1)
            decimalDivisor /= 10;
        else
            break;
    } while (1);
    GT2_FINISH_CREDIT_DIGITS(digits, digitIndex);
    digitsUntilComma = digitIndex % 3;
    if (!digitsUntilComma)
        digitsUntilComma = 3;
    digitIndex = 0;
    *out = digits[digitIndex];
    nextDigit = digits[digitIndex + 1];
    goto advance;
    do {
        if (--digitsUntilComma == 0) {
            *out++ = ',';
            digitsUntilComma = 3;
        }
        ++digitIndex;
        *out = digits[digitIndex];
        nextDigit = digits[digitIndex + 1];
advance:
        ++out;
    } while (nextDigit);
    *out = 0;
}

/* Format the value into a temporary byte string, then widen each character into the output buffer, including the terminating zero. */
void gtmenu_format_value_wide(short *out, int value)
{
    char buf[64];
    int charIndex;
    crt_sprintf_gtos_alias(buf, g_gtmenu_display_power_format, value);
    for (charIndex = 0; ; ++charIndex) {
        *out++ = buf[charIndex];
        if (!buf[charIndex]) break;
    }
}

void gtmenu_format_hundredths_wide(short *out, int value)
{
    char buf[64];
    int charIndex;
    crt_sprintf_gtos_alias(buf, (const char *)&g_gtmenu_hundredths_format, value / 100, value % 100);
    for (charIndex = 0; ; ++charIndex) {
        *out++ = buf[charIndex];
        if (!buf[charIndex]) break;
    }
}

static const char gtmenu_signed_decimal_format[] = "%d";

void gtmenu_format_signed_decimal_wide(short *out, int value)
{
    char buf[64];
    int charIndex;

    crt_sprintf_gtos_alias(buf, gtmenu_signed_decimal_format, value);
    charIndex = 0;
    for (; (*out++ = buf[charIndex], buf[charIndex]); charIndex++)
        ;
}

static int gtmenu_garage_row_callback(int event, RowContext *ctx, int index)
{
    enum { GTMENU_GARAGE_ROW_EVENT_HIGHLIGHT = 6 };
    RowList *list = ctx->list;
    int alpha = ctx->alpha;
    unsigned long *draw = ctx->draw;
    int x = ctx->x, y = ctx->y;
    RowBox box;
    RowRect rowRect;
    RowRect *currentCarIcon;
    RowCar *car;
    RowGarage *garage = (RowGarage *)&g_gtmenu_garage;
    int flagText,primaryCarText,secondaryCarText,textColor,pos,carId,textStartX,primaryTextEndX;
    y += 4;
    switch (event) {
    case GTMENU_GARAGE_ROW_EVENT_DRAW:
        if ((index == list->selected) & (gtmenu_garage_highlight_timer >= 0)) {
            box.rect.x=x; box.rect.y=y-14; box.rect.w=384; box.rect.h=20;
            box.color=0x141414; box.highlight_color=0x505050;
            drawAnimatedKeyBoxHighlight(draw,&box,gtmenu_garage_highlight_timer*128/GT2_REFRESH_HZ);
            gpu_alloc_draw_mode(draw,544);
        }
        car=&garage->cars[index]; carId=car->id;
        flagText=GTMenu_GetCarFlagText(car->flags>>15); primaryCarText=GTMenu_GetPrimaryCarText(carId); secondaryCarText=GTMenu_GetSecondaryCarText(carId);
        textColor=menu_interpolate_color(garage_row_fade_base_color,garage_row_text_color,alpha,128);
        textStartX = x - 152;
        pos = textStartX + gtmenu_draw_garage_text_run(draw, flagText, textStartX, y, textColor);
        primaryTextEndX = pos + gtmenu_draw_garage_text_run(draw, primaryCarText, pos, y, textColor);
        gtmenu_draw_garage_text_run(draw, secondaryCarText, primaryTextEndX + GT2_GARAGE_SECONDARY_TEXT_GAP, y, textColor);
        box.rect.x = x - 165;
        box.rect.y = y - 9;
        box.rect.w = 9;
        box.rect.h = 12;
        box.color = get_car_variant_value_by_code(car->paint, car->variant);
        menu_draw_gradient_box(draw, &box, alpha);
        if (garage->current == index) {
            currentCarIcon = menu_alloc_clip(draw, menu_interpolate_color(garage_row_fade_base_color, garage_current_car_icon_color, alpha, 128));
            currentCarIcon->x = x - 184;
            currentCarIcon->y = y - 8;
            currentCarIcon->w = 14;
            currentCarIcon->h = 8;
        }
        rowRect.x = x - 192;
        rowRect.w = 384;
        rowRect.y = y - 14;
        rowRect.h = 20;
        DrawColoredBox(draw,menu_interpolate_color(garage_row_fade_base_color,garage_row_rect_color,alpha,128),&rowRect);
        break;
    case GTMENU_GARAGE_ROW_EVENT_HIGHLIGHT: gtmenu_garage_highlight_timer=0; break;
    }
    return 1;
}

short gtmenu_garage_list_config[26] = {
    1, 20, 11, 0, 384, 18, 2, 2568, 120, 120,
    GT2_TENTH_SECOND_FRAMES,
};
static unsigned char garage_row_fade_base_color[4] = { 0, 0, 0, 0 };

static unsigned char garage_row_text_color[4] = ",<P";

static unsigned char garage_row_rect_color[4] = "P(";

static unsigned char garage_current_car_icon_color[4] = { 160, 80, 20, 0 };

void gtmenu_init_garage_list(short *state)
{
    initMenuList(gtmenu_garage_list_config, (MenuListCallback)gtmenu_garage_row_callback, 0);
    *state = 0;
    gtmenu_garage_highlight_timer = -1;
}
