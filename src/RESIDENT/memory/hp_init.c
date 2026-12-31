#include "runtime/resident_hooks.h"
#include "runtime/heap_block.h"

void crt_init_heap(void)
{
    int heap_start, heap_end;
    int size;
    heap_start = ((int)(_end + 15) & -16);
    heap_start |= 0x80000000;
    heap_end = g_crt_saved_sp & -16;
    heap_end = (heap_end - g_heap_safety_margin_bytes + 15) & -16;
    heap_end |= 0x80000000;
    size = 0;
    if (heap_start < heap_end)
        size = heap_end - heap_start;
    initBlockHeap((HeapBlock *)heap_start, size);
}
int g_heap_safety_margin_bytes = 65536;
