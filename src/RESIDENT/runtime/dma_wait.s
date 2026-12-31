	opt	c+,at-,m+

	xdef	dma_wait_mdec_in
	xdef	dma_wait_mdec_out
	xdef	dma_wait_gpu
	xdef	dma_wait_cdrom
	xdef	dma_wait_spu
	xdef	gpu_frame_reset

	section	.text
DMA_CH_BASE equ $1f801080

; dma_wait_mdec_in()
;   Selects PS1 DMA channel 0 (MDECin) and tail-jumps to .dma_wait_channel
;   (shared poll loop clobbers v0, v1, a0, a1).
;   In:        none
;   Out:       a0 = channel index (0)
;   Clobbers:  none
;   Preserves: s0-s7, gp, sp, fp, ra
dma_wait_mdec_in:
	beq	zero,zero,.dma_wait_channel
	addiu	a0,zero,0

; dma_wait_mdec_out()
;   Selects PS1 DMA channel 1 (MDECout) and tail-jumps to .dma_wait_channel
;   (shared poll loop clobbers v0, v1, a0, a1).
;   In:        none
;   Out:       a0 = channel index (1)
;   Clobbers:  none
;   Preserves: s0-s7, gp, sp, fp, ra
dma_wait_mdec_out:
	beq	zero,zero,.dma_wait_channel
	addiu	a0,zero,1

; dma_wait_gpu()
;   Selects PS1 DMA channel 2 (GPU) and tail-jumps to .dma_wait_channel
;   (shared poll loop clobbers v0, v1, a0, a1).
;   In:        none
;   Out:       a0 = channel index (2)
;   Clobbers:  none
;   Preserves: s0-s7, gp, sp, fp, ra
dma_wait_gpu:
	beq	zero,zero,.dma_wait_channel
	addiu	a0,zero,2

; dma_wait_cdrom()
;   Selects PS1 DMA channel 3 (CDROM) and tail-jumps to .dma_wait_channel
;   (shared poll loop clobbers v0, v1, a0, a1).
;   In:        none
;   Out:       a0 = channel index (3)
;   Clobbers:  none
;   Preserves: s0-s7, gp, sp, fp, ra
dma_wait_cdrom:
	beq	zero,zero,.dma_wait_channel
	addiu	a0,zero,3

; dma_wait_spu()
;   Selects PS1 DMA channel 4 (SPU) and tail-jumps to .dma_wait_channel
;   (shared poll loop clobbers v0, v1, a0, a1).
;   In:        none
;   Out:       a0 = channel index (4)
;   Clobbers:  none
;   Preserves: s0-s7, gp, sp, fp, ra
dma_wait_spu:
	beq	zero,zero,.dma_wait_channel
	addiu	a0,zero,4

; gpu_frame_reset()
;   Polls PS1 DMA channel 6 (OTC) CHCR busy bit until clear or timeout.
;   In:        none
;   Out:       none
;   Clobbers:  v0, v1, a0, a1
;   Preserves: s0-s7, gp, sp, fp, ra
gpu_frame_reset:
	addiu	a0,zero,6
.dma_wait_channel:
	li	v0,DMA_CH_BASE
	sll	a0,a0,4
	addu	a0,a0,v0
	li	v1,$002efb44
	lui	a1,$100
.dma_poll_loop:
	lw	v0,8(a0)
	nop
	and	v0,v0,a1
	beq	v0,zero,.dma_poll_done
	addiu	v1,v1,-1
	bne	v1,zero,.dma_poll_loop
	nop
.dma_poll_done:
	jr	ra
	nop
