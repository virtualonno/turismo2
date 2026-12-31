#include "pad/libpad_direct.h"


int PadGetState(int port)
{
    PadInfo *info = _padFuncPort2Info(port);

    if (info->cmd || info->prev || (info != info->self && info->mtapFlag) || *info->output) {
        switch (info->state) {
        case 2:
            return 1;
        case 3:
            return 1;
        case 6:
            return 4;
        }
    }
    return info->state;
}
