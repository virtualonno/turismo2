struct DmaChannel { unsigned madr, bcr, chcr, pad; };
struct DmaPorts { struct DmaChannel ch[7]; unsigned dpcr, dicr; };
#include "gpu_ports.h"

extern int GPU_cw(unsigned long cmd);
extern int SetIntrMask(int mask);

void gpu_reset(void)
{
    int mask;

    GPU_cw(0);
    mask = SetIntrMask(0);
    ((volatile struct DmaPorts *)0x1f801080)->ch[2].chcr = 0x401;
    ((volatile struct DmaPorts *)0x1f801080)->dpcr |= 0x800;
    ((volatile struct GpuPorts *)0x1f801810)->status = 0;
    SetIntrMask(mask);
}
