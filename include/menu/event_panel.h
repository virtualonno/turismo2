#ifndef EVENT_PANEL_H
#define EVENT_PANEL_H

#include "race_ui/race_key_text.h"

struct MenuDrawStyle {
    Vec3 *heading;
    short headingSize, headingStyle;
    Vec3 *body;
    short bodySize, bodyStyle;
    int color;
    short marginX, marginY;
};
struct PanelInfo {
    char name[64];
    unsigned char race_mode;
    unsigned char type, special;
    unsigned int id;
    char reserved[10];
    short number;
};

struct PanelLabel {
    unsigned long *ot;
    KeyText *text;
    short style, fade;
    unsigned int color, mark;
};

void drawEventPanelLabel(struct PanelLabel *label, char *name, int width, int x, int y);

void drawEventPanel(struct MenuDrawStyle *, unsigned long *, KeyText *, struct PanelInfo *, int, int, int, int);

extern unsigned int eventPanelDividerColor;
extern unsigned int eventPanelActionTextColor;
extern unsigned int eventPanelHeadingTextColor;
extern unsigned int eventPanelHeadingGradientColor;
extern unsigned int eventPanelSectorTextColor;
extern unsigned int eventPanelLabelColor;
extern unsigned int eventPanelBlackColor;
#endif
