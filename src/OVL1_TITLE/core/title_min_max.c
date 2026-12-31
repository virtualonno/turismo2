#include "menu/menu_color.h"

int GTMenuMaxOfThree(int a, int b, int c)
{
    if (a > b) {
        if (c > a)
            return c;
    } else {
        if (c > b)
            return c;
        return b;
    }
    return a;
}

int GTMenuMinOfThree(int a, int b, int c)
{
    if (a < b) {
        if (c < a)
            return c;
    } else {
        if (c < b)
            return c;
        return b;
    }
    return a;
}
