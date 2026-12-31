/* The controller driver's initialization and start, and the interrupt entry that clears the
 * controller port's control register on each vertical blank. */
#include <sys/types.h>
#include <kernel.h>
#include "runtime/api_int.h"
#include "psx_hw.h"

#define PAD_RESET_WAIT 10

static long InitPadFlag = 0;
static volatile struct Sio0Reg *pad = (struct Sio0Reg *)SIO0_REG_BASE;
static volatile struct IntrReg *intr = (struct IntrReg *)INTR_STAT_ADDR;

struct IntrChainEntry _apiPadPatch;

static long SetPatchPad(void);

void SetInitPadFlag(long flag)
{
    InitPadFlag = flag;
}

long ReadInitPadFlag(void)
{
    return InitPadFlag;
}

extern void _remove_ChgclrPAD(void);

long PAD_init(long mode, long *tbl, long ignoredA, long ignoredB)
{
    _remove_ChgclrPAD();
    EnterCriticalSection();
    _patch_pad();
    ExitCriticalSection();
    ChangeClearPAD(0);
    SetPatchPad();
    PAD_init2(mode, tbl, ignoredA, ignoredB);
    InitPadFlag = 1;
    return 1;
}

long InitPAD(char *bufA, long lenA, char *bufB, long lenB)
{
    _remove_ChgclrPAD();
    EnterCriticalSection();
    _patch_pad();
    ExitCriticalSection();
    ChangeClearPAD(0);
    SetPatchPad();
    InitPAD2(bufA, lenA, bufB, lenB);
    InitPadFlag = 1;
    return 1;
}

long StartPAD(void)
{
    StartPAD2();
    ChangeClearPAD(0);
    EnablePAD();
    return 1;
}

static long _Pad1(void);
static long _IsVSync(void);

static inline void setup_patch_rp(long (*handler)(void), long (*check)(void))
{
    _apiPadPatch.handler = handler;
    _apiPadPatch.check = check;
    _apiPadPatch.next = 0;
    _apiPadPatch.unused = 0;
}

static long SetPatchPad(void)
{
    EnterCriticalSection();
    setup_patch_rp(_Pad1, _IsVSync);
    SysDeqIntRP(PAD_INTR_PRIORITY, &_apiPadPatch);
    SysEnqIntRP(PAD_INTR_PRIORITY, &_apiPadPatch);
    ExitCriticalSection();
    return 1;
}

static inline void wait(volatile long count)
{
    while (count--) {
    }
}

static long _Pad1(void)
{
    pad->control = 0;
    wait(PAD_RESET_WAIT);
    return 0;
}

static long _IsVSync(void)
{
    if (!(intr->mask & INTR_MASK_VBLANK) || !(intr->stat & INTR_MASK_VBLANK)) {
        return 0;
    }
    return 1;
}
