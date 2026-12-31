#include "pad/libpad_direct.h"

extern int (*_padFuncChkEng)(PadInfo *);
extern void _padSetCmd(PadInfo *p, unsigned char cmd, unsigned char *param, unsigned char paramlen);
static void sendAlign(PadInfo *);
static int finishAlign(PadInfo *);

int PadSetActAlign(int port, unsigned char *data)
{
    PadInfo *p = _padFuncPort2Info(port);
    if (_padFuncChkEng(p))
        return 0;
    p->step = 1;
    p->send = sendAlign;
    p->align_data = data;
    p->recv = finishAlign;
    return 1;
}

static void sendAlign(PadInfo *p)
{
    _padSetCmd(p, 0x4d, p->align_data, 6);
}

static int finishAlign(PadInfo *p)
{
    int i, j, count, size;
    unsigned char *data;
    for (i = 0; i < p->count; i++) {
        data = p->align_data;
        count = 0;
        for (j = 0; j < 6; j++) {
            if (*data++ == i)
                count++;
        }
        data = p->align_data;
        size = p->act[i][2];
        if (!size)
            size = 1;
        for (j = 0; j < 6; j++) {
            if (*data++ == i) {
                if (count < size) {
                    p->map[j] = 0xff;
                    count--;
                } else {
                    p->map[j] = i;
                }
            }
        }
    }
    p->step = 0xfe;
    return 0;
}
