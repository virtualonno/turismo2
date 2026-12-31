	.text
	.set	noreorder

# setjmp(jmp_buf env)
#   Snapshots callee-saved MIPS registers ($ra, $sp, $fp, $s0-$s7, $gp) into env
#   and returns 0.
#   In:        $a0 = env, $s0-$s7, $fp
#   Out:       $v0 = 0
#   Clobbers:  none
#   Preserves: $s0-$s7, $gp, $sp, $fp, $ra
	.globl	setjmp
	.ent	setjmp
setjmp:
	sw	$ra,0($a0)
	sw	$sp,4($a0)
	sw	$fp,8($a0)
	sw	$s0,12($a0)
	sw	$s1,16($a0)
	sw	$s2,20($a0)
	sw	$s3,24($a0)
	sw	$s4,28($a0)
	sw	$s5,32($a0)
	sw	$s6,36($a0)
	sw	$s7,40($a0)
	sw	$gp,44($a0)
	jr	$ra
	move	$v0,$zero
	.end	setjmp

# longjmp(jmp_buf env, int val)
#   Restores callee-saved MIPS registers from env and returns val to the saved
#   setjmp call site.
#   In:        $a0 = env, $a1 = return value
#   Out:       $v0 = val, $s0-$s7, $fp
#   Clobbers:  $gp, $sp, $ra
	.globl	longjmp
	.ent	longjmp
longjmp:
	lw	$ra,0($a0)
	lw	$sp,4($a0)
	lw	$fp,8($a0)
	lw	$s0,12($a0)
	lw	$s1,16($a0)
	lw	$s2,20($a0)
	lw	$s3,24($a0)
	lw	$s4,28($a0)
	lw	$s5,32($a0)
	lw	$s6,36($a0)
	lw	$s7,40($a0)
	lw	$gp,44($a0)
	jr	$ra
	move	$v0,$a1
	.end	longjmp
