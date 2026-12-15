#include "gt2_config.h"
#include "gt2_timing.h"
#include "text_draw.h"

typedef struct MenuDialogState {
    char pad0[0x26];
    short partState;
    char pad28[4];
    unsigned short flags;
    char pad2e[4];
    short blinkTimer;
} MenuDialogState;

typedef struct MenuSliderResetState {
    char pad0[4];
    short currentValue;
    short minimumValue;
    char pad8[0x14];
    short blinkTimer;
} MenuSliderResetState;

typedef struct FadeTri {
    long tag;
    short x0, y0;
    short x1, y1;
    short x2, y2;
} FadeTri;

void *gpu_alloc_flat_triangle(void *ot, long color);

void resetMenuSlider(MenuSliderResetState *slider)
{
    slider->currentValue = slider->minimumValue;
    slider->blinkTimer = -1;
}

void set_sound_mode(int index);

int updateMenuSlider(short *slider, unsigned int *input)
{
    int result = -2;
    int value, previous;
    unsigned int buttons;

    if (slider[14] < 0)
        return -2;
    if (++slider[14] >= GT2_SLIDER_BLINK_PERIOD)
        slider[14] = 0;
    if (input) {
        value = slider[2];
        buttons = input[1];
        previous = value;
        if (buttons & 0x500) {
            result = -1;
        } else if (buttons & 0xa00) {
            result = value;
        } else {
            buttons |= input[3];
            if (buttons & 4)
                value--;
            if (buttons & 8)
                value++;
            if (value < slider[3])
                value = slider[3];
            if (value > slider[4])
                value = slider[4];
            if (value != previous && slider[13] >= 0)
                set_sound_mode(slider[13]);
            slider[2] = value;
        }
    }
    return result;
}

void drawMenuSlider(void *sliderState, unsigned long *ot, void *textContext)
{
    struct MenuSliderDrawState {
        short x, y, value, min, max, pad;
        unsigned int color;
        void *font;
        short height, spacing, style, changeSoundMode, timer;
    } *s = sliderState;
    struct MenuSliderTextContext {
        unsigned char font[12];
        int flags;
        void *draw;
        unsigned int color;
    } *text = textContext;
    extern int crt_sprintf_gtos_alias(char *, const char *, ...);
    extern void applyFontStyle(void *, void *);
    extern void drawTextWithFixedWidthDigitsCentered(void *, char *, int, int, int, int, int);
    char valueText[64];
    int x, y;
    int arrowOffset;
    int fadeSteps, arrowIntensity;
    FadeTri *arrow;

    if (s->timer < 0)
        return;
    crt_sprintf_gtos_alias(valueText, "%d", s->value);
    applyFontStyle(text, s->font);
    text->draw = ot;
    text->color = s->color;
    drawTextWithFixedWidthDigitsCentered(text, valueText, s->x, s->y + (s->height >> 1), s->spacing, s->style, 0);
    x = s->x;
    y = s->y;
    arrowOffset = (short)(text->font[8] * 2);
    fadeSteps = GT2_ARROW_FADE_END - s->timer;
    if (fadeSteps > GT2_ARROW_FADE_STEPS)
        fadeSteps = GT2_ARROW_FADE_STEPS;
    if (fadeSteps < 0)
        fadeSteps = 0;
    arrowIntensity = fadeSteps * 255 / GT2_ARROW_FADE_STEPS;
    if (s->value != s->max) {
        arrow = gpu_alloc_flat_triangle(ot, arrowIntensity | (arrowIntensity >> 1) << 8 | 0x2000000);
        arrow->x0 = x + arrowOffset;
        arrow->x1 = x + arrowOffset + 6;
        arrow->x2 = x + arrowOffset;
        arrow->y0 = y - 10;
        arrow->y1 = y;
        arrow->y2 = y + 10;
    }
    if (s->value != s->min) {
        arrow = gpu_alloc_flat_triangle(ot, arrowIntensity | (arrowIntensity >> 1) << 8 | 0x2000000);
        arrow->x0 = x - arrowOffset;
        arrow->x1 = x - arrowOffset - 6;
        arrow->x2 = x - arrowOffset;
        arrow->y0 = y - 10;
        arrow->y1 = y;
        arrow->y2 = y + 10;
    }
}

#if GT2_VIDEO_PAL
char gMenuDialogPartSettings[28] = {
    0x80, 0x02, 0x0a, 0x00, 0x20, 0x00, 0x32, 0x00, 0x10, 0x00, 0x02, 0x01, 0xe1, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0xe0, 0xe0, 0xe0, 0x00, 0xff, 0xff, 0xff, 0x00,
};
#else
char gMenuDialogPartSettings[28] = {
    0x80, 0x02, 0x0c, 0x00, 0x20, 0x00, 0x3c, 0x00, 0x14, 0x00, 0x02, 0x01, 0xe1, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0xe0, 0xe0, 0xe0, 0x00, 0xff, 0xff, 0xff, 0x00,
};
#endif
extern void initTextSlot(void *, void *, int);

void initMenuDialog(void *dialogStorage, void *configData)
{
    struct Input {
        unsigned short x, y;
        int arg, partColor, unkC, unk10;
        unsigned char flags;
        signed char unk15;
        unsigned char unk16;
        int unk18;
    } *src = configData;
    struct MenuDialogPart {
        char pad[10];
        unsigned char unkA;
        char rest[29];
    } *part;
    struct MenuDialogLayout {
        unsigned short x, y;
        struct MenuDialogPart part;
        short flags, width, height, blinkTimer;
        int unk34, unk38;
    } *dst = dialogStorage;
    struct MenuDialogPartSettings {
        char pad[11];
        unsigned char unkB;
        int padC;
        int unk10, unk14;
    } *settings;
    int dialogWidth, dialogHeight, value;

    dst->x = src->x;
    dst->y = src->y;
    switch (src->flags & 6) {
    case 4:
        dialogWidth = 96;
        dialogHeight = 24;
        break;
    case 2:
        dialogWidth = 96;
        dialogHeight = 12;
        break;
    case 6:
        dialogWidth = 128;
        dialogHeight = 24;
        break;
    case 0:
    default:
        dialogWidth = 80;
        dialogHeight = 12;
        break;
    }
    dst->width = dialogWidth;
    dst->height = dialogHeight;
    settings = (struct MenuDialogPartSettings *)gMenuDialogPartSettings;
    settings->unk10 = src->unk18;
    settings->unkB = src->unk16;
    settings->unk14 = src->partColor;
    part = &dst->part;
    initTextSlot(part, settings, src->arg);
    value = src->unk15;
    part->unkA = value;
    dst->flags = src->flags;
    dst->unk34 = src->unkC;
    dst->unk38 = src->unk10;
    dst->blinkTimer = -1;
}

extern void startTextSlotReveal(void *, int);

unsigned int openMenuDialog(unsigned int dialogAddress)
{
    unsigned int flagsAddress;
    unsigned int previousFlags;
    unsigned int openingFlags;

    startTextSlotReveal(dialogAddress + 4, 0xffffffff);
    flagsAddress = dialogAddress + 44;
    previousFlags = *(unsigned short *)(void *)flagsAddress;
    *(unsigned short *)(void *)(50 + dialogAddress) = 0;
    openingFlags = previousFlags | 128;
    *(unsigned short *)(void *)flagsAddress = openingFlags;
    return openingFlags;
}

void resetMenuDialog(MenuDialogState *dialog)
{
    dialog->blinkTimer = -1;
    dialog->partState = -1;
}

void startTextSlotFadeOut(void *arg);

void startMenuDialogClose(MenuDialogState *dialog)
{
    dialog->blinkTimer = GT2_DIALOG_CLOSE_DELAY_FRAMES;
    startTextSlotFadeOut((char *)dialog + 4);
}

void updateTextSlotTimer(void *);

int updateMenuDialog(MenuDialogState *dialog, const unsigned int *input)
{
    int result = -2;
    if (dialog->blinkTimer < 0) {
        if (dialog->blinkTimer < -1)
            dialog->blinkTimer++;
        return -2;
    }
    if (++dialog->blinkTimer >= GT2_DIALOG_BLINK_PERIOD) {
        dialog->blinkTimer = GT2_DIALOG_BLINK_RESET;
        dialog->flags &= ~0x80;
    }
    if (input) {
        unsigned int buttons = input[1];
        if (buttons & 0xa00)
            result = 0;
        if (buttons & 0x500)
            result = -1;
    }
    updateTextSlotTimer((char *)dialog + 4);
    return result;
}
