#ifndef GTMENU_PANEL_CURSOR_H
#define GTMENU_PANEL_CURSOR_H

struct GTMenuScene;

typedef struct MenuCursor {
    short drawX;
    short drawY;
    signed char state;
    signed char moveDir;
    signed char inputDir;
    short prevX;
    short prevY;
    short x;
    short y;
    int vx;
    int vy;
    int fx;
    int fy;
    signed char frame;
    short *target;
} MenuCursor;

#ifdef __cplusplus
extern "C" {
#endif

void gtmenu_configure_panel(struct GTMenuScene *panel, int model_id, int base_car_id, int color,
                            int garage_index, int use_wheels, int wheel_code, int garage_value);
void gtmenu_refresh_cursor_target(MenuCursor *cursor);
void gtmenu_set_cursor_target(MenuCursor *cursor, short *target);

#ifdef __cplusplus
}
#endif

#endif
