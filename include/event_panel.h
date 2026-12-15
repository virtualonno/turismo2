#ifndef EVENT_PANEL_H
#define EVENT_PANEL_H

#include "race_key_text.h"

struct MenuDrawStyle {
    Vec3 *heading;
    short pad, headingStyle;
    Vec3 *body;
    short reserved, bodyStyle;
    int color;
    short field_14, field_16;
};
struct PanelInfo {
    char pad[65];
    unsigned char type, special;
    unsigned int id;
    char reserved[10];
    short number;
};
void drawEventPanel(struct MenuDrawStyle *, unsigned long *, KeyText *, struct PanelInfo *, int, int, int, int);


extern unsigned int eventPanelDividerColor;
extern unsigned int eventPanelActionTextColor;
extern unsigned int eventPanelHeadingTextColor;
extern unsigned int eventPanelHeadingGradientColor;
extern unsigned int eventPanelSectorTextColor;
extern unsigned int eventPanelLabelColor;
extern unsigned int eventPanelBlackColor;
#endif
