#ifndef ROUNDED_END_BOX_H
#define ROUNDED_END_BOX_H


#ifdef __cplusplus
extern "C" {
#endif

typedef struct RoundedEndBox {
    unsigned int color;
    short x, y, w, h;
} RoundedEndBox;

void DrawRoundedEndBox(unsigned long *ot, RoundedEndBox *box, int end_cap_scale);

#ifdef __cplusplus
}
#endif

#endif
