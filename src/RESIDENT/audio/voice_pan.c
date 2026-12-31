#include "audio/sound_driver.h"

const unsigned short voice_pan_table[128] = {
    0, 203, 405, 608, 810, 1013, 1215, 1417, 1619, 1820, 2021, 2222, 2423,
    2623, 2823, 3022, 3221, 3420, 3618, 3815, 4012, 4208, 4403, 4598, 4792, 4986,
    5178, 5370, 5561, 5752, 5941, 6129, 6317, 6503, 6689, 6873, 7057, 7239, 7420,
    7600, 7779, 7957, 8133, 8309, 8483, 8655, 8827, 8997, 9166, 9333, 9499, 9663,
    9826, 9987, 10147, 10306, 10462, 10617, 10771, 10923, 11073, 11222, 11368, 11513, 11657,
    11798, 11938, 12076, 12212, 12346, 12478, 12609, 12737, 12863, 12988, 13111, 13231, 13350,
    13466, 13580, 13693, 13803, 13911, 14017, 14121, 14223, 14322, 14419, 14515, 14607, 14698,
    14787, 14873, 14957, 15038, 15117, 15194, 15269, 15341, 15411, 15479, 15544, 15607, 15667,
    15726, 15781, 15834, 15885, 15934, 15980, 16023, 16064, 16103, 16139, 16173, 16204, 16233,
    16259, 16283, 16304, 16323, 16339, 16353, 16364, 16373, 16379, 16383, 16384,
};

void voice_pan_volume(struct VolPair *dst, int vol, int pan)
{
    dst->l = (vol * voice_pan_table[127 - pan]) >> 14;
    dst->r = (vol * voice_pan_table[pan]) >> 14;
}

struct SeqBank *seq_bank_relocate(struct SeqBank *b)
{
    unsigned int delta;
    unsigned int i;
    int j;

    if (b->magic != SEQ_BANK_MAGIC) {
        return 0;
    }
    delta = (unsigned int)(unsigned long)b - b->base;
    b->base = (unsigned int)(unsigned long)b;
    for (i = 0; i < b->count; i++) {
        for (j = 0; j < 16; j++) {
            if (b->entries[i].tracks[j] != 0) {
                *(unsigned char **)&b->entries[i].tracks[j] += delta;
            }
        }
    }
    return b;
}
