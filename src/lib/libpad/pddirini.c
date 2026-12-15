#include "libpad_int.h"

extern void _padInitDirPort(void);
extern struct PadDir {
    char unk0[12];
    int unk12;
    struct PadDir *self;
    char unk20[28];
    unsigned char *buf;
    char unk52[41];
    unsigned char align[6];
    char unk99[141];
} *_padInfoDir;

void PadInitDirect(unsigned char *a, unsigned char *b)
{
    int i, j;
    unsigned char *q;
    struct PadDir *p;
    _padIntExec = 0;
    _padModeMtap = 0;
    _padInitDirPort();
    _padInfoDir[0].buf = a;
    _padInfoDir[1].buf = b;
    for (i = 0, p = _padInfoDir; i < 2; i++, p++) {
        p->unk12 = 0;
        p->self = p;
        p->buf[0] = 255;
        p->buf[1] = 0;
        for (j = 0, q = p->align; j < 6; j++)
            *q++ = 255;
    }
    _padIntExec = 1;
}
