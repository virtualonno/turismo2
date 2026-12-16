#include "psx_intrinsics.h"
#include "libgcc_division.h"

void (*g_runtime_ctor_list[2])(void);

typedef unsigned int DivWord;
typedef unsigned int DivDouble __attribute__((mode(DI)));
typedef int SignedDivDouble __attribute__((mode(DI)));
typedef union {
    DivDouble value;
    struct { DivWord lo, hi; } words;
} DivPair;
extern const unsigned char g_libgcc_clz_table[256];

#define count_leading_zeros(count, value) do { \
    DivWord d = (value); \
    unsigned byte_shift = d < 65536 ? (d < 256 ? 0 : 8) : (d < 0x1000000 ? 16 : 24); \
    (count) = 32 - (g_libgcc_clz_table[d >> byte_shift] + byte_shift); \
} while (0)

#define udiv_qrnnd(quot, rem, n1, n0, d) do { \
    DivWord dh = (d) >> 16, dl = (d) & 65535; \
    DivWord qh, ql, rh, rl, m; \
    qh = n1 / dh; \
    rh = n1 % dh; \
    m = qh * dl; \
    rh = (rh << 16) | (n0 >> 16); \
    if (rh < m) { \
        --qh; \
        rh += d; \
        if (rh >= d && rh < m) { \
            --qh; \
            rh += d; \
        } \
    } \
    rh -= m; \
    ql = rh / dh; \
    rl = rh % dh; \
    m = ql * dl; \
    rl = (rl << 16) | (n0 & 65535); \
    if (rl < m) { \
        --ql; \
        rl += d; \
        if (rl >= d && rl < m) { \
            --ql; \
            rl += d; \
        } \
    } \
    rl -= m; \
    (quot) = (qh << 16) | ql; \
    (rem) = rl; \
} while (0)

static __inline__ DivDouble div_magnitude(DivDouble numerator, DivDouble denominator)
{
    DivPair n, d, q;
    DivWord m1, m0, d0, d1, n0, n1, n2, q0, q1, shift, back;
    n.value = numerator;
    d.value = denominator;
    d0 = d.words.lo;
    d1 = d.words.hi;
    n0 = n.words.lo;
    n1 = n.words.hi;
    if (d1 == 0) {
        if (d0 > n1) {
            count_leading_zeros(shift, d0);
            if (shift) {
                d0 <<= shift;
                n1 = (n1 << shift) | (n0 >> (32 - shift));
                n0 <<= shift;
            }
            udiv_qrnnd(q0, n0, n1, n0, d0);
            q1 = 0;
        } else {
            if (!d0) d0 = 1U / d0;
            count_leading_zeros(shift, d0);
            if (!shift) {
                n1 -= d0;
                q1 = 1;
            } else {
                back = 32 - shift;
                d0 <<= shift;
                n2 = n1 >> back;
                n1 = (n1 << shift) | (n0 >> back);
                n0 <<= shift;
                udiv_qrnnd(q1, n1, n2, n1, d0);
            }
            udiv_qrnnd(q0, n0, n1, n0, d0);
        }
    } else {
        if (d1 > n1) q0 = 0;
        else {
            count_leading_zeros(shift, d1);
            if (!shift) {
                if (n1 > d1 || n0 >= d0) q0 = 1;
                else q0 = 0;
            } else {
                back = 32 - shift;
                d1 = (d1 << shift) | (d0 >> back);
                d0 <<= shift;
                n2 = n1 >> back;
                n1 = (n1 << shift) | (n0 >> back);
                n0 <<= shift;
                udiv_qrnnd(q0, n1, n2, n1, d1);
                /* Form both product words for the quotient correction. */
                MIPS_MULTU_HILO(m1, m0, q0, d0);
                if (m1 > n1 || (m1 == n1 && m0 > n0)) {
                    DivWord borrow_lo = m0 - d0;
                    --q0;
                    m1 = m1 - d1 - (borrow_lo > m0);
                    m0 = borrow_lo;
                }
            }
        }
        q1 = 0;
    }
    q.words.lo = q0;
    q.words.hi = q1;
    return q.value;
}

static __inline__ DivDouble div_negate(DivDouble x)
{
    DivPair u, v;
    u.value = x;
    v.words.lo = -u.words.lo;
    v.words.hi = -u.words.hi - (v.words.lo != 0);
    return v.value;
}

SignedDivDouble __divdi3(SignedDivDouble numerator, SignedDivDouble denominator)
{
    int negative = 0;
    DivPair n, d, q;
    n.value = numerator;
    d.value = denominator;
    if ((int)n.words.hi < 0) {
        negative = -1;
        n.value = div_negate(n.value);
    }
    if ((int)d.words.hi < 0) {
        negative = ~negative;
        d.value = div_negate(d.value);
    }
    q.value = div_magnitude(n.value, d.value);
    if (negative)
        q.value = div_negate(q.value);
    return q.value;
}
