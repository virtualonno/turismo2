#include "crt_format.h"
#include "crt_vsprintf_put_char.h"

static char *s_vsprintf_cursor;

int crt_vsprintf_put_char(int ch)
{
    *s_vsprintf_cursor++ = ch;
    return 0;
}

int crt_vsprintf(char *buf, const char *fmt, void *args)
{
    int len;
    s_vsprintf_cursor = buf;
    len = formatToCallback(crt_vsprintf_put_char, fmt, args);
    buf[len] = 0;
    return len;
}
