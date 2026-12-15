#include <sys/types.h>
#include <libcd.h>
#include "cd_int.h"

CdlCB CdSyncCallback(CdlCB func)
{
    CdlCB old = CD_cbsync;

    CD_cbsync = func;
    return old;
}
