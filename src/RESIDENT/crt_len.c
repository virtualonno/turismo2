#include "crt_string.h"
int crt_strlen(const char *text)
{
    const char *p = text;
    int len = -1;
    int current_char;
    do {
        current_char = *p++;
        len++;
    } while (current_char);
    return len;
}
