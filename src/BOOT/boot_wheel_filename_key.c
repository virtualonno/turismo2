#include "boot_wheel_filename_key.h"

#define WHEEL_CODE(a, b) ((a) | ((b) << 8))

static unsigned short boot_wheel_prefix_codes[] = {
    WHEEL_CODE('b', 'b'), WHEEL_CODE('b', 'r'), WHEEL_CODE('d', 'u'),
    WHEEL_CODE('e', 'n'), WHEEL_CODE('f', 'a'), WHEEL_CODE('o', 'z'),
    WHEEL_CODE('r', 'a'), WHEEL_CODE('s', 'p'), WHEEL_CODE('y', 'o'), 0
};

/* Combine the two-character prefix table ordinal, decimal digits at positions 2 through 4, type derived from position 6, and the character at position 7. Types '4', '5' and '6' map to 1, 2 and 3 respectively. */
unsigned int boot_pack_wheel_filename_key(char *s)
{
    unsigned int result = 0;
    int code = s[0] | (s[1] << 8);
    int entry, i, number, type;

    for (i = 0; (entry = boot_wheel_prefix_codes[i]) != 0; i++) {
        if (entry == code)
            break;
    }
    code = i;
    number = (s[2] - '0') * 100;
    number += (s[3] - '0') * 10;
    number += s[4] - '0';
    switch (s[6]) {
    case '4': type = 1; break;
    case '5': type = 2; break;
    case '6': type = 3; break;
    default: type = 0; break;
    }
    result = (result << 4) | code;
    result = (result << 12) | number;
    result = (result << 3) | type;
    return (result << 13) | s[7];
}
