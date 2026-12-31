#ifndef MENU_DRAW_H
#define MENU_DRAW_H

#ifdef __cplusplus
extern "C" {
#endif

/* Textured sprite packet returned by menu_alloc_textured_sprite (DR_TPAGE + SPRT, after the OT tag). */
struct TexturedSpritePrim {
    unsigned short tpage;
    unsigned short draw_mode_cmd;
    unsigned int color_code;
    short x, y;
    unsigned char u, v;
    unsigned short clut;
    short w, h;
};

/* Screen-space gradient rectangle passed to drawSemiTransparent*GradientRect. */
struct MenuGradientRect {
    short x, y, w, h;
    unsigned int start_color, end_color;
};

/* Sprite geometry payload returned by ot_alloc_sprite (after OT tag and color). */
struct MenuSpritePrim {
    unsigned short x, y;
    unsigned char u, v;
    unsigned short clut;
    unsigned short width, height;
};

struct MenuSlotItem {
    unsigned char speed;
    unsigned char wave_speed;
    unsigned short delay;
    short shadow_spread;
    short hold;
    short fade_duration;
    signed char item_flags;
    unsigned char line_height;
    short size;
    unsigned char *font_mode;
    int attrs;
    int end_color;
    const char *text;
    unsigned char level;
    short timer __attribute__((aligned(2)));
    short duration;
    short length;
};

struct MenuSlotMenu {
    short x, y;
    struct MenuSlotItem items[3];
    signed char sound;
    char selection;
    short width, height, timer, delay;
    unsigned short flags;
    int reserved, colors[2];
};

struct KeyText;

/* The GPU tile's four coordinate halfwords follow its link and color words. */
unsigned long *menu_alloc_clip(void *ordering_table, unsigned int rgb);
int drawSpacedText(struct KeyText *font, char *text, int x, int y, int spacing);

#ifdef __cplusplus
}
#endif

#endif
