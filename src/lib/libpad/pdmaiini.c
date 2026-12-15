#include <libapi.h>

#include "libpad_int.h"

extern struct PadDir {
    char unk0[12];
    int unk12;
    struct PadDir *self;
    char unk20[28];
    unsigned char *buf;
    char unk52[41];
    unsigned char align[6];
    char unk99[141];
} *_padInfoDir;
extern void (*_padFuncClrInfo)(struct PadDir *);
struct IntrReg {
    unsigned long stat;
    unsigned long mask;
};
static volatile struct IntrReg *irq = (struct IntrReg *)0x1f801070;
extern int SysDeqIntRP(int, void *);
extern int SysEnqIntRP(int, void *);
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
