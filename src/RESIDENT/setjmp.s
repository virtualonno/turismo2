	.text
	.set	noreorder

# setjmp(jmp_buf env)
#   Snapshots callee-saved MIPS registers ($ra, $sp, $fp, $s0-$s7, $gp) into env
#   and returns 0.
#   In:        a0 = env, s0-s7, fp
#   Out:       v0 = 0
#   Clobbers:  none
#   Preserves: s0-s7, gp, sp, fp, ra
	.globl	setjmp
	.ent	setjmp
setjmp:
	sw	$ra,0($4)
	sw	$sp,4($4)
	sw	$fp,8($4)
	sw	$16,12($4)
	sw	$17,16($4)
	sw	$18,20($4)
	sw	$19,24($4)
	sw	$20,28($4)
	sw	$21,32($4)
	sw	$22,36($4)
	sw	$23,40($4)
	sw	$gp,44($4)
	jr	$ra
	move	$2,$zero
	.end	setjmp

# longjmp(jmp_buf env, int val)
#   Restores callee-saved MIPS registers from env and returns val to the saved
#   setjmp call site.
#   In:        a0 = env, a1 = return value
#   Out:       v0 = val, s0-s7, fp
#   Clobbers:  gp, sp, ra
	.globl	longjmp
	.ent	longjmp
longjmp:
	lw	$ra,0($4)
	lw	$sp,4($4)
	lw	$fp,8($4)
	lw	$16,12($4)
	lw	$17,16($4)
	lw	$18,20($4)
	lw	$19,24($4)
	lw	$20,28($4)
	lw	$21,32($4)
	lw	$22,36($4)
	lw	$23,40($4)
	lw	$gp,44($4)
	jr	$ra
	move	$2,$5
	.end	longjmp
