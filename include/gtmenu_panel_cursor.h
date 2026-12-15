#ifndef GTMENU_PANEL_CURSOR_H
#define GTMENU_PANEL_CURSOR_H

struct GtMenuPanel;

typedef struct {
    unsigned short field_0x0;
    unsigned char pad_0x2[38];
    unsigned int field_0x28;
    unsigned char pad_0x2c[4];
    unsigned int field_0x30;
} GtMenuType5Record;

typedef struct MenuCursor {
    short drawX;
    short drawY;
    signed char state;
    signed char moveDir;
    signed char inputDir;
    char pad7;
    short prevX;
    short prevY;
    short x;
    short y;
    int vx;
    int vy;
    int fx;
    int fy;
    signed char unk20;
    char pad21[3];
    short *target;
} MenuCursor;

void gtmenu_configure_panel(struct GtMenuPanel *panel, int a, int b, int c, int d, int e, int f, int g);
int GTMenuGetCursorReturnTarget();
void gtmenu_set_type5_record(GtMenuType5Record *arg1);
void gtmenu_refresh_cursor_target(MenuCursor *cursor);
void gtmenu_set_cursor_target(MenuCursor *cursor, short *target);

#endif
