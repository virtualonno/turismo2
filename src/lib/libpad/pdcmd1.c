#include "pad/libpad_direct.h"


int PadSetAct(int port, unsigned char *data, int len)
{
    PadInfo *info = _padFuncPort2Info(port);

    info->tx = data;
    info->txlen = len;
}
