	.text
	.set	noreorder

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
