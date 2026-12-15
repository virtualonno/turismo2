	opt	c+,at-,m-

	xref	g_sound_voice_state
	xdef	voice_set_priority
	xdef	voice_set_pitch
	xdef	voice_set_volume
	xdef	voice_key_off
	xdef	voice_release

	section	.text

voice_set_priority:
	lb	v0,0(a0)
	lui	a3,(g_sound_voice_state+$8000)>>16
	bltz	v0,.voice_set_priority_return_2
	addiu	a3,a3,(g_sound_voice_state-(((g_sound_voice_state+$8000)>>16)<<16))
	addiu	v1,a3,8
	sll	at,v0,2
	addu	at,at,v0
	sll	v0,at,3
	addu	v0,v0,v1
	addiu	t0,zero,1
	lbu	v1,4(v0)
	sb	t0,4(v0)
	lw	t0,20(v0)
	nop
	bne	t0,a0,.voice_set_priority_return
	nop
	sb	a1,3(v0)
.voice_set_priority_return:
	jr	ra
	sb	v1,4(v0)
.voice_set_priority_return_2:
	jr	ra
	nop

voice_set_pitch:
	lb	v0,0(a0)
	lui	v1,(g_sound_voice_state+8+$8000)>>16
	bltz	v0,.voice_set_pitch_return_2
	addiu	v1,v1,(g_sound_voice_state+8-(((g_sound_voice_state+8+$8000)>>16)<<16))
	sll	at,v0,2
	addu	at,at,v0
	sll	v0,at,3
	addu	v0,v0,v1
	addiu	t0,zero,1
	lbu	v1,4(v0)
	sb	t0,4(v0)
	lw	t0,20(v0)
	nop
	bne	t0,a0,.voice_set_pitch_return
	ori	t1,zero,$2
	sb	t1,4(v0)
	lbu	t1,5(v0)
	sh	a1,12(v0)
	ori	t1,t1,$1
	sb	t1,5(v0)
.voice_set_pitch_return:
	jr	ra
	sb	v1,4(v0)
.voice_set_pitch_return_2:
	jr	ra
	nop

voice_set_volume:
	lb	v0,0(a0)
	lui	v1,(g_sound_voice_state+8+$8000)>>16
	bltz	v0,.voice_set_volume_return_2
	addiu	v1,v1,(g_sound_voice_state+8-(((g_sound_voice_state+8+$8000)>>16)<<16))
	sll	at,v0,2
	addu	at,at,v0
	sll	v0,at,3
	addu	v0,v0,v1
	addiu	t0,zero,1
	lbu	v1,4(v0)
	sb	t0,4(v0)
	lw	t0,20(v0)
	addiu	t1,zero,2
	bne	t0,a0,.voice_set_volume_return
	lw	a1,0(a1)
	sb	t1,4(v0)
	lbu	t1,5(v0)
	sw	a1,8(v0)
	ori	t1,t1,$2
	sb	t1,5(v0)
.voice_set_volume_return:
	jr	ra
	sb	v1,4(v0)
.voice_set_volume_return_2:
	jr	ra
	nop

voice_key_off:
	lb	v0,0(a0)
	lui	v1,(g_sound_voice_state+8+$8000)>>16
	bltz	v0,.fn3_return_2
	addiu	v1,v1,(g_sound_voice_state+8-(((g_sound_voice_state+8+$8000)>>16)<<16))
	sll	at,v0,2
	addu	at,at,v0
	sll	v0,at,3
	addu	v0,v0,v1
	addiu	t0,zero,1
	lbu	v1,4(v0)
	sb	t0,4(v0)
	lw	t0,20(v0)
	ori	t1,zero,$100
	bne	t0,a0,.fn3_return
	nop
	sh	t1,6(v0)
.fn3_return:
	jr	ra
	sb	v1,4(v0)
.fn3_return_2:
	jr	ra
	nop

voice_release:
	lb	v0,0(a0)
	lui	v1,(g_sound_voice_state+8+$8000)>>16
	bltz	v0,.fn4_return_2
	addiu	v1,v1,(g_sound_voice_state+8-(((g_sound_voice_state+8+$8000)>>16)<<16))
	sll	at,v0,2
	addu	at,at,v0
	sll	v0,at,3
	addu	v0,v0,v1
	addiu	t0,zero,1
	lbu	v1,4(v0)
	sb	t0,4(v0)
	lw	t0,20(v0)
	nop
	bne	t0,a0,.fn4_return
	nor	t0,zero,zero
	sb	t0,0(a0)
	sw	zero,20(v0)
.fn4_return:
	jr	ra
	sb	v1,4(v0)
.fn4_return_2:
	jr	ra
	nop
