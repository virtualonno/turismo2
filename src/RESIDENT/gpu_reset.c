#include "gpu_ports.h"

extern int GPU_cw(unsigned long cmd);
extern int SetIntrMask(int mask);

void gpu_reset(void)
{
    int mask;

    GPU_cw(0);
    mask = SetIntrMask(0);
    PSX_DMA_PORTS->ch[DMA_GPU].chcr = 0x401;
    PSX_DMA_PORTS->dpcr |= 0x800;
    PSX_GPU_PORTS->status = 0;
    SetIntrMask(mask);
}
