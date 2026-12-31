#include "gt2_crt.h"
#include "runtime/crt_format.h"
#include "runtime/heap_block.h"

enum {
    CRT_FORMAT_LENGTH_DEFAULT = 0,
    CRT_FORMAT_LENGTH_SHORT = 1,
    CRT_FORMAT_LENGTH_LONG = 2,
    CRT_FORMAT_LENGTH_LONG_LONG = 3
};

unsigned long long decimalDivisors64[19] = {
    1000000000000000000ULL, 100000000000000000ULL, 10000000000000000ULL, 1000000000000000ULL,
    100000000000000ULL, 10000000000000ULL, 1000000000000ULL, 100000000000ULL,
    10000000000ULL, 1000000000, 100000000, 10000000,
    1000000, 100000, 10000, 1000,
    100, 10, 1,
};
HeapBlock *heapFirstBlock = 0;
unsigned heapTotalBytes = 0;


static int emitFormattedString(int (*emit)(int), int flags, int width, int precision, const char *text)
{
    int trailing = 0;
    int leading = 0;
    int count = 0;
    int length, pad, i;

    length = crt_strlen(text);
    if (precision >= 0 && precision < length)
        length = precision;
    width -= length;
    if (width < 0)
        width = 0;
    if (!(flags & 1))
        leading = width;
    else
        trailing = width;
    pad = flags & 4 ? '0' : ' ';
    for (i = 0; i < leading; i++) {
        if (emit(pad) < 0)
            return -1;
        count++;
    }
    i = 0;
    if (length > 0) {
        const char *p = text;
        do {
            if (emit(*p) < 0)
                return -1;
            p++;
            count++;
        } while (++i < length);
    }
    for (i = 0; i < trailing; i++) {
        if (emit(' ') < 0)
            return -1;
        count++;
    }
    return count;
}

static int emitFormattedNumber(int (*emit)(int), int flags, int width, int precision,
                  char signChar, const char *digits, int length, int base)
{
    char prefix[64];
    int trailing = 0;
    int prefixLength = 0;
    int leading = 0;
    int zeros;
    int i, count;
    int sign = signChar;

    if (width < 0)
        width = 0;
    if (precision < 0)
        precision = 1;
    if (base <= 10) {
        if (sign != '-' && (flags & 2))
            sign = '+';
        if (sign)
            prefix[0] = sign, prefixLength = 1;
    }
    if (flags & 16) {
        if (base >= 8)
            prefix[prefixLength++] = '0';
        if (base >= 16)
            prefix[prefixLength++] = base & 1 ? 'X' : 'x';
    }
    zeros = precision - length;
    if (zeros < 0)
        zeros = 0;
    if (!(length | zeros)) {
        leading = width;
        prefixLength = 0;
    } else {
        i = width - (prefixLength + length) - zeros;
        if (i < 0) {
            zeros += i;
            if (zeros <= 0)
                zeros = length == 0;
        } else if (!(flags & 1)) {
            if (flags & 4)
                zeros += i;
            else
                leading = i;
        } else
            trailing = i;
    }
    i = 0;
    count = 0;
    for (; i < leading; i++) {
        if (emit(' ') < 0)
            return -1;
        count++;
    }
    i = 0;
    if (prefixLength > 0) {
        const char *p = prefix;
        do {
            if (emit(*p) < 0)
                return -1;
            p++;
            count++;
        } while (++i < prefixLength);
    }
    for (i = 0; i < zeros; i++) {
        if (emit('0') < 0)
            return -1;
        count++;
    }
    i = 0;
    if (length > 0) {
        const char *p = digits;
        do {
            if (emit(*p) < 0)
                return -1;
            p++;
            count++;
        } while (++i < length);
    }
    for (i = 0; i < trailing; i++) {
        if (emit(' ') < 0)
            return -1;
        count++;
    }
    return count;
}

static int emitDecimalNumber(int (*emit)(int), int flags, int width, int precision,
                  unsigned long long value, int sign, int decimalPointIndex)
{
    char buf[64];
    int ch;
    int started, digitCount, i, digit;
    unsigned long long divisor;

    if (!decimalPointIndex || precision < 0 || (decimalPointIndex = 18 - precision) < 0)
        decimalPointIndex = 19;
    started = 0;
    digitCount = 0;
    for (i = 0; i < 19; i++) {
        divisor = decimalDivisors64[i];
        digit = 0;
        while (value >= divisor) {
            digit++;
            value -= divisor;
        }
        ch = digit + '0';
        if (started || digit || i == decimalPointIndex) {
            if (i == decimalPointIndex) {
                buf[digitCount++] = ch;
                ch = '.';
            }
            buf[digitCount++] = ch;
            started = 1;
        }
    }
    return emitFormattedNumber(emit, flags, width, precision, (char)sign, buf, digitCount, 10);
}

static int emitOctalNumber(int (*emit)(int), int flags, int width, int precision,
                  unsigned long long value, int sign)
{
    char buf[64];
    int writeIndex = 1, shift = 63, digit;
    char *out = buf + 1;
    char *base = buf;

    buf[0] = sign;
    sign = 0;
    do {
        digit = (value >> shift) & 7;
        if (sign || digit) {
            sign = 1;
            base[writeIndex++] = '0' + digit;
        }
        shift -= 3;
    } while (shift >= 0);
    digit = writeIndex - 1;
    return emitFormattedNumber(emit, flags, width, precision, buf[0], out, digit, 8);
}

static int emitHexNumber(int (*emit)(int), int flags, int width, int precision,
                  unsigned long long value, int conversionSpec)
{
    char buf[64];
    char *out;
    int digitCount = 0, shift, digit;
    int format = conversionSpec;
    int (*output)(int) = emit;
    int started;
    const char *digits = format == 'x' ? "0123456789abcdef" : "0123456789ABCDEF";

    started = 0;
    out = buf;
    for (shift = 60; shift >= 0; shift -= 4) {
        digit = (value >> shift) & 15;
        if (started || digit) {
            started = 1;
            buf[digitCount++] = digits[digit];
        }
    }
    return emitFormattedNumber(output, flags, width, precision, 0, out, digitCount, format == 'X' ? 17 : 16);
}

static unsigned int parseFormatDecimal(void *formatCursor)
{
    const char *p = *(const char **)formatCursor;
    int c = *p;
    unsigned value = 0;
    while (c >= '0' && c <= '9') {
        unsigned scaledValueMinusAsciiZero = value * 10 - '0';
        value = scaledValueMinusAsciiZero + c;
        c = *++p;
    }
    *(const char **)formatCursor = p;
    return value;
}

/* Core printf-style formatter supporting width, precision, zero/left padding,
 * and decimal, octal, hex, char, and string conversions through a char sink. */
unsigned int formatToCallback(int (*emit)(int), const char *fmt, int *args)
{
    int count = 0, flags, width, precision, length, n, escaped;
    const char *start;
    int c;
    char sign;
    long long value;
    unsigned long long magnitude;

    while ((c = *fmt++) != 0) {
        start = fmt;
        escaped = c == '%';
        if (*fmt != '%')
            escaped = 0;
        if (c != '%' || escaped) {
            fmt += escaped;
            if ((*emit)(c))
                return -1;
            count++;
            continue;
        }
        flags = 0;
        for (;; fmt++) {
            c = *fmt;
            switch (*fmt) {
            case '-': flags |= 1; continue;
            case '+': flags |= 2; continue;
            case '0': flags |= 4; continue;
            case ' ': flags |= 8; continue;
            case '#': flags |= 16; continue;
            }
            break;
        }
        width = -1;
        if ((unsigned)(c - '0') < 10) {
            width = parseFormatDecimal(&fmt);
            c = *fmt;
        } else if (c == '*') {
            width = *args++;
            c = *++fmt;
        }
        precision = -1;
        if (c == '.') {
            c = *++fmt;
            if ((unsigned)(c - '0') < 10)
                precision = parseFormatDecimal(&fmt);
            else if (c == '*') {
                width = *args++;
                fmt++;
            }
        }
        switch (*fmt++) {
        case 'h': length = CRT_FORMAT_LENGTH_SHORT; break;
        case 'l': length = CRT_FORMAT_LENGTH_LONG; break;
        case 'L': length = CRT_FORMAT_LENGTH_LONG_LONG; break;
        default: length = CRT_FORMAT_LENGTH_DEFAULT; fmt--; break;
        }
        c = *fmt;
        switch (*fmt++) {
        case 'd': case 'i': case 'u': case 't': case 'o': case 'x': case 'X':
            switch (length) {
            case CRT_FORMAT_LENGTH_SHORT:
                value = (short)*args++;
                magnitude = value & 0xffff;
                break;
            case CRT_FORMAT_LENGTH_LONG_LONG:
                value = *(long long *)args;
                args += 2;
                magnitude = value;
                break;
            default:
                value = *args++;
                magnitude = value & 0xffffffffU;
                break;
            }
            sign = 0;
            if (value < 0 && (c == 'd' || c == 'i' || c == 't')) {
                magnitude = -value;
                sign = '-';
            }
            switch ((char)c) {
            case 'd': case 'u':
                n = emitDecimalNumber(emit, flags, width, precision, magnitude, sign, 0);
                break;
            case 't':
                n = emitDecimalNumber(emit, flags, width, precision, magnitude, sign, 1);
                break;
            case 'i': case 'o':
                n = emitOctalNumber(emit, flags, width, precision, magnitude, sign);
                break;
            case 'x': case 'X':
                n = emitHexNumber(emit, flags, width, precision, magnitude, c);
                break;
            default: n = 0;
            }
            if (n < 0)
                return -1;
            count += n;
            break;
        case 'E': case 'G': case 'e': case 'f': case 'g':
            if (length < 2)
                args++;
            else if (length < 3)
                args += sizeof(double) / sizeof(*args);
            else
                args += sizeof(long double) / sizeof(*args);
            break;
        case 'n': case 'p':
            args++;
            break;
        case 'c':
            if ((*emit)((char)*args) < 0)
                return -1;
            args++;
            count++;
            break;
        case 's':
            n = emitFormattedString(emit, flags, width, precision, (char *)*args);
            args++;
            if (n < 0)
                return -1;
            count += n;
            break;
        default:
            fmt = start;
        }
    }
    return count;
}

void initBlockHeap(HeapBlock *base, unsigned size)
{
    heapFirstBlock = base;
    heapTotalBytes = size;
    if (size < sizeof(HeapBlock))
        size = 0;
    else
        size -= sizeof(HeapBlock);
    heapFirstBlock->prev = 0;
    heapFirstBlock->next = 0;
    heapFirstBlock->size = size;
    heapFirstBlock->flag = 0;
}
