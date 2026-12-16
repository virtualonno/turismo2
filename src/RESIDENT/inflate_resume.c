#include <setjmp.h>
#include "inflate_resume.h"

extern jmp_buf g_inflate_worker_jmpbuf, g_inflate_caller_jmpbuf;
extern struct InflateState *g_inflate_stream_state __attribute__((section(".bss")));

int inflate_stream_step(void)
{
    if (g_inflate_stream_state) {
        switch (setjmp(g_inflate_caller_jmpbuf)) {
        case 0:
            longjmp(g_inflate_worker_jmpbuf, 1);
            break;
        case 1:
            return 0;
        }
    }
    return 1;
}
