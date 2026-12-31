	opt	c+,at-,m+

	xref	g_sound_voice_state
	xdef	voice_alloc
	xdef	voice_start

	section	.text

; voice_alloc(unsigned int priority)
;   Allocates one of 24 SPU voices round-robin (a0 = priority), evicting oldest/lowest.
;   Out:       v0 = allocated voice index (0..23) or -1
;   Clobbers:  at, v0, v1, a1, a2, a3, t0-t9
;   Preserves: s0-s7, gp, sp, fp, ra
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
.scan_free_voice:
	bne	v0,a2,.check_free_voice
	addiu	v1,v1,40
	addiu	v1,a3,8
	nor	v0,zero,zero
.check_free_voice:
	lbu	t0,4(v1)
	lbu	t1,0(v1)
	bne	t0,zero,.next_free_voice
	addiu	v0,v0,1
	bne	t1,zero,.next_free_voice
	ori	t0,zero,$1
	sb	t0,4(v1)
	lbu	t1,0(v1)
	nop
	bne	t1,zero,.unlock_busy_voice
	nop
.claim_voice:
	sb	a0,3(v1)
	jr	ra
	sb	v0,0(a3)
.unlock_busy_voice:
	sb	zero,4(v1)
.next_free_voice:
	bne	a1,zero,.scan_free_voice
	addiu	a1,a1,-1
	xor	t6,t6,t6
	addiu	a1,zero,23
.scan_evict_voice:
	bne	v0,a2,.check_evict_voice
	addiu	v1,v1,40
	addiu	v1,a3,8
	nor	v0,zero,zero
.check_evict_voice:
	lbu	t0,4(v1)
	addiu	v0,v0,1
	bne	t0,zero,.next_evict_voice
	ori	t1,zero,$1
	sb	t1,4(v1)
	lw	t0,0(v1)
	ori	t2,zero,$1
	andi	t1,t0,$ff
	beq	t1,zero,.claim_voice
	srl	t3,t0,16
	bne	t1,t2,.unlock_evict_voice
	srl	t2,t0,24
	sltu	at,t2,a0
	bne	at,zero,.unlock_evict_voice
	andi	t3,t3,$ff
	bne	t3,zero,.compare_evict_candidate
	lw	t4,24(v1)
	lbu	t3,6(v1)
.compare_evict_candidate:
	beq	t6,zero,.select_evict_candidate
	nop
	bne	t2,t9,.unlock_prev_candidate
	slt	t0,t3,t8
	bne	t0,zero,.unlock_prev_candidate
	sltu	t0,t7,t4
	beq	t0,zero,.unlock_evict_voice
	nop
.unlock_prev_candidate:
	sb	zero,4(t6)
.select_evict_candidate:
	addu	t5,v0,zero
	addu	t6,v1,zero
	addu	t7,t4,zero
	addu	t8,t3,zero
	beq	zero,zero,.next_evict_voice
	addu	t9,t2,zero
.unlock_evict_voice:
	sb	zero,4(v1)
.next_evict_voice:
	bne	a1,zero,.scan_evict_voice
	addiu	a1,a1,-1
	bne	t6,zero,.evict_selected_voice
	addu	v0,t5,zero
	jr	ra
	nor	v0,zero,zero
.evict_selected_voice:
	lw	t0,20(t6)
	nor	t1,zero,zero
	beq	t0,zero,.finish_evicted_voice
	lui	t2,$100
	sw	zero,20(t6)
	sb	t1,0(t0)
.finish_evicted_voice:
	ori	t2,t2,$1
	sw	t2,4(t6)
	jr	ra
	sb	v0,0(a3)

; voice_start(int voice_index, const void *voice_params)
;   Programs a locked SPU voice slot from voice_params and arms key-on.
;   In:        a0 = voice index (0..23), a1 = voice parameter block
;   Out:       none
;   Clobbers:  at, a0, a2, t0-t4, hi, lo
;   Preserves: s0-s7, gp, sp, fp, ra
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
