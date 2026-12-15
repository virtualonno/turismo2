/*
 * Raw PSX DMA channel 4 (SPU) block transfer (64-byte blocks, 8-byte SPU RAM
 * address units, SPU_DELAY 0x1F801014 timing register, and optional flush block).
 */
#include "gt2_config.h"
#include "spu_dma_transfer.h"

void spu_start_dma_transfer(void *src, unsigned int spu_address, int size, int read_from_spu)
{
    size = (size + 63) >> 6;
    if (!size) return;
    {
        volatile unsigned *dma_registers = (volatile unsigned *)0x1f801080;
        volatile unsigned short *spu_registers = (volatile unsigned short *)0x1f801c00;
        unsigned dma_block_control, spu_control, mode, spu_delay_control, dma_command;
        spu_address = (int)spu_address >> 3;
        dma_command = 0x1000201;
        {
            volatile unsigned *spu_delay_register = (volatile unsigned *)0x1f801014;
            spu_control = spu_registers[213] & 0xffcf;
            mode = spu_control | 0x20;
            spu_delay_control = (*spu_delay_register & 0xf0ffffff) | 0x20000000;
            dma_block_control = ((size + GT2_SPU_DMA_FLUSH_BLOCK) << 16) | 16;
            if (read_from_spu) {
                dma_command = 0x1000200;
                spu_delay_control |= 0x2000000;
                mode |= 0x10;
            }
            spu_registers[211] = spu_address;
            spu_registers[213] = mode;
            *spu_delay_register = spu_delay_control;
            dma_registers[16] = (unsigned)src;
            dma_registers[17] = dma_block_control;
            dma_registers[18] = dma_command;
        }
    }
}
