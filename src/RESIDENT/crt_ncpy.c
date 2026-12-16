#include "crt_string.h"
#include <memory.h>
#include "crt_ncpy.h"


char *crt_strncpy_no_pad(char *dst, const char *src, int limit)
{
    unsigned int byte_limit = limit;
    unsigned int copy_length = crt_strlen(src) + 1;
    if (copy_length > byte_limit)
        copy_length = byte_limit;
    bcopy(src, dst, copy_length);
    return dst;
}
