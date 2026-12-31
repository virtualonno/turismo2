#ifndef GPU_PORTS_H
#define GPU_PORTS_H

#include "psx_hw.h"

struct GpuPorts { volatile unsigned data, status; };
#define PSX_GPU_PORTS ((struct GpuPorts *)GPU_DATA_ADDR)

int GPU_cw(unsigned long cmd);
int SetIntrMask(int mask);

#endif
