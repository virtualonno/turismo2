#include "pad/libpad_int.h"
#include "pad/libpad_direct.h"

extern void _padInitDirPort(void);

void PadInitDirect(unsigned char *a, unsigned char *b)
{
    int i, j;
    unsigned char *q;
    struct PadDir *p;
    _padIntExec = 0;
    _padModeMtap = 0;
    _padInitDirPort();
    _padInfoDir[0].output = a;
    _padInfoDir[1].output = b;
    for (i = 0, p = _padInfoDir; i < 2; i++, p++) {
        p->sub = 0;
        p->self = p;
        p->output[0] = 255;
        p->output[1] = 0;
        for (j = 0, q = p->map; j < 6; j++)
            *q++ = 255;
    }
    _padIntExec = 1;
}
