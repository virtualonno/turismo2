#include "crt_string.h"
#include <strings.h>


char *crt_strcat(char *dest, const char *src)
{
    strcpy(dest + crt_strlen(dest), src);
    return dest;
}
