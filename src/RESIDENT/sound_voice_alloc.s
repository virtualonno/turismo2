	opt	c+,at-,m+

	xref	g_sound_voice_state
	xdef	voice_alloc
	xdef	voice_start

	section	.text

voice_alloc:
	la	a3,g_sound_voice_state
	lb	v0,0(a3)
	addiu	a2,zero,23
	sll	at,v0,2
	addu	at,at,v0
	sll	v1,at,3
	addu	v1,v1,a3
	addiu	v1,v1,8
	addu	a1,a2,zero
.voice_alloc_loop:
	bne	v0,a2,.voice_alloc_skip
	addiu	v1,v1,40
	addiu	v1,a3,8
	nor	v0,zero,zero
.voice_alloc_skip:
	lbu	t0,4(v1)
	lbu	t1,0(v1)
	bne	t0,zero,.voice_alloc_next_2
	addiu	v0,v0,1
	bne	t1,zero,.voice_alloc_next_2
	ori	t0,zero,$1
	sb	t0,4(v1)
	lbu	t1,0(v1)
	nop
	bne	t1,zero,.voice_alloc_next
	nop
.voice_alloc_loop_2:
	sb	a0,3(v1)
	jr	ra
	sb	v0,0(a3)
.voice_alloc_next:
	sb	zero,4(v1)
.voice_alloc_next_2:
	bne	a1,zero,.voice_alloc_loop
	addiu	a1,a1,-1
	xor	t6,t6,t6
	addiu	a1,zero,23
.voice_alloc_loop_3:
	bne	v0,a2,.voice_alloc_skip_2
	addiu	v1,v1,40
	addiu	v1,a3,8
	nor	v0,zero,zero
.voice_alloc_skip_2:
	lbu	t0,4(v1)
	addiu	v0,v0,1
	bne	t0,zero,.voice_alloc_next_4
	ori	t1,zero,$1
	sb	t1,4(v1)
	lw	t0,0(v1)
	ori	t2,zero,$1
	andi	t1,t0,$ff
	beq	t1,zero,.voice_alloc_loop_2
	srl	t3,t0,16
	bne	t1,t2,.voice_alloc_next_3
	srl	t2,t0,24
	sltu	at,t2,a0
	bne	at,zero,.voice_alloc_next_3
	andi	t3,t3,$ff
	bne	t3,zero,.voice_alloc_skip_3
	lw	t4,24(v1)
	lbu	t3,6(v1)
.voice_alloc_skip_3:
	beq	t6,zero,.voice_alloc_skip_4
	nop
	bne	t2,t9,.voice_alloc_join
	slt	t0,t3,t8
	bne	t0,zero,.voice_alloc_join
	sltu	t0,t7,t4
	beq	t0,zero,.voice_alloc_next_3
	nop
.voice_alloc_join:
	sb	zero,4(t6)
.voice_alloc_skip_4:
	addu	t5,v0,zero
	addu	t6,v1,zero
	addu	t7,t4,zero
	addu	t8,t3,zero
	beq	zero,zero,.voice_alloc_next_4
	addu	t9,t2,zero
.voice_alloc_next_3:
	sb	zero,4(v1)
.voice_alloc_next_4:
	bne	a1,zero,.voice_alloc_loop_3
	addiu	a1,a1,-1
	bne	t6,zero,.voice_alloc_else
	addu	v0,t5,zero
	jr	ra
	nor	v0,zero,zero
.voice_alloc_else:
	lw	t0,20(t6)
	nor	t1,zero,zero
	beq	t0,zero,.voice_alloc_return
	lui	t2,$100
	sw	zero,20(t6)
	sb	t1,0(t0)
.voice_alloc_return:
	ori	t2,t2,$1
	sw	t2,4(t6)
	jr	ra
	sb	v0,0(a3)

voice_start:
	la	a2,g_sound_voice_state
	addiu	t0,a2,8
	sll	at,a0,2
	addu	at,at,a0
	sll	a0,at,3
	addu	a0,a0,t0
	addiu	t0,zero,2
	sb	t0,4(a0)
	lhu	t0,12(a1)
	lhu	t1,6(a2)
	sb	zero,1(a0)
	multu	t0,t1
	sw	zero,24(a0)
	sw	zero,32(a0)
	lw	t0,0(a1)
	lw	t1,4(a1)
	lw	t2,8(a1)
	mflo	t3
	lb	t4,15(a1)
	sw	t0,8(a0)
	sw	t1,12(a0)
	sw	t2,16(a0)
	sw	t3,28(a0)
	andi	t0,t4,$1
	sb	t0,36(a0)
	addiu	t0,zero,1
	sb	t0,2(a2)
	li	t0,$00010700
	jr	ra
	sw	t0,4(a0)
