#include "crt_heap_init.h"
#include "resident_hooks.h"

extern char _end[];
typedef struct Block Block;
extern void initBlockHeap(Block *base, unsigned size);

void crt_init_heap(void)
{
    int heap_start, heap_end;
    int size;
    heap_start = ((int)(_end + 15) & -16);
    heap_start |= 0x80000000;
    heap_end = g_crt_saved_sp & -16;
    heap_end = (heap_end - g_heap_top_reserved_bytes + 15) & -16;
    heap_end |= 0x80000000;
    size = 0;
    if (heap_start < heap_end)
        size = heap_end - heap_start;
    initBlockHeap((Block *)heap_start, size);
}
int g_heap_top_reserved_bytes = 65536;
