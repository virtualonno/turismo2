#include "gt2_config.h"
#include "gt2_timing.h"
#include "text_draw.h"
#include "fade_tri.h"
#include "menu_dialog_state.h"
#include "menu_slider_reset_state.h"
#include "resident_internal.h"



typedef struct FadeTri FadeTri;

void *gpu_alloc_flat_triangle(void *ot, long color);

/* Restore the minimum value and disable slider input and drawing. */
void resetMenuSlider(MenuSliderResetState *slider)
{
    slider->currentValue = slider->minimumValue;
    slider->blinkTimer = -1;
}

void play_menu_sfx(int index);

/* Clamp directional changes to the slider range and play the configured sound on change. Return the confirmed value, -1 for cancel, or -2 while pending. */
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
                play_menu_sfx(slider[13]);
            slider[2] = value;
        }
    }
    return result;
}

void drawMenuSlider(void *sliderState, unsigned long *ot, void *textContext)
{
    struct MenuSliderDrawState {
        short x, y, value, min, max;
        unsigned char _unk_0x0a[2];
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

static char gMenuDialogPartSettings[28] = {
    0x80, 0x02, GT2_FADE_FRAMES, 0x00, 0x20, 0x00, GT2_REFRESH_HZ, 0x00, GT2_THIRD_SECOND_FRAMES, 0x00, 0x02, 0x01, 0xe1, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0xe0, 0xe0, 0xe0, 0x00, 0xff, 0xff, 0xff, 0x00,
};
extern void initTextSlot(struct SlotItem *slot, struct SlotStyle *style, char *text);

void initMenuDialog(void *dialogStorage, void *configData)
{
    struct Input {
        unsigned short x, y;
        int arg, partColor, highlightColor, baseColor;
        unsigned char flags;
        signed char textSlotOverride;
        unsigned char textStyleOption;
        int textStyleParameter;
    } *src = configData;
    struct MenuDialogPart {
        unsigned char _unk_0x00[10];
        unsigned char textSlotOverride;
        char rest[29];
    } *part;
    struct MenuDialogLayout {
        unsigned short x, y;
        struct MenuDialogPart part;
        short flags, width, height, blinkTimer;
        int highlightColor, baseColor;
    } *dst = dialogStorage;
    struct MenuDialogPartSettings {
        unsigned char _unk_0x00[11];
        unsigned char textStyleOption;
        unsigned char _unk_0x0c[4];
        int textStyleParameter, partColor;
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
    settings->textStyleParameter = src->textStyleParameter;
    settings->textStyleOption = src->textStyleOption;
    settings->partColor = src->partColor;
    part = &dst->part;
    initTextSlot(part, settings, src->arg);
    value = src->textSlotOverride;
    part->textSlotOverride = value;
    dst->flags = src->flags;
    dst->highlightColor = src->highlightColor;
    dst->baseColor = src->baseColor;
    dst->blinkTimer = -1;
}

extern void startTextSlotReveal(struct SlotItem *slot, int duration);

/* Begin the text reveal, restart the blink timer and return the flags with the opening bit set. */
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

/* Mark both the dialog timer and embedded text slot inactive. */
void resetMenuDialog(MenuDialogState *dialog)
{
    dialog->blinkTimer = -1;
    dialog->partState = -1;
}

void startTextSlotFadeOut(void *arg);

/* Start the text fade-out and set the dialog close delay. */
void startMenuDialogClose(MenuDialogState *dialog)
{
    dialog->blinkTimer = GT2_DIALOG_CLOSE_DELAY_FRAMES;
    startTextSlotFadeOut((char *)dialog + 4);
}

void updateTextSlotTimer(void *);

/* Advance dialog timing and return 0 for confirm, -1 for cancel or -2 while pending. Cancel takes precedence over confirm. */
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
