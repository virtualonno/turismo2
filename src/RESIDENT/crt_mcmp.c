#include "crt_memcmp.h"

int crt_memcmp(const unsigned char *lhs, const unsigned char *rhs, int count) {
    if (count != 0) {
        do {
            unsigned int left_byte = *lhs++;
            unsigned int right_byte = *rhs++;
            if (left_byte < right_byte) {
                return -1;
            }
            if (right_byte < left_byte) {
                return 1;
            }
        } while (--count != 0);
    }
    return 0;
}
