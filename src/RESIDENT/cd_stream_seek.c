#include "cd_stream_seek.h"
#include "runtime_hooks.h"

void cd_stream_reset();
void cd_stream_wait_idle(void);
int cd_stream_get_status(void);

int cd_stream_wait_until_idle(void (*idle)())
{
    for (;;) {
        cd_stream_reset();
        cd_stream_wait_command7();
        cd_stream_wait_idle();
        if (cd_stream_get_status() == 0)
            return 1;
        if (idle != 0)
            idle();
    }
}

struct StreamDriver;
extern struct StreamDriver g_cd_stream_state;
void cd_stream_prepare_buffer_read(int file, int sector, int size, int flags);

__asm__(
    ".text\n"
    ".align 2\n"
    ".globl cd_stream_seek_sector\n"
    "cd_stream_seek_sector:\n"
    "\tsll $5, $5, 11\n"
);

int cd_stream_seek_bytes(int file, int offset, int mode)
{
    int byteOffsetInSector;
    cd_stream_prepare_buffer_read(file, offset >> 11, mode, 0);
    byteOffsetInSector = offset & 0x7ff;
    *(unsigned short *)((unsigned char *)&g_cd_stream_state + 0x38) = byteOffsetInSector;
    return cd_stream_wait_until_idle(0);
}

