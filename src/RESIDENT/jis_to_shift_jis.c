#include "jis_to_shift_jis.h"

unsigned int jis_to_shift_jis(int jis)
{
    int cell = jis & 255;
    int shift_jis_base = (((jis & 0xff00) + 0x2100) >> 1) ^ 0xa000;

    if (!(jis & 0x100))
        shift_jis_base -= 2;
    else
        shift_jis_base = shift_jis_base + 32 - (cell < 96);
    return shift_jis_base + cell;
}
