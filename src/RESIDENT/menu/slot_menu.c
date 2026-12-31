#include "menu/menu_draw.h"
#include "gt2_config.h"
#include "gt2_timing.h"
#include "render/gradient_rect.h"
#include "menu/key_box.h"
#include "race_ui/race_key_text.h"
#include "render/resident_render_api.h"
#include "../resident_internal.h"
typedef struct MenuSlot { short attempts[19]; short itemTimer; } MenuSlot;
typedef struct MenuSlotSet { MenuSlot slots[3]; unsigned char slot_set_state[4]; char sound; char selection; unsigned char slot_selection_state[4]; short timer; short delay; unsigned short flags; } MenuSlotSet;

struct MenuChoiceItem {
    unsigned char slot_item_state[10];
    signed char textSlotOverride;
    unsigned char slot_item_text_state[21];
    unsigned char level;
    char tail[7];
};
enum {
    SLOT_MENU_FLAGS_SHORT = 0,
    SLOT_MENU_FLAGS_TALL = 2,
    SLOT_MENU_FLAGS_WIDE = 4,
    SLOT_MENU_FLAGS_LARGE = 6
};

struct SlotMenu {
    short x, y;
    struct MenuChoiceItem items[3];
    signed char sound;
    unsigned char selection;
    short width, height, timer, delay;
    unsigned short flags;
    int reserved, colors[2];
};
struct SlotMenuSource {
    short x, y;
    int items[3];
    int attrs[2], colors[2];
    unsigned short flags;
    signed char textSlotOverride;
    unsigned short textStyleOption;
    int textStyleParameter;
    signed char sound;
};
struct MenuSlotStyle {
    unsigned char slot_style_state[11];
    unsigned char textStyleOption;
    short size;
    int textStyleParameter, attrs;
    int color;
};
static int s_slot_button_black = 0;
static struct MenuSlotStyle s_slot_menu_text_style = {
    { 0x80, 0x02, GT2_FADE_OUT_FRAMES, 0x00, 0x20, 0x00, GT2_REFRESH_HZ, 0x00, GT2_THIRD_SECOND_FRAMES, 0x00, 0x02 },
    0x01,
    72,
    0,
    815328,
    0x00ffffff,
};
/* Initialize a choice label and apply the source override shared by both choices. */
static __inline__ void setup_slot(struct MenuChoiceItem *item, struct MenuSlotStyle *style, struct SlotMenuSource *src, int value)
{
    int field;
    initTextSlot((struct SlotItem *)item, (struct SlotStyle *)style, (char *)value);
    field = src->textSlotOverride;
    item->textSlotOverride = field;
}
struct SlotButton {
    short x, y;
    struct MenuChoiceItem item;
    unsigned short flags;
    unsigned short width, height;
    short timer;
    int color, base;
};

/* Draw the centered button and its label, or shrink the background during the closing animation. */
void slot_button_draw(struct SlotButton *button, unsigned long *ot, KeyText *keyText)
{
    KeyRect box;
    struct GradientRect gradient;
    int white, color;
    enum { fade_frames = GT2_FADE_FRAMES };
    unsigned long *backgroundOt = ot + 2;
    int level = 127;
    int offset = -2;
    unsigned short flags = button->flags;
    int left = button->x - (button->width >> 1);
    int timer, bottom, fade, width;
    KeyRect *rect;
    struct MenuChoiceItem *item;

    if (flags & 4)
        offset = -4;
    timer = button->timer;
    if (timer < 0) {
        if (timer < -1) {
            timer += fade_frames + 1;
            width = button->width;
            width -= width * timer / fade_frames;
            color = menu_interpolate_color((unsigned char *)&button->color, (unsigned char *)&s_slot_button_black, timer, fade_frames);
            gradient.x = button->x - (width >> 1);
            gradient.w = width;
            gradient.y = button->y;
            gradient.h = button->height;
            gradient.left = color;
            gradient.right = color;
            drawSemiTransparentGradientRect(ot, &gradient);
            gpu_alloc_draw_mode(ot, 32);
        }
        return;
    }
    if (timer < fade_frames)
        level = timer * 127 / fade_frames;
    bottom = button->y + button->height;
    color = level | level << 8 | level << 16;
    box.x = gradient.x = left;
    box.y = gradient.y = button->y;
    box.w = gradient.w = button->width;
    box.h = gradient.h = button->height;
    DrawColoredBox(ot, color, &box);
    gradient.left = button->base;
    gradient.right = s_slot_button_black;
    drawSemiTransparentGradientRect(backgroundOt, &gradient);
    gpu_alloc_draw_mode(ot, 512);
    item = &button->item;
    item->level = level;
    drawTextSlot(item, ot, left + (button->width >> 1), bottom + offset, keyText);
    ot++;
    fade = 0;
    if (button->timer >= fade_frames) {
        fade = fade_frames * 5 - (button->timer - fade_frames) * 4;
        if (fade < 0)
            fade = 0;
    }
    level = 128;
    if (flags & 0x80)
        level = 255;
    white = level | level << 8 | level << 16;
    color = menu_interpolate_color((unsigned char *)&button->color, (unsigned char *)&white, fade, fade_frames * 5);
    timer = fade_frames - button->timer;
    if (timer < 0)
        timer = 0;
    color = menu_interpolate_color((unsigned char *)&color, (unsigned char *)&s_slot_button_black, timer, fade_frames);
    rect = menu_alloc_clip(ot, color);
    rect->x = left;
    rect->y = button->y;
    rect->w = button->width;
    rect->h = button->height;
    gpu_alloc_draw_mode(ot, 544);
}

/* Initialize a hidden prompt and two choices. Size flags 0, 2, 4 and 6 select 80x12, 96x12, 96x24 and 128x24 buttons respectively. */
void slot_menu_init(struct SlotMenu *menu, struct SlotMenuSource *src, int selected)
{
    struct MenuSlotStyle *style;
    int width, height;
    int textStyleOption = src->textStyleOption;
    int textStyleParameter = src->textStyleParameter;
    menu->x = src->x;
    menu->y = src->y;
    switch (src->flags & 6) {
    case SLOT_MENU_FLAGS_WIDE: width = 96; height = 24; break;
    case SLOT_MENU_FLAGS_TALL: width = 96; height = 12; break;
    case SLOT_MENU_FLAGS_LARGE: width = 128; height = 24; break;
    case SLOT_MENU_FLAGS_SHORT: default: width = 80; height = 12; break;
    }
    menu->width = width;
    menu->height = height;
    style = &s_slot_menu_text_style;
    style->textStyleParameter = textStyleParameter;
    style->textStyleOption = textStyleOption;
    style->attrs = src->attrs[0];
    style->size = 200;
    if (src->attrs[0] & 0x02000000) style->size = 233;
    initTextSlot((struct SlotItem *)&menu->items[0], (struct SlotStyle *)style, (char *)src->items[0]);
    style->attrs = src->attrs[1];
    style->size = 192;
    if (src->attrs[1] & 0x02000000) style->size = 225;
    setup_slot(&menu->items[1], style, src, src->items[1]);
    setup_slot(&menu->items[2], style, src, src->items[2]);
    menu->sound = src->sound;
    menu->selection = selected != 0;
    menu->flags = src->flags;
    menu->colors[0] = src->colors[0];
    menu->colors[1] = src->colors[1];
    menu->timer = -1;
    menu->delay = 0;
}

void slot_menu_open(struct SlotMenu *menuData)
{
    struct SlotMenu *menu = menuData;

    startTextSlotReveal((struct SlotItem *)&menu->items[0], 60);
    startTextSlotReveal((struct SlotItem *)&menu->items[1], -1);
    startTextSlotReveal((struct SlotItem *)&menu->items[2], -1);
    menu->timer = 0;
    menu->delay = 0;
    menu->flags |= 0x80;
}

/* Hide the menu immediately and disable all three item timers. */
void slot_menu_hide(MenuSlotSet *set)
{
    set->timer = -1;
    set->delay = 0;
    set->slots[0].itemTimer = -1;
    set->slots[1].itemTimer = -1;
    set->slots[2].itemTimer = -1;
}

/* Start the exit countdown and fade out the prompt and both choices. */
void slot_menu_begin_close(struct SlotSet *set)
{
    MenuSlotSet *menuSet = (MenuSlotSet *)set;
    menuSet->timer = GT2_EXIT_DELAY_FRAMES;
    startTextSlotFadeOut(&menuSet->slots[0].attempts[2]);
    startTextSlotFadeOut(&menuSet->slots[1].attempts[2]);
    startTextSlotFadeOut(&menuSet->slots[2].attempts[2]);
}

/* Advance animation and process optional input. Return the confirmed choice, -1 for cancel, -2 for no action or -3 for a selection change. */
int slot_menu_update(MenuSlotSet *set, unsigned int *input)
{
    enum { interval = GT2_FADE_FRAMES };
    int result = -2;
    int selection, previous;
    unsigned int buttons;
    if (set->timer < 0) {
        if (set->timer < -1)
            set->timer++;
        updateTextSlotTimer((struct SlotItem *)&set->slots[0].attempts[2]);
        return -2;
    }
    if (++set->timer >= interval * 6) {
        set->timer = interval;
        set->flags &= ~0x80;
    }
    if (set->delay > 0)
        set->delay--;
    if (input) {
        buttons = input[1];
        selection = set->selection;
        if (buttons & 0x500) {
            result = -1;
            if (set->flags & 8)
                slot_menu_begin_close(set);
        } else if (buttons & 0xa00) {
            result = selection;
            if (set->flags & 8)
                slot_menu_begin_close(set);
        } else {
            previous = selection;
            if (buttons & 4)
                selection = 0;
            if (buttons & 8)
                selection = 1;
            if (selection != previous) {
                result = -3;
                if (set->timer >= interval)
                    set->timer = interval;
                set->delay = interval / 2;
                set->flags |= 0x80;
                if (set->sound >= 0)
                    play_menu_sfx(set->sound);
            }
            set->selection = selection != 0;
        }
    }
    updateTextSlotTimer((struct SlotItem *)&set->slots[0].attempts[2]);
    updateTextSlotTimer((struct SlotItem *)&set->slots[1].attempts[2]);
    updateTextSlotTimer((struct SlotItem *)&set->slots[2].attempts[2]);
    return result;
}

static int s_slot_menu_black = 0;
/* Draw the prompt, paired choices and sliding selection highlight. Closing shrinks the selected background while retaining the prompt. */
void slot_menu_draw(struct SlotMenu *menu, unsigned long *ot, KeyText *keyText)
{
    enum { slot_fade_frames = GT2_FADE_FRAMES, slot_shrink_frames = GT2_FADE_OUT_FRAMES, slot_slide_frames = GT2_TENTH_SECOND_FRAMES };
    KeyRect box;
    struct GradientRect gradient;
    int white, color;
    int level = 127, width = 0;
    int topOffset = -2, bottomOffset = -2;
    unsigned short flags = menu->flags;
    unsigned long *backgroundOt = ot + 2;
    struct MenuChoiceItem *item;
    int frame;
    int timer, left, right, y, bottom, highlightFade;
    KeyRect *rect;
    if (flags & 4) { topOffset = -4; bottomOffset = -4; }
    frame = menu->timer;
    if (frame < 0) {
        if (frame < -1) {
            timer = frame + slot_shrink_frames + 1;
            left = menu->x + ((unsigned short)menu->width >> 1);
            if (!*(signed char *)&menu->selection) left -= (unsigned short)menu->width;
            width = (unsigned short)menu->width - (unsigned short)menu->width * timer / slot_shrink_frames;
            color = menu_interpolate_color((unsigned char *)&menu->colors[0], (unsigned char *)&s_slot_menu_black, timer, slot_shrink_frames);
            gradient.x = left - (width >> 1);
            gradient.w = width;
            gradient.y = menu->y;
            gradient.h = menu->height;
            gradient.left = color;
            gradient.right = color;
            drawSemiTransparentGradientRect(ot, &gradient);
            gpu_alloc_draw_mode(ot, 32);
            drawTextSlot(&menu->items[0], ot, menu->x, menu->y + topOffset, keyText);
        }
        return;
    }
    if (frame < slot_fade_frames) {
        timer = slot_fade_frames - frame;
        level = frame * 127 / slot_fade_frames;
        width = ((unsigned short)menu->width << 1) * timer / slot_fade_frames;
    }
    if (flags & 1) width = -width;
    color = level | level << 8 | level << 16;
    right = menu->x + width;
    left = right - (unsigned short)menu->width;
    y = menu->y;
    bottom = y + (unsigned short)menu->height;
    box.y = gradient.y = y;
    box.w = gradient.w = menu->width;
    box.h = gradient.h = menu->height;
    box.x = left;
    DrawColoredBox(ot, color, &box);
    box.x = right;
    DrawColoredBox(ot, color, &box);
    gradient.left = menu->colors[1];
    gradient.right = s_slot_menu_black;
    gradient.x = left;
    drawSemiTransparentGradientRect(backgroundOt, &gradient);
    gradient.x = right;
    drawSemiTransparentGradientRect(backgroundOt, &gradient);
    gpu_alloc_draw_mode(ot, 512);
    drawTextSlot(&menu->items[0], ot, menu->x, y + topOffset, keyText);
    item = &menu->items[1];
    item->level = level;
    drawTextSlot(item, ot, left + ((unsigned short)menu->width >> 1), bottom + bottomOffset, keyText);
    item = &menu->items[2];
    item->level = level;
    drawTextSlot(item, ot, right + ((unsigned short)menu->width >> 1), bottom + bottomOffset, keyText);
    ot++;
    highlightFade = 0;
    if (menu->timer >= slot_fade_frames) {
        highlightFade = slot_fade_frames * 5 - (menu->timer - slot_fade_frames) * 4;
        if (highlightFade < 0) highlightFade = 0;
    }
    level = 128;
    if (flags & 128) level = 255;
    white = level | level << 8 | level << 16;
    color = menu_interpolate_color((unsigned char *)&menu->colors[0], (unsigned char *)&white, highlightFade, slot_fade_frames * 5);
    timer = slot_fade_frames - menu->timer;
    if (timer < 0) timer = 0;
    color = menu_interpolate_color((unsigned char *)&color, (unsigned char *)&s_slot_menu_black, timer, slot_fade_frames);
    rect = menu_alloc_clip(ot, color);
    rect->x = left;
    if (*(signed char *)&menu->selection) rect->x = right;
    rect->y = y;
    rect->w = menu->width;
    rect->h = menu->height;
    width = (unsigned short)menu->width * menu->delay / slot_slide_frames;
    if (menu->delay > 0) {
        gradient.y = y;
        gradient.w = width;
        gradient.h = menu->height;
        gradient.x = right;
        gradient.left = color;
        gradient.right = s_slot_menu_black;
        if (*(signed char *)&menu->selection) {
            gradient.x = right - width;
            gradient.left = s_slot_menu_black;
            gradient.right = color;
        }
        drawSemiTransparentGradientRect(ot, &gradient);
    }
    gpu_alloc_draw_mode(ot, 544);
}
