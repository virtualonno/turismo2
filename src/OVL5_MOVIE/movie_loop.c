#include "movie_loop.h"

void *memset(void *dest, int value, unsigned int size);

void mdec_slice_init(MdecSlice *slice, int is24)
{
    memset(slice, 0, sizeof(*slice));
    slice->state = 2;
    slice->is24 = is24;
}

void mdec_slice_set_size(MdecSlice *m, int width, int height)
{
    int aligned_h;
    int stride;

    width = (width + 15) >> 4;
    aligned_h = (height + 15) & -16;
    m->slices = width;
    if (m->is24 == 0) {
        stride = aligned_h * 8;
        width = 16;
    } else {
        stride = aligned_h * 12;
        width = 24;
    }
    m->w = width;
    m->h = height;
    m->slice_words = stride;
}

void DecDCTReset(int mode);
void gpu_dma_sync(void);
void DecDCTin(unsigned long *buf, int mode);
void DecDCTout(unsigned long *buf, int size);

void movie_decode_start(MdecSlice *slice, int x, int y, unsigned long *bs)
{
    int is24;
    unsigned short count;

    is24 = slice->is24;
    count = slice->slices;
    slice->state = 0;
    slice->slices_left = count;
    if (is24 != 0) {
        slice->x = (x * 3) >> 1;
    } else {
        slice->x = x;
    }
    slice->y = y;
    DecDCTReset(1);
    if (is24 == 0) {
        gpu_dma_sync();
    }
    DecDCTin(bs, is24);
    DecDCTout((unsigned long *)slice->slice_buf[count & 1], slice->slice_words);
}

void mdec_slice_stop(MdecSlice *m)
{
    DecDCTReset(1);
    m->state = 3;
}

/* PlayStation MDEC MPEG-1 AC VLC lookup table (11 leading-zero rows x 64 entries).
 * Upper 6 bits: code bit length; lower 16 bits: packed MDEC (run << 10) | level. */
static unsigned int g_mdec_vlc_table[11][64] = {
    {
        0x14000002u, 0x14000002u, 0x14000002u, 0x14000002u, 0x14000002u, 0x14000002u, 0x14000002u, 0x14000002u,
        0x140003feu, 0x140003feu, 0x140003feu, 0x140003feu, 0x140003feu, 0x140003feu, 0x140003feu, 0x140003feu,
        0x14000801u, 0x14000801u, 0x14000801u, 0x14000801u, 0x14000801u, 0x14000801u, 0x14000801u, 0x14000801u,
        0x14000bffu, 0x14000bffu, 0x14000bffu, 0x14000bffu, 0x14000bffu, 0x14000bffu, 0x14000bffu, 0x14000bffu,
        0x10000401u, 0x10000401u, 0x10000401u, 0x10000401u, 0x10000401u, 0x10000401u, 0x10000401u, 0x10000401u,
        0x10000401u, 0x10000401u, 0x10000401u, 0x10000401u, 0x10000401u, 0x10000401u, 0x10000401u, 0x10000401u,
        0x100007ffu, 0x100007ffu, 0x100007ffu, 0x100007ffu, 0x100007ffu, 0x100007ffu, 0x100007ffu, 0x100007ffu,
        0x100007ffu, 0x100007ffu, 0x100007ffu, 0x100007ffu, 0x100007ffu, 0x100007ffu, 0x100007ffu, 0x100007ffu
    },
    {
        0x24003401u, 0x240037ffu, 0x24000006u, 0x240003fau, 0x24003001u, 0x240033ffu, 0x24002c01u, 0x24002fffu,
        0x24000c02u, 0x24000ffeu, 0x24000403u, 0x240007fdu, 0x24000005u, 0x240003fbu, 0x24002801u, 0x24002bffu,
        0x18000003u, 0x18000003u, 0x18000003u, 0x18000003u, 0x18000003u, 0x18000003u, 0x18000003u, 0x18000003u,
        0x180003fdu, 0x180003fdu, 0x180003fdu, 0x180003fdu, 0x180003fdu, 0x180003fdu, 0x180003fdu, 0x180003fdu,
        0x18001001u, 0x18001001u, 0x18001001u, 0x18001001u, 0x18001001u, 0x18001001u, 0x18001001u, 0x18001001u,
        0x180013ffu, 0x180013ffu, 0x180013ffu, 0x180013ffu, 0x180013ffu, 0x180013ffu, 0x180013ffu, 0x180013ffu,
        0x18000c01u, 0x18000c01u, 0x18000c01u, 0x18000c01u, 0x18000c01u, 0x18000c01u, 0x18000c01u, 0x18000c01u,
        0x18000fffu, 0x18000fffu, 0x18000fffu, 0x18000fffu, 0x18000fffu, 0x18000fffu, 0x18000fffu, 0x18000fffu
    },
    {
        0x1c001c01u, 0x1c001c01u, 0x1c001c01u, 0x1c001c01u, 0x1c001c01u, 0x1c001c01u, 0x1c001c01u, 0x1c001c01u,
        0x1c001fffu, 0x1c001fffu, 0x1c001fffu, 0x1c001fffu, 0x1c001fffu, 0x1c001fffu, 0x1c001fffu, 0x1c001fffu,
        0x1c001801u, 0x1c001801u, 0x1c001801u, 0x1c001801u, 0x1c001801u, 0x1c001801u, 0x1c001801u, 0x1c001801u,
        0x1c001bffu, 0x1c001bffu, 0x1c001bffu, 0x1c001bffu, 0x1c001bffu, 0x1c001bffu, 0x1c001bffu, 0x1c001bffu,
        0x1c000402u, 0x1c000402u, 0x1c000402u, 0x1c000402u, 0x1c000402u, 0x1c000402u, 0x1c000402u, 0x1c000402u,
        0x1c0007feu, 0x1c0007feu, 0x1c0007feu, 0x1c0007feu, 0x1c0007feu, 0x1c0007feu, 0x1c0007feu, 0x1c0007feu,
        0x1c001401u, 0x1c001401u, 0x1c001401u, 0x1c001401u, 0x1c001401u, 0x1c001401u, 0x1c001401u, 0x1c001401u,
        0x1c0017ffu, 0x1c0017ffu, 0x1c0017ffu, 0x1c0017ffu, 0x1c0017ffu, 0x1c0017ffu, 0x1c0017ffu, 0x1c0017ffu
    },
    {
        0x20000802u, 0x20000802u, 0x20000802u, 0x20000802u, 0x20000802u, 0x20000802u, 0x20000802u, 0x20000802u,
        0x20000bfeu, 0x20000bfeu, 0x20000bfeu, 0x20000bfeu, 0x20000bfeu, 0x20000bfeu, 0x20000bfeu, 0x20000bfeu,
        0x20002401u, 0x20002401u, 0x20002401u, 0x20002401u, 0x20002401u, 0x20002401u, 0x20002401u, 0x20002401u,
        0x200027ffu, 0x200027ffu, 0x200027ffu, 0x200027ffu, 0x200027ffu, 0x200027ffu, 0x200027ffu, 0x200027ffu,
        0x20000004u, 0x20000004u, 0x20000004u, 0x20000004u, 0x20000004u, 0x20000004u, 0x20000004u, 0x20000004u,
        0x200003fcu, 0x200003fcu, 0x200003fcu, 0x200003fcu, 0x200003fcu, 0x200003fcu, 0x200003fcu, 0x200003fcu,
        0x20002001u, 0x20002001u, 0x20002001u, 0x20002001u, 0x20002001u, 0x20002001u, 0x20002001u, 0x20002001u,
        0x200023ffu, 0x200023ffu, 0x200023ffu, 0x200023ffu, 0x200023ffu, 0x200023ffu, 0x200023ffu, 0x200023ffu
    },
    {
        0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u,
        0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u,
        0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u,
        0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u,
        0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u,
        0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u,
        0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u,
        0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u
    },
    {
        0x2c004001u, 0x2c004001u, 0x2c004001u, 0x2c004001u, 0x2c0043ffu, 0x2c0043ffu, 0x2c0043ffu, 0x2c0043ffu,
        0x2c001402u, 0x2c001402u, 0x2c001402u, 0x2c001402u, 0x2c0017feu, 0x2c0017feu, 0x2c0017feu, 0x2c0017feu,
        0x2c000007u, 0x2c000007u, 0x2c000007u, 0x2c000007u, 0x2c0003f9u, 0x2c0003f9u, 0x2c0003f9u, 0x2c0003f9u,
        0x2c000803u, 0x2c000803u, 0x2c000803u, 0x2c000803u, 0x2c000bfdu, 0x2c000bfdu, 0x2c000bfdu, 0x2c000bfdu,
        0x2c000404u, 0x2c000404u, 0x2c000404u, 0x2c000404u, 0x2c0007fcu, 0x2c0007fcu, 0x2c0007fcu, 0x2c0007fcu,
        0x2c003c01u, 0x2c003c01u, 0x2c003c01u, 0x2c003c01u, 0x2c003fffu, 0x2c003fffu, 0x2c003fffu, 0x2c003fffu,
        0x2c003801u, 0x2c003801u, 0x2c003801u, 0x2c003801u, 0x2c003bffu, 0x2c003bffu, 0x2c003bffu, 0x2c003bffu,
        0x2c001002u, 0x2c001002u, 0x2c001002u, 0x2c001002u, 0x2c0013feu, 0x2c0013feu, 0x2c0013feu, 0x2c0013feu
    },
    {
        0x3400000bu, 0x3400000bu, 0x340003f5u, 0x340003f5u, 0x34002002u, 0x34002002u, 0x340023feu, 0x340023feu,
        0x34001003u, 0x34001003u, 0x340013fdu, 0x340013fdu, 0x3400000au, 0x3400000au, 0x340003f6u, 0x340003f6u,
        0x34000804u, 0x34000804u, 0x34000bfcu, 0x34000bfcu, 0x34001c02u, 0x34001c02u, 0x34001ffeu, 0x34001ffeu,
        0x34005401u, 0x34005401u, 0x340057ffu, 0x340057ffu, 0x34005001u, 0x34005001u, 0x340053ffu, 0x340053ffu,
        0x34000009u, 0x34000009u, 0x340003f7u, 0x340003f7u, 0x34004c01u, 0x34004c01u, 0x34004fffu, 0x34004fffu,
        0x34004801u, 0x34004801u, 0x34004bffu, 0x34004bffu, 0x34000405u, 0x34000405u, 0x340007fbu, 0x340007fbu,
        0x34000c03u, 0x34000c03u, 0x34000ffdu, 0x34000ffdu, 0x34000008u, 0x34000008u, 0x340003f8u, 0x340003f8u,
        0x34001802u, 0x34001802u, 0x34001bfeu, 0x34001bfeu, 0x34004401u, 0x34004401u, 0x340047ffu, 0x340047ffu
    },
    {
        0x38002802u, 0x38002802u, 0x38002bfeu, 0x38002bfeu, 0x38002402u, 0x38002402u, 0x380027feu, 0x380027feu,
        0x38001403u, 0x38001403u, 0x380017fdu, 0x380017fdu, 0x38000c04u, 0x38000c04u, 0x38000ffcu, 0x38000ffcu,
        0x38000805u, 0x38000805u, 0x38000bfbu, 0x38000bfbu, 0x38000407u, 0x38000407u, 0x380007f9u, 0x380007f9u,
        0x38000406u, 0x38000406u, 0x380007fau, 0x380007fau, 0x3800000fu, 0x3800000fu, 0x380003f1u, 0x380003f1u,
        0x3800000eu, 0x3800000eu, 0x380003f2u, 0x380003f2u, 0x3800000du, 0x3800000du, 0x380003f3u, 0x380003f3u,
        0x3800000cu, 0x3800000cu, 0x380003f4u, 0x380003f4u, 0x38006801u, 0x38006801u, 0x38006bffu, 0x38006bffu,
        0x38006401u, 0x38006401u, 0x380067ffu, 0x380067ffu, 0x38006001u, 0x38006001u, 0x380063ffu, 0x380063ffu,
        0x38005c01u, 0x38005c01u, 0x38005fffu, 0x38005fffu, 0x38005801u, 0x38005801u, 0x38005bffu, 0x38005bffu
    },
    {
        0x1800001fu, 0x1800001fu, 0x180003e1u, 0x180003e1u, 0x1800001eu, 0x1800001eu, 0x180003e2u, 0x180003e2u,
        0x1800001du, 0x1800001du, 0x180003e3u, 0x180003e3u, 0x1800001cu, 0x1800001cu, 0x180003e4u, 0x180003e4u,
        0x1800001bu, 0x1800001bu, 0x180003e5u, 0x180003e5u, 0x1800001au, 0x1800001au, 0x180003e6u, 0x180003e6u,
        0x18000019u, 0x18000019u, 0x180003e7u, 0x180003e7u, 0x18000018u, 0x18000018u, 0x180003e8u, 0x180003e8u,
        0x18000017u, 0x18000017u, 0x180003e9u, 0x180003e9u, 0x18000016u, 0x18000016u, 0x180003eau, 0x180003eau,
        0x18000015u, 0x18000015u, 0x180003ebu, 0x180003ebu, 0x18000014u, 0x18000014u, 0x180003ecu, 0x180003ecu,
        0x18000013u, 0x18000013u, 0x180003edu, 0x180003edu, 0x18000012u, 0x18000012u, 0x180003eeu, 0x180003eeu,
        0x18000011u, 0x18000011u, 0x180003efu, 0x180003efu, 0x18000010u, 0x18000010u, 0x180003f0u, 0x180003f0u
    },
    {
        0x1c000028u, 0x1c000028u, 0x1c0003d8u, 0x1c0003d8u, 0x1c000027u, 0x1c000027u, 0x1c0003d9u, 0x1c0003d9u,
        0x1c000026u, 0x1c000026u, 0x1c0003dau, 0x1c0003dau, 0x1c000025u, 0x1c000025u, 0x1c0003dbu, 0x1c0003dbu,
        0x1c000024u, 0x1c000024u, 0x1c0003dcu, 0x1c0003dcu, 0x1c000023u, 0x1c000023u, 0x1c0003ddu, 0x1c0003ddu,
        0x1c000022u, 0x1c000022u, 0x1c0003deu, 0x1c0003deu, 0x1c000021u, 0x1c000021u, 0x1c0003dfu, 0x1c0003dfu,
        0x1c000020u, 0x1c000020u, 0x1c0003e0u, 0x1c0003e0u, 0x1c00040eu, 0x1c00040eu, 0x1c0007f2u, 0x1c0007f2u,
        0x1c00040du, 0x1c00040du, 0x1c0007f3u, 0x1c0007f3u, 0x1c00040cu, 0x1c00040cu, 0x1c0007f4u, 0x1c0007f4u,
        0x1c00040bu, 0x1c00040bu, 0x1c0007f5u, 0x1c0007f5u, 0x1c00040au, 0x1c00040au, 0x1c0007f6u, 0x1c0007f6u,
        0x1c000409u, 0x1c000409u, 0x1c0007f7u, 0x1c0007f7u, 0x1c000408u, 0x1c000408u, 0x1c0007f8u, 0x1c0007f8u
    },
    {
        0x20000412u, 0x20000412u, 0x200007eeu, 0x200007eeu, 0x20000411u, 0x20000411u, 0x200007efu, 0x200007efu,
        0x20000410u, 0x20000410u, 0x200007f0u, 0x200007f0u, 0x2000040fu, 0x2000040fu, 0x200007f1u, 0x200007f1u,
        0x20001803u, 0x20001803u, 0x20001bfdu, 0x20001bfdu, 0x20004002u, 0x20004002u, 0x200043feu, 0x200043feu,
        0x20003c02u, 0x20003c02u, 0x20003ffeu, 0x20003ffeu, 0x20003802u, 0x20003802u, 0x20003bfeu, 0x20003bfeu,
        0x20003402u, 0x20003402u, 0x200037feu, 0x200037feu, 0x20003002u, 0x20003002u, 0x200033feu, 0x200033feu,
        0x20002c02u, 0x20002c02u, 0x20002ffeu, 0x20002ffeu, 0x20007c01u, 0x20007c01u, 0x20007fffu, 0x20007fffu,
        0x20007801u, 0x20007801u, 0x20007bffu, 0x20007bffu, 0x20007401u, 0x20007401u, 0x200077ffu, 0x200077ffu,
        0x20007001u, 0x20007001u, 0x200073ffu, 0x200073ffu, 0x20006c01u, 0x20006c01u, 0x20006fffu, 0x20006fffu
    }
};

#define MDEC_CONSUME(k) \
    (bits -= (k), buf <<= (k), \
     bits <= 0 ? (bits += 16, buf |= (unsigned int)(*src++) << (16 - bits)) : 0)

/* Uses PS1 GTE COP2 LZCS ($30) / LZCR ($31) hardware leading-zero counter. */
void mdec_decode_bitstream(unsigned short *in_hdr, unsigned short *out)
{
    unsigned short *src;
    unsigned short *dc_src;
    unsigned short *dst;
    unsigned short *end;
    unsigned char *dc_hi;
    unsigned char *dc_lo;
    unsigned char *dc_buf;
    unsigned int buf;
    int blocks;
    int bits;

    out[0] = in_hdr[0];
    out[1] = in_hdr[1];
    blocks = (((int)in_hdr[2] + 15) >> 4) * (((int)in_hdr[3] + 15) >> 4) * 6;
    src = in_hdr + 5;
    dc_src = src;
    src = (unsigned short *)((unsigned char *)src + in_hdr[4]);
    dc_buf = (unsigned char *)gtzip_decompress(__builtin_alloca(blocks * 2), dc_src, blocks * 2);
    buf = ((unsigned int)src[0] << 16) | src[1];
    src += 2;
    bits = 16;
    dc_hi = dc_buf;
    dc_lo = dc_hi + blocks;
    dst = out + 2;

    for (;;) {
        int tmp;
        int n;
        int noBlocksLeft = -1;
        unsigned short endOfBlock = 0xfe00;

        if (--blocks == noBlocksLeft) {
            break;
        }
        tmp = *dc_lo++;
        tmp |= *dc_hi++ << 8;
        *dst++ = tmp;

        for (;; MDEC_CONSUME(n)) {
            __asm__ volatile ("mtc2 %0, $30" : : "r"(buf));
            if ((int)buf < 0) {
                int v;
                tmp = buf >> 29;
                if (tmp < 6) {
                    *dst++ = endOfBlock;
                    MDEC_CONSUME(2);
                    break;
                }
                n = 3;
                v = 1023;
                if (tmp == 6) {
                    v = 1;
                }
                *dst++ = v;
            } else {
                int lz;
                int tbl_off;
                unsigned int val;
                __asm__ ("mfc2 %0, $31" : "=r"(lz));
                tbl_off = lz << 8;
                if ((buf >> 23) == 0) {
                    MDEC_CONSUME(9);
                    lz -= 9;
                } else if (lz == 5) {
                    MDEC_CONSUME(6);
                    *dst++ = buf >> 16;
                    n = 16;
                    continue;
                }
                tbl_off += (buf >> (23 - lz)) & 0xfc;
                val = *(unsigned int *)(void *)((char *)g_mdec_vlc_table + tbl_off - 256);
                dst++;
                n = val >> 26;
                dst[-1] = val;
            }
        }
    }

    end = out + 2 + (out[0] << 1);
    while (dst < end) {
        *dst++ = 0xfe00;
    }
}
