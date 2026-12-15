.text
.align 2
.globl race_render_unclipped_object_part
race_render_unclipped_object_part:
.set noreorder
.set noat
	addiu $sp, $sp, -16
	sw $s0, 0($sp)
	addu $s0, $a0, $zero
	sw $s2, 8($sp)
	sw $s1, 4($sp)
	lw $v0, 0($s0)
	lui $at, 0x1f80
	sw $v0, 112($at)
	lhu $v1, 48($s0)
	lw $t2, 4($s0)
	beq $v1, $zero, .Lpoly_9cf8
	lui $t4, 0x1f80
	lw $t0, 104($t4)
	sll $v0, $v1, 0x1
	addu $v0, $v0, $v1
	sll $v0, $v0, 0x2
	addu $t5, $t2, $v0
.Lpoly_9b9c:
	lw $v1, 112($t4)
	lw $t1, 0($t2)
	lw $t3, 4($t2)
	sll $v0, $t1, 0x3
	andi $v0, $v0, 0x1ff8
	addu $v0, $v0, $v1
	lw $a2, 0($v0)
	lw $a3, 4($v0)
	sra $v0, $t1, 0x7
	andi $v0, $v0, 0x1ff8
	addu $v0, $v0, $v1
	lw $a0, 0($v0)
	lw $a1, 4($v0)
	sra $v0, $t1, 0x11
	andi $v0, $v0, 0x1ff8
	addu $v0, $v0, $v1
	lw $v1, 0($v0)
	lw $v0, 4($v0)
	mtc2 $a2, $0
	mtc2 $a3, $1
	mtc2 $a0, $4
	mtc2 $a1, $5
	mtc2 $v1, $2
	mtc2 $v0, $3
	c2 0x280030
	lw $v0, 8($t2)
	nop
	mtc2 $v0, $6
	cfc2 $v0, $31
	mfc2 $a1, $17
	mfc2 $a3, $18
	mfc2 $a2, $19
	c2 0x1400006
	mfc2 $v1, $24
	nop
	bltz $v0, .Lpoly_9ce8
	and $a0, $v1, $t1
	beq $v1, $zero, .Lpoly_9ce8
	nop
	bltz $a0, .Lpoly_9ce8
	nop
	lw $v0, 932($t4)
	addiu $v0, $zero, 1024
	and $v0, $t3, $v0
	addiu $v0, $zero, 0
	mtc2 $v0, $8
	c2 0x780010
	lw $v1, 152($t4)
	srl $v0, $t1, 0x1e
	andi $v0, $v0, 0x1
	lw $a0, 100($t4)
	slt $at, $a1, $a2
	bne $at, $v0, .Lpoly_9c78
	nop
	addu $a1, $a2, $zero
.Lpoly_9c78:
	slt $at, $a1, $a3
	bne $at, $v0, .Lpoly_9c88
	sra $a1, $a1, 0x0
	sra $a1, $a3, 0x0
.Lpoly_9c88:
	sllv $a1, $a1, $v1
	srl $a1, $a1, 0xd
	subu $v0, $zero, $v0
	andi $v0, $v0, 0x60
	addu $a1, $a1, $v0
	slti $a2, $a1, 4096
	bne $a2, $zero, .Lpoly_9cac
	sll $a1, $a1, 0x2
	addiu $a1, $zero, 16380
.Lpoly_9cac:
	addu $a2, $a0, $a1
	lw $v1, 108($t4)
	lwl $a0, 2($a2)
	swc2 $22, 4($t0)
	sll $v0, $t0, 0x8
	swl $v0, 2($a2)
	swc2 $12, 8($t0)
	swc2 $13, 16($t0)
	swc2 $14, 12($t0)
	addiu $v0, $zero, 4
	sb $v0, 3($t0)
	sltu $v0, $v1, $t0
	swl $a0, 2($t0)
	bne $v0, $zero, .Lpoly_9cf4
	addiu $t0, $t0, 20
.Lpoly_9ce8:
	addiu $t2, $t2, 12
	bne $t2, $t5, .Lpoly_9b9c
	nop
.Lpoly_9cf4:
	sw $t0, 104($t4)
.Lpoly_9cf8:
	lhu $v1, 50($s0)
	lw $t5, 8($s0)
	beq $v1, $zero, .Lpoly_9ee0
	lui $t6, 0x1f80
	lw $t3, 104($t6)
	sll $v0, $v1, 0x1
	addu $v0, $v0, $v1
	sll $v0, $v0, 0x2
	addu $t8, $t5, $v0
.Lpoly_9d1c:
	lw $v1, 112($t6)
	lw $t4, 0($t5)
	lw $t7, 4($t5)
	sll $v0, $t4, 0x3
	andi $v0, $v0, 0x1ff8
	addu $v0, $v0, $v1
	lw $t1, 0($v0)
	lw $t2, 4($v0)
	sra $v0, $t4, 0x7
	andi $v0, $v0, 0x1ff8
	addu $v0, $v0, $v1
	lw $a2, 0($v0)
	lw $a3, 4($v0)
	sra $v0, $t4, 0x11
	andi $v0, $v0, 0x1ff8
	addu $v0, $v0, $v1
	lw $a0, 0($v0)
	lw $a1, 4($v0)
	sll $v0, $t7, 0x3
	andi $v0, $v0, 0x1ff8
	addu $v0, $v0, $v1
	lw $t0, 0($v0)
	lw $v0, 4($v0)
	mtc2 $t1, $4
	mtc2 $t2, $5
	mtc2 $a2, $0
	mtc2 $a3, $1
	mtc2 $a0, $2
	mtc2 $a1, $3
	c2 0x280030
	cfc2 $v1, $31
	swc2 $12, 192($t6)
	mfc2 $a1, $17
	mfc2 $t1, $18
	mfc2 $t2, $19
	c2 0x1400006
	mtc2 $t0, $0
	mtc2 $v0, $1
	mfc2 $a0, $24
	c2 0x180001
	cfc2 $v0, $31
	mfc2 $t0, $19
	c2 0x1400006
	mfc2 $a2, $24
	or $v0, $v1, $v0
	bltz $v0, .Lpoly_9ed0
	nop
	subu $a0, $zero, $a0
	addiu $a3, $a0, -1
	or $v0, $a0, $a2
	beq $v0, $zero, .Lpoly_9ed0
	addiu $v1, $a2, -1
	and $v0, $a3, $v1
	and $v0, $v0, $t4
	bltz $v0, .Lpoly_9ed0
	nop
	srl $v1, $t4, 0x1e
	andi $v1, $v1, 0x1
	slt $at, $a1, $t1
	bne $at, $v1, .Lpoly_9e14
	nop
	addu $a1, $t1, $zero
.Lpoly_9e14:
	slt $at, $a1, $t2
	bne $at, $v1, .Lpoly_9e24
	nop
	addu $a1, $t2, $zero
.Lpoly_9e24:
	slt $at, $a1, $t0
	bne $at, $v1, .Lpoly_9e34
	sra $a1, $a1, 0x0
	sra $a1, $t0, 0x0
.Lpoly_9e34:
	lw $v0, 152($t6)
	lw $a0, 100($t6)
	sllv $a1, $a1, $v0
	srl $a1, $a1, 0xd
	subu $v1, $zero, $v1
	andi $v1, $v1, 0x60
	addu $a1, $a1, $v1
	slti $a2, $a1, 4096
	bne $a2, $zero, .Lpoly_9e60
	sll $a1, $a1, 0x2
	addiu $a1, $zero, 16380
.Lpoly_9e60:
	addu $a2, $a0, $a1
	lw $v1, 8($t5)
	lw $v0, 932($t6)
	addiu $v0, $zero, 1024
	and $v0, $t7, $v0
	addiu $v0, $zero, 0
	mtc2 $v1, $6
	mtc2 $v0, $8
	nop
	c2 0x780010
	mfc2 $v1, $22
	lw $a0, 108($t6)
	sw $v1, 4($t3)
	lw $v1, 192($t6)
	lwl $v0, 2($a2)
	swc2 $13, 8($t3)
	sw $v1, 12($t3)
	swc2 $14, 16($t3)
	swc2 $12, 20($t3)
	lui $v1, 0x500
	srl $v0, $v0, 0x8
	or $v0, $v0, $v1
	sw $v0, 0($t3)
	sll $v0, $t3, 0x8
	swl $v0, 2($a2)
	sltu $v0, $a0, $t3
	bne $v0, $zero, .Lpoly_9edc
	addiu $t3, $t3, 24
.Lpoly_9ed0:
	addiu $t5, $t5, 12
	bne $t5, $t8, .Lpoly_9d1c
	nop
.Lpoly_9edc:
	sw $t3, 104($t6)
.Lpoly_9ee0:
	lhu $v1, 52($s0)
	lw $t2, 12($s0)
	beq $v1, $zero, .Lpoly_a078
	lui $t3, 0x1f80
	lw $t0, 104($t3)
	sll $v0, $v1, 0x2
	addu $v0, $v0, $v1
	sll $v0, $v0, 0x2
	addu $t5, $t2, $v0
.Lpoly_9f04:
	lw $v1, 112($t3)
	lw $t1, 0($t2)
	lw $t4, 4($t2)
	sll $v0, $t1, 0x3
	andi $v0, $v0, 0x1ff8
	addu $v0, $v0, $v1
	lw $a2, 0($v0)
	lw $a3, 4($v0)
	sra $v0, $t1, 0x7
	andi $v0, $v0, 0x1ff8
	addu $v0, $v0, $v1
	lw $a0, 0($v0)
	lw $a1, 4($v0)
	sra $v0, $t1, 0x11
	andi $v0, $v0, 0x1ff8
	addu $v0, $v0, $v1
	lw $v1, 0($v0)
	lw $v0, 4($v0)
	mtc2 $a2, $0
	mtc2 $a3, $1
	mtc2 $a0, $4
	mtc2 $a1, $5
	mtc2 $v1, $2
	mtc2 $v0, $3
	c2 0x280030
	lw $v0, 8($t2)
	lw $v1, 12($t2)
	lw $a0, 16($t2)
	mtc2 $v0, $6
	mtc2 $v0, $20
	mtc2 $v1, $21
	mtc2 $a0, $22
	cfc2 $v0, $31
	mfc2 $a1, $17
	mfc2 $a3, $18
	mfc2 $a2, $19
	c2 0x1400006
	mfc2 $v1, $24
	nop
	bltz $v0, .Lpoly_a068
	and $a0, $v1, $t1
	beq $v1, $zero, .Lpoly_a068
	nop
	bltz $a0, .Lpoly_a068
	nop
	lw $v0, 932($t3)
	addiu $v0, $zero, 1024
	and $v0, $t4, $v0
	addiu $v0, $zero, 0
	mtc2 $v0, $8
	c2 0xf8002a
	lw $v1, 152($t3)
	srl $v0, $t1, 0x1e
	andi $v0, $v0, 0x1
	lw $a0, 100($t3)
	slt $at, $a1, $a2
	bne $at, $v0, .Lpoly_9ff0
	nop
	addu $a1, $a2, $zero
.Lpoly_9ff0:
	slt $at, $a1, $a3
	bne $at, $v0, .Lpoly_a000
	sra $a1, $a1, 0x0
	sra $a1, $a3, 0x0
.Lpoly_a000:
	sllv $a1, $a1, $v1
	srl $a1, $a1, 0xd
	subu $v0, $zero, $v0
	andi $v0, $v0, 0x60
	addu $a1, $a1, $v0
	slti $a2, $a1, 4096
	bne $a2, $zero, .Lpoly_a024
	sll $a1, $a1, 0x2
	addiu $a1, $zero, 16380
.Lpoly_a024:
	addu $a2, $a0, $a1
	lw $v1, 108($t3)
	lwl $a0, 2($a2)
	swc2 $20, 4($t0)
	swc2 $21, 12($t0)
	swc2 $22, 20($t0)
	sll $v0, $t0, 0x8
	swl $v0, 2($a2)
	swc2 $12, 8($t0)
	swc2 $13, 24($t0)
	swc2 $14, 16($t0)
	addiu $v0, $zero, 6
	sb $v0, 3($t0)
	sltu $v0, $v1, $t0
	swl $a0, 2($t0)
	bne $v0, $zero, .Lpoly_a074
	addiu $t0, $t0, 28
.Lpoly_a068:
	addiu $t2, $t2, 20
	bne $t2, $t5, .Lpoly_9f04
	nop
.Lpoly_a074:
	sw $t0, 104($t3)
.Lpoly_a078:
	lhu $v1, 54($s0)
	lw $t5, 16($s0)
	beq $v1, $zero, .Lpoly_a290
	lui $t6, 0x1f80
	lw $t3, 104($t6)
	sll $v0, $v1, 0x1
	addu $v0, $v0, $v1
	sll $v0, $v0, 0x3
	addu $t8, $t5, $v0
.Lpoly_a09c:
	lw $v1, 112($t6)
	lw $t4, 0($t5)
	lw $t7, 4($t5)
	sll $v0, $t4, 0x3
	andi $v0, $v0, 0x1ff8
	addu $v0, $v0, $v1
	lw $t1, 0($v0)
	lw $t2, 4($v0)
	sra $v0, $t4, 0x7
	andi $v0, $v0, 0x1ff8
	addu $v0, $v0, $v1
	lw $a2, 0($v0)
	lw $a3, 4($v0)
	sra $v0, $t4, 0x11
	andi $v0, $v0, 0x1ff8
	addu $v0, $v0, $v1
	lw $a0, 0($v0)
	lw $a1, 4($v0)
	sll $v0, $t7, 0x3
	andi $v0, $v0, 0x1ff8
	addu $v0, $v0, $v1
	lw $t0, 0($v0)
	lw $v0, 4($v0)
	mtc2 $t1, $4
	mtc2 $t2, $5
	mtc2 $a2, $0
	mtc2 $a3, $1
	mtc2 $a0, $2
	mtc2 $a1, $3
	c2 0x280030
	cfc2 $v1, $31
	swc2 $12, 192($t6)
	mfc2 $a1, $17
	mfc2 $t1, $18
	mfc2 $t2, $19
	c2 0x1400006
	mtc2 $t0, $0
	mtc2 $v0, $1
	mfc2 $a0, $24
	c2 0x180001
	cfc2 $v0, $31
	mfc2 $t0, $19
	c2 0x1400006
	mfc2 $a2, $24
	or $v0, $v1, $v0
	bltz $v0, .Lpoly_a280
	nop
	subu $a0, $zero, $a0
	addiu $a3, $a0, -1
	or $v0, $a0, $a2
	beq $v0, $zero, .Lpoly_a280
	addiu $v1, $a2, -1
	and $v0, $a3, $v1
	and $v0, $v0, $t4
	bltz $v0, .Lpoly_a280
	nop
	srl $v1, $t4, 0x1e
	andi $v1, $v1, 0x1
	slt $at, $a1, $t1
	bne $at, $v1, .Lpoly_a194
	nop
	addu $a1, $t1, $zero
.Lpoly_a194:
	slt $at, $a1, $t2
	bne $at, $v1, .Lpoly_a1a4
	nop
	addu $a1, $t2, $zero
.Lpoly_a1a4:
	slt $at, $a1, $t0
	bne $at, $v1, .Lpoly_a1b4
	sra $a1, $a1, 0x0
	sra $a1, $t0, 0x0
.Lpoly_a1b4:
	lw $v0, 152($t6)
	lw $a0, 100($t6)
	sllv $a1, $a1, $v0
	srl $a1, $a1, 0xd
	subu $v1, $zero, $v1
	andi $v1, $v1, 0x60
	addu $a1, $a1, $v1
	slti $a3, $a1, 4096
	bne $a3, $zero, .Lpoly_a1e0
	sll $a1, $a1, 0x2
	addiu $a1, $zero, 16380
.Lpoly_a1e0:
	addu $a3, $a0, $a1
	lw $a2, 8($t5)
	lw $v1, 12($t5)
	lw $a0, 16($t5)
	lw $a1, 20($t5)
	lw $v0, 932($t6)
	addiu $v0, $zero, 1024
	and $v0, $t7, $v0
	addiu $v0, $zero, 0
	mtc2 $a2, $6
	mtc2 $v0, $8
	nop
	c2 0x780010
	mfc2 $a2, $22
	mtc2 $v1, $20
	mtc2 $a0, $21
	mtc2 $a1, $22
	nop
	nop
	c2 0xf8002a
	lw $a0, 108($t6)
	sw $a2, 4($t3)
	swc2 $20, 12($t3)
	swc2 $21, 28($t3)
	swc2 $22, 20($t3)
	lw $v1, 192($t6)
	lwl $v0, 2($a3)
	swc2 $13, 8($t3)
	sw $v1, 16($t3)
	swc2 $14, 24($t3)
	swc2 $12, 32($t3)
	lui $v1, 0x800
	srl $v0, $v0, 0x8
	or $v0, $v0, $v1
	sw $v0, 0($t3)
	sll $v0, $t3, 0x8
	swl $v0, 2($a3)
	sltu $v0, $a0, $t3
	bne $v0, $zero, .Lpoly_a28c
	addiu $t3, $t3, 36
.Lpoly_a280:
	addiu $t5, $t5, 24
	bne $t5, $t8, .Lpoly_a09c
	nop
.Lpoly_a28c:
	sw $t3, 104($t6)
.Lpoly_a290:
	lhu $v1, 56($s0)
	lw $t2, 20($s0)
	beq $v1, $zero, .Lpoly_a930
	lui $t7, 0x1f80
	addiu $v0, $zero, 1152
	sh $v0, 916($t7)
	lw $t0, 104($t7)
	sll $v0, $v1, 0x1
	addu $v0, $v0, $v1
	sll $v0, $v0, 0x3
	addu $s1, $t2, $v0
.Lpoly_a2bc:
	lw $v1, 112($t7)
	lw $t3, 0($t2)
	lw $t4, 4($t2)
	sll $v0, $t3, 0x3
	andi $v0, $v0, 0x1ff8
	addu $v0, $v0, $v1
	lw $a2, 0($v0)
	lw $a3, 4($v0)
	sra $v0, $t3, 0x7
	andi $v0, $v0, 0x1ff8
	addu $v0, $v0, $v1
	lw $a0, 0($v0)
	lw $a1, 4($v0)
	sra $v0, $t3, 0x11
	andi $v0, $v0, 0x1ff8
	addu $v0, $v0, $v1
	lw $v1, 0($v0)
	lw $v0, 4($v0)
	mtc2 $a2, $0
	mtc2 $a3, $1
	mtc2 $a0, $4
	mtc2 $a1, $5
	mtc2 $v1, $2
	mtc2 $v0, $3
	c2 0x280030
	lw $v0, 8($t2)
	nop
	mtc2 $v0, $6
	cfc2 $v0, $31
	mfc2 $a1, $17
	mfc2 $a3, $18
	mfc2 $a2, $19
	c2 0x1400006
	mfc2 $t1, $24
	nop
	bltz $v0, .Lpoly_a920
	and $v1, $t1, $t3
	beq $t1, $zero, .Lpoly_a920
	nop
	bltz $v1, .Lpoly_a920
	nop
	lw $v0, 932($t7)
	addiu $v0, $zero, 1024
	and $v0, $t4, $v0
	addiu $v0, $zero, 0
	mtc2 $v0, $8
	c2 0x780010
	lw $v1, 152($t7)
	srl $v0, $t3, 0x1e
	andi $v0, $v0, 0x1
	lw $a0, 100($t7)
	slt $at, $a1, $a2
	bne $at, $v0, .Lpoly_a398
	nop
	addu $a1, $a2, $zero
.Lpoly_a398:
	slt $at, $a1, $a3
	bne $at, $v0, .Lpoly_a3a8
	sra $a1, $a1, 0x0
	sra $a1, $a3, 0x0
.Lpoly_a3a8:
	sllv $a1, $a1, $v1
	srl $a1, $a1, 0xd
	subu $v0, $zero, $v0
	andi $v0, $v0, 0x60
	addu $a1, $a1, $v0
	slti $a2, $a1, 4096
	bne $a2, $zero, .Lpoly_a3cc
	sll $a1, $a1, 0x2
	addiu $a1, $zero, 16380
.Lpoly_a3cc:
	addu $a2, $a0, $a1
	lw $a1, 12($t2)
	lw $a3, 16($t2)
	lw $t3, 20($t2)
	bgez $t1, .Lpoly_a3ec
	slti $v0, $t1, 1153
	subu $t1, $zero, $t1
	slti $v0, $t1, 1153
.Lpoly_a3ec:
	bne $v0, $zero, .Lpoly_a8dc
	nop
	sw $t0, 104($t7)
	sw $t2, 936($t7)
	sw $a2, 156($t7)
	sw $a3, 164($t7)
	swl $a1, 165($t7)
	swc2 $0, 168($t7)
	swc2 $1, 172($t7)
	swc2 $4, 184($t7)
	swc2 $5, 188($t7)
	swc2 $2, 200($t7)
	swc2 $3, 204($t7)
	sh $a1, 174($t7)
	sh $a3, 190($t7)
	sh $t3, 206($t7)
	swc2 $12, 176($t7)
	swc2 $14, 192($t7)
	swc2 $13, 208($t7)
	swc2 $22, 160($t7)
	lui $a2, 0x1f80
	ori $a2, $a2, 0xa8
	lui $t4, 0x1f80
	lw $a3, 104($t4)
	addu $t2, $t4, $zero
	ori $t2, $t2, 0xe8
	addu $a1, $t4, $zero
	ori $a1, $a1, 0xe8
	addu $t0, $t4, $zero
	ori $t0, $t0, 0xf4
	addu $v1, $t4, $zero
	ori $v1, $v1, 0xb7
.Lpoly_a46c:
	lbu $a0, 0($v1)
	sw $a2, 0($a1)
	andi $v0, $a0, 0x20
	beq $v0, $zero, .Lpoly_a4a4
	addiu $a1, $a1, 4
	lwc2 $0, 0($a2)
	lwc2 $1, -11($v1)
	nop
	c2 0x180001
	cfc2 $v0, $31
	swc2 $14, -7($v1)
	bltz $v0, .Lpoly_a4a4
	andi $a0, $a0, 0x1f
	sb $a0, 0($v1)
.Lpoly_a4a4:
	addiu $v1, $v1, 16
	bne $a1, $t0, .Lpoly_a46c
	addiu $a2, $a2, 16
	sw $a3, 904($t4)
	sw $a3, 908($t4)
	sll $a3, $a3, 0x8
	swl $a3, 914($t4)
	addiu $s2, $zero, 7
	sb $s2, 915($t4)
.Lpoly_a4c8:
	addiu $t1, $t2, 16
	lw $a2, 0($t2)
	lw $a3, 4($t2)
	lw $t0, 8($t2)
	lh $a1, 0($a2)
	lh $v1, 0($a3)
	lh $a0, 0($t0)
	addu $v0, $a1, $v1
	sra $v0, $v0, 0x1
	sh $v0, 16($t2)
	addu $v0, $v1, $a0
	sra $v0, $v0, 0x1
	sh $v0, 16($t1)
	addu $v0, $a0, $a1
	sra $v0, $v0, 0x1
	sh $v0, 32($t1)
	lh $a1, 2($a2)
	lh $v1, 2($a3)
	lh $a0, 2($t0)
	addu $v0, $a1, $v1
	sra $v0, $v0, 0x1
	sh $v0, 2($t1)
	addu $v0, $v1, $a0
	sra $v0, $v0, 0x1
	sh $v0, 18($t1)
	addu $v0, $a0, $a1
	sra $v0, $v0, 0x1
	sh $v0, 34($t1)
	lh $a1, 4($a2)
	lh $v1, 4($a3)
	lh $a0, 4($t0)
	addu $v0, $a1, $v1
	sra $v0, $v0, 0x1
	sh $v0, 4($t1)
	addu $v0, $v1, $a0
	sra $v0, $v0, 0x1
	sh $v0, 20($t1)
	addu $v0, $a0, $a1
	sra $v0, $v0, 0x1
	sh $v0, 36($t1)
	lwc2 $0, 0($t1)
	lwc2 $1, 4($t1)
	addiu $t3, $t1, 48
	c2 0x180001
	lbu $a1, 6($a2)
	lbu $v1, 6($a3)
	lbu $a0, 6($t0)
	addu $v0, $a1, $v1
	sra $v0, $v0, 0x1
	sb $v0, 6($t1)
	addu $v0, $v1, $a0
	sra $v0, $v0, 0x1
	sb $v0, 22($t1)
	addu $v0, $a0, $a1
	sra $v0, $v0, 0x1
	sb $v0, 38($t1)
	lbu $a1, 7($a2)
	lbu $v1, 7($a3)
	lbu $a0, 7($t0)
	addu $v0, $a1, $v1
	sra $v0, $v0, 0x1
	sb $v0, 7($t1)
	addu $v0, $v1, $a0
	sra $v0, $v0, 0x1
	sb $v0, 23($t1)
	addu $v0, $a0, $a1
	sra $v0, $v0, 0x1
	sb $v0, 39($t1)
	lhu $t0, 98($t4)
	lhu $v0, 94($t4)
	lhu $v1, 96($t4)
	addiu $a3, $v0, -1
	addiu $v1, $v1, -1
.Lpoly_a5ec:
	cfc2 $a2, $31
	lwc2 $0, 16($t1)
	lwc2 $1, 20($t1)
	swc2 $14, 8($t1)
	mfc2 $v0, $11
	c2 0x180001
	slt $a0, $v0, $t0
	lh $v0, 8($t1)
	lh $a1, 10($t1)
	bgez $v0, .Lpoly_a61c
	nop
	ori $a0, $a0, 0x2
.Lpoly_a61c:
	slt $v0, $a3, $v0
	sll $v0, $v0, 0x2
	bgez $a1, .Lpoly_a630
	or $a0, $a0, $v0
	ori $a0, $a0, 0x8
.Lpoly_a630:
	slt $v0, $v1, $a1
	sll $v0, $v0, 0x4
	bgez $a2, .Lpoly_a644
	or $a0, $a0, $v0
	ori $a0, $a0, 0x20
.Lpoly_a644:
	addiu $t1, $t1, 16
	bne $t1, $t3, .Lpoly_a5ec
	sb $a0, -1($t1)
	lw $a1, 104($t4)
	lw $t9, 160($t4)
	lwl $t6, 165($t4)
	lw $t5, 164($t4)
	lui $t8, 0x7900
	addiu $t1, $zero, 2
	addiu $t3, $t2, 8
.Lpoly_a66c:
	bne $t1, $zero, .Lpoly_a678
	addiu $v1, $t1, -1
	addiu $v1, $zero, 2
.Lpoly_a678:
	sll $v0, $v1, 0x4
	addiu $v0, $v0, 16
	addu $t0, $t2, $v0
	sll $v0, $v1, 0x2
	addu $v0, $t2, $v0
	lw $a2, 0($t3)
	lw $a3, 0($v0)
	lbu $v1, 15($t0)
	lbu $v0, 15($a2)
	lbu $a0, 15($a3)
	or $v0, $v0, $v1
	or $v0, $v0, $a0
	andi $v0, $v0, 0x20
	bne $v0, $zero, .Lpoly_a704
	addiu $v1, $a1, 32
	lwc2 $12, 8($a2)
	lwc2 $13, 8($t0)
	lwc2 $14, 8($a3)
	swc2 $12, 8($a1)
	swc2 $13, 16($a1)
	c2 0x1400006
	lwr $t6, 6($a2)
	lwr $t5, 6($t0)
	sw $t6, 12($a1)
	lwr $v0, 6($a3)
	sw $t5, 20($a1)
	subu $v1, $v1, $t8
	sw $v0, 28($a1)
	sw $v1, 0($a1)
	mfc2 $v0, $24
	swc2 $14, 24($a1)
	beq $v0, $zero, .Lpoly_a704
	sw $t9, 4($a1)
	sw $a1, 908($t4)
	addiu $a1, $a1, 32
.Lpoly_a704:
	addiu $t3, $t3, -4
	addiu $t1, $t1, -1
	bgez $t1, .Lpoly_a66c
	sw $a1, 104($t4)
	lw $v1, 104($t4)
	lw $v0, 108($t4)
	lw $a0, 904($t4)
	sltu $v0, $v0, $v1
	beq $v0, $zero, .Lpoly_a74c
	addiu $a2, $zero, 3
	j .Lpoly_a8bc
	sw $a0, 104($t4)
.Lpoly_a734:
	sb $a2, 28($t2)
	addiu $t2, $t2, 96
	sw $t3, 0($t2)
	sw $t1, 4($t2)
	j .Lpoly_a4c8
	sw $a3, 8($t2)
.Lpoly_a74c:
	addiu $v0, $zero, 3
.Lpoly_a750:
	bne $a2, $v0, .Lpoly_a768
	sll $v0, $a2, 0x2
	addiu $t3, $t2, 16
	addiu $t1, $t2, 32
	j .Lpoly_a79c
	addiu $a3, $t2, 48
.Lpoly_a768:
	addu $v0, $t2, $v0
	lw $t3, 0($v0)
	sll $v0, $a2, 0x4
	addiu $v0, $v0, 16
	addu $t1, $t2, $v0
	beq $a2, $zero, .Lpoly_a794
	addiu $v1, $t2, 16
	addiu $v0, $a2, -1
	sll $v0, $v0, 0x4
	j .Lpoly_a798
	addu $v0, $v1, $v0
.Lpoly_a794:
	addiu $v0, $t2, 48
.Lpoly_a798:
	addu $a3, $v0, $zero
.Lpoly_a79c:
	lbu $a1, 15($t3)
	lbu $v1, 15($t1)
	lbu $a0, 15($a3)
	and $v0, $a1, $v1
	and $v0, $v0, $a0
	andi $v0, $v0, 0x1f
	bne $v0, $zero, .Lpoly_a85c
	or $v0, $a1, $v1
	or $v0, $v0, $a0
	andi $v0, $v0, 0x20
	bne $v0, $zero, .Lpoly_a854
	addiu $v0, $t4, 808
	lw $a0, 104($t4)
	lwc2 $12, 8($t3)
	lwc2 $13, 8($t1)
	lwc2 $14, 8($a3)
	swc2 $12, 8($a0)
	swc2 $13, 16($a0)
	c2 0x1400006
	lw $t5, 160($t4)
	addiu $v0, $a0, 32
	lui $v1, 0x7900
	subu $v0, $v0, $v1
	sw $v0, 0($a0)
	lhu $t0, 916($t4)
	lwl $a1, 165($t4)
	lwr $a1, 6($t3)
	mfc2 $v0, $24
	lw $v1, 164($t4)
	bgez $v0, .Lpoly_a81c
	swc2 $14, 24($a0)
	subu $v0, $zero, $v0
.Lpoly_a81c:
	sltu $v0, $t0, $v0
	sw $t5, 4($a0)
	bne $v0, $zero, .Lpoly_a854
	addiu $v0, $t4, 808
	lwr $v1, 6($t1)
	sw $a1, 12($a0)
	lwr $v0, 6($a3)
	sw $v1, 20($a0)
	sw $v0, 28($a0)
	sw $a0, 908($t4)
	addiu $a0, $a0, 32
	sw $a0, 104($t4)
	j .Lpoly_a860
	addiu $a2, $a2, -1
.Lpoly_a854:
	bne $t2, $v0, .Lpoly_a734
	nop
.Lpoly_a85c:
	addiu $a2, $a2, -1
.Lpoly_a860:
	bgez $a2, .Lpoly_a750
	addiu $v0, $zero, 3
	addiu $v0, $t4, 232
	beq $t2, $v0, .Lpoly_a880
	nop
	lbu $a2, -68($t2)
	j .Lpoly_a85c
	addiu $t2, $t2, -96
.Lpoly_a880:
	lw $a2, 104($t4)
	lw $v0, 108($t4)
	lw $v1, 904($t4)
	sltu $v0, $v0, $a2
	beq $v0, $zero, .Lpoly_a8a0
	nop
	j .Lpoly_a8bc
	sw $v1, 104($t4)
.Lpoly_a8a0:
	lw $a0, 156($t4)
	beq $a2, $v1, .Lpoly_a8bc
	sll $a1, $v1, 0x8
	lw $v1, 908($t4)
	lwl $v0, 2($a0)
	swl $a1, 2($a0)
	swl $v0, 2($v1)
.Lpoly_a8bc:
	lw $t0, 104($t7)
	lw $a0, 108($t7)
	lw $t2, 936($t7)
	sltu $v0, $t0, $a0
	bne $v0, $zero, .Lpoly_a920
	nop
	j .Lpoly_a930
	sw $t0, 104($t7)
.Lpoly_a8dc:
	lw $a0, 108($t7)
	lwl $v1, 2($a2)
	swc2 $22, 4($t0)
	sw $a1, 12($t0)
	sw $a3, 20($t0)
	sw $t3, 28($t0)
	sll $v0, $t0, 0x8
	swl $v0, 2($a2)
	swc2 $12, 8($t0)
	swc2 $13, 24($t0)
	swc2 $14, 16($t0)
	addiu $v0, $zero, 7
	sb $v0, 3($t0)
	sltu $v0, $a0, $t0
	swl $v1, 2($t0)
	bne $v0, $zero, .Lpoly_a92c
	addiu $t0, $t0, 32
.Lpoly_a920:
	addiu $t2, $t2, 24
	bne $t2, $s1, .Lpoly_a2bc
	nop
.Lpoly_a92c:
	sw $t0, 104($t7)
.Lpoly_a930:
	lhu $v1, 58($s0)
	lw $t4, 24($s0)
	beq $v1, $zero, .Lpoly_b114
	lui $t8, 0x1f80
	addiu $v0, $zero, 2048
	sh $v0, 916($t8)
	lw $t3, 104($t8)
	sll $v0, $v1, 0x1
	addu $v0, $v0, $v1
	sll $v0, $v0, 0x3
	addu $v0, $t4, $v0
	sw $v0, 940($t8)
.Lpoly_a960:
	lw $v1, 112($t8)
	lw $t5, 0($t4)
	lw $t7, 4($t4)
	sll $v0, $t5, 0x3
	andi $v0, $v0, 0x1ff8
	addu $v0, $v0, $v1
	lw $t1, 0($v0)
	lw $t2, 4($v0)
	sra $v0, $t5, 0x7
	andi $v0, $v0, 0x1ff8
	addu $v0, $v0, $v1
	lw $a0, 0($v0)
	lw $a1, 4($v0)
	sw $a0, 184($t8)
	sw $a1, 188($t8)
	sra $v0, $t5, 0x11
	andi $v0, $v0, 0x1ff8
	addu $v0, $v0, $v1
	lw $a2, 0($v0)
	lw $a3, 4($v0)
	sll $v0, $t7, 0x3
	andi $v0, $v0, 0x1ff8
	addu $v0, $v0, $v1
	lw $t0, 0($v0)
	lw $v0, 4($v0)
	mtc2 $t1, $4
	mtc2 $t2, $5
	mtc2 $a0, $0
	mtc2 $a1, $1
	mtc2 $a2, $2
	mtc2 $a3, $3
	c2 0x280030
	cfc2 $v1, $31
	swc2 $12, 192($t8)
	mfc2 $a1, $17
	mfc2 $t1, $18
	mfc2 $t2, $19
	c2 0x1400006
	mtc2 $t0, $0
	mtc2 $v0, $1
	mfc2 $a0, $24
	c2 0x180001
	cfc2 $v0, $31
	mfc2 $t6, $19
	c2 0x1400006
	mfc2 $a2, $24
	or $v0, $v1, $v0
	bltz $v0, .Lpoly_b100
	nop
	subu $a0, $zero, $a0
	addiu $a3, $a0, -1
	addu $t0, $a0, $a2
	or $v0, $a0, $a2
	beq $v0, $zero, .Lpoly_b100
	addiu $v1, $a2, -1
	and $v0, $a3, $v1
	and $v0, $v0, $t5
	bltz $v0, .Lpoly_b100
	nop
	srl $v1, $t5, 0x1e
	andi $v1, $v1, 0x1
	slt $at, $a1, $t1
	bne $at, $v1, .Lpoly_aa64
	nop
	addu $a1, $t1, $zero
.Lpoly_aa64:
	slt $at, $a1, $t2
	bne $at, $v1, .Lpoly_aa74
	nop
	addu $a1, $t2, $zero
.Lpoly_aa74:
	slt $at, $a1, $t6
	bne $at, $v1, .Lpoly_aa84
	sra $a1, $a1, 0x0
	sra $a1, $t6, 0x0
.Lpoly_aa84:
	lw $v0, 152($t8)
	lw $a0, 100($t8)
	sllv $a1, $a1, $v0
	srl $a1, $a1, 0xd
	subu $v1, $zero, $v1
	andi $v1, $v1, 0x60
	addu $a1, $a1, $v1
	slti $a3, $a1, 4096
	bne $a3, $zero, .Lpoly_aab0
	sll $a1, $a1, 0x2
	addiu $a1, $zero, 16380
.Lpoly_aab0:
	addu $a3, $a0, $a1
	lw $v1, 8($t4)
	lw $v0, 932($t8)
	addiu $v0, $zero, 1024
	and $v0, $t7, $v0
	addiu $v0, $zero, 0
	mtc2 $v1, $6
	mtc2 $v0, $8
	nop
	c2 0x780010
	mfc2 $v1, $22
	lw $a1, 12($t4)
	lw $a2, 16($t4)
	lw $a0, 20($t4)
	bgez $t0, .Lpoly_aaf8
	slti $v0, $t0, 2049
	subu $t0, $zero, $t0
	slti $v0, $t0, 2049
.Lpoly_aaf8:
	bne $v0, $zero, .Lpoly_b0ac
	nop
	sw $t3, 104($t8)
	sw $t4, 936($t8)
	sw $a3, 156($t8)
	swc2 $22, 160($t8)
	swc2 $4, 168($t8)
	swc2 $5, 172($t8)
	swc2 $2, 200($t8)
	swc2 $3, 204($t8)
	swc2 $0, 216($t8)
	swc2 $1, 220($t8)
	swc2 $13, 176($t8)
	swc2 $12, 208($t8)
	swc2 $14, 224($t8)
	sw $a2, 164($t8)
	swl $a1, 165($t8)
	srl $v0, $a0, 0x10
	sh $a1, 174($t8)
	sh $a2, 190($t8)
	sh $a0, 206($t8)
	sh $v0, 222($t8)
	lui $a2, 0x1f80
	ori $a2, $a2, 0xa8
	lui $t6, 0x1f80
	lw $a3, 104($t6)
	addu $t5, $t6, $zero
	ori $t5, $t5, 0xe8
	addu $a1, $t6, $zero
	ori $a1, $a1, 0xe8
	addu $t0, $t6, $zero
	ori $t0, $t0, 0xf8
	addu $v1, $t6, $zero
	ori $v1, $v1, 0xb7
.Lpoly_ab80:
	lbu $a0, 0($v1)
	sw $a2, 0($a1)
	andi $v0, $a0, 0x20
	beq $v0, $zero, .Lpoly_abb8
	addiu $a1, $a1, 4
	lwc2 $0, 0($a2)
	lwc2 $1, -11($v1)
	nop
	c2 0x180001
	cfc2 $v0, $31
	swc2 $14, -7($v1)
	bltz $v0, .Lpoly_abb8
	andi $a0, $a0, 0x1f
	sb $a0, 0($v1)
.Lpoly_abb8:
	addiu $v1, $v1, 16
	bne $a1, $t0, .Lpoly_ab80
	addiu $a2, $a2, 16
	sw $a3, 904($t6)
	sw $a3, 908($t6)
	sll $a3, $a3, 0x8
	swl $a3, 914($t6)
	addiu $s2, $zero, 9
	sb $s2, 915($t6)
.Lpoly_abdc:
	addiu $t4, $t5, 16
	lw $t0, 0($t5)
	lw $t1, 4($t5)
	lw $t2, 8($t5)
	lw $t3, 12($t5)
	lh $a2, 0($t0)
	lh $v1, 0($t1)
	lh $a1, 0($t2)
	addu $a3, $a2, $v1
	sra $v0, $a3, 0x1
	sh $v0, 16($t4)
	lh $a0, 0($t3)
	addu $v0, $v1, $a1
	sra $v0, $v0, 0x1
	sh $v0, 32($t4)
	addu $v1, $a1, $a0
	sra $v0, $v1, 0x1
	sh $v0, 48($t4)
	addu $v0, $a0, $a2
	sra $v0, $v0, 0x1
	sh $v0, 64($t4)
	addu $v0, $a3, $v1
	sra $v0, $v0, 0x2
	sh $v0, 16($t5)
	lh $a2, 2($t0)
	lh $v1, 2($t1)
	lh $a1, 2($t2)
	addu $a3, $a2, $v1
	sra $v0, $a3, 0x1
	sh $v0, 18($t4)
	lh $a0, 2($t3)
	addu $v0, $v1, $a1
	sra $v0, $v0, 0x1
	sh $v0, 34($t4)
	addu $v1, $a1, $a0
	sra $v0, $v1, 0x1
	sh $v0, 50($t4)
	addu $v0, $a0, $a2
	sra $v0, $v0, 0x1
	sh $v0, 66($t4)
	addu $v0, $a3, $v1
	sra $v0, $v0, 0x2
	sh $v0, 2($t4)
	lh $a2, 4($t0)
	lh $v1, 4($t1)
	lh $a1, 4($t2)
	addu $a3, $a2, $v1
	sra $v0, $a3, 0x1
	sh $v0, 20($t4)
	lh $a0, 4($t3)
	addu $v0, $v1, $a1
	sra $v0, $v0, 0x1
	sh $v0, 36($t4)
	addu $v1, $a1, $a0
	sra $v0, $v1, 0x1
	sh $v0, 52($t4)
	addu $v0, $a0, $a2
	sra $v0, $v0, 0x1
	sh $v0, 68($t4)
	addu $v0, $a3, $v1
	sra $v0, $v0, 0x2
	sh $v0, 4($t4)
	lwc2 $0, 0($t4)
	lwc2 $1, 4($t4)
	addiu $t7, $t4, 80
	c2 0x180001
	lbu $a2, 6($t0)
	lbu $v1, 6($t1)
	lbu $a1, 6($t2)
	addu $a3, $a2, $v1
	sra $v0, $a3, 0x1
	sb $v0, 22($t4)
	lbu $a0, 6($t3)
	addu $v0, $v1, $a1
	sra $v0, $v0, 0x1
	sb $v0, 38($t4)
	addu $v1, $a1, $a0
	sra $v0, $v1, 0x1
	sb $v0, 54($t4)
	addu $v0, $a0, $a2
	sra $v0, $v0, 0x1
	sb $v0, 70($t4)
	addu $v0, $a3, $v1
	sra $v0, $v0, 0x2
	sb $v0, 6($t4)
	lbu $a2, 7($t0)
	lbu $v1, 7($t1)
	lbu $a1, 7($t2)
	addu $a3, $a2, $v1
	sra $v0, $a3, 0x1
	sb $v0, 23($t4)
	lbu $a0, 7($t3)
	addu $v0, $v1, $a1
	sra $v0, $v0, 0x1
	sb $v0, 39($t4)
	addu $v1, $a1, $a0
	sra $v0, $v1, 0x1
	sb $v0, 55($t4)
	addu $v0, $a0, $a2
	sra $v0, $v0, 0x1
	sb $v0, 71($t4)
	addu $v0, $a3, $v1
	sra $v0, $v0, 0x2
	sb $v0, 7($t4)
	lhu $t0, 98($t6)
	lhu $v0, 94($t6)
	lhu $v1, 96($t6)
	addiu $a3, $v0, -1
	addiu $v1, $v1, -1
.Lpoly_ad90:
	cfc2 $a2, $31
	lwc2 $0, 16($t4)
	lwc2 $1, 20($t4)
	swc2 $14, 8($t4)
	mfc2 $v0, $11
	c2 0x180001
	slt $a0, $v0, $t0
	lh $v0, 8($t4)
	lh $a1, 10($t4)
	bgez $v0, .Lpoly_adc0
	nop
	ori $a0, $a0, 0x2
.Lpoly_adc0:
	slt $v0, $a3, $v0
	sll $v0, $v0, 0x2
	bgez $a1, .Lpoly_add4
	or $a0, $a0, $v0
	ori $a0, $a0, 0x8
.Lpoly_add4:
	slt $v0, $v1, $a1
	sll $v0, $v0, 0x4
	bgez $a2, .Lpoly_ade8
	or $a0, $a0, $v0
	ori $a0, $a0, 0x20
.Lpoly_ade8:
	addiu $t4, $t4, 16
	bne $t4, $t7, .Lpoly_ad90
	sb $a0, -1($t4)
	lw $a1, 104($t6)
	lw $t7, 160($t6)
	lwl $t4, 165($t6)
	lw $t3, 164($t6)
	lui $t9, 0x7900
	lui $v0, 0xf800
	addu $t7, $t7, $v0
	addiu $t1, $zero, 3
	addiu $t2, $t5, 12
	addiu $v1, $t1, -1
.Lpoly_ae1c:
	andi $v1, $v1, 0x3
	sll $v0, $v1, 0x4
	addiu $v0, $v0, 32
	addu $t0, $t5, $v0
	sll $v1, $v1, 0x2
	addu $v1, $t5, $v1
	lw $a2, 0($t2)
	lw $a3, 0($v1)
	lbu $v1, 15($t0)
	lbu $v0, 15($a2)
	lbu $a0, 15($a3)
	or $v0, $v0, $v1
	or $v0, $v0, $a0
	andi $v0, $v0, 0x20
	bne $v0, $zero, .Lpoly_aeac
	addiu $v1, $a1, 32
	lwc2 $12, 8($a2)
	lwc2 $13, 8($t0)
	lwc2 $14, 8($a3)
	swc2 $12, 8($a1)
	swc2 $13, 16($a1)
	c2 0x1400006
	lwr $t4, 6($a2)
	lwr $t3, 6($t0)
	sw $t4, 12($a1)
	lwr $v0, 6($a3)
	sw $t3, 20($a1)
	subu $v1, $v1, $t9
	sw $v0, 28($a1)
	sw $v1, 0($a1)
	mfc2 $v0, $24
	swc2 $14, 24($a1)
	beq $v0, $zero, .Lpoly_aeac
	sw $t7, 4($a1)
	sw $a1, 908($t6)
	addiu $a1, $a1, 32
.Lpoly_aeac:
	addiu $t2, $t2, -4
	addiu $t1, $t1, -1
	sw $a1, 104($t6)
	bgez $t1, .Lpoly_ae1c
	addiu $v1, $t1, -1
	lw $v1, 104($t6)
	lw $v0, 108($t6)
	lw $a0, 904($t6)
	sltu $v0, $v0, $v1
	beq $v0, $zero, .Lpoly_aef4
	addiu $a3, $zero, 3
	j .Lpoly_b08c
	sw $a0, 104($t6)
.Lpoly_aee0:
	sw $t1, 0($t5)
	sw $t2, 4($t5)
	sw $t3, 8($t5)
	j .Lpoly_abdc
	sw $t0, 12($t5)
.Lpoly_aef4:
	addiu $v0, $a3, -1
.Lpoly_aef8:
	andi $a0, $v0, 0x3
	sll $v1, $a3, 0x2
	addu $v1, $t5, $v1
	sll $v0, $a3, 0x4
	addiu $v0, $v0, 32
	addu $t2, $t5, $v0
	addiu $t3, $t5, 16
	sll $v0, $a0, 0x4
	addiu $v0, $v0, 32
	addu $t0, $t5, $v0
	lw $t1, 0($v1)
	lbu $a1, 15($t2)
	lbu $v1, 15($t3)
	lbu $a2, 15($t1)
	lbu $a0, 15($t0)
	and $v0, $a2, $a1
	and $v0, $v0, $v1
	and $v0, $v0, $a0
	andi $v0, $v0, 0x1f
	bne $v0, $zero, .Lpoly_b02c
	or $v0, $a2, $a1
	or $v0, $v0, $v1
	or $v0, $v0, $a0
	andi $v0, $v0, 0x20
	bne $v0, $zero, .Lpoly_b004
	addiu $v0, $t6, 808
	lw $a2, 104($t6)
	lwc2 $12, 8($t2)
	lwc2 $13, 8($t1)
	lwc2 $14, 8($t3)
	swc2 $12, 16($a2)
	swc2 $13, 8($a2)
	c2 0x1400006
	lw $v1, 160($t6)
	addiu $v0, $a2, 40
	lui $a0, 0x7700
	subu $v0, $v0, $a0
	sw $v0, 0($a2)
	sw $v1, 4($a2)
	lhu $t4, 916($t6)
	mfc2 $a1, $24
	lwc2 $12, 8($t0)
	lwl $v0, 165($t6)
	lw $v1, 164($t6)
	c2 0x1400006
	lwr $v0, 6($t1)
	lwr $v1, 6($t2)
	sw $v0, 12($a2)
	lwr $a0, 6($t3)
	sw $v1, 20($a2)
	lwr $v0, 6($t0)
	sw $a0, 36($a2)
	sw $v0, 28($a2)
	mfc2 $v0, $24
	swc2 $12, 24($a2)
	subu $v0, $a1, $v0
	bgez $v0, .Lpoly_afe4
	swc2 $14, 32($a2)
	subu $v0, $zero, $v0
.Lpoly_afe4:
	sltu $v0, $t4, $v0
	bne $v0, $zero, .Lpoly_b004
	addiu $v0, $t6, 808
	sw $a2, 908($t6)
	addiu $a2, $a2, 40
	sw $a2, 104($t6)
	j .Lpoly_b030
	addiu $a3, $a3, -1
.Lpoly_b004:
	beq $t5, $v0, .Lpoly_b02c
	andi $a0, $a3, 0x1
	sb $a3, 28($t5)
	beq $a0, $zero, .Lpoly_aee0
	addiu $t5, $t5, 96
	sw $t0, 0($t5)
	sw $t1, 4($t5)
	sw $t2, 8($t5)
	j .Lpoly_abdc
	sw $t3, 12($t5)
.Lpoly_b02c:
	addiu $a3, $a3, -1
.Lpoly_b030:
	bgez $a3, .Lpoly_aef8
	addiu $v0, $a3, -1
	addiu $v0, $t6, 232
	beq $t5, $v0, .Lpoly_b050
	nop
	lbu $a3, -68($t5)
	j .Lpoly_b02c
	addiu $t5, $t5, -96
.Lpoly_b050:
	lw $a2, 104($t6)
	lw $v0, 108($t6)
	lw $v1, 904($t6)
	sltu $v0, $v0, $a2
	beq $v0, $zero, .Lpoly_b070
	nop
	j .Lpoly_b08c
	sw $v1, 104($t6)
.Lpoly_b070:
	lw $a0, 156($t6)
	beq $a2, $v1, .Lpoly_b08c
	sll $a1, $v1, 0x8
	lw $v1, 908($t6)
	lwl $v0, 2($a0)
	swl $a1, 2($a0)
	swl $v0, 2($v1)
.Lpoly_b08c:
	lw $t3, 104($t8)
	lw $a0, 108($t8)
	lw $t4, 936($t8)
	sltu $v0, $t3, $a0
	bne $v0, $zero, .Lpoly_b100
	nop
	j .Lpoly_b114
	sw $t3, 104($t8)
.Lpoly_b0ac:
	sw $a1, 12($t3)
	sw $a2, 20($t3)
	sw $a0, 36($t3)
	swl $a0, 29($t3)
	lw $a0, 108($t8)
	sw $v1, 4($t3)
	lw $v1, 192($t8)
	lwl $v0, 2($a3)
	swc2 $13, 8($t3)
	sw $v1, 16($t3)
	swc2 $14, 24($t3)
	swc2 $12, 32($t3)
	lui $v1, 0x900
	srl $v0, $v0, 0x8
	or $v0, $v0, $v1
	sw $v0, 0($t3)
	sll $v0, $t3, 0x8
	swl $v0, 2($a3)
	sltu $v0, $a0, $t3
	bne $v0, $zero, .Lpoly_b110
	addiu $t3, $t3, 40
.Lpoly_b100:
	lw $v0, 940($t8)
	addiu $t4, $t4, 24
	bne $t4, $v0, .Lpoly_a960
	nop
.Lpoly_b110:
	sw $t3, 104($t8)
.Lpoly_b114:
	lhu $v1, 60($s0)
	lw $t1, 28($s0)
	beq $v1, $zero, .Lpoly_b868
	lui $t7, 0x1f80
	addiu $v0, $zero, 1152
	sh $v0, 916($t7)
	lw $t0, 104($t7)
	sll $v0, $v1, 0x5
	addu $s1, $t1, $v0
.Lpoly_b138:
	lw $v1, 112($t7)
	lw $t3, 0($t1)
	lw $t4, 4($t1)
	sll $v0, $t3, 0x3
	andi $v0, $v0, 0x1ff8
	addu $v0, $v0, $v1
	lw $a2, 0($v0)
	lw $a3, 4($v0)
	sra $v0, $t3, 0x7
	andi $v0, $v0, 0x1ff8
	addu $v0, $v0, $v1
	lw $a0, 0($v0)
	lw $a1, 4($v0)
	sra $v0, $t3, 0x11
	andi $v0, $v0, 0x1ff8
	addu $v0, $v0, $v1
	lw $v1, 0($v0)
	lw $v0, 4($v0)
	mtc2 $a2, $0
	mtc2 $a3, $1
	mtc2 $a0, $4
	mtc2 $a1, $5
	mtc2 $v1, $2
	mtc2 $v0, $3
	c2 0x280030
	lw $v0, 8($t1)
	lw $v1, 24($t1)
	lw $a0, 28($t1)
	mtc2 $v0, $6
	mtc2 $v0, $20
	mtc2 $v1, $21
	mtc2 $a0, $22
	cfc2 $v0, $31
	mfc2 $a1, $17
	mfc2 $a3, $18
	mfc2 $a2, $19
	c2 0x1400006
	mfc2 $t2, $24
	nop
	bltz $v0, .Lpoly_b858
	and $v1, $t2, $t3
	beq $t2, $zero, .Lpoly_b858
	nop
	bltz $v1, .Lpoly_b858
	nop
	lw $v0, 932($t7)
	addiu $v0, $zero, 1024
	and $v0, $t4, $v0
	addiu $v0, $zero, 0
	mtc2 $v0, $8
	c2 0xf8002a
	lw $v1, 152($t7)
	srl $v0, $t3, 0x1e
	andi $v0, $v0, 0x1
	lw $a0, 100($t7)
	slt $at, $a1, $a2
	bne $at, $v0, .Lpoly_b224
	nop
	addu $a1, $a2, $zero
.Lpoly_b224:
	slt $at, $a1, $a3
	bne $at, $v0, .Lpoly_b234
	sra $a1, $a1, 0x0
	sra $a1, $a3, 0x0
.Lpoly_b234:
	sllv $a1, $a1, $v1
	srl $a1, $a1, 0xd
	subu $v0, $zero, $v0
	andi $v0, $v0, 0x60
	addu $a1, $a1, $v0
	slti $a2, $a1, 4096
	bne $a2, $zero, .Lpoly_b258
	sll $a1, $a1, 0x2
	addiu $a1, $zero, 16380
.Lpoly_b258:
	addu $a2, $a0, $a1
	lw $a1, 12($t1)
	lw $a3, 16($t1)
	lw $t3, 20($t1)
	bgez $t2, .Lpoly_b278
	slti $v0, $t2, 1153
	subu $t2, $zero, $t2
	slti $v0, $t2, 1153
.Lpoly_b278:
	bne $v0, $zero, .Lpoly_b80c
	nop
	sw $t0, 104($t7)
	sw $t1, 936($t7)
	sw $a2, 156($t7)
	sw $a3, 164($t7)
	swl $a1, 165($t7)
	swc2 $0, 168($t7)
	swc2 $1, 172($t7)
	swc2 $4, 184($t7)
	swc2 $5, 188($t7)
	swc2 $2, 200($t7)
	swc2 $3, 204($t7)
	sh $a1, 174($t7)
	sh $a3, 190($t7)
	sh $t3, 206($t7)
	swc2 $12, 176($t7)
	swc2 $14, 192($t7)
	swc2 $13, 208($t7)
	swc2 $22, 160($t7)
	swc2 $22, 180($t7)
	swc2 $20, 196($t7)
	swc2 $21, 212($t7)
	lui $a2, 0x1f80
	ori $a2, $a2, 0xa8
	lui $t5, 0x1f80
	lw $a3, 104($t5)
	addu $t2, $t5, $zero
	ori $t2, $t2, 0xe8
	addu $a1, $t5, $zero
	ori $a1, $a1, 0xe8
	addu $t0, $t5, $zero
	ori $t0, $t0, 0xf4
	addu $v1, $t5, $zero
	ori $v1, $v1, 0xb7
.Lpoly_b304:
	lbu $a0, 0($v1)
	sw $a2, 0($a1)
	andi $v0, $a0, 0x20
	beq $v0, $zero, .Lpoly_b33c
	addiu $a1, $a1, 4
	lwc2 $0, 0($a2)
	lwc2 $1, -11($v1)
	nop
	c2 0x180001
	cfc2 $v0, $31
	swc2 $14, -7($v1)
	bltz $v0, .Lpoly_b33c
	andi $a0, $a0, 0x1f
	sb $a0, 0($v1)
.Lpoly_b33c:
	addiu $v1, $v1, 16
	bne $a1, $t0, .Lpoly_b304
	addiu $a2, $a2, 16
	sw $a3, 904($t5)
	sw $a3, 908($t5)
	sll $a3, $a3, 0x8
	swl $a3, 914($t5)
	addiu $s2, $zero, 9
	sb $s2, 915($t5)
.Lpoly_b360:
	addiu $t1, $t2, 16
	lw $a2, 0($t2)
	lw $a3, 4($t2)
	lw $t0, 8($t2)
	lh $a1, 0($a2)
	lh $v1, 0($a3)
	lh $a0, 0($t0)
	addu $v0, $a1, $v1
	sra $v0, $v0, 0x1
	sh $v0, 16($t2)
	addu $v0, $v1, $a0
	sra $v0, $v0, 0x1
	sh $v0, 16($t1)
	addu $v0, $a0, $a1
	sra $v0, $v0, 0x1
	sh $v0, 32($t1)
	lh $a1, 2($a2)
	lh $v1, 2($a3)
	lh $a0, 2($t0)
	addu $v0, $a1, $v1
	sra $v0, $v0, 0x1
	sh $v0, 2($t1)
	addu $v0, $v1, $a0
	sra $v0, $v0, 0x1
	sh $v0, 18($t1)
	addu $v0, $a0, $a1
	sra $v0, $v0, 0x1
	sh $v0, 34($t1)
	lh $a1, 4($a2)
	lh $v1, 4($a3)
	lh $a0, 4($t0)
	addu $v0, $a1, $v1
	sra $v0, $v0, 0x1
	sh $v0, 4($t1)
	addu $v0, $v1, $a0
	sra $v0, $v0, 0x1
	sh $v0, 20($t1)
	addu $v0, $a0, $a1
	sra $v0, $v0, 0x1
	sh $v0, 36($t1)
	lw $a1, 12($a2)
	lw $v1, 12($a3)
	lui $at, 0xfe
	ori $at, $at, 0xfefe
	and $a1, $a1, $at
	lw $a0, 12($t0)
	lui $at, 0xfe
	ori $at, $at, 0xfefe
	and $v1, $v1, $at
	addu $v0, $a1, $v1
	sra $v0, $v0, 0x1
	sw $v0, 12($t1)
	lui $at, 0xfe
	ori $at, $at, 0xfefe
	and $a0, $a0, $at
	addu $v0, $v1, $a0
	sra $v0, $v0, 0x1
	sw $v0, 28($t1)
	addu $v0, $a0, $a1
	sra $v0, $v0, 0x1
	sw $v0, 44($t1)
	lwc2 $0, 0($t1)
	lwc2 $1, 4($t1)
	addiu $t3, $t1, 48
	c2 0x180001
	lbu $a1, 6($a2)
	lbu $v1, 6($a3)
	lbu $a0, 6($t0)
	addu $v0, $a1, $v1
	sra $v0, $v0, 0x1
	sb $v0, 6($t1)
	addu $v0, $v1, $a0
	sra $v0, $v0, 0x1
	sb $v0, 22($t1)
	addu $v0, $a0, $a1
	sra $v0, $v0, 0x1
	sb $v0, 38($t1)
	lbu $a1, 7($a2)
	lbu $v1, 7($a3)
	lbu $a0, 7($t0)
	addu $v0, $a1, $v1
	sra $v0, $v0, 0x1
	sb $v0, 7($t1)
	addu $v0, $v1, $a0
	sra $v0, $v0, 0x1
	sb $v0, 23($t1)
	addu $v0, $a0, $a1
	sra $v0, $v0, 0x1
	sb $v0, 39($t1)
	lhu $t0, 98($t5)
	lhu $v0, 94($t5)
	lhu $v1, 96($t5)
	addiu $a3, $v0, -1
	addiu $v1, $v1, -1
.Lpoly_b4d8:
	cfc2 $a2, $31
	lwc2 $0, 16($t1)
	lwc2 $1, 20($t1)
	swc2 $14, 8($t1)
	mfc2 $v0, $11
	c2 0x180001
	slt $a0, $v0, $t0
	lh $v0, 8($t1)
	lh $a1, 10($t1)
	bgez $v0, .Lpoly_b508
	nop
	ori $a0, $a0, 0x2
.Lpoly_b508:
	slt $v0, $a3, $v0
	sll $v0, $v0, 0x2
	bgez $a1, .Lpoly_b51c
	or $a0, $a0, $v0
	ori $a0, $a0, 0x8
.Lpoly_b51c:
	slt $v0, $v1, $a1
	sll $v0, $v0, 0x4
	bgez $a2, .Lpoly_b530
	or $a0, $a0, $v0
	ori $a0, $a0, 0x20
.Lpoly_b530:
	addiu $t1, $t1, 16
	bne $t1, $t3, .Lpoly_b4d8
	sb $a0, -1($t1)
	lw $a1, 104($t5)
	lbu $t9, 163($t5)
	lwl $t6, 165($t5)
	lw $t4, 164($t5)
	lui $t8, 0x7700
	addiu $t1, $zero, 2
	addiu $t3, $t2, 8
.Lpoly_b558:
	bne $t1, $zero, .Lpoly_b564
	addiu $v1, $t1, -1
	addiu $v1, $zero, 2
.Lpoly_b564:
	sll $v0, $v1, 0x4
	addiu $v0, $v0, 16
	addu $t0, $t2, $v0
	sll $v0, $v1, 0x2
	addu $v0, $t2, $v0
	lw $a2, 0($t3)
	lw $a3, 0($v0)
	lbu $v1, 15($t0)
	lbu $v0, 15($a2)
	lbu $a0, 15($a3)
	or $v0, $v0, $v1
	or $v0, $v0, $a0
	andi $v0, $v0, 0x20
	bne $v0, $zero, .Lpoly_b608
	addiu $v1, $a1, 40
	lwc2 $12, 8($a2)
	lwc2 $13, 8($t0)
	lwc2 $14, 8($a3)
	swc2 $12, 8($a1)
	swc2 $13, 20($a1)
	c2 0x1400006
	lwr $t6, 6($a2)
	lwr $t4, 6($t0)
	sw $t6, 12($a1)
	lwr $v0, 6($a3)
	sw $t4, 24($a1)
	subu $v1, $v1, $t8
	sw $v0, 36($a1)
	sw $v1, 0($a1)
	mfc2 $v0, $24
	lw $a0, 12($a2)
	beq $v0, $zero, .Lpoly_b608
	swc2 $14, 32($a1)
	lw $v1, 12($t0)
	sw $a0, 4($a1)
	lw $v0, 12($a3)
	sw $v1, 16($a1)
	sw $v0, 28($a1)
	sb $t9, 7($a1)
	sw $a1, 908($t5)
	addiu $a1, $a1, 40
.Lpoly_b608:
	addiu $t3, $t3, -4
	addiu $t1, $t1, -1
	bgez $t1, .Lpoly_b558
	sw $a1, 104($t5)
	lw $v1, 104($t5)
	lw $v0, 108($t5)
	lw $a0, 904($t5)
	sltu $v0, $v0, $v1
	beq $v0, $zero, .Lpoly_b660
	addiu $a3, $zero, 3
	j .Lpoly_b7ec
	sw $a0, 104($t5)
.Lpoly_b638:
	lbu $v1, 31($t2)
	nop
	andi $v1, $v1, 0x3f
	or $v1, $v1, $v0
	sb $v1, 31($t2)
	addiu $t2, $t2, 96
	sw $t3, 0($t2)
	sw $t1, 4($t2)
	j .Lpoly_b360
	sw $t0, 8($t2)
.Lpoly_b660:
	addiu $v0, $zero, 3
.Lpoly_b664:
	bne $a3, $v0, .Lpoly_b67c
	sll $v0, $a3, 0x2
	addiu $t3, $t2, 16
	addiu $t1, $t2, 32
	j .Lpoly_b6b0
	addiu $t0, $t2, 48
.Lpoly_b67c:
	addu $v0, $t2, $v0
	lw $t3, 0($v0)
	sll $v0, $a3, 0x4
	addiu $v0, $v0, 16
	addu $t1, $t2, $v0
	beq $a3, $zero, .Lpoly_b6a8
	addiu $v1, $t2, 16
	addiu $v0, $a3, -1
	sll $v0, $v0, 0x4
	j .Lpoly_b6ac
	addu $v0, $v1, $v0
.Lpoly_b6a8:
	addiu $v0, $t2, 48
.Lpoly_b6ac:
	addu $t0, $v0, $zero
.Lpoly_b6b0:
	lbu $a1, 15($t3)
	lbu $v1, 15($t1)
	lbu $a0, 15($t0)
	and $v0, $a1, $v1
	and $v0, $v0, $a0
	andi $v0, $v0, 0x1f
	bne $v0, $zero, .Lpoly_b788
	or $v0, $a1, $v1
	or $v0, $v0, $a0
	andi $v0, $v0, 0x20
	bne $v0, $zero, .Lpoly_b780
	addiu $v0, $t5, 808
	lw $a0, 104($t5)
	lwc2 $12, 8($t3)
	lwc2 $13, 8($t1)
	lwc2 $14, 8($t0)
	swc2 $12, 8($a0)
	swc2 $13, 20($a0)
	c2 0x1400006
	addiu $a2, $a0, 40
	lui $v1, 0x7700
	lhu $t4, 916($t5)
	lwl $v0, 165($t5)
	lwr $v0, 6($t3)
	lw $a1, 164($t5)
	lwr $a1, 6($t1)
	sw $v0, 12($a0)
	mfc2 $v0, $24
	swc2 $14, 32($a0)
	bgez $v0, .Lpoly_b730
	subu $a2, $a2, $v1
	subu $v0, $zero, $v0
.Lpoly_b730:
	sltu $v0, $t4, $v0
	sw $a2, 0($a0)
	bne $v0, $zero, .Lpoly_b780
	addiu $v0, $t5, 808
	lwr $v0, 6($t0)
	sw $a1, 24($a0)
	lw $v1, 12($t3)
	sw $v0, 36($a0)
	lw $v0, 12($t1)
	sw $v1, 4($a0)
	lw $v1, 12($t0)
	sw $v0, 16($a0)
	lbu $v0, 163($t5)
	sw $v1, 28($a0)
	sb $v0, 7($a0)
	sw $a0, 908($t5)
	addiu $a0, $a0, 40
	sw $a0, 104($t5)
	j .Lpoly_b78c
	addiu $a3, $a3, -1
.Lpoly_b780:
	bne $t2, $v0, .Lpoly_b638
	sll $v0, $a3, 0x6
.Lpoly_b788:
	addiu $a3, $a3, -1
.Lpoly_b78c:
	bgez $a3, .Lpoly_b664
	addiu $v0, $zero, 3
	addiu $v0, $t5, 232
	beq $t2, $v0, .Lpoly_b7b0
	nop
	lbu $a3, -65($t2)
	addiu $t2, $t2, -96
	j .Lpoly_b788
	srl $a3, $a3, 0x6
.Lpoly_b7b0:
	lw $a2, 104($t5)
	lw $v0, 108($t5)
	lw $v1, 904($t5)
	sltu $v0, $v0, $a2
	beq $v0, $zero, .Lpoly_b7d0
	nop
	j .Lpoly_b7ec
	sw $v1, 104($t5)
.Lpoly_b7d0:
	lw $a0, 156($t5)
	beq $a2, $v1, .Lpoly_b7ec
	sll $a1, $v1, 0x8
	lw $v1, 908($t5)
	lwl $v0, 2($a0)
	swl $a1, 2($a0)
	swl $v0, 2($v1)
.Lpoly_b7ec:
	lw $t0, 104($t7)
	lw $a0, 108($t7)
	lw $t1, 936($t7)
	sltu $v0, $t0, $a0
	bne $v0, $zero, .Lpoly_b858
	nop
	j .Lpoly_b868
	sw $t0, 104($t7)
.Lpoly_b80c:
	lw $a0, 108($t7)
	lwl $v1, 2($a2)
	swc2 $20, 4($t0)
	swc2 $21, 16($t0)
	swc2 $22, 28($t0)
	sw $a1, 12($t0)
	sw $a3, 24($t0)
	sw $t3, 36($t0)
	sll $v0, $t0, 0x8
	swl $v0, 2($a2)
	swc2 $12, 8($t0)
	swc2 $13, 32($t0)
	swc2 $14, 20($t0)
	addiu $v0, $zero, 9
	sb $v0, 3($t0)
	sltu $v0, $a0, $t0
	swl $v1, 2($t0)
	bne $v0, $zero, .Lpoly_b864
	addiu $t0, $t0, 40
.Lpoly_b858:
	addiu $t1, $t1, 32
	bne $t1, $s1, .Lpoly_b138
	nop
.Lpoly_b864:
	sw $t0, 104($t7)
.Lpoly_b868:
	lhu $a0, 62($s0)
	lw $t4, 32($s0)
	beq $a0, $zero, .Lpoly_c168
	lui $t8, 0x1f80
	addiu $v0, $zero, 2048
	sh $v0, 916($t8)
	lw $t3, 104($t8)
	sll $v0, $a0, 0x3
	addu $v0, $v0, $a0
	sll $v0, $v0, 0x2
	addu $v0, $t4, $v0
	sw $v0, 940($t8)
.Lpoly_b898:
	lw $v1, 112($t8)
	lw $t5, 0($t4)
	lw $t7, 4($t4)
	sll $v0, $t5, 0x3
	andi $v0, $v0, 0x1ff8
	addu $v0, $v0, $v1
	lw $t1, 0($v0)
	lw $t2, 4($v0)
	sra $v0, $t5, 0x7
	andi $v0, $v0, 0x1ff8
	addu $v0, $v0, $v1
	lw $a0, 0($v0)
	lw $a1, 4($v0)
	sw $a0, 184($t8)
	sw $a1, 188($t8)
	sra $v0, $t5, 0x11
	andi $v0, $v0, 0x1ff8
	addu $v0, $v0, $v1
	lw $a2, 0($v0)
	lw $a3, 4($v0)
	sll $v0, $t7, 0x3
	andi $v0, $v0, 0x1ff8
	addu $v0, $v0, $v1
	lw $t0, 0($v0)
	lw $v0, 4($v0)
	mtc2 $t1, $4
	mtc2 $t2, $5
	mtc2 $a0, $0
	mtc2 $a1, $1
	mtc2 $a2, $2
	mtc2 $a3, $3
	c2 0x280030
	cfc2 $v1, $31
	swc2 $12, 192($t8)
	mfc2 $a1, $17
	mfc2 $t1, $18
	mfc2 $t2, $19
	c2 0x1400006
	mtc2 $t0, $0
	mtc2 $v0, $1
	mfc2 $a0, $24
	c2 0x180001
	cfc2 $v0, $31
	mfc2 $t6, $19
	c2 0x1400006
	mfc2 $a2, $24
	or $v0, $v1, $v0
	bltz $v0, .Lpoly_c154
	nop
	subu $a0, $zero, $a0
	addiu $a3, $a0, -1
	addu $t0, $a0, $a2
	or $v0, $a0, $a2
	beq $v0, $zero, .Lpoly_c154
	addiu $v1, $a2, -1
	and $v0, $a3, $v1
	and $v0, $v0, $t5
	bltz $v0, .Lpoly_c154
	nop
	srl $v1, $t5, 0x1e
	andi $v1, $v1, 0x1
	slt $at, $a1, $t1
	bne $at, $v1, .Lpoly_b99c
	nop
	addu $a1, $t1, $zero
.Lpoly_b99c:
	slt $at, $a1, $t2
	bne $at, $v1, .Lpoly_b9ac
	nop
	addu $a1, $t2, $zero
.Lpoly_b9ac:
	slt $at, $a1, $t6
	bne $at, $v1, .Lpoly_b9bc
	sra $a1, $a1, 0x0
	sra $a1, $t6, 0x0
.Lpoly_b9bc:
	lw $v0, 152($t8)
	lw $a0, 100($t8)
	sllv $a1, $a1, $v0
	srl $a1, $a1, 0xd
	subu $v1, $zero, $v1
	andi $v1, $v1, 0x60
	addu $a1, $a1, $v1
	slti $a3, $a1, 4096
	bne $a3, $zero, .Lpoly_b9e8
	sll $a1, $a1, 0x2
	addiu $a1, $zero, 16380
.Lpoly_b9e8:
	addu $a3, $a0, $a1
	lw $a2, 8($t4)
	lw $v1, 24($t4)
	lw $a0, 28($t4)
	lw $a1, 32($t4)
	lw $v0, 932($t8)
	addiu $v0, $zero, 1024
	and $v0, $t7, $v0
	addiu $v0, $zero, 0
	mtc2 $a2, $6
	mtc2 $v0, $8
	nop
	c2 0x780010
	mfc2 $a2, $22
	mtc2 $v1, $20
	mtc2 $a0, $21
	mtc2 $a1, $22
	nop
	nop
	c2 0xf8002a
	lw $a0, 12($t4)
	lw $a1, 16($t4)
	lw $v1, 20($t4)
	bgez $t0, .Lpoly_ba54
	slti $v0, $t0, 2049
	subu $t0, $zero, $t0
	slti $v0, $t0, 2049
.Lpoly_ba54:
	bne $v0, $zero, .Lpoly_c0f4
	nop
	sw $t3, 104($t8)
	sw $t4, 936($t8)
	sw $a3, 156($t8)
	sw $a2, 160($t8)
	swc2 $4, 168($t8)
	swc2 $5, 172($t8)
	swc2 $2, 200($t8)
	swc2 $3, 204($t8)
	swc2 $0, 216($t8)
	swc2 $1, 220($t8)
	swc2 $13, 176($t8)
	swc2 $12, 208($t8)
	swc2 $14, 224($t8)
	sw $a1, 164($t8)
	swl $a0, 165($t8)
	srl $v0, $v1, 0x10
	sh $a0, 174($t8)
	sh $a1, 190($t8)
	sh $v1, 206($t8)
	sh $v0, 222($t8)
	sw $a2, 180($t8)
	swc2 $20, 196($t8)
	swc2 $21, 212($t8)
	swc2 $22, 228($t8)
	lui $a2, 0x1f80
	ori $a2, $a2, 0xa8
	lui $t6, 0x1f80
	lw $a3, 104($t6)
	addu $t5, $t6, $zero
	ori $t5, $t5, 0xe8
	addu $a1, $t6, $zero
	ori $a1, $a1, 0xe8
	addu $t0, $t6, $zero
	ori $t0, $t0, 0xf8
	addu $v1, $t6, $zero
	ori $v1, $v1, 0xb7
.Lpoly_baec:
	lbu $a0, 0($v1)
	sw $a2, 0($a1)
	andi $v0, $a0, 0x20
	beq $v0, $zero, .Lpoly_bb24
	addiu $a1, $a1, 4
	lwc2 $0, 0($a2)
	lwc2 $1, -11($v1)
	nop
	c2 0x180001
	cfc2 $v0, $31
	swc2 $14, -7($v1)
	bltz $v0, .Lpoly_bb24
	andi $a0, $a0, 0x1f
	sb $a0, 0($v1)
.Lpoly_bb24:
	addiu $v1, $v1, 16
	bne $a1, $t0, .Lpoly_baec
	addiu $a2, $a2, 16
	sw $a3, 904($t6)
	sw $a3, 908($t6)
	sll $a3, $a3, 0x8
	swl $a3, 914($t6)
	addiu $s2, $zero, 12
	sb $s2, 915($t6)
.Lpoly_bb48:
	addiu $t4, $t5, 16
	lw $t0, 0($t5)
	lw $t1, 4($t5)
	lw $t2, 8($t5)
	lw $t3, 12($t5)
	lh $a2, 0($t0)
	lh $v1, 0($t1)
	lh $a1, 0($t2)
	addu $a3, $a2, $v1
	sra $v0, $a3, 0x1
	sh $v0, 16($t4)
	lh $a0, 0($t3)
	addu $v0, $v1, $a1
	sra $v0, $v0, 0x1
	sh $v0, 32($t4)
	addu $v1, $a1, $a0
	sra $v0, $v1, 0x1
	sh $v0, 48($t4)
	addu $v0, $a0, $a2
	sra $v0, $v0, 0x1
	sh $v0, 64($t4)
	addu $v0, $a3, $v1
	sra $v0, $v0, 0x2
	sh $v0, 16($t5)
	lh $a2, 2($t0)
	lh $v1, 2($t1)
	lh $a1, 2($t2)
	addu $a3, $a2, $v1
	sra $v0, $a3, 0x1
	sh $v0, 18($t4)
	lh $a0, 2($t3)
	addu $v0, $v1, $a1
	sra $v0, $v0, 0x1
	sh $v0, 34($t4)
	addu $v1, $a1, $a0
	sra $v0, $v1, 0x1
	sh $v0, 50($t4)
	addu $v0, $a0, $a2
	sra $v0, $v0, 0x1
	sh $v0, 66($t4)
	addu $v0, $a3, $v1
	sra $v0, $v0, 0x2
	sh $v0, 2($t4)
	lh $a2, 4($t0)
	lh $v1, 4($t1)
	lh $a1, 4($t2)
	addu $a3, $a2, $v1
	sra $v0, $a3, 0x1
	sh $v0, 20($t4)
	lh $a0, 4($t3)
	addu $v0, $v1, $a1
	sra $v0, $v0, 0x1
	sh $v0, 36($t4)
	addu $v1, $a1, $a0
	sra $v0, $v1, 0x1
	sh $v0, 52($t4)
	addu $v0, $a0, $a2
	sra $v0, $v0, 0x1
	sh $v0, 68($t4)
	addu $v0, $a3, $v1
	sra $v0, $v0, 0x2
	sh $v0, 4($t4)
	lw $a2, 12($t0)
	lw $v0, 12($t1)
	lui $at, 0xfe
	ori $at, $at, 0xfefe
	and $a2, $a2, $at
	lw $v1, 12($t2)
	lui $at, 0xfe
	ori $at, $at, 0xfefe
	and $v0, $v0, $at
	addu $a1, $a2, $v0
	sra $a1, $a1, 0x1
	sw $a1, 28($t4)
	lw $a0, 12($t3)
	lui $at, 0xfe
	ori $at, $at, 0xfefe
	and $v1, $v1, $at
	addu $v0, $v0, $v1
	sra $v0, $v0, 0x1
	sw $v0, 44($t4)
	lui $at, 0xfe
	ori $at, $at, 0xfefe
	and $a0, $a0, $at
	addu $v1, $v1, $a0
	sra $v1, $v1, 0x1
	sw $v1, 60($t4)
	lui $at, 0xfe
	ori $at, $at, 0xfefe
	and $a1, $a1, $at
	addu $v0, $a0, $a2
	sra $v0, $v0, 0x1
	sw $v0, 76($t4)
	lui $at, 0xfe
	ori $at, $at, 0xfefe
	and $v1, $v1, $at
	addu $v0, $a1, $v1
	sra $v0, $v0, 0x1
	sw $v0, 12($t4)
	lwc2 $0, 0($t4)
	lwc2 $1, 4($t4)
	addiu $t7, $t4, 80
	c2 0x180001
	lbu $a2, 6($t0)
	lbu $v1, 6($t1)
	lbu $a1, 6($t2)
	addu $a3, $a2, $v1
	sra $v0, $a3, 0x1
	sb $v0, 22($t4)
	lbu $a0, 6($t3)
	addu $v0, $v1, $a1
	sra $v0, $v0, 0x1
	sb $v0, 38($t4)
	addu $v1, $a1, $a0
	sra $v0, $v1, 0x1
	sb $v0, 54($t4)
	addu $v0, $a0, $a2
	sra $v0, $v0, 0x1
	sb $v0, 70($t4)
	addu $v0, $a3, $v1
	sra $v0, $v0, 0x2
	sb $v0, 6($t4)
	lbu $a2, 7($t0)
	lbu $v1, 7($t1)
	lbu $a1, 7($t2)
	addu $a3, $a2, $v1
	sra $v0, $a3, 0x1
	sb $v0, 23($t4)
	lbu $a0, 7($t3)
	addu $v0, $v1, $a1
	sra $v0, $v0, 0x1
	sb $v0, 39($t4)
	addu $v1, $a1, $a0
	sra $v0, $v1, 0x1
	sb $v0, 55($t4)
	addu $v0, $a0, $a2
	sra $v0, $v0, 0x1
	sb $v0, 71($t4)
	addu $v0, $a3, $v1
	sra $v0, $v0, 0x2
	sb $v0, 7($t4)
	lhu $t0, 98($t6)
	lhu $v0, 94($t6)
	lhu $v1, 96($t6)
	addiu $a3, $v0, -1
	addiu $v1, $v1, -1
.Lpoly_bd90:
	cfc2 $a2, $31
	lwc2 $0, 16($t4)
	lwc2 $1, 20($t4)
	swc2 $14, 8($t4)
	mfc2 $v0, $11
	c2 0x180001
	slt $a0, $v0, $t0
	lh $v0, 8($t4)
	lh $a1, 10($t4)
	bgez $v0, .Lpoly_bdc0
	nop
	ori $a0, $a0, 0x2
.Lpoly_bdc0:
	slt $v0, $a3, $v0
	sll $v0, $v0, 0x2
	bgez $a1, .Lpoly_bdd4
	or $a0, $a0, $v0
	ori $a0, $a0, 0x8
.Lpoly_bdd4:
	slt $v0, $v1, $a1
	sll $v0, $v0, 0x4
	bgez $a2, .Lpoly_bde8
	or $a0, $a0, $v0
	ori $a0, $a0, 0x20
.Lpoly_bde8:
	addiu $t4, $t4, 16
	bne $t4, $t7, .Lpoly_bd90
	sb $a0, -1($t4)
	lw $a1, 104($t6)
	lbu $t7, 163($t6)
	lwl $t4, 165($t6)
	lw $t3, 164($t6)
	lui $t9, 0x7700
	addiu $t7, $t7, -8
	addiu $t1, $zero, 3
	addiu $t2, $t5, 12
	addiu $v1, $t1, -1
.Lpoly_be18:
	andi $v1, $v1, 0x3
	sll $v0, $v1, 0x4
	addiu $v0, $v0, 32
	addu $t0, $t5, $v0
	sll $v1, $v1, 0x2
	addu $v1, $t5, $v1
	lw $a2, 0($t2)
	lw $a3, 0($v1)
	lbu $v1, 15($t0)
	lbu $v0, 15($a2)
	lbu $a0, 15($a3)
	or $v0, $v0, $v1
	or $v0, $v0, $a0
	andi $v0, $v0, 0x20
	bne $v0, $zero, .Lpoly_bec0
	addiu $v1, $a1, 40
	lwc2 $12, 8($a2)
	lwc2 $13, 8($t0)
	lwc2 $14, 8($a3)
	swc2 $12, 8($a1)
	swc2 $13, 20($a1)
	c2 0x1400006
	lwr $t4, 6($a2)
	lwr $t3, 6($t0)
	sw $t4, 12($a1)
	lwr $v0, 6($a3)
	sw $t3, 24($a1)
	subu $v1, $v1, $t9
	sw $v0, 36($a1)
	sw $v1, 0($a1)
	mfc2 $v0, $24
	lw $a0, 12($a2)
	beq $v0, $zero, .Lpoly_bec0
	swc2 $14, 32($a1)
	lw $v1, 12($t0)
	sw $a0, 4($a1)
	lw $v0, 12($a3)
	sw $v1, 16($a1)
	sw $v0, 28($a1)
	sb $t7, 7($a1)
	sw $a1, 908($t6)
	addiu $a1, $a1, 40
.Lpoly_bec0:
	addiu $t2, $t2, -4
	addiu $t1, $t1, -1
	sw $a1, 104($t6)
	bgez $t1, .Lpoly_be18
	addiu $v1, $t1, -1
	lw $v1, 104($t6)
	lw $v0, 108($t6)
	lw $a0, 904($t6)
	sltu $v0, $v0, $v1
	beq $v0, $zero, .Lpoly_bf08
	addiu $a3, $zero, 3
	j .Lpoly_c0d4
	sw $a0, 104($t6)
.Lpoly_bef4:
	sw $t1, 0($t5)
	sw $t2, 4($t5)
	sw $t3, 8($t5)
	j .Lpoly_bb48
	sw $t0, 12($t5)
.Lpoly_bf08:
	addiu $v0, $a3, -1
.Lpoly_bf0c:
	andi $a0, $v0, 0x3
	sll $v1, $a3, 0x2
	addu $v1, $t5, $v1
	sll $v0, $a3, 0x4
	addiu $v0, $v0, 32
	addu $t2, $t5, $v0
	addiu $t3, $t5, 16
	sll $v0, $a0, 0x4
	addiu $v0, $v0, 32
	addu $t0, $t5, $v0
	lw $t1, 0($v1)
	lbu $a1, 15($t2)
	lbu $v1, 15($t3)
	lbu $a2, 15($t1)
	lbu $a0, 15($t0)
	and $v0, $a2, $a1
	and $v0, $v0, $v1
	and $v0, $v0, $a0
	andi $v0, $v0, 0x1f
	bne $v0, $zero, .Lpoly_c070
	or $v0, $a2, $a1
	or $v0, $v0, $v1
	or $v0, $v0, $a0
	andi $v0, $v0, 0x20
	bne $v0, $zero, .Lpoly_c038
	addiu $v0, $t6, 808
	lw $a2, 104($t6)
	lwc2 $12, 8($t2)
	lwc2 $13, 8($t1)
	lwc2 $14, 8($t3)
	swc2 $12, 20($a2)
	swc2 $13, 8($a2)
	c2 0x1400006
	lw $v0, 12($t1)
	lw $v1, 12($t2)
	sw $v0, 4($a2)
	lw $a0, 12($t3)
	sw $v1, 16($a2)
	lw $v0, 12($t0)
	sw $a0, 40($a2)
	sw $v0, 28($a2)
	mfc2 $a1, $24
	lwc2 $12, 8($t0)
	lwl $v0, 165($t6)
	lw $v1, 164($t6)
	c2 0x1400006
	lwr $v0, 6($t1)
	lwr $v1, 6($t2)
	sw $v0, 12($a2)
	lwr $a0, 6($t3)
	sw $v1, 24($a2)
	lwr $v0, 6($t0)
	sw $a0, 48($a2)
	sw $v0, 36($a2)
	mfc2 $v0, $24
	lhu $v1, 916($t6)
	subu $v0, $a1, $v0
	bgez $v0, .Lpoly_bffc
	swc2 $12, 32($a2)
	subu $v0, $zero, $v0
.Lpoly_bffc:
	sltu $v0, $v1, $v0
	swc2 $14, 44($a2)
	bne $v0, $zero, .Lpoly_c038
	addiu $v0, $t6, 808
	lbu $v1, 163($t6)
	addiu $v0, $a2, 52
	lui $a0, 0x7400
	subu $v0, $v0, $a0
	sw $v0, 0($a2)
	sb $v1, 7($a2)
	sw $a2, 908($t6)
	addiu $a2, $a2, 52
	sw $a2, 104($t6)
	j .Lpoly_c074
	addiu $a3, $a3, -1
.Lpoly_c038:
	beq $t5, $v0, .Lpoly_c070
	sll $v0, $a3, 0x6
	lbu $a0, 31($t5)
	nop
	andi $v1, $a0, 0x3f
	or $a0, $v1, $v0
	sb $a0, 31($t5)
	beq $a0, $zero, .Lpoly_bef4
	addiu $t5, $t5, 96
	sw $t0, 0($t5)
	sw $t1, 4($t5)
	sw $t2, 8($t5)
	j .Lpoly_bb48
	sw $t3, 12($t5)
.Lpoly_c070:
	addiu $a3, $a3, -1
.Lpoly_c074:
	bgez $a3, .Lpoly_bf0c
	addiu $v0, $a3, -1
	addiu $v0, $t6, 232
	beq $t5, $v0, .Lpoly_c098
	nop
	lbu $a3, -65($t5)
	addiu $t5, $t5, -96
	j .Lpoly_c070
	srl $a3, $a3, 0x6
.Lpoly_c098:
	lw $a2, 104($t6)
	lw $v0, 108($t6)
	lw $v1, 904($t6)
	sltu $v0, $v0, $a2
	beq $v0, $zero, .Lpoly_c0b8
	nop
	j .Lpoly_c0d4
	sw $v1, 104($t6)
.Lpoly_c0b8:
	lw $a0, 156($t6)
	beq $a2, $v1, .Lpoly_c0d4
	sll $a1, $v1, 0x8
	lw $v1, 908($t6)
	lwl $v0, 2($a0)
	swl $a1, 2($a0)
	swl $v0, 2($v1)
.Lpoly_c0d4:
	lw $t3, 104($t8)
	lw $a0, 108($t8)
	lw $t4, 936($t8)
	sltu $v0, $t3, $a0
	bne $v0, $zero, .Lpoly_c154
	nop
	j .Lpoly_c168
	sw $t3, 104($t8)
.Lpoly_c0f4:
	sw $a0, 12($t3)
	sw $a1, 24($t3)
	sw $v1, 48($t3)
	swl $v1, 37($t3)
	lw $a0, 108($t8)
	sw $a2, 4($t3)
	swc2 $20, 16($t3)
	swc2 $21, 40($t3)
	swc2 $22, 28($t3)
	lw $v1, 192($t8)
	lwl $v0, 2($a3)
	swc2 $13, 8($t3)
	sw $v1, 20($t3)
	swc2 $14, 32($t3)
	swc2 $12, 44($t3)
	lui $v1, 0xc00
	srl $v0, $v0, 0x8
	or $v0, $v0, $v1
	sw $v0, 0($t3)
	sll $v0, $t3, 0x8
	swl $v0, 2($a3)
	sltu $v0, $a0, $t3
	bne $v0, $zero, .Lpoly_c164
	addiu $t3, $t3, 52
.Lpoly_c154:
	lw $v0, 940($t8)
	addiu $t4, $t4, 36
	bne $t4, $v0, .Lpoly_b898
	nop
.Lpoly_c164:
	sw $t3, 104($t8)
.Lpoly_c168:
	lw $s2, 8($sp)
	lw $s1, 4($sp)
	lw $s0, 0($sp)
	jr $ra
	addiu $sp, $sp, 16
.set at
.set reorder
