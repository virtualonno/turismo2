	opt	c+,at-,m+

	xdef	dma_wait_mdec_in
	xdef	dma_wait_mdec_out
	xdef	dma_wait_gpu
	xdef	dma_wait_cdrom
	xdef	dma_wait_spu
	xdef	gpu_frame_reset

	section	.text

dma_wait_mdec_in:
	beq	zero,zero,.gpu_frame_reset_join
	addiu	a0,zero,0

dma_wait_mdec_out:
	beq	zero,zero,.gpu_frame_reset_join
	addiu	a0,zero,1

dma_wait_gpu:
	beq	zero,zero,.gpu_frame_reset_join
	addiu	a0,zero,2

dma_wait_cdrom:
	beq	zero,zero,.gpu_frame_reset_join
	addiu	a0,zero,3

dma_wait_spu:
	beq	zero,zero,.gpu_frame_reset_join
	addiu	a0,zero,4

gpu_frame_reset:
	addiu	a0,zero,6
.gpu_frame_reset_join:
	li	v0,$1f801080
	sll	a0,a0,4
	addu	a0,a0,v0
	li	v1,$002efb44
	lui	a1,$100
.gpu_frame_reset_loop:
	lw	v0,8(a0)
	nop
	and	v0,v0,a1
	beq	v0,zero,.gpu_frame_reset_loop_exit
	addiu	v1,v1,-1
	bne	v1,zero,.gpu_frame_reset_loop
	nop
.gpu_frame_reset_loop_exit:
	jr	ra
	nop
