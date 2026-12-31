#ifndef PANEL_LABEL_H
#define PANEL_LABEL_H

#include "race_ui/race_key_text.h"

struct PanelLabel {
    unsigned long *ot;
    KeyText *text;
    short style, fade;
    unsigned int color, mark;
};


void loadPadLevelCalibrations(unsigned char *src);
void drawEventPanelLabel(struct PanelLabel *label, char *name, int width, int x, int y);
#endif
