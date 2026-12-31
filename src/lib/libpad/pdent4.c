#include "pad/libpad_direct.h"


int PadInfoAct(int port, int actno, int term)
{
    PadInfo *p;
    unsigned char *act;

    p = _padFuncPort2Info(port);
    if (actno < 0) {
        return p->count;
    }
    if (actno >= p->count) {
        return 0;
    }
    act = p->act[actno];
    switch (term) {
    case 1:
        return act[0];
    case 2:
        return act[1];
    case 3:
        return act[2];
    case 4:
        return act[3];
    case 5:
        return act[4];
    default:
        return 0;
    }
}
