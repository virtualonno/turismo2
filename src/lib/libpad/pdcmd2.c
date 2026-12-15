typedef struct PadInfo {
    unsigned char pad0[4];
    unsigned char (*act)[5];
    unsigned char pad8[12];
    void (*send)(struct PadInfo *);
    int (*finish)(struct PadInfo *);
    unsigned char pad28[4];
    unsigned char *data;
    unsigned char pad36[34];
    unsigned char state;
    unsigned char pad71[22];
    unsigned char align[6];
    unsigned char pad99[134];
    unsigned char numAct;
} PadInfo;

extern PadInfo *(*_padFuncPort2Info)(int);
extern int (*_padFuncChkEng)(PadInfo *);
extern void _padSetCmd(PadInfo *p, unsigned char cmd, unsigned char *param, unsigned char paramlen);
static void sendAlign(PadInfo *);
static int finishAlign(PadInfo *);

int PadSetActAlign(int port, unsigned char *data)
{
    PadInfo *p = _padFuncPort2Info(port);
    if (_padFuncChkEng(p))
        return 0;
    p->state = 1;
    p->send = sendAlign;
    p->data = data;
    p->finish = finishAlign;
    return 1;
}

static void sendAlign(PadInfo *p)
{
    _padSetCmd(p, 0x4d, p->data, 6);
}

static int finishAlign(PadInfo *p)
{
    int i, j, count, size;
    unsigned char *data;
    for (i = 0; i < p->numAct; i++) {
        data = p->data;
        count = 0;
        for (j = 0; j < 6; j++) {
            if (*data++ == i)
                count++;
        }
        data = p->data;
        size = p->act[i][2];
        if (!size)
            size = 1;
        for (j = 0; j < 6; j++) {
            if (*data++ == i) {
                if (count < size) {
                    p->align[j] = 0xff;
                    count--;
                } else {
                    p->align[j] = i;
                }
            }
        }
    }
    p->state = 0xfe;
    return 0;
}
