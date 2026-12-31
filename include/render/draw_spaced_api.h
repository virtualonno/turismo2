#ifndef DRAW_SPACED_API_H
#define DRAW_SPACED_API_H

#include "race_ui/race_key_text.h"

#ifdef __cplusplus
extern "C" {
#endif
int drawSpacedTextRightAligned(KeyText *text, char *str, int x, int y, int spacing);

#ifdef __cplusplus
}
#endif

#endif
