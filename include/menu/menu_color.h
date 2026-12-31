#ifndef MENU_COLOR_H
#define MENU_COLOR_H

#ifdef __cplusplus
extern "C" {
#endif

int GTMenuMaxOfThree(int a, int b, int c);
int GTMenuMinOfThree(int a, int b, int c);
void GTMenuConvertRGB555ToHSV(unsigned short col, short *hsv);

#ifdef __cplusplus
}
#endif

#endif
