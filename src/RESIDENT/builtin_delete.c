#include "runtime/heap_block.h"


void __builtin_delete(void *ptr)
{
    if (ptr != 0) {
        heap_free(ptr);
    }
}
