#include <strings.h>

extern int crt_strlen(int text);

char *crt_strcat(char *dest, const char *src)
{
    strcpy(dest + crt_strlen((int)dest), src);
    return dest;
}
