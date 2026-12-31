#ifndef TITLE_US_ARCADE_VARIANT_H
#define TITLE_US_ARCADE_VARIANT_H

#include "title_ui/title_selection_types.h"

typedef struct {
    short a;
    short b;
    short c;
    short d;
} TitleSlotIds;

void title_deactivate_slot_cursor(TitleSlotIds *p);
int title_handle_slot_buttons(TitleSlotIds *slots, TitleSlotButtons *buttons);

#endif
