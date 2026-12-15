typedef struct PadInfo {
    unsigned char pad0[4];
    unsigned char (*act)[5];
    unsigned char pad8[12];
    void (*send)(struct PadInfo *);
    int (*finish)(struct PadInfo *);
    unsigned char pad28[4];
    unsigned char *data;
    unsigned char pad36[4];
    unsigned char *actData;
    unsigned char pad44[8];
    unsigned char actLen;
    unsigned char pad53[17];
    unsigned char state;
    unsigned char pad71[22];
    unsigned char align[6];
    unsigned char pad99[134];
    unsigned char numAct;
} PadInfo;

extern PadInfo *(*_padFuncPort2Info)(int);

int PadSetAct(int port, unsigned char *data, int len)
{
    PadInfo *info = _padFuncPort2Info(port);

    info->actData = data;
    info->actLen = len;
}
