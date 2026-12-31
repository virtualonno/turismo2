#include "car/carprep_init.h"
#include <memory.h>


void carprep_clear_work_buffer(void *dst)
{
    memset(dst, -1, 0x17e8);
}
