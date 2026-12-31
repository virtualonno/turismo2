	opt	c+,at-,m-

	xref	g_sound_voice_state
	xdef	sound_voice_set_mute_flag

	section	.text

; sound_voice_set_mute_flag(signed char *handle, unsigned int mute_flag)
;   Updates a live voice slot's mute flag and marks the voice table dirty.
;   In:        a0 = voice handle pointer, a1 = mute flag byte
;   Out:       none
;   Clobbers:  at, v0, v1, a3, t0, t1
;   Preserves: s0-s7, gp, sp, fp, ra
sound_voice_set_mute_flag:
	lb	v0,0(a0)
	lui	a3,(g_sound_voice_state+$8000)>>16
	bltz	v0,.L_voice_mute_exit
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
	addiu	t1,zero,2
	bne	t0,a0,.L_voice_mute_done
	ori	t0,zero,1
	sb	a1,36(v0)
	sb	t0,2(a3)
.L_voice_mute_done:
	jr	ra
	sb	v1,4(v0)
.L_voice_mute_exit:
	jr	ra
	nop
