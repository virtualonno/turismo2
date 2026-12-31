#ifndef INFLATE_RESUME_H
#define INFLATE_RESUME_H

#include <setjmp.h>

struct InflateState;
extern jmp_buf g_inflate_worker_jmpbuf, g_inflate_caller_jmpbuf;
extern struct InflateState *g_inflate_stream_state __attribute__((section(".bss")));

extern int inflate_stream_step(void);

#endif
