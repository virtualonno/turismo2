#include <setjmp.h>
#include "inflate.h"
#include "inflate_tables.h"

struct InflateInput {
    char pad[36];
    unsigned char *start, *end;
};
struct InflateState *g_inflate_stream_state __attribute__((section(".bss")));
static unsigned inflate_output_size __attribute__((section(".bss")));
jmp_buf g_inflate_worker_jmpbuf __attribute__((section(".bss")));
jmp_buf g_inflate_caller_jmpbuf __attribute__((section(".bss")));

void inflate_stream_worker(void)
{
    inflateGzipStream(g_inflate_stream_state);
    g_inflate_stream_state = 0;
    longjmp(g_inflate_caller_jmpbuf, 2);
}

static struct InflateState *inflate_suspend(struct InflateState *state)
{
    if (!setjmp(g_inflate_worker_jmpbuf)) longjmp(g_inflate_caller_jmpbuf, 1);
    return state;
}

static struct InflateInput *inflate_suspend_on_flush(struct InflateInput *input)
{
    if (!setjmp(g_inflate_worker_jmpbuf)) longjmp(g_inflate_caller_jmpbuf, 1);
    input->end = input->start + inflate_output_size;
    return input;
}

struct InflateWorkspace {
    struct InflateState state;
    unsigned int pad;
    struct InflateEntry pool[1536];
    unsigned int stack[1004];
};

static __inline__ void inflate_init_workspace(
    struct InflateState *state,
    unsigned char *in,
    unsigned char *out,
    int out_size,
    struct InflateState *(*poll)(struct InflateState *),
    struct InflateState *(*refill)(struct InflateState *),
    struct InflateState *(*flush)(struct InflateState *),
    void *pool,
    int pool_size)
{
    state->poll = poll;
    state->refill = refill;
    state->input_start = (unsigned short *)in;
    state->input = (unsigned short *)in;
    state->input_end = (unsigned short *)(in - 1);
    if (flush == 0 || out_size == 0)
        out_size = -1;
    state->flush = flush;
    state->output_start = out;
    state->output = out;
    state->output_end = out + out_size;
    state->pool_start = pool;
    state->pool_end = (struct InflateEntry *)((char *)pool + pool_size);
}

int inflate_stream_start(unsigned char *in, unsigned char *out, unsigned int out_size, struct InflateWorkspace *workspace)
{
    g_inflate_stream_state = &workspace->state;
    inflate_output_size = out_size;
    inflate_init_workspace(
        &workspace->state,
        in,
        out,
        out_size,
        inflate_suspend,
        0,
        (struct InflateState *(*)(struct InflateState *))inflate_suspend_on_flush,
        workspace->pool,
        sizeof(workspace->pool));
    switch (setjmp(g_inflate_caller_jmpbuf)) {
    case 0:
        __asm__ volatile (
            ".set noreorder\n"
            "\taddu $3, $29, $0\n"
            "\tjal inflate_stream_worker\n"
            "\taddu $29, %0, $0\n"
            ".set reorder"
            : : "r"(&workspace->stack[1003]) : "$3"
        );
    case 1:
        return 0;
    default:
        return 1;
    }
}
