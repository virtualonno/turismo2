	opt	c+,at-,m-

	xref	g_sound_voice_state
	xdef	voice_set_priority
	xdef	voice_set_pitch
	xdef	voice_set_volume
	xdef	voice_key_off
	xdef	voice_release

	section	.text

; voice_set_priority(signed char *handle, unsigned int priority)
;   Updates the priority byte of a live voice slot under its lock byte.
;   In:        a0 = voice handle pointer, a1 = priority byte
;   Out:       none
;   Clobbers:  at, v0, v1, a3, t0
;   Preserves: s0-s7, gp, sp, fp, ra
voice_set_priority:
	lb	v0,0(a0)
	lui	a3,(g_sound_voice_state+$8000)>>16
	bltz	v0,.voice_set_priority_invalid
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
	bne	t0,a0,.voice_set_priority_unlock
	nop
	sb	a1,3(v0)
.voice_set_priority_unlock:
	jr	ra
	sb	v1,4(v0)
.voice_set_priority_invalid:
	jr	ra
	nop

; voice_set_pitch(signed char *handle, unsigned short pitch)
;   Updates a live voice slot's SPU pitch register value and dirty flag.
;   In:        a0 = voice handle pointer, a1 = SPU pitch value
;   Out:       none
;   Clobbers:  at, v0, v1, t0, t1
;   Preserves: s0-s7, gp, sp, fp, ra
voice_set_pitch:
	lb	v0,0(a0)
	lui	v1,(g_sound_voice_state+8+$8000)>>16
	bltz	v0,.voice_set_pitch_invalid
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
	bne	t0,a0,.voice_set_pitch_unlock
	ori	t1,zero,$2
	sb	t1,4(v0)
	lbu	t1,5(v0)
	sh	a1,12(v0)
	ori	t1,t1,$1
	sb	t1,5(v0)
.voice_set_pitch_unlock:
	jr	ra
	sb	v1,4(v0)
.voice_set_pitch_invalid:
	jr	ra
	nop

; voice_set_volume(signed char *handle, const unsigned int *stereo_volume)
;   Updates a live voice slot's packed L/R volume word and dirty flag.
;   In:        a0 = voice handle pointer, a1 = pointer to packed L/R volume word
;   Out:       none
;   Clobbers:  at, v0, v1, a1, t0, t1
;   Preserves: s0-s7, gp, sp, fp, ra
voice_set_volume:
	lb	v0,0(a0)
	lui	v1,(g_sound_voice_state+8+$8000)>>16
	bltz	v0,.voice_set_volume_invalid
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
	bne	t0,a0,.voice_set_volume_unlock
	lw	a1,0(a1)
	sb	t1,4(v0)
	lbu	t1,5(v0)
	sw	a1,8(v0)
	ori	t1,t1,$2
	sb	t1,5(v0)
.voice_set_volume_unlock:
	jr	ra
	sb	v1,4(v0)
.voice_set_volume_invalid:
	jr	ra
	nop

; voice_key_off(signed char *handle)
;   Requests SPU key-off on a live voice slot under its lock byte.
;   In:        a0 = voice handle pointer
;   Out:       none
;   Clobbers:  at, v0, v1, t0, t1
;   Preserves: s0-s7, gp, sp, fp, ra
voice_key_off:
	lb	v0,0(a0)
	lui	v1,(g_sound_voice_state+8+$8000)>>16
	bltz	v0,.voice_key_off_invalid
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
	bne	t0,a0,.voice_key_off_unlock
	nop
	sh	t1,6(v0)
.voice_key_off_unlock:
	jr	ra
	sb	v1,4(v0)
.voice_key_off_invalid:
	jr	ra
	nop

; voice_release(signed char *handle)
;   Detaches handle from its SPU voice slot (setting *handle = -1) under lock.
;   In:        a0 = voice handle pointer
;   Out:       none
;   Clobbers:  at, v0, v1, t0
;   Preserves: s0-s7, gp, sp, fp, ra
voice_release:
	lb	v0,0(a0)
	lui	v1,(g_sound_voice_state+8+$8000)>>16
	bltz	v0,.voice_release_invalid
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
	bne	t0,a0,.voice_release_unlock
	nor	t0,zero,zero
	sb	t0,0(a0)
	sw	zero,20(v0)
.voice_release_unlock:
	jr	ra
	sb	v1,4(v0)
.voice_release_invalid:
	jr	ra
	nop
