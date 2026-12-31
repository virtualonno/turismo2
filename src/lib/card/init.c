/*
 * Memory card initialization, start, and stop routines.
 */
#include <sys/types.h>
#include <kernel.h>
#include "runtime/api_int.h"
#include "card_int.h"
#include "runtime/etc_int.h"
#include <libetc.h>

extern void _copy_memcard_patch(void);

extern void _patch_card_info(void);

/* "Ps", a byte that differs by library, then five more; nothing reads them */
static long card_id[2] = {0x00037350, 0x00460000};

void InitCARD(long val)
{
    long entered;

    ChangeClearPAD(0);
    VSync(0);
    entered = EnterCriticalSection();
    if (ReadInitPadFlag() == 0) {
        val = 0;
    }
    InitCARD2(val);
    _copy_memcard_patch();
    _patch_card();
    _patch_card2();
    _patch_card_info();
    if (entered == 1) {
        ExitCriticalSection();
    }
}

long StartCARD(void)
{
    long entered = EnterCriticalSection();

    StartCARD2();
    ChangeClearPAD(0);
    if (entered == 1) {
        ExitCriticalSection();
    }
    return 0;
}

long StopCARD(void)
{
    StopCARD2();
    _ExitCard();
    return 0;
}
