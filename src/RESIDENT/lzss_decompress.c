#include "psx_intrinsics.h"

void *lzss_decompress(void *dest, const unsigned char *src, int remaining)
{
    unsigned char *out = dest;
    int flags = 0, bit = 0;
    unsigned int word;

    while (remaining > 0) {
        if (!bit)
            flags = *src++;
        else
            flags >>= 1;
        PSX_LWR_MEM(word, *src);
        src++;
        if (!(flags & 1)) {
            *out++ = word;
            remaining--;
        } else {
            int length, distance, extended;
            unsigned char *from;

            PSX_LWL_MEM(word, src[2]);
            src++;
            length = word & 255;
            distance = word >> 8;
            extended = distance & 128;
            distance &= 127;
            if (extended) {
                distance <<= 8;
                distance |= (word >> 16) & 255;
                src++;
            }
            length += 3;
            distance++;
            remaining -= length;
            if (remaining < 0)
                length += remaining;
            from = out - distance;
            if (distance >= 4) {
                while (length >= 4) {
                    PSX_READ_U32_UNALIGNED(word, from);
                    length -= 4;
                    PSX_WRITE_U32_UNALIGNED(word, out);
                    from += 4;
                    out += 4;
                }
            }
            while (length) {
                length--;
                *out++ = *from++;
            }
        }
        bit = (bit + 1) & 7;
    }
    return dest;
}
