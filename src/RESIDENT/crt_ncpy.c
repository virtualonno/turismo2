#include <memory.h>

extern int crt_strlen(int text);

char *crt_strncpy_no_pad(char *dst, const char *src, int limit)
{
    unsigned int byte_limit = limit;
    unsigned int copy_length = crt_strlen((int)src) + 1;
    if (copy_length > byte_limit)
        copy_length = byte_limit;
    bcopy(src, dst, copy_length);
    return dst;
}
