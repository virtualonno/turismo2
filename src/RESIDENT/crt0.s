	opt	c+,at-,m+

	xdef	g_crt_argc
	xdef	g_crt_argv
	xdef	g_crt_saved_regs
	xdef	g_crt_saved_sp
	xref	g_crt_initial_sp
	xref	_fbss
	xref	_end
	xref	crt_exit
	xref	crt_init_heap_and_hardware
	xref	resident_main
	xdef	crt0_resident_entry

	section	.text

; crt0_resident_entry(int argc, char **argv)
;   Saves BIOS registers, clears BSS, initializes heap/hardware, calls resident_main.
;   In:        a0 = argc, a1 = argv, s0-s7, gp, sp, fp, ra
;   Out:       v0 = exit code, s0-s7, fp
;   Clobbers:  at, v1, a0-a3, t0-t9, gp, sp, ra, hi, lo
crt0_resident_entry:
	la	v0,g_crt_saved_regs
	lw	v1,g_crt_initial_sp
	sw	a0,-8(v0)
	sw	a1,-4(v0)
	sw	s0,0(v0)
	sw	s1,4(v0)
	sw	s2,8(v0)
	sw	s3,12(v0)
	sw	s4,16(v0)
	sw	s5,20(v0)
	sw	s6,24(v0)
	sw	s7,28(v0)
	sw	gp,32(v0)
	beq	v1,zero,.sp_ready
	sw	sp,36(v0)
	addu	sp,v1,zero
.sp_ready:
	sw	fp,40(v0)
	sw	ra,44(v0)
	addiu	sp,sp,-24
	la	v0,_end
	la	v1,_fbss
	beq	v0,v1,.clear_bss_done
	sw	ra,16(sp)
.clear_bss_loop:
	addiu	v0,v0,-4
	bne	v0,v1,.clear_bss_loop
	sw	zero,0(v0)
.clear_bss_done:
	jal	crt_init_heap_and_hardware
	nop
	lui	v0,(g_crt_argc+$8000)>>16
	lui	v1,(g_crt_argv+$8000)>>16
	opt	m-
	lw	a0,(g_crt_argc-(((g_crt_argc+$8000)>>16)<<16))(v0)
	lw	a1,(g_crt_argv-(((g_crt_argv+$8000)>>16)<<16))(v1)
	opt	m+
	jal	resident_main
	nop
	jal	crt_exit
	addu	a0,v0,zero
	la	v0,g_crt_saved_regs
	lw	s0,0(v0)
	lw	s1,4(v0)
	lw	s2,8(v0)
	lw	s3,12(v0)
	lw	s4,16(v0)
	lw	s5,20(v0)
	lw	s6,24(v0)
	lw	s7,28(v0)
	lw	gp,32(v0)
	lw	sp,36(v0)
	lw	ra,44(v0)
	lw	fp,40(v0)
	jr	ra
	addu	v0,a0,zero

	section	.data
g_crt_argc:
	dw	$00000000
g_crt_argv:
	dw	$00000000
g_crt_saved_regs:
	dw	$00000000,$00000000,$00000000,$00000000,$00000000,$00000000,$00000000,$00000000,$00000000
g_crt_saved_sp:
	dw	$00000000,$00000000,$00000000
