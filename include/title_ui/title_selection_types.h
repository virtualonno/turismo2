#ifndef TITLE_SELECTION_TYPES_H
#define TITLE_SELECTION_TYPES_H

#include "title/title_bytes.h"

struct TitleSelection { int kind; struct TitleCode code; struct TitleBytes info; };

typedef struct { int held, pressed, released, repeat; } TitleSlotButtons;


struct TitleInput;
struct TitleBindingIcon;

struct TitleBindingIcon *title_lookup_binding_icon(int id);
void title_mark_selection_inactive(struct TitleSelection *selection);
void title_build_selection_from_input(struct TitleSelection *out, struct TitleInput *input, int n);
void title_store_selection_in_settings(struct TitleSelection *sel, int n);
int title_handle_selection_buttons(struct TitleSelection *sel, TitleSlotButtons *buttons, int row);
#endif
