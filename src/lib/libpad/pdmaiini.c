#include <libapi.h>

#include "pad/libpad_int.h"
#include "pad/libpad_direct.h"
#include "psx_hw.h"

extern void (*_padFuncClrInfo)(struct PadDir *);
static volatile struct IntrReg *irq = (struct IntrReg *)0x1f801070;
extern void SysDeqIntRP(int, void *);
extern void SysEnqIntRP(int, void *);
extern void ChangeClearRCnt(long, long);

void PadStartCom(void)
{
    _padIntExec = 0;
    EnterCriticalSection();
    SysDeqIntRP(2, _padVsyncParam);
    SysEnqIntRP(2, _padVsyncParam);
    irq->stat = ~1;
    irq->mask |= 1;
    ChangeClearRCnt(3, 0);
    ExitCriticalSection();
    _padFuncClrInfo(_padInfoDir);
    _padFuncClrInfo(_padInfoDir + 1);
    _padRestPeriod[0] = _padRestPeriod[1] = 0;
    _padIntExec = 1;
}

void PadStopCom(void)
{
    EnterCriticalSection();
    ChangeClearRCnt(3, 1);
    SysDeqIntRP(2, _padVsyncParam);
    ExitCriticalSection();
}
