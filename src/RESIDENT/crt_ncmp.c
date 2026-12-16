#include "crt_ncmp.h"
int crt_strncasecmp(const signed char *lhs, const signed char *rhs, unsigned int count)
{
    if (count != 0) {
        do {
            int left_char = *lhs++;
            int right_char = *rhs++;
            if ((unsigned int)(left_char - 'a') <= 25) {
                left_char = (signed char)(left_char - 32);
            }
            if ((unsigned int)(right_char - 'a') <= 25) {
                right_char = (signed char)(right_char - 32);
            }
            if (left_char != right_char) {
                return left_char - right_char;
            }
            if (left_char == 0) {
                break;
            }
        } while (--count != 0);
    }
    return 0;
}
