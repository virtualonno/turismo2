#ifndef LIBPAD_INT_H
#define LIBPAD_INT_H

extern void (*_padFuncNextPort)(int);
extern int _padIntExec;
extern int _padSioChan;
extern int _padSioState;
extern int _padTotalCurr;
extern int _padModeMtap;
extern int _padChanStop;
extern int _padFixResult[2];
extern int _padVsyncParam[4];
extern int _padRestPeriod[2];

int _padIsVsync(void);
int _padIntPad(void);
int _padClrIntSio0(void);
void _padWaitRXready(void);
void _padSetRC2wait(int limit);
int _padChkRC2wait(void);

#endif
