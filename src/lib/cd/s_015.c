#include <sys/types.h>
#include <libcd.h>
#include "cd_int.h"

CdlCB CdReadyCallback(CdlCB func)
{
    CdlCB old = CD_cbready;

    CD_cbready = func;
    return old;
}
