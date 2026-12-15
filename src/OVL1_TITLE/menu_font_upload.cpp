#include <sys/types.h>
#include <libgte.h>
#include <libgpu.h>

extern "C" void gpu_upload_tim_block_to_rect(u_long *p, RECT *r);
extern "C" void gpu_dma_sync(void);

extern "C" void arcade_upload_pack_to_texture_page(u_long *tim, int tpage)
{
    u_long *p = tim + 2;
    RECT rect;

    if ((tim[1] >> 3) & 1) {
        p = (u_long *)((char *)p + *p);
    }
    rect.x = (tpage & 0xf) << 6;
    rect.y = (tpage & 0x10) << 4;
    rect.w = ((u_short *)p)[4];
    rect.h = ((u_short *)p)[5];
    gpu_upload_tim_block_to_rect(p, &rect);
    gpu_dma_sync();
}
