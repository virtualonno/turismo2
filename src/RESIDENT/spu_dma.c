/*
 * SPU DMA completion callback: clears SPUCNT transfer-mode bits (4..5) so
 * subsequent manual/DMA SPU RAM transfers start from idle state.
 */
#include "sound_driver.h"

__asm__(".text\n"
        ".align 2\n"
        ".globl spu_dma_complete\n"
        "spu_dma_complete:\n"
        "\tlui $4, %hi(g_spu_hardware_context)\n"
        "\taddiu $4, $4, %lo(g_spu_hardware_context)\n");
static void spu_dma_complete_body(void)
    __asm__(".L_spu_dma_complete");
static void spu_dma_complete_body(void)
{
    volatile struct SpuRegs *spu = SPU_REGS;
    spu->cnt &= ~0x30;
}
