#include "sound_driver.h"

int g_spu_hardware_context;

void *DMACallback(int dma, void (*func)(void));
void spu_dma_complete(void);

__asm__(".text\n"
        ".align 2\n"
        ".globl spu_init_hardware\n"
        "spu_init_hardware:\n"
        "\tlui $4, %hi(g_spu_hardware_context)\n"
        "\taddiu $4, $4, %lo(g_spu_hardware_context)\n");
static void spu_init_hardware_body(void *context)
    __asm__(".L_spu_init_hardware_body_body");
static void spu_init_hardware_body(void *context)
{
    volatile unsigned int *dma = (volatile unsigned int *)0x1f801080;

    dma[28] |= 0xb0000;
    DMACallback(4, spu_dma_complete);
    {
        volatile struct SpuRegs *spu = SPU_REGS;
        struct SpuVoiceReg *voice;

        spu->mvol_l = 0;
        spu->mvol_r = 0;
        spu->transfer_ctrl = 4;
        spu->cd_vol_l = 0;
        spu->cd_vol_r = 0;
        ((volatile unsigned short *)(spu + 1))[0] = 0;
        ((volatile unsigned short *)(spu + 1))[1] = 0;
        for (voice = (struct SpuVoiceReg *)spu->v; voice != (struct SpuVoiceReg *)spu->v + 24; voice++) {
            voice->vol_l = 0;
            voice->vol_r = 0;
        }
        spu->rvol_l = 0;
        spu->rvol_r = 0;
        spu->pmon_lo = 0;
        spu->pmon_hi = 0;
        spu->non_lo = 0;
        spu->non_hi = 0;
        spu->eon_lo = 0;
        spu->eon_hi = 0;
        spu->cnt = 0xc001;
    }
}
