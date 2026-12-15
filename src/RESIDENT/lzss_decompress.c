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
        __asm__("lwr %0,%1" : "=r"(word) : "m"(*src));
        src++;
        if (!(flags & 1)) {
            *out++ = word;
            remaining--;
        } else {
            int length, distance, extended;
            unsigned char *from;

            __asm__("lwl %0,%1" : "=r"(word) : "m"(src[2]), "0"(word));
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
                    __asm__("lwr %0,0(%1)" : "=r"(word) : "r"(from) : "memory");
                    __asm__("lwl %0,3(%1)" : "=r"(word) : "r"(from), "0"(word) : "memory");
                    length -= 4;
                    __asm__ volatile("swr %0,0(%1)" : : "r"(word), "r"(out) : "memory");
                    __asm__ volatile("swl %0,3(%1)" : : "r"(word), "r"(out) : "memory");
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
