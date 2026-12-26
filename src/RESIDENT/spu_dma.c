#include "psx_thunks.h"
/*
 * SPU DMA completion callback: clears SPUCNT transfer-mode bits (4..5) so
 * subsequent manual/DMA SPU RAM transfers start from idle state.
 */
#include "sound_driver.h"

PSX_ENTRY_spu_dma_complete();
static void spu_dma_complete_body(void)
    __asm__(".L_spu_dma_complete");
static void spu_dma_complete_body(void)
{
    volatile struct SpuRegs *spu = SPU_REGS;
    spu->cnt &= ~0x30;
}
