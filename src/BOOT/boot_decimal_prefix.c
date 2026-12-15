#include "boot_decimal_prefix.h"

int boot_parse_decimal_prefix(char *s)
{
    int c;
    int n = 0;

    while ((unsigned)((c = *s++) - '0') < 10)
        n = n * 10 + (c - '0');
    return n;
}
