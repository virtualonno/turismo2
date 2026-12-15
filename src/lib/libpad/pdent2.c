typedef struct PadInfo {
    unsigned char pad0[16];
    struct PadInfo *parent;
    unsigned char pad20[28];
    unsigned char *buf;
    unsigned char pad52[3];
    unsigned char flag_37;
    unsigned char flag_38;
    unsigned char flag_39;
    unsigned char pad58[15];
    unsigned char padState;
} PadInfo;

extern PadInfo *(*_padFuncPort2Info)(int);

int PadGetState(int port)
{
    PadInfo *info = _padFuncPort2Info(port);

    if (info->flag_37 || info->flag_38 || (info != info->parent && info->flag_39) || *info->buf) {
        switch (info->padState) {
        case 2:
            return 1;
        case 3:
            return 1;
        case 6:
            return 4;
        }
    }
    return info->padState;
}
