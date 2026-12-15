.text
.align 2
.globl race_render_clipped_object_part
race_render_clipped_object_part:
.set noreorder
.set noat
	addiu $sp, $sp, -16448
	sw $s5, 16436($sp)
	addu $s5, $a0, $zero
	sw $ra, 16444($sp)
	sw $s6, 16440($sp)
	sw $s4, 16432($sp)
	sw $s3, 16428($sp)
	sw $s2, 16424($sp)
	sw $s1, 16420($sp)
	sw $s0, 16416($sp)
	lhu $v0, 44($s5)
	nop
	beq $v0, $zero, .Lclip_f7d0
	addiu $a3, $sp, 16
	lw $t2, 0($s5)
	addiu $v0, $sp, 32
	lui $at, 0x1f80
	sw $v0, 112($at)
	lhu $v0, 44($s5)
	addiu $s1, $zero, 1
	sll $v0, $v0, 0x3
	addu $v0, $t2, $v0
	addiu $s0, $v0, 8
	lwc2 $0, 0($t2)
	lwc2 $1, 4($t2)
	lw $t5, 12($t2)
	c2 0x180001
.Lclip_c1e8:
	bgez $t0, .Lclip_c1f4
	sh $t0, 0($a3)
	subu $t0, $zero, $t0
.Lclip_c1f4:
	bgez $v1, .Lclip_c200
	addu $v0, $t0, $zero
	ori $a1, $a1, 0x2
.Lclip_c200:
	bgez $t1, .Lclip_c20c
	sh $t1, 2($a3)
	subu $t1, $zero, $t1
.Lclip_c20c:
	bgez $t4, .Lclip_c218
	or $v0, $v0, $t1
	ori $a1, $a1, 0x4
.Lclip_c218:
	bgez $a2, .Lclip_c224
	sh $a2, 6($a3)
	subu $a2, $zero, $a2
.Lclip_c224:
	bgez $a0, .Lclip_c230
	or $v0, $v0, $a2
	ori $a1, $a1, 0x8
.Lclip_c230:
	bgez $t3, .Lclip_c23c
	sw $v0, 12($a3)
	ori $a1, $a1, 0x10
.Lclip_c23c:
	bgez $t7, .Lclip_c248
	sw $t6, 8($a3)
	ori $a1, $a1, 0x20
.Lclip_c248:
	mfc2 $t0, $9
	mfc2 $t1, $10
	mfc2 $a2, $11
	cfc2 $t7, $31
	mfc2 $t6, $14
	c2 0x4be012
	andi $v0, $t0, 0xffff
	lw $a0, 8($t2)
	sll $v1, $t1, 0x10
	or $v0, $v0, $v1
	mtc2 $v0, $2
	mtc2 $a2, $3
	mfc2 $v1, $9
	mfc2 $t4, $10
	c2 0x4ce012
	sh $a1, 4($a3)
	mtc2 $a0, $0
	mtc2 $t5, $1
	addiu $t2, $t2, 8
	addiu $a3, $a3, 16
	lw $t5, 12($t2)
	mfc2 $a0, $9
	mfc2 $t3, $10
	c2 0x180001
	bne $t2, $s0, .Lclip_c1e8
	slt $a1, $a2, $s1
	ctc2 $zero, $5
	ctc2 $zero, $6
	ctc2 $zero, $7
	addiu $at, $zero, 4096
	ctc2 $at, $0
	ctc2 $zero, $1
	ctc2 $at, $2
	ctc2 $zero, $3
	ctc2 $at, $4
	lhu $v1, 48($s5)
	lw $s1, 4($s5)
	beq $v1, $zero, .Lclip_c5cc
	lui $s0, 0x1f80
	lw $t3, 104($s0)
	sll $v0, $v1, 0x1
	addu $v0, $v0, $v1
	sll $v0, $v0, 0x2
	addu $s2, $s1, $v0
.Lclip_c2f8:
	lw $v0, 112($s0)
	lw $t5, 0($s1)
	lw $t4, 4($s1)
	sll $a3, $t5, 0x4
	andi $a3, $a3, 0x3ff0
	addu $a3, $a3, $v0
	sra $a2, $t5, 0x6
	andi $a2, $a2, 0x3ff0
	addu $a2, $a2, $v0
	sra $a1, $t5, 0x10
	andi $a1, $a1, 0x3ff0
	addu $a1, $a1, $v0
	lw $t0, 4($a3)
	lw $t1, 4($a2)
	lw $t2, 4($a1)
	sw $a3, 232($s0)
	sw $a2, 236($s0)
	sw $a1, 240($s0)
	swl $t0, 173($s0)
	sb $t0, 183($s0)
	swl $t1, 189($s0)
	sb $t1, 199($s0)
	swl $t2, 205($s0)
	sb $t2, 215($s0)
	and $v0, $t0, $t1
	and $v0, $v0, $t2
	andi $v0, $v0, 0x1f
	bne $v0, $zero, .Lclip_c5bc
	nop
	lw $v1, 8($a3)
	lw $a0, 8($a2)
	lw $v0, 8($a1)
	mtc2 $v1, $12
	mtc2 $v0, $13
	mtc2 $a0, $14
	or $t6, $t0, $t1
	or $t6, $t6, $t2
	c2 0x1400006
	lw $t7, 100($s0)
	lw $v0, 932($s0)
	addiu $v0, $zero, 1024
	and $v0, $t4, $v0
	mfc2 $v1, $24
	andi $t4, $t6, 0x20
	addiu $a0, $t4, -32
	or $v0, $v1, $t4
	beq $v0, $zero, .Lclip_c5bc
	nop
	and $v0, $v1, $t5
	and $v0, $v0, $a0
	bltz $v0, .Lclip_c5bc
	nop
	lw $v0, 152($s0)
	srl $a0, $t5, 0x1e
	andi $a0, $a0, 0x1
	slt $at, $t0, $t1
	bne $at, $a0, .Lclip_c3e4
	addu $v1, $t0, $zero
	addu $v1, $t1, $zero
.Lclip_c3e4:
	slt $at, $v1, $t2
	bne $at, $a0, .Lclip_c3f4
	sra $v1, $v1, 0x10
	sra $v1, $t2, 0x10
.Lclip_c3f4:
	sllv $v1, $v1, $v0
	sra $v1, $v1, 0xd
	subu $a0, $zero, $a0
	bgez $v1, .Lclip_c40c
	andi $a0, $a0, 0x60
	addu $v1, $zero, $zero
.Lclip_c40c:
	addu $v1, $v1, $a0
	slti $t1, $v1, 4096
	bne $t1, $zero, .Lclip_c420
	sll $v1, $v1, 0x2
	addiu $v1, $zero, 16380
.Lclip_c420:
	addu $t1, $t7, $v1
	addiu $v0, $zero, 0
	lw $v1, 8($s1)
	mtc2 $v0, $8
	mtc2 $v1, $6
	nop
	nop
	c2 0x780010
	lw $v0, 0($a3)
	lw $v1, 0($a2)
	lw $a0, 0($a1)
	sw $v0, 168($s0)
	sw $v1, 184($s0)
	sw $a0, 200($s0)
	beq $t4, $zero, .Lclip_c510
	andi $v0, $t6, 0x3f
	bgez $t5, .Lclip_c510
	nop
	lh $v1, 184($s0)
	lh $a3, 186($s0)
	ctc2 $v1, $0
	lh $t0, 188($s0)
	ctc2 $a3, $2
	lh $v0, 200($s0)
	ctc2 $t0, $4
	lh $v1, 202($s0)
	mtc2 $v0, $9
	lh $v0, 204($s0)
	mtc2 $v1, $10
	mtc2 $v0, $11
	lh $v0, 168($s0)
	lh $a1, 170($s0)
	c2 0x170000c
	lh $a2, 172($s0)
	mfc2 $v1, $25
	mfc2 $a3, $26
	mult $v0, $v1
	mflo $a0
	mfhi $v1
	mfc2 $t0, $27
	addiu $v0, $zero, 4096
	mult $a1, $a3
	ctc2 $v0, $0
	ctc2 $v0, $2
	ctc2 $v0, $4
	mflo $v0
	mfhi $a1
	addu $a0, $a0, $v0
	sltu $v0, $a0, $v0
	mult $a2, $t0
	addu $v1, $v1, $a1
	addu $v1, $v1, $v0
	mflo $v0
	mfhi $a1
	addu $a0, $a0, $v0
	sltu $v0, $a0, $v0
	addu $v1, $v1, $a1
	addu $v1, $v1, $v0
	bgez $v1, .Lclip_c5bc
	andi $v0, $t6, 0x3f
.Lclip_c510:
	beq $v0, $zero, .Lclip_c580
	nop
	sw $t3, 104($s0)
	sw $t1, 156($s0)
	swc2 $22, 160($s0)
	lw $a3, 232($s0)
	lw $a2, 236($s0)
	lw $a1, 240($s0)
	lh $v0, 12($a3)
	lh $v1, 12($a2)
	sh $v0, 174($s0)
	lh $v0, 12($a1)
	sh $v1, 190($s0)
	sh $v0, 206($s0)
	swc2 $12, 176($s0)
	swc2 $13, 208($s0)
	swc2 $14, 192($s0)
	addu $a0, $s0, $zero
	jal clip_and_emit_polygon
	addiu $a1, $zero, 3
	lw $t3, 104($s0)
	lw $v1, 108($s0)
	nop
	sltu $v0, $t3, $v1
	bne $v0, $zero, .Lclip_c5bc
	nop
	j .Lclip_c5cc
	sw $t3, 104($s0)
.Lclip_c580:
	lw $v1, 108($s0)
	lwl $v0, 2($t1)
	swc2 $22, 4($t3)
	sltu $a1, $v1, $t3
	swc2 $12, 8($t3)
	swc2 $13, 16($t3)
	swc2 $14, 12($t3)
	lui $v1, 0x400
	sll $a0, $t3, 0x8
	srl $v0, $v0, 0x8
	or $v0, $v0, $v1
	sw $v0, 0($t3)
	addiu $t3, $t3, 20
	bne $a1, $zero, .Lclip_c5c8
	swl $a0, 2($t1)
.Lclip_c5bc:
	addiu $s1, $s1, 12
	bne $s1, $s2, .Lclip_c2f8
	nop
.Lclip_c5c8:
	sw $t3, 104($s0)
.Lclip_c5cc:
	lhu $v1, 50($s5)
	lw $s3, 8($s5)
	beq $v1, $zero, .Lclip_c9bc
	lui $s0, 0x1f80
	lw $t7, 104($s0)
	lw $a1, 0($s3)
	sll $v0, $v1, 0x1
	addu $v0, $v0, $v1
	sll $v0, $v0, 0x2
	addu $v0, $s3, $v0
	sw $a1, 944($s0)
	sw $v0, 940($s0)
.Lclip_c5fc:
	lw $a0, 112($s0)
	lw $s1, 944($s0)
	lw $a1, 12($s3)
	sll $t2, $s1, 0x4
	andi $t2, $t2, 0x3ff0
	addu $t2, $t2, $a0
	sw $t2, 232($s0)
	sra $t4, $s1, 0x6
	lw $s2, 4($s3)
	sw $a1, 944($s0)
	andi $t4, $t4, 0x3ff0
	addu $t4, $t4, $a0
	sw $t4, 236($s0)
	sra $t5, $s1, 0x10
	lw $v1, 4($t2)
	andi $t5, $t5, 0x3ff0
	addu $t5, $t5, $a0
	sw $t5, 240($s0)
	sll $t6, $s2, 0x4
	andi $t6, $t6, 0x3ff0
	lw $v0, 4($t4)
	swl $v1, 173($s0)
	sb $v1, 183($s0)
	addu $t6, $t6, $a0
	sw $t6, 244($s0)
	srl $t0, $s1, 0x1e
	lw $t1, 4($t5)
	swl $v0, 189($s0)
	sb $v0, 199($s0)
	and $a0, $v1, $v0
	or $a1, $v1, $v0
	andi $t0, $t0, 0x1
	lw $t3, 4($t6)
	swl $t1, 205($s0)
	sb $t1, 215($s0)
	slt $at, $v1, $v0
	bne $at, $t0, .Lclip_c698
	addu $a2, $v1, $zero
	addu $a2, $v0, $zero
.Lclip_c698:
	lw $a3, 8($s3)
	swl $t3, 221($s0)
	sb $t3, 231($s0)
	and $v0, $t1, $t3
	or $v1, $t1, $t3
	lw $t8, 8($t2)
	mtc2 $a3, $6
	and $v0, $a0, $v0
	andi $v0, $v0, 0x1f
	bne $v0, $zero, .Lclip_c9a8
	or $t9, $a1, $v1
	lw $s4, 8($t4)
	mtc2 $t8, $14
	addiu $v0, $zero, 1024
	slt $at, $a2, $t1
	bne $at, $t0, .Lclip_c6e0
	and $v0, $s2, $v0
	addu $a2, $t1, $zero
.Lclip_c6e0:
	slt $at, $a2, $t3
	lw $v1, 152($s0)
	lw $v0, 932($s0)
	lw $a1, 8($t5)
	mtc2 $s4, $12
	sw $s4, 192($s0)
	bne $at, $t0, .Lclip_c704
	sra $a2, $a2, 0x10
	sra $a2, $t3, 0x10
.Lclip_c704:
	sllv $a2, $a2, $v1
	sra $a2, $a2, 0xd
	subu $t0, $zero, $t0
	bgez $a2, .Lclip_c71c
	andi $t0, $t0, 0x60
	addu $a2, $zero, $zero
.Lclip_c71c:
	addu $a2, $a2, $t0
	lw $a0, 8($t6)
	mtc2 $a1, $13
	slti $t3, $a2, 4096
	bne $t3, $zero, .Lclip_c738
	sll $a2, $a2, 0x2
	addiu $a2, $zero, 16380
.Lclip_c738:
	c2 0x1400006
	lw $v0, 100($s0)
	lw $s2, 0($t2)
	addu $t3, $v0, $a2
	addiu $v1, $zero, 0
	mfc2 $v0, $24
	mtc2 $a0, $15
	subu $v0, $zero, $v0
	addiu $t1, $v0, -1
	c2 0x1400006
	lw $t2, 0($t4)
	mtc2 $v1, $8
	sw $t8, 176($s0)
	sw $a1, 208($s0)
	sw $a0, 224($s0)
	mfc2 $v1, $24
	lw $t0, 0($t5)
	c2 0x780010
	or $v0, $v0, $v1
	andi $a0, $t9, 0x20
	or $v0, $v0, $a0
	addiu $a1, $a0, -32
	lw $a2, 0($t6)
	beq $v0, $zero, .Lclip_c9a8
	addiu $v1, $v1, -1
	mfc2 $a3, $22
	and $v0, $t1, $v1
	and $v0, $v0, $s1
	and $v0, $v0, $a1
	bltz $v0, .Lclip_c9a8
	nop
	sw $s2, 168($s0)
	sw $t2, 184($s0)
	sw $t0, 200($s0)
	sw $a2, 216($s0)
	beq $a0, $zero, .Lclip_c8f8
	andi $v0, $t9, 0x3f
	bgez $s1, .Lclip_c8f8
	nop
	lh $v0, 184($s0)
	lh $v1, 186($s0)
	ctc2 $v0, $0
	lh $v0, 188($s0)
	ctc2 $v1, $2
	lh $v1, 216($s0)
	ctc2 $v0, $4
	lh $a0, 218($s0)
	mtc2 $v1, $9
	lh $v0, 220($s0)
	mtc2 $a0, $10
	mtc2 $v0, $11
	lwc2 $0, 168($s0)
	lwc2 $1, 172($s0)
	c2 0x170000c
	lwc2 $2, 200($s0)
	lwc2 $3, 204($s0)
	mfc2 $v0, $25
	mfc2 $v1, $26
	mfc2 $a0, $27
	sra $a2, $v0, 0x18
	andi $a2, $a2, 0xffff
	sra $a1, $v1, 0x18
	sll $a1, $a1, 0x10
	or $a2, $a2, $a1
	ctc2 $a2, $0
	sra $a2, $a0, 0x18
	andi $a2, $a2, 0xffff
	sra $a1, $v0, 0xc
	andi $a1, $a1, 0xfff
	sll $a1, $a1, 0x10
	or $a2, $a2, $a1
	ctc2 $a2, $1
	sra $a2, $v1, 0xc
	andi $a2, $a2, 0xfff
	sra $a1, $a0, 0xc
	andi $a1, $a1, 0xfff
	sll $a1, $a1, 0x10
	or $a2, $a2, $a1
	ctc2 $a2, $2
	andi $a2, $v0, 0xfff
	andi $a1, $v1, 0xfff
	sll $a1, $a1, 0x10
	or $a2, $a2, $a1
	ctc2 $a2, $3
	andi $a2, $a0, 0xfff
	ctc2 $a2, $4
	c2 0x406012
	mfc2 $a0, $27
	mfc2 $v0, $26
	mfc2 $a1, $25
	c2 0x40e012
	sra $a0, $a0, 0xc
	addu $v0, $v0, $a0
	sra $v0, $v0, 0xc
	addu $v1, $a1, $v0
	mfc2 $a0, $27
	mfc2 $v0, $26
	mfc2 $a1, $25
	sra $a0, $a0, 0xc
	addu $v0, $v0, $a0
	sra $v0, $v0, 0xc
	addu $v0, $a1, $v0
	subu $v0, $zero, $v0
	addiu $at, $zero, 4096
	ctc2 $at, $0
	ctc2 $zero, $1
	ctc2 $at, $2
	ctc2 $zero, $3
	ctc2 $at, $4
	or $v1, $v1, $v0
	bgez $v1, .Lclip_c9a8
	andi $v0, $t9, 0x3f
.Lclip_c8f8:
	beq $v0, $zero, .Lclip_c968
	nop
	sw $t7, 104($s0)
	sw $t3, 156($s0)
	swc2 $22, 160($s0)
	lw $t2, 232($s0)
	lw $t4, 236($s0)
	lw $t5, 240($s0)
	lw $t6, 244($s0)
	lh $v0, 12($t2)
	lh $v1, 12($t4)
	sh $v0, 174($s0)
	lh $a0, 12($t5)
	sh $v1, 190($s0)
	lh $v0, 12($t6)
	sh $a0, 206($s0)
	sh $v0, 222($s0)
	addu $a0, $s0, $zero
	jal clip_and_emit_polygon
	addiu $a1, $zero, 4
	lw $t7, 104($s0)
	lw $v1, 108($s0)
	nop
	sltu $v0, $t7, $v1
	bne $v0, $zero, .Lclip_c9a8
	nop
	j .Lclip_c9bc
	sw $t7, 104($s0)
.Lclip_c968:
	lw $v1, 108($s0)
	lwl $v0, 2($t3)
	swc2 $22, 4($t7)
	sltu $a0, $v1, $t7
	lui $v1, 0x500
	swc2 $12, 20($t7)
	swc2 $13, 8($t7)
	srl $v0, $v0, 0x8
	sw $s4, 12($t7)
	or $v0, $v0, $v1
	swc2 $14, 16($t7)
	sll $v1, $t7, 0x8
	sw $v0, 0($t7)
	addiu $t7, $t7, 24
	bne $a0, $zero, .Lclip_c9b8
	swl $v1, 2($t3)
.Lclip_c9a8:
	lw $v0, 940($s0)
	addiu $s3, $s3, 12
	bne $s3, $v0, .Lclip_c5fc
	nop
.Lclip_c9b8:
	sw $t7, 104($s0)
.Lclip_c9bc:
	lhu $v1, 52($s5)
	lw $s1, 12($s5)
	beq $v1, $zero, .Lclip_cce0
	lui $s0, 0x1f80
	lw $t3, 104($s0)
	sll $v0, $v1, 0x2
	addu $v0, $v0, $v1
	sll $v0, $v0, 0x2
	addu $s2, $s1, $v0
.Lclip_c9e0:
	lw $v0, 112($s0)
	lw $t4, 0($s1)
	lw $t5, 4($s1)
	sll $t0, $t4, 0x4
	andi $t0, $t0, 0x3ff0
	addu $t0, $t0, $v0
	sra $a3, $t4, 0x6
	andi $a3, $a3, 0x3ff0
	addu $a3, $a3, $v0
	sra $a2, $t4, 0x10
	andi $a2, $a2, 0x3ff0
	addu $a2, $a2, $v0
	lw $a1, 4($t0)
	lw $t1, 4($a3)
	lw $t2, 4($a2)
	sw $t0, 232($s0)
	sw $a3, 236($s0)
	sw $a2, 240($s0)
	swl $a1, 173($s0)
	sb $a1, 183($s0)
	swl $t1, 189($s0)
	sb $t1, 199($s0)
	swl $t2, 205($s0)
	sb $t2, 215($s0)
	and $v0, $a1, $t1
	and $v0, $v0, $t2
	andi $v0, $v0, 0x1f
	bne $v0, $zero, .Lclip_ccd0
	nop
	lw $v1, 8($t0)
	lw $a0, 8($a3)
	lw $v0, 8($a2)
	mtc2 $v1, $12
	mtc2 $v0, $13
	mtc2 $a0, $14
	or $t6, $a1, $t1
	or $t6, $t6, $t2
	c2 0x1400006
	lw $t7, 100($s0)
	lw $v0, 932($s0)
	addiu $v0, $zero, 1024
	and $v0, $t5, $v0
	mfc2 $v1, $24
	andi $t5, $t6, 0x20
	addiu $a0, $t5, -32
	or $v0, $v1, $t5
	beq $v0, $zero, .Lclip_ccd0
	nop
	and $v0, $v1, $t4
	and $v0, $v0, $a0
	bltz $v0, .Lclip_ccd0
	nop
	lw $v0, 152($s0)
	srl $a0, $t4, 0x1e
	andi $a0, $a0, 0x1
	slt $at, $a1, $t1
	bne $at, $a0, .Lclip_cacc
	addu $v1, $a1, $zero
	addu $v1, $t1, $zero
.Lclip_cacc:
	slt $at, $v1, $t2
	bne $at, $a0, .Lclip_cadc
	sra $v1, $v1, 0x10
	sra $v1, $t2, 0x10
.Lclip_cadc:
	sllv $v1, $v1, $v0
	sra $v1, $v1, 0xd
	subu $a0, $zero, $a0
	bgez $v1, .Lclip_caf4
	andi $a0, $a0, 0x60
	addu $v1, $zero, $zero
.Lclip_caf4:
	addu $v1, $v1, $a0
	slti $t1, $v1, 4096
	bne $t1, $zero, .Lclip_cb08
	sll $v1, $v1, 0x2
	addiu $v1, $zero, 16380
.Lclip_cb08:
	addu $t1, $t7, $v1
	addiu $v0, $zero, 0
	lw $a1, 8($s1)
	lw $v1, 12($s1)
	lw $a0, 16($s1)
	mtc2 $v0, $8
	mtc2 $a1, $6
	mtc2 $a1, $20
	mtc2 $v1, $21
	mtc2 $a0, $22
	nop
	nop
	c2 0xf8002a
	mfc2 $a1, $22
	lw $v0, 0($t0)
	lw $v1, 0($a3)
	lw $a0, 0($a2)
	sw $v0, 168($s0)
	sw $v1, 184($s0)
	sw $a0, 200($s0)
	beq $t5, $zero, .Lclip_cc10
	andi $v0, $t6, 0x3f
	bgez $t4, .Lclip_cc10
	nop
	lh $v1, 184($s0)
	lh $a3, 186($s0)
	ctc2 $v1, $0
	lh $t0, 188($s0)
	ctc2 $a3, $2
	lh $v0, 200($s0)
	ctc2 $t0, $4
	lh $v1, 202($s0)
	mtc2 $v0, $9
	lh $v0, 204($s0)
	mtc2 $v1, $10
	mtc2 $v0, $11
	lh $v0, 168($s0)
	lh $a1, 170($s0)
	c2 0x170000c
	lh $a2, 172($s0)
	mfc2 $v1, $25
	mfc2 $a3, $26
	mult $v0, $v1
	mflo $a0
	mfhi $v1
	mfc2 $t0, $27
	addiu $v0, $zero, 4096
	mult $a1, $a3
	ctc2 $v0, $0
	ctc2 $v0, $2
	ctc2 $v0, $4
	mflo $v0
	mfhi $a1
	addu $a0, $a0, $v0
	sltu $v0, $a0, $v0
	mult $a2, $t0
	addu $v1, $v1, $a1
	addu $v1, $v1, $v0
	mflo $v0
	mfhi $a1
	addu $a0, $a0, $v0
	sltu $v0, $a0, $v0
	addu $v1, $v1, $a1
	addu $v1, $v1, $v0
	bgez $v1, .Lclip_ccd0
	andi $v0, $t6, 0x3f
.Lclip_cc10:
	beq $v0, $zero, .Lclip_cc8c
	nop
	sw $t3, 104($s0)
	sw $t1, 156($s0)
	swc2 $20, 160($s0)
	swc2 $20, 180($s0)
	swc2 $21, 196($s0)
	swc2 $22, 212($s0)
	lw $t0, 232($s0)
	lw $a3, 236($s0)
	lw $a2, 240($s0)
	lh $v0, 12($t0)
	lh $v1, 12($a3)
	sh $v0, 174($s0)
	lh $v0, 12($a2)
	sh $v1, 190($s0)
	sh $v0, 206($s0)
	swc2 $12, 176($s0)
	swc2 $13, 208($s0)
	swc2 $14, 192($s0)
	addu $a0, $s0, $zero
	jal ClipAndSubmitGouraudPolygon
	addiu $a1, $zero, 3
	lw $t3, 104($s0)
	lw $v1, 108($s0)
	nop
	sltu $v0, $t3, $v1
	bne $v0, $zero, .Lclip_ccd0
	nop
	j .Lclip_cce0
	sw $t3, 104($s0)
.Lclip_cc8c:
	lw $v1, 108($s0)
	lwl $v0, 2($t1)
	swc2 $20, 4($t3)
	swc2 $21, 12($t3)
	swc2 $22, 20($t3)
	sltu $a1, $v1, $t3
	swc2 $12, 8($t3)
	swc2 $13, 24($t3)
	swc2 $14, 16($t3)
	lui $v1, 0x600
	sll $a0, $t3, 0x8
	srl $v0, $v0, 0x8
	or $v0, $v0, $v1
	sw $v0, 0($t3)
	addiu $t3, $t3, 28
	bne $a1, $zero, .Lclip_ccdc
	swl $a0, 2($t1)
.Lclip_ccd0:
	addiu $s1, $s1, 20
	bne $s1, $s2, .Lclip_c9e0
	nop
.Lclip_ccdc:
	sw $t3, 104($s0)
.Lclip_cce0:
	lhu $v1, 54($s5)
	lw $s2, 16($s5)
	beq $v1, $zero, .Lclip_d108
	lui $s0, 0x1f80
	lw $t6, 104($s0)
	lw $a1, 0($s2)
	sll $v0, $v1, 0x1
	addu $v0, $v0, $v1
	sll $v0, $v0, 0x3
	addu $v0, $s2, $v0
	sw $a1, 944($s0)
	sw $v0, 940($s0)
.Lclip_cd10:
	lw $a0, 112($s0)
	lw $s1, 944($s0)
	lw $a1, 24($s2)
	sll $t1, $s1, 0x4
	andi $t1, $t1, 0x3ff0
	addu $t1, $t1, $a0
	sw $t1, 232($s0)
	sra $t4, $s1, 0x6
	lw $t8, 4($s2)
	sw $a1, 944($s0)
	andi $t4, $t4, 0x3ff0
	addu $t4, $t4, $a0
	sw $t4, 236($s0)
	sra $t5, $s1, 0x10
	lw $v1, 4($t1)
	andi $t5, $t5, 0x3ff0
	addu $t5, $t5, $a0
	sw $t5, 240($s0)
	sll $t3, $t8, 0x4
	andi $t3, $t3, 0x3ff0
	lw $v0, 4($t4)
	swl $v1, 173($s0)
	sb $v1, 183($s0)
	addu $t3, $t3, $a0
	sw $t3, 244($s0)
	srl $a3, $s1, 0x1e
	lw $t0, 4($t5)
	swl $v0, 189($s0)
	sb $v0, 199($s0)
	and $a0, $v1, $v0
	or $a1, $v1, $v0
	andi $a3, $a3, 0x1
	lw $t2, 4($t3)
	swl $t0, 205($s0)
	sb $t0, 215($s0)
	slt $at, $v1, $v0
	bne $at, $a3, .Lclip_cdac
	addu $a2, $v1, $zero
	addu $a2, $v0, $zero
.Lclip_cdac:
	lw $t7, 8($s2)
	swl $t2, 221($s0)
	sb $t2, 231($s0)
	and $v0, $t0, $t2
	or $v1, $t0, $t2
	lw $t9, 8($t1)
	mtc2 $t7, $6
	and $v0, $a0, $v0
	andi $v0, $v0, 0x1f
	bne $v0, $zero, .Lclip_d0f4
	or $s4, $a1, $v1
	lw $s3, 8($t4)
	mtc2 $t9, $14
	addiu $v0, $zero, 1024
	slt $at, $a2, $t0
	bne $at, $a3, .Lclip_cdf4
	and $v0, $t8, $v0
	addu $a2, $t0, $zero
.Lclip_cdf4:
	slt $at, $a2, $t2
	lw $v1, 152($s0)
	lw $v0, 932($s0)
	lw $a1, 8($t5)
	mtc2 $s3, $12
	sw $s3, 192($s0)
	bne $at, $a3, .Lclip_ce18
	sra $a2, $a2, 0x10
	sra $a2, $t2, 0x10
.Lclip_ce18:
	sllv $a2, $a2, $v1
	sra $a2, $a2, 0xd
	subu $a3, $zero, $a3
	bgez $a2, .Lclip_ce30
	andi $a3, $a3, 0x60
	addu $a2, $zero, $zero
.Lclip_ce30:
	addu $a2, $a2, $a3
	lw $a0, 8($t3)
	mtc2 $a1, $13
	slti $t2, $a2, 4096
	bne $t2, $zero, .Lclip_ce4c
	sll $a2, $a2, 0x2
	addiu $a2, $zero, 16380
.Lclip_ce4c:
	c2 0x1400006
	lw $v0, 100($s0)
	lw $t8, 0($t1)
	addu $t2, $v0, $a2
	addiu $v1, $zero, 0
	mfc2 $v0, $24
	mtc2 $a0, $15
	subu $v0, $zero, $v0
	addiu $t1, $v0, -1
	c2 0x1400006
	lw $t0, 12($s2)
	mtc2 $v1, $8
	sw $t9, 176($s0)
	sw $a1, 208($s0)
	sw $a0, 224($s0)
	mfc2 $v1, $24
	lw $a2, 16($s2)
	c2 0x780010
	or $v0, $v0, $v1
	andi $a0, $s4, 0x20
	or $v0, $v0, $a0
	addiu $a3, $a0, -32
	lw $a1, 20($s2)
	beq $v0, $zero, .Lclip_d0f4
	addiu $v1, $v1, -1
	mfc2 $t7, $22
	mtc2 $t0, $20
	mtc2 $a2, $21
	lw $a2, 0($t4)
	mtc2 $a1, $22
	and $v0, $t1, $v1
	and $v0, $v0, $s1
	c2 0xf8002a
	and $v0, $v0, $a3
	lw $v1, 0($t5)
	bltz $v0, .Lclip_d0f4
	nop
	lw $v0, 0($t3)
	sw $t8, 168($s0)
	sw $a2, 184($s0)
	sw $v1, 200($s0)
	sw $v0, 216($s0)
	beq $a0, $zero, .Lclip_d028
	andi $v0, $s4, 0x3f
	bgez $s1, .Lclip_d028
	nop
	lh $v0, 184($s0)
	lh $v1, 186($s0)
	ctc2 $v0, $0
	lh $v0, 188($s0)
	ctc2 $v1, $2
	lh $v1, 216($s0)
	ctc2 $v0, $4
	lh $a0, 218($s0)
	mtc2 $v1, $9
	lh $v0, 220($s0)
	mtc2 $a0, $10
	mtc2 $v0, $11
	lwc2 $0, 168($s0)
	lwc2 $1, 172($s0)
	c2 0x170000c
	lwc2 $2, 200($s0)
	lwc2 $3, 204($s0)
	mfc2 $v0, $25
	mfc2 $v1, $26
	mfc2 $a0, $27
	sra $a2, $v0, 0x18
	andi $a2, $a2, 0xffff
	sra $a1, $v1, 0x18
	sll $a1, $a1, 0x10
	or $a2, $a2, $a1
	ctc2 $a2, $0
	sra $a2, $a0, 0x18
	andi $a2, $a2, 0xffff
	sra $a1, $v0, 0xc
	andi $a1, $a1, 0xfff
	sll $a1, $a1, 0x10
	or $a2, $a2, $a1
	ctc2 $a2, $1
	sra $a2, $v1, 0xc
	andi $a2, $a2, 0xfff
	sra $a1, $a0, 0xc
	andi $a1, $a1, 0xfff
	sll $a1, $a1, 0x10
	or $a2, $a2, $a1
	ctc2 $a2, $2
	andi $a2, $v0, 0xfff
	andi $a1, $v1, 0xfff
	sll $a1, $a1, 0x10
	or $a2, $a2, $a1
	ctc2 $a2, $3
	andi $a2, $a0, 0xfff
	ctc2 $a2, $4
	c2 0x406012
	mfc2 $a0, $27
	mfc2 $v0, $26
	mfc2 $a1, $25
	c2 0x40e012
	sra $a0, $a0, 0xc
	addu $v0, $v0, $a0
	sra $v0, $v0, 0xc
	addu $v1, $a1, $v0
	mfc2 $a0, $27
	mfc2 $v0, $26
	mfc2 $a1, $25
	sra $a0, $a0, 0xc
	addu $v0, $v0, $a0
	sra $v0, $v0, 0xc
	addu $v0, $a1, $v0
	subu $v0, $zero, $v0
	addiu $at, $zero, 4096
	ctc2 $at, $0
	ctc2 $zero, $1
	ctc2 $at, $2
	ctc2 $zero, $3
	ctc2 $at, $4
	or $v1, $v1, $v0
	bgez $v1, .Lclip_d0f4
	andi $v0, $s4, 0x3f
.Lclip_d028:
	beq $v0, $zero, .Lclip_d0a8
	nop
	sw $t6, 104($s0)
	sw $t2, 156($s0)
	sw $t7, 160($s0)
	sw $t7, 180($s0)
	swc2 $20, 196($s0)
	swc2 $21, 212($s0)
	swc2 $22, 228($s0)
	lw $t1, 232($s0)
	lw $t4, 236($s0)
	lw $t5, 240($s0)
	lw $t3, 244($s0)
	lh $v0, 12($t1)
	lh $v1, 12($t4)
	sh $v0, 174($s0)
	lh $a0, 12($t5)
	sh $v1, 190($s0)
	lh $v0, 12($t3)
	sh $a0, 206($s0)
	sh $v0, 222($s0)
	addu $a0, $s0, $zero
	jal ClipAndSubmitGouraudPolygon
	addiu $a1, $zero, 4
	lw $t6, 104($s0)
	lw $v0, 108($s0)
	nop
	sltu $v0, $t6, $v0
	bne $v0, $zero, .Lclip_d0f4
	nop
	j .Lclip_d108
	sw $t6, 104($s0)
.Lclip_d0a8:
	lw $v0, 108($s0)
	lwl $v1, 2($t2)
	sw $t7, 4($t6)
	sltu $a0, $v0, $t6
	swc2 $20, 12($t6)
	swc2 $21, 28($t6)
	swc2 $22, 20($t6)
	lui $v0, 0x800
	swc2 $12, 32($t6)
	swc2 $13, 8($t6)
	srl $v1, $v1, 0x8
	sw $s3, 16($t6)
	or $v1, $v1, $v0
	swc2 $14, 24($t6)
	sll $v0, $t6, 0x8
	sw $v1, 0($t6)
	addiu $t6, $t6, 36
	bne $a0, $zero, .Lclip_d104
	swl $v0, 2($t2)
.Lclip_d0f4:
	lw $v0, 940($s0)
	addiu $s2, $s2, 24
	bne $s2, $v0, .Lclip_cd10
	nop
.Lclip_d104:
	sw $t6, 104($s0)
.Lclip_d108:
	lhu $v1, 56($s5)
	lw $t7, 20($s5)
	beq $v1, $zero, .Lclip_d944
	lui $t4, 0x1f80
	addiu $v0, $zero, 1152
	sh $v0, 916($t4)
	lw $t3, 104($t4)
	sll $v0, $v1, 0x1
	addu $v0, $v0, $v1
	sll $v0, $v0, 0x3
	addu $s3, $t7, $v0
.Lclip_d134:
	lw $v0, 112($t4)
	lw $s0, 0($t7)
	lw $t5, 4($t7)
	sll $a3, $s0, 0x4
	andi $a3, $a3, 0x3ff0
	addu $a3, $a3, $v0
	sra $a2, $s0, 0x6
	andi $a2, $a2, 0x3ff0
	addu $a2, $a2, $v0
	sra $a1, $s0, 0x10
	andi $a1, $a1, 0x3ff0
	addu $a1, $a1, $v0
	lw $t0, 4($a3)
	lw $t1, 4($a2)
	lw $t2, 4($a1)
	sw $a3, 232($t4)
	sw $a2, 236($t4)
	sw $a1, 240($t4)
	swl $t0, 173($t4)
	sb $t0, 183($t4)
	swl $t1, 189($t4)
	sb $t1, 199($t4)
	swl $t2, 205($t4)
	sb $t2, 215($t4)
	and $v0, $t0, $t1
	and $v0, $v0, $t2
	andi $v0, $v0, 0x1f
	bne $v0, $zero, .Lclip_d934
	nop
	lw $v1, 8($a3)
	lw $a0, 8($a2)
	lw $v0, 8($a1)
	mtc2 $v1, $12
	mtc2 $v0, $13
	mtc2 $a0, $14
	or $v1, $t0, $t1
	or $v1, $v1, $t2
	c2 0x1400006
	lw $s1, 100($t4)
	lw $v0, 932($t4)
	addiu $v0, $zero, 1024
	and $v0, $t5, $v0
	mfc2 $t5, $24
	andi $t6, $v1, 0x20
	addiu $v1, $t6, -32
	or $v0, $t5, $t6
	beq $v0, $zero, .Lclip_d934
	nop
	and $v0, $t5, $s0
	and $v0, $v0, $v1
	bltz $v0, .Lclip_d934
	nop
	lw $v0, 152($t4)
	srl $a0, $s0, 0x1e
	andi $a0, $a0, 0x1
	slt $at, $t0, $t1
	bne $at, $a0, .Lclip_d220
	addu $v1, $t0, $zero
	addu $v1, $t1, $zero
.Lclip_d220:
	slt $at, $v1, $t2
	bne $at, $a0, .Lclip_d230
	sra $v1, $v1, 0x10
	sra $v1, $t2, 0x10
.Lclip_d230:
	sllv $v1, $v1, $v0
	sra $v1, $v1, 0xd
	subu $a0, $zero, $a0
	bgez $v1, .Lclip_d248
	andi $a0, $a0, 0x60
	addu $v1, $zero, $zero
.Lclip_d248:
	addu $v1, $v1, $a0
	slti $t1, $v1, 4096
	bne $t1, $zero, .Lclip_d25c
	sll $v1, $v1, 0x2
	addiu $v1, $zero, 16380
.Lclip_d25c:
	addu $t1, $s1, $v1
	addiu $v0, $zero, 0
	lw $v1, 8($t7)
	mtc2 $v0, $8
	mtc2 $v1, $6
	nop
	nop
	c2 0x780010
	lw $t2, 12($t7)
	lw $s1, 16($t7)
	lw $s2, 20($t7)
	lw $v0, 0($a3)
	lw $v1, 0($a2)
	lw $a0, 0($a1)
	sw $v0, 168($t4)
	sw $v1, 184($t4)
	beq $t6, $zero, .Lclip_d41c
	sw $a0, 200($t4)
	bgez $s0, .Lclip_d354
	nop
	lh $v1, 184($t4)
	lh $a3, 186($t4)
	ctc2 $v1, $0
	lh $t0, 188($t4)
	ctc2 $a3, $2
	lh $v0, 200($t4)
	ctc2 $t0, $4
	lh $v1, 202($t4)
	mtc2 $v0, $9
	lh $v0, 204($t4)
	mtc2 $v1, $10
	mtc2 $v0, $11
	lh $v0, 168($t4)
	lh $a1, 170($t4)
	c2 0x170000c
	lh $a2, 172($t4)
	mfc2 $v1, $25
	mfc2 $a3, $26
	mult $v0, $v1
	mflo $a0
	mfhi $v1
	mfc2 $t0, $27
	addiu $v0, $zero, 4096
	mult $a1, $a3
	ctc2 $v0, $0
	ctc2 $v0, $2
	ctc2 $v0, $4
	mflo $v0
	mfhi $a1
	addu $a0, $a0, $v0
	sltu $v0, $a0, $v0
	mult $a2, $t0
	addu $v1, $v1, $a1
	addu $v1, $v1, $v0
	mflo $v0
	mfhi $a1
	addu $a0, $a0, $v0
	sltu $v0, $a0, $v0
	addu $v1, $v1, $a1
	addu $v1, $v1, $v0
	bgez $v1, .Lclip_d934
	nop
.Lclip_d354:
	lw $a3, 232($t4)
	lw $a2, 236($t4)
	lw $a1, 240($t4)
	lh $v0, 12($a3)
	lh $v1, 12($a2)
	lh $a0, 12($a1)
	or $a1, $v0, $v1
	or $a1, $a1, $a0
	mtc2 $a1, $30
	nop
	nop
	mfc2 $a1, $31
	nop
	addiu $a1, $a1, -17
	blez $a1, .Lclip_d434
	nop
	lh $v0, 168($t4)
	lh $v1, 170($t4)
	lh $a0, 172($t4)
	sllv $v0, $v0, $a1
	sllv $v1, $v1, $a1
	sllv $a0, $a0, $a1
	sh $v0, 168($t4)
	sh $v1, 170($t4)
	sh $a0, 172($t4)
	lh $v0, 184($t4)
	lh $v1, 186($t4)
	lh $a0, 188($t4)
	sllv $v0, $v0, $a1
	sllv $v1, $v1, $a1
	sllv $a0, $a0, $a1
	sh $v0, 184($t4)
	sh $v1, 186($t4)
	sh $a0, 188($t4)
	lh $v0, 200($t4)
	lh $v1, 202($t4)
	lh $a0, 204($t4)
	sllv $v0, $v0, $a1
	sllv $v1, $v1, $a1
	sllv $a0, $a0, $a1
	sh $v0, 200($t4)
	sh $v1, 202($t4)
	j .Lclip_d434
	sh $a0, 204($t4)
.Lclip_d404:
	sb $a2, 28($t2)
	addiu $t2, $t2, 96
	sw $t3, 0($t2)
	sw $t1, 4($t2)
	j .Lclip_d4f0
	sw $a3, 8($t2)
.Lclip_d41c:
	bgez $t5, .Lclip_d42c
	slti $v0, $t5, 1153
	subu $t5, $zero, $t5
	slti $v0, $t5, 1153
.Lclip_d42c:
	bne $v0, $zero, .Lclip_d8ec
	nop
.Lclip_d434:
	sw $t3, 104($t4)
	sw $t7, 936($t4)
	sw $t1, 156($t4)
	swc2 $22, 160($t4)
	sw $s1, 164($t4)
	swl $t2, 165($t4)
	sh $t2, 174($t4)
	sh $s1, 190($t4)
	sh $s2, 206($t4)
	swc2 $12, 176($t4)
	swc2 $13, 208($t4)
	swc2 $14, 192($t4)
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
.Lclip_d494:
	lbu $a0, 0($v1)
	sw $a2, 0($a1)
	andi $v0, $a0, 0x20
	beq $v0, $zero, .Lclip_d4cc
	addiu $a1, $a1, 4
	lwc2 $0, 0($a2)
	lwc2 $1, -11($v1)
	nop
	c2 0x180001
	cfc2 $v0, $31
	swc2 $14, -7($v1)
	bltz $v0, .Lclip_d4cc
	andi $a0, $a0, 0x1f
	sb $a0, 0($v1)
.Lclip_d4cc:
	addiu $v1, $v1, 16
	bne $a1, $t0, .Lclip_d494
	addiu $a2, $a2, 16
	sw $a3, 904($t5)
	sw $a3, 908($t5)
	sll $a3, $a3, 0x8
	swl $a3, 914($t5)
	addiu $s6, $zero, 7
	sb $s6, 915($t5)
.Lclip_d4f0:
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
	lhu $t0, 98($t5)
	lhu $v0, 94($t5)
	lhu $v1, 96($t5)
	addiu $a3, $v0, -1
	addiu $v1, $v1, -1
.Lclip_d614:
	cfc2 $a2, $31
	lwc2 $0, 16($t1)
	lwc2 $1, 20($t1)
	swc2 $14, 8($t1)
	mfc2 $v0, $11
	c2 0x180001
	slt $a0, $v0, $t0
	lh $v0, 8($t1)
	lh $a1, 10($t1)
	bgez $v0, .Lclip_d644
	nop
	ori $a0, $a0, 0x2
.Lclip_d644:
	slt $v0, $a3, $v0
	sll $v0, $v0, 0x2
	bgez $a1, .Lclip_d658
	or $a0, $a0, $v0
	ori $a0, $a0, 0x8
.Lclip_d658:
	slt $v0, $v1, $a1
	sll $v0, $v0, 0x4
	bgez $a2, .Lclip_d66c
	or $a0, $a0, $v0
	ori $a0, $a0, 0x20
.Lclip_d66c:
	addiu $t1, $t1, 16
	bne $t1, $t3, .Lclip_d614
	sb $a0, -1($t1)
	lw $a1, 104($t5)
	lw $s1, 160($t5)
	lwl $t7, 165($t5)
	lw $t6, 164($t5)
	lui $s0, 0x7900
	addiu $t1, $zero, 2
	addiu $t3, $t2, 8
.Lclip_d694:
	bne $t1, $zero, .Lclip_d6a0
	addiu $v1, $t1, -1
	addiu $v1, $zero, 2
.Lclip_d6a0:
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
	bne $v0, $zero, .Lclip_d72c
	addiu $v1, $a1, 32
	lwc2 $12, 8($a2)
	lwc2 $13, 8($t0)
	lwc2 $14, 8($a3)
	swc2 $12, 8($a1)
	swc2 $13, 16($a1)
	c2 0x1400006
	lwr $t7, 6($a2)
	lwr $t6, 6($t0)
	sw $t7, 12($a1)
	lwr $v0, 6($a3)
	sw $t6, 20($a1)
	subu $v1, $v1, $s0
	sw $v0, 28($a1)
	sw $v1, 0($a1)
	mfc2 $v0, $24
	swc2 $14, 24($a1)
	beq $v0, $zero, .Lclip_d72c
	sw $s1, 4($a1)
	sw $a1, 908($t5)
	addiu $a1, $a1, 32
.Lclip_d72c:
	addiu $t3, $t3, -4
	addiu $t1, $t1, -1
	bgez $t1, .Lclip_d694
	sw $a1, 104($t5)
	lw $v1, 104($t5)
	lw $v0, 108($t5)
	lw $a0, 904($t5)
	sltu $v0, $v0, $v1
	beq $v0, $zero, .Lclip_d75c
	addiu $a2, $zero, 3
	j .Lclip_d8cc
	sw $a0, 104($t5)
.Lclip_d75c:
	addiu $v0, $zero, 3
.Lclip_d760:
	bne $a2, $v0, .Lclip_d778
	sll $v0, $a2, 0x2
	addiu $t3, $t2, 16
	addiu $t1, $t2, 32
	j .Lclip_d7ac
	addiu $a3, $t2, 48
.Lclip_d778:
	addu $v0, $t2, $v0
	lw $t3, 0($v0)
	sll $v0, $a2, 0x4
	addiu $v0, $v0, 16
	addu $t1, $t2, $v0
	beq $a2, $zero, .Lclip_d7a4
	addiu $v1, $t2, 16
	addiu $v0, $a2, -1
	sll $v0, $v0, 0x4
	j .Lclip_d7a8
	addu $v0, $v1, $v0
.Lclip_d7a4:
	addiu $v0, $t2, 48
.Lclip_d7a8:
	addu $a3, $v0, $zero
.Lclip_d7ac:
	lbu $a1, 15($t3)
	lbu $v1, 15($t1)
	lbu $a0, 15($a3)
	and $v0, $a1, $v1
	and $v0, $v0, $a0
	andi $v0, $v0, 0x1f
	bne $v0, $zero, .Lclip_d86c
	or $v0, $a1, $v1
	or $v0, $v0, $a0
	andi $v0, $v0, 0x20
	bne $v0, $zero, .Lclip_d864
	addiu $v0, $t5, 808
	lw $a0, 104($t5)
	lwc2 $12, 8($t3)
	lwc2 $13, 8($t1)
	lwc2 $14, 8($a3)
	swc2 $12, 8($a0)
	swc2 $13, 16($a0)
	c2 0x1400006
	lw $t6, 160($t5)
	addiu $v0, $a0, 32
	lui $v1, 0x7900
	subu $v0, $v0, $v1
	sw $v0, 0($a0)
	lhu $t0, 916($t5)
	lwl $a1, 165($t5)
	lwr $a1, 6($t3)
	mfc2 $v0, $24
	lw $v1, 164($t5)
	bgez $v0, .Lclip_d82c
	swc2 $14, 24($a0)
	subu $v0, $zero, $v0
.Lclip_d82c:
	sltu $v0, $t0, $v0
	sw $t6, 4($a0)
	bne $v0, $zero, .Lclip_d864
	addiu $v0, $t5, 808
	lwr $v1, 6($t1)
	sw $a1, 12($a0)
	lwr $v0, 6($a3)
	sw $v1, 20($a0)
	sw $v0, 28($a0)
	sw $a0, 908($t5)
	addiu $a0, $a0, 32
	sw $a0, 104($t5)
	j .Lclip_d870
	addiu $a2, $a2, -1
.Lclip_d864:
	bne $t2, $v0, .Lclip_d404
	nop
.Lclip_d86c:
	addiu $a2, $a2, -1
.Lclip_d870:
	bgez $a2, .Lclip_d760
	addiu $v0, $zero, 3
	addiu $v0, $t5, 232
	beq $t2, $v0, .Lclip_d890
	nop
	lbu $a2, -68($t2)
	j .Lclip_d86c
	addiu $t2, $t2, -96
.Lclip_d890:
	lw $a2, 104($t5)
	lw $v0, 108($t5)
	lw $v1, 904($t5)
	sltu $v0, $v0, $a2
	beq $v0, $zero, .Lclip_d8b0
	nop
	j .Lclip_d8cc
	sw $v1, 104($t5)
.Lclip_d8b0:
	lw $a0, 156($t5)
	beq $a2, $v1, .Lclip_d8cc
	sll $a1, $v1, 0x8
	lw $v1, 908($t5)
	lwl $v0, 2($a0)
	swl $a1, 2($a0)
	swl $v0, 2($v1)
.Lclip_d8cc:
	lw $t3, 104($t4)
	lw $v1, 108($t4)
	lw $t7, 936($t4)
	sltu $v0, $t3, $v1
	bne $v0, $zero, .Lclip_d934
	nop
	j .Lclip_d944
	sw $t3, 104($t4)
.Lclip_d8ec:
	lw $v1, 108($t4)
	lwl $v0, 2($t1)
	swc2 $22, 4($t3)
	sw $t2, 12($t3)
	sw $s1, 20($t3)
	sw $s2, 28($t3)
	sltu $a1, $v1, $t3
	swc2 $12, 8($t3)
	swc2 $13, 24($t3)
	swc2 $14, 16($t3)
	lui $v1, 0x700
	sll $a0, $t3, 0x8
	srl $v0, $v0, 0x8
	or $v0, $v0, $v1
	sw $v0, 0($t3)
	addiu $t3, $t3, 32
	bne $a1, $zero, .Lclip_d940
	swl $a0, 2($t1)
.Lclip_d934:
	addiu $t7, $t7, 24
	bne $t7, $s3, .Lclip_d134
	nop
.Lclip_d940:
	sw $t3, 104($t4)
.Lclip_d944:
	lhu $v1, 58($s5)
	lw $s1, 24($s5)
	beq $v1, $zero, .Lclip_e36c
	lui $t6, 0x1f80
	addiu $v0, $zero, 2048
	sh $v0, 916($t6)
	lw $s0, 104($t6)
	lw $a1, 0($s1)
	sll $v0, $v1, 0x1
	addu $v0, $v0, $v1
	sll $v0, $v0, 0x3
	addu $v0, $s1, $v0
	sw $a1, 944($t6)
	sw $v0, 940($t6)
.Lclip_d97c:
	lw $a0, 112($t6)
	lw $t8, 944($t6)
	lw $a1, 24($s1)
	sll $t2, $t8, 0x4
	andi $t2, $t2, 0x3ff0
	addu $t2, $t2, $a0
	sw $t2, 232($t6)
	sra $t4, $t8, 0x6
	lw $s2, 4($s1)
	sw $a1, 944($t6)
	andi $t4, $t4, 0x3ff0
	addu $t4, $t4, $a0
	sw $t4, 236($t6)
	sra $t5, $t8, 0x10
	lw $v1, 4($t2)
	andi $t5, $t5, 0x3ff0
	addu $t5, $t5, $a0
	sw $t5, 240($t6)
	sll $t7, $s2, 0x4
	andi $t7, $t7, 0x3ff0
	lw $v0, 4($t4)
	swl $v1, 173($t6)
	sb $v1, 183($t6)
	addu $t7, $t7, $a0
	sw $t7, 244($t6)
	srl $t0, $t8, 0x1e
	lw $t1, 4($t5)
	swl $v0, 189($t6)
	sb $v0, 199($t6)
	and $a0, $v1, $v0
	or $a1, $v1, $v0
	andi $t0, $t0, 0x1
	lw $t3, 4($t7)
	swl $t1, 205($t6)
	sb $t1, 215($t6)
	slt $at, $v1, $v0
	bne $at, $t0, .Lclip_da18
	addu $a2, $v1, $zero
	addu $a2, $v0, $zero
.Lclip_da18:
	lw $a3, 8($s1)
	swl $t3, 221($t6)
	sb $t3, 231($t6)
	and $v0, $t1, $t3
	or $v1, $t1, $t3
	lw $t9, 8($t2)
	mtc2 $a3, $6
	and $v0, $a0, $v0
	andi $v0, $v0, 0x1f
	bne $v0, $zero, .Lclip_e358
	or $a3, $a1, $v1
	lw $a1, 8($t4)
	mtc2 $t9, $14
	addiu $v0, $zero, 1024
	slt $at, $a2, $t1
	bne $at, $t0, .Lclip_da60
	and $v0, $s2, $v0
	addu $a2, $t1, $zero
.Lclip_da60:
	slt $at, $a2, $t3
	lw $v1, 152($t6)
	lw $v0, 932($t6)
	lw $a0, 8($t5)
	mtc2 $a1, $12
	sw $a1, 192($t6)
	bne $at, $t0, .Lclip_da84
	sra $a2, $a2, 0x10
	sra $a2, $t3, 0x10
.Lclip_da84:
	sllv $a2, $a2, $v1
	sra $a2, $a2, 0xd
	subu $t0, $zero, $t0
	bgez $a2, .Lclip_da9c
	andi $t0, $t0, 0x60
	addu $a2, $zero, $zero
.Lclip_da9c:
	addu $a2, $a2, $t0
	lw $v1, 8($t7)
	mtc2 $a0, $13
	slti $s3, $a2, 4096
	bne $s3, $zero, .Lclip_dab8
	sll $a2, $a2, 0x2
	addiu $a2, $zero, 16380
.Lclip_dab8:
	c2 0x1400006
	lw $v0, 100($t6)
	lw $s2, 0($t2)
	addu $s3, $v0, $a2
	addiu $v0, $zero, 0
	mfc2 $a1, $24
	mtc2 $v1, $15
	subu $a1, $zero, $a1
	addiu $t3, $a1, -1
	c2 0x1400006
	lw $t4, 0($t4)
	mtc2 $v0, $8
	sw $t9, 176($t6)
	sw $a0, 208($t6)
	sw $v1, 224($t6)
	mfc2 $a0, $24
	lw $t2, 0($t5)
	c2 0x780010
	or $v0, $a1, $a0
	andi $a2, $a3, 0x20
	or $v0, $v0, $a2
	addiu $t0, $a2, -32
	lw $t1, 0($t7)
	beq $v0, $zero, .Lclip_e358
	addiu $v1, $a0, -1
	mfc2 $a3, $22
	and $v0, $t3, $v1
	and $v0, $v0, $t8
	and $v0, $v0, $t0
	bltz $v0, .Lclip_e358
	nop
	sw $s2, 168($t6)
	sw $t4, 184($t6)
	sw $t2, 200($t6)
	addu $v0, $a1, $a0
	bgez $v0, .Lclip_db50
	sw $t1, 216($t6)
	subu $v0, $zero, $v0
.Lclip_db50:
	lw $t0, 12($s1)
	lw $t1, 16($s1)
	lw $a3, 20($s1)
	beq $a2, $zero, .Lclip_dd84
	slti $v0, $v0, 2049
	bgez $t8, .Lclip_dc90
	nop
	lh $v0, 184($t6)
	lh $v1, 186($t6)
	ctc2 $v0, $0
	lh $v0, 188($t6)
	ctc2 $v1, $2
	lh $v1, 216($t6)
	ctc2 $v0, $4
	lh $a0, 218($t6)
	mtc2 $v1, $9
	lh $v0, 220($t6)
	mtc2 $a0, $10
	mtc2 $v0, $11
	lwc2 $0, 168($t6)
	lwc2 $1, 172($t6)
	c2 0x170000c
	lwc2 $2, 200($t6)
	lwc2 $3, 204($t6)
	mfc2 $v0, $25
	mfc2 $v1, $26
	mfc2 $a0, $27
	sra $a2, $v0, 0x18
	andi $a2, $a2, 0xffff
	sra $a1, $v1, 0x18
	sll $a1, $a1, 0x10
	or $a2, $a2, $a1
	ctc2 $a2, $0
	sra $a2, $a0, 0x18
	andi $a2, $a2, 0xffff
	sra $a1, $v0, 0xc
	andi $a1, $a1, 0xfff
	sll $a1, $a1, 0x10
	or $a2, $a2, $a1
	ctc2 $a2, $1
	sra $a2, $v1, 0xc
	andi $a2, $a2, 0xfff
	sra $a1, $a0, 0xc
	andi $a1, $a1, 0xfff
	sll $a1, $a1, 0x10
	or $a2, $a2, $a1
	ctc2 $a2, $2
	andi $a2, $v0, 0xfff
	andi $a1, $v1, 0xfff
	sll $a1, $a1, 0x10
	or $a2, $a2, $a1
	ctc2 $a2, $3
	andi $a2, $a0, 0xfff
	ctc2 $a2, $4
	c2 0x406012
	mfc2 $a0, $27
	mfc2 $v0, $26
	mfc2 $a1, $25
	c2 0x40e012
	sra $a0, $a0, 0xc
	addu $v0, $v0, $a0
	sra $v0, $v0, 0xc
	addu $v1, $a1, $v0
	mfc2 $a0, $27
	mfc2 $v0, $26
	mfc2 $a1, $25
	sra $a0, $a0, 0xc
	addu $v0, $v0, $a0
	sra $v0, $v0, 0xc
	addu $v0, $a1, $v0
	subu $v0, $zero, $v0
	addiu $at, $zero, 4096
	ctc2 $at, $0
	ctc2 $zero, $1
	ctc2 $at, $2
	ctc2 $zero, $3
	ctc2 $at, $4
	or $v1, $v1, $v0
	bgez $v1, .Lclip_e358
	nop
.Lclip_dc90:
	lw $t2, 232($t6)
	lw $t4, 236($t6)
	lw $t5, 240($t6)
	lw $t7, 244($t6)
	lh $a1, 12($t2)
	lh $v1, 12($t4)
	lh $a0, 12($t5)
	lh $v0, 12($t7)
	or $v1, $a1, $v1
	or $v0, $a0, $v0
	or $a1, $v1, $v0
	mtc2 $a1, $30
	nop
	nop
	mfc2 $a1, $31
	nop
	addiu $a1, $a1, -17
	blez $a1, .Lclip_dd8c
	nop
	lh $v0, 168($t6)
	lh $v1, 170($t6)
	lh $a0, 172($t6)
	sllv $v0, $v0, $a1
	sllv $v1, $v1, $a1
	sllv $a0, $a0, $a1
	sh $v0, 168($t6)
	sh $v1, 170($t6)
	sh $a0, 172($t6)
	lh $v0, 184($t6)
	lh $v1, 186($t6)
	lh $a0, 188($t6)
	sllv $v0, $v0, $a1
	sllv $v1, $v1, $a1
	sllv $a0, $a0, $a1
	sh $v0, 184($t6)
	sh $v1, 186($t6)
	sh $a0, 188($t6)
	lh $v0, 200($t6)
	lh $v1, 202($t6)
	lh $a0, 204($t6)
	sllv $v0, $v0, $a1
	sllv $v1, $v1, $a1
	sllv $a0, $a0, $a1
	sh $v0, 200($t6)
	sh $v1, 202($t6)
	sh $a0, 204($t6)
	lh $v0, 216($t6)
	lh $v1, 218($t6)
	lh $a0, 220($t6)
	sllv $v0, $v0, $a1
	sllv $v1, $v1, $a1
	sllv $a0, $a0, $a1
	sh $v0, 216($t6)
	sh $v1, 218($t6)
	j .Lclip_dd8c
	sh $a0, 220($t6)
.Lclip_dd70:
	sw $t1, 0($t5)
	sw $t2, 4($t5)
	sw $t3, 8($t5)
	j .Lclip_de44
	sw $t0, 12($t5)
.Lclip_dd84:
	bne $v0, $zero, .Lclip_e304
	nop
.Lclip_dd8c:
	sw $s0, 104($t6)
	sw $s1, 936($t6)
	sw $s3, 156($t6)
	swc2 $22, 160($t6)
	sw $t1, 164($t6)
	swl $t0, 165($t6)
	srl $v0, $a3, 0x10
	sh $t0, 174($t6)
	sh $t1, 190($t6)
	sh $a3, 206($t6)
	sh $v0, 222($t6)
	lui $a2, 0x1f80
	ori $a2, $a2, 0xa8
	lui $t7, 0x1f80
	lw $a3, 104($t7)
	addu $t5, $t7, $zero
	ori $t5, $t5, 0xe8
	addu $a1, $t7, $zero
	ori $a1, $a1, 0xe8
	addu $t0, $t7, $zero
	ori $t0, $t0, 0xf8
	addu $v1, $t7, $zero
	ori $v1, $v1, 0xb7
.Lclip_dde8:
	lbu $a0, 0($v1)
	sw $a2, 0($a1)
	andi $v0, $a0, 0x20
	beq $v0, $zero, .Lclip_de20
	addiu $a1, $a1, 4
	lwc2 $0, 0($a2)
	lwc2 $1, -11($v1)
	nop
	c2 0x180001
	cfc2 $v0, $31
	swc2 $14, -7($v1)
	bltz $v0, .Lclip_de20
	andi $a0, $a0, 0x1f
	sb $a0, 0($v1)
.Lclip_de20:
	addiu $v1, $v1, 16
	bne $a1, $t0, .Lclip_dde8
	addiu $a2, $a2, 16
	sw $a3, 904($t7)
	sw $a3, 908($t7)
	sll $a3, $a3, 0x8
	swl $a3, 914($t7)
	addiu $s6, $zero, 9
	sb $s6, 915($t7)
.Lclip_de44:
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
	addiu $s0, $t4, 80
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
	lhu $t0, 98($t7)
	lhu $v0, 94($t7)
	lhu $v1, 96($t7)
	addiu $a3, $v0, -1
	addiu $v1, $v1, -1
.Lclip_dff8:
	cfc2 $a2, $31
	lwc2 $0, 16($t4)
	lwc2 $1, 20($t4)
	swc2 $14, 8($t4)
	mfc2 $v0, $11
	c2 0x180001
	slt $a0, $v0, $t0
	lh $v0, 8($t4)
	lh $a1, 10($t4)
	bgez $v0, .Lclip_e028
	nop
	ori $a0, $a0, 0x2
.Lclip_e028:
	slt $v0, $a3, $v0
	sll $v0, $v0, 0x2
	bgez $a1, .Lclip_e03c
	or $a0, $a0, $v0
	ori $a0, $a0, 0x8
.Lclip_e03c:
	slt $v0, $v1, $a1
	sll $v0, $v0, 0x4
	bgez $a2, .Lclip_e050
	or $a0, $a0, $v0
	ori $a0, $a0, 0x20
.Lclip_e050:
	addiu $t4, $t4, 16
	bne $t4, $s0, .Lclip_dff8
	sb $a0, -1($t4)
	lw $a1, 104($t7)
	lw $s0, 160($t7)
	lwl $t4, 165($t7)
	lw $t3, 164($t7)
	lui $s1, 0x7900
	lui $v0, 0xf800
	addu $s0, $s0, $v0
	addiu $t1, $zero, 3
	addiu $t2, $t5, 12
	addiu $v1, $t1, -1
.Lclip_e084:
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
	bne $v0, $zero, .Lclip_e114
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
	subu $v1, $v1, $s1
	sw $v0, 28($a1)
	sw $v1, 0($a1)
	mfc2 $v0, $24
	swc2 $14, 24($a1)
	beq $v0, $zero, .Lclip_e114
	sw $s0, 4($a1)
	sw $a1, 908($t7)
	addiu $a1, $a1, 32
.Lclip_e114:
	addiu $t2, $t2, -4
	addiu $t1, $t1, -1
	sw $a1, 104($t7)
	bgez $t1, .Lclip_e084
	addiu $v1, $t1, -1
	lw $v1, 104($t7)
	lw $v0, 108($t7)
	lw $a0, 904($t7)
	sltu $v0, $v0, $v1
	beq $v0, $zero, .Lclip_e148
	addiu $a3, $zero, 3
	j .Lclip_e2e0
	sw $a0, 104($t7)
.Lclip_e148:
	addiu $v0, $a3, -1
.Lclip_e14c:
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
	bne $v0, $zero, .Lclip_e280
	or $v0, $a2, $a1
	or $v0, $v0, $v1
	or $v0, $v0, $a0
	andi $v0, $v0, 0x20
	bne $v0, $zero, .Lclip_e258
	addiu $v0, $t7, 808
	lw $a2, 104($t7)
	lwc2 $12, 8($t2)
	lwc2 $13, 8($t1)
	lwc2 $14, 8($t3)
	swc2 $12, 16($a2)
	swc2 $13, 8($a2)
	c2 0x1400006
	lw $v1, 160($t7)
	addiu $v0, $a2, 40
	lui $a0, 0x7700
	subu $v0, $v0, $a0
	sw $v0, 0($a2)
	sw $v1, 4($a2)
	lhu $t4, 916($t7)
	mfc2 $a1, $24
	lwc2 $12, 8($t0)
	lwl $v0, 165($t7)
	lw $v1, 164($t7)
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
	bgez $v0, .Lclip_e238
	swc2 $14, 32($a2)
	subu $v0, $zero, $v0
.Lclip_e238:
	sltu $v0, $t4, $v0
	bne $v0, $zero, .Lclip_e258
	addiu $v0, $t7, 808
	sw $a2, 908($t7)
	addiu $a2, $a2, 40
	sw $a2, 104($t7)
	j .Lclip_e284
	addiu $a3, $a3, -1
.Lclip_e258:
	beq $t5, $v0, .Lclip_e280
	andi $a0, $a3, 0x1
	sb $a3, 28($t5)
	beq $a0, $zero, .Lclip_dd70
	addiu $t5, $t5, 96
	sw $t0, 0($t5)
	sw $t1, 4($t5)
	sw $t2, 8($t5)
	j .Lclip_de44
	sw $t3, 12($t5)
.Lclip_e280:
	addiu $a3, $a3, -1
.Lclip_e284:
	bgez $a3, .Lclip_e14c
	addiu $v0, $a3, -1
	addiu $v0, $t7, 232
	beq $t5, $v0, .Lclip_e2a4
	nop
	lbu $a3, -68($t5)
	j .Lclip_e280
	addiu $t5, $t5, -96
.Lclip_e2a4:
	lw $a2, 104($t7)
	lw $v0, 108($t7)
	lw $v1, 904($t7)
	sltu $v0, $v0, $a2
	beq $v0, $zero, .Lclip_e2c4
	nop
	j .Lclip_e2e0
	sw $v1, 104($t7)
.Lclip_e2c4:
	lw $a0, 156($t7)
	beq $a2, $v1, .Lclip_e2e0
	sll $a1, $v1, 0x8
	lw $v1, 908($t7)
	lwl $v0, 2($a0)
	swl $a1, 2($a0)
	swl $v0, 2($v1)
.Lclip_e2e0:
	lw $s0, 104($t6)
	lw $s1, 936($t6)
	lw $v0, 108($t6)
	nop
	sltu $v0, $s0, $v0
	bne $v0, $zero, .Lclip_e358
	nop
	j .Lclip_e36c
	sw $s0, 104($t6)
.Lclip_e304:
	lw $v0, 108($t6)
	lwl $v1, 2($s3)
	swc2 $22, 4($s0)
	sltu $a0, $v0, $s0
	sw $t0, 12($s0)
	sw $t1, 20($s0)
	sw $a3, 36($s0)
	swl $a3, 29($s0)
	lui $v0, 0x900
	swc2 $12, 32($s0)
	lw $a1, 192($t6)
	swc2 $13, 8($s0)
	srl $v1, $v1, 0x8
	sw $a1, 16($s0)
	or $v1, $v1, $v0
	swc2 $14, 24($s0)
	sll $v0, $s0, 0x8
	sw $v1, 0($s0)
	addiu $s0, $s0, 40
	bne $a0, $zero, .Lclip_e368
	swl $v0, 2($s3)
.Lclip_e358:
	lw $v0, 940($t6)
	addiu $s1, $s1, 24
	bne $s1, $v0, .Lclip_d97c
	nop
.Lclip_e368:
	sw $s0, 104($t6)
.Lclip_e36c:
	lhu $v1, 60($s5)
	lw $t6, 28($s5)
	beq $v1, $zero, .Lclip_ec78
	lui $t5, 0x1f80
	addiu $v0, $zero, 1152
	sh $v0, 916($t5)
	lw $t2, 104($t5)
	sll $v0, $v1, 0x5
	addu $s4, $t6, $v0
.Lclip_e390:
	lw $v0, 112($t5)
	lw $t7, 0($t6)
	lw $t4, 4($t6)
	sll $t0, $t7, 0x4
	andi $t0, $t0, 0x3ff0
	addu $t0, $t0, $v0
	sra $a2, $t7, 0x6
	andi $a2, $a2, 0x3ff0
	addu $a2, $a2, $v0
	sra $a1, $t7, 0x10
	andi $a1, $a1, 0x3ff0
	addu $a1, $a1, $v0
	lw $a3, 4($t0)
	lw $t1, 4($a2)
	lw $t3, 4($a1)
	sw $t0, 232($t5)
	sw $a2, 236($t5)
	sw $a1, 240($t5)
	swl $a3, 173($t5)
	sb $a3, 183($t5)
	swl $t1, 189($t5)
	sb $t1, 199($t5)
	swl $t3, 205($t5)
	sb $t3, 215($t5)
	and $v0, $a3, $t1
	and $v0, $v0, $t3
	andi $v0, $v0, 0x1f
	bne $v0, $zero, .Lclip_ec68
	nop
	lw $v1, 8($t0)
	lw $a0, 8($a2)
	lw $v0, 8($a1)
	mtc2 $v1, $12
	mtc2 $v0, $13
	mtc2 $a0, $14
	or $v1, $a3, $t1
	or $v1, $v1, $t3
	c2 0x1400006
	lw $s1, 100($t5)
	lw $v0, 932($t5)
	addiu $v0, $zero, 1024
	and $v0, $t4, $v0
	mfc2 $t4, $24
	andi $s0, $v1, 0x20
	addiu $v1, $s0, -32
	or $v0, $t4, $s0
	beq $v0, $zero, .Lclip_ec68
	nop
	and $v0, $t4, $t7
	and $v0, $v0, $v1
	bltz $v0, .Lclip_ec68
	nop
	lw $v0, 152($t5)
	srl $a0, $t7, 0x1e
	andi $a0, $a0, 0x1
	slt $at, $a3, $t1
	bne $at, $a0, .Lclip_e47c
	addu $v1, $a3, $zero
	addu $v1, $t1, $zero
.Lclip_e47c:
	slt $at, $v1, $t3
	bne $at, $a0, .Lclip_e48c
	sra $v1, $v1, 0x10
	sra $v1, $t3, 0x10
.Lclip_e48c:
	sllv $v1, $v1, $v0
	sra $v1, $v1, 0xd
	subu $a0, $zero, $a0
	bgez $v1, .Lclip_e4a4
	andi $a0, $a0, 0x60
	addu $v1, $zero, $zero
.Lclip_e4a4:
	addu $v1, $v1, $a0
	slti $t3, $v1, 4096
	bne $t3, $zero, .Lclip_e4b8
	sll $v1, $v1, 0x2
	addiu $v1, $zero, 16380
.Lclip_e4b8:
	addu $t3, $s1, $v1
	addiu $v0, $zero, 0
	lw $t1, 8($t6)
	lw $a0, 24($t6)
	lw $v1, 28($t6)
	mtc2 $v0, $8
	mtc2 $t1, $6
	mtc2 $t1, $20
	mtc2 $a0, $21
	mtc2 $v1, $22
	nop
	nop
	c2 0xf8002a
	mfc2 $t1, $22
	lw $s1, 12($t6)
	lw $s2, 16($t6)
	lw $s3, 20($t6)
	lw $v0, 0($t0)
	lw $v1, 0($a2)
	lw $a0, 0($a1)
	sw $v0, 168($t5)
	sw $v1, 184($t5)
	beq $s0, $zero, .Lclip_e6a0
	sw $a0, 200($t5)
	bgez $t7, .Lclip_e5c8
	nop
	lh $v1, 184($t5)
	lh $a3, 186($t5)
	ctc2 $v1, $0
	lh $t0, 188($t5)
	ctc2 $a3, $2
	lh $v0, 200($t5)
	ctc2 $t0, $4
	lh $v1, 202($t5)
	mtc2 $v0, $9
	lh $v0, 204($t5)
	mtc2 $v1, $10
	mtc2 $v0, $11
	lh $v0, 168($t5)
	lh $a1, 170($t5)
	c2 0x170000c
	lh $a2, 172($t5)
	mfc2 $v1, $25
	mfc2 $a3, $26
	mult $v0, $v1
	mflo $a0
	mfhi $v1
	mfc2 $t0, $27
	addiu $v0, $zero, 4096
	mult $a1, $a3
	ctc2 $v0, $0
	ctc2 $v0, $2
	ctc2 $v0, $4
	mflo $v0
	mfhi $a1
	addu $a0, $a0, $v0
	sltu $v0, $a0, $v0
	mult $a2, $t0
	addu $v1, $v1, $a1
	addu $v1, $v1, $v0
	mflo $v0
	mfhi $a1
	addu $a0, $a0, $v0
	sltu $v0, $a0, $v0
	addu $v1, $v1, $a1
	addu $v1, $v1, $v0
	bgez $v1, .Lclip_ec68
	nop
.Lclip_e5c8:
	lw $t0, 232($t5)
	lw $a2, 236($t5)
	lw $a1, 240($t5)
	lh $v0, 12($t0)
	lh $v1, 12($a2)
	lh $a0, 12($a1)
	or $a1, $v0, $v1
	or $a1, $a1, $a0
	mtc2 $a1, $30
	nop
	nop
	mfc2 $a1, $31
	nop
	addiu $a1, $a1, -17
	blez $a1, .Lclip_e6b8
	nop
	lh $v0, 168($t5)
	lh $v1, 170($t5)
	lh $a0, 172($t5)
	sllv $v0, $v0, $a1
	sllv $v1, $v1, $a1
	sllv $a0, $a0, $a1
	sh $v0, 168($t5)
	sh $v1, 170($t5)
	sh $a0, 172($t5)
	lh $v0, 184($t5)
	lh $v1, 186($t5)
	lh $a0, 188($t5)
	sllv $v0, $v0, $a1
	sllv $v1, $v1, $a1
	sllv $a0, $a0, $a1
	sh $v0, 184($t5)
	sh $v1, 186($t5)
	sh $a0, 188($t5)
	lh $v0, 200($t5)
	lh $v1, 202($t5)
	lh $a0, 204($t5)
	sllv $v0, $v0, $a1
	sllv $v1, $v1, $a1
	sllv $a0, $a0, $a1
	sh $v0, 200($t5)
	sh $v1, 202($t5)
	j .Lclip_e6b8
	sh $a0, 204($t5)
.Lclip_e678:
	lbu $v1, 31($t2)
	nop
	andi $v1, $v1, 0x3f
	or $v1, $v1, $v0
	sb $v1, 31($t2)
	addiu $t2, $t2, 96
	sw $t3, 0($t2)
	sw $t1, 4($t2)
	j .Lclip_e794
	sw $t0, 8($t2)
.Lclip_e6a0:
	bgez $t4, .Lclip_e6b0
	slti $v0, $t4, 1153
	subu $t4, $zero, $t4
	slti $v0, $t4, 1153
.Lclip_e6b0:
	bne $v0, $zero, .Lclip_ec18
	nop
.Lclip_e6b8:
	sw $t2, 104($t5)
	sw $t6, 936($t5)
	sw $t3, 156($t5)
	sw $t1, 160($t5)
	sw $s2, 164($t5)
	swl $s1, 165($t5)
	mfc2 $a0, $20
	sll $t1, $t1, 0x8
	swl $t1, 182($t5)
	mfc2 $v1, $21
	sll $a0, $a0, 0x8
	swl $a0, 198($t5)
	sll $v1, $v1, 0x8
	swl $v1, 214($t5)
	sh $s1, 174($t5)
	sh $s2, 190($t5)
	sh $s3, 206($t5)
	swc2 $12, 176($t5)
	swc2 $13, 208($t5)
	swc2 $14, 192($t5)
	lui $a2, 0x1f80
	ori $a2, $a2, 0xa8
	lui $t6, 0x1f80
	lw $a3, 104($t6)
	addu $t2, $t6, $zero
	ori $t2, $t2, 0xe8
	addu $a1, $t6, $zero
	ori $a1, $a1, 0xe8
	addu $t0, $t6, $zero
	ori $t0, $t0, 0xf4
	addu $v1, $t6, $zero
	ori $v1, $v1, 0xb7
.Lclip_e738:
	lbu $a0, 0($v1)
	sw $a2, 0($a1)
	andi $v0, $a0, 0x20
	beq $v0, $zero, .Lclip_e770
	addiu $a1, $a1, 4
	lwc2 $0, 0($a2)
	lwc2 $1, -11($v1)
	nop
	c2 0x180001
	cfc2 $v0, $31
	swc2 $14, -7($v1)
	bltz $v0, .Lclip_e770
	andi $a0, $a0, 0x1f
	sb $a0, 0($v1)
.Lclip_e770:
	addiu $v1, $v1, 16
	bne $a1, $t0, .Lclip_e738
	addiu $a2, $a2, 16
	sw $a3, 904($t6)
	sw $a3, 908($t6)
	sll $a3, $a3, 0x8
	swl $a3, 914($t6)
	addiu $s6, $zero, 9
	sb $s6, 915($t6)
.Lclip_e794:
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
	lhu $t0, 98($t6)
	lhu $v0, 94($t6)
	lhu $v1, 96($t6)
	addiu $a3, $v0, -1
	addiu $v1, $v1, -1
.Lclip_e90c:
	cfc2 $a2, $31
	lwc2 $0, 16($t1)
	lwc2 $1, 20($t1)
	swc2 $14, 8($t1)
	mfc2 $v0, $11
	c2 0x180001
	slt $a0, $v0, $t0
	lh $v0, 8($t1)
	lh $a1, 10($t1)
	bgez $v0, .Lclip_e93c
	nop
	ori $a0, $a0, 0x2
.Lclip_e93c:
	slt $v0, $a3, $v0
	sll $v0, $v0, 0x2
	bgez $a1, .Lclip_e950
	or $a0, $a0, $v0
	ori $a0, $a0, 0x8
.Lclip_e950:
	slt $v0, $v1, $a1
	sll $v0, $v0, 0x4
	bgez $a2, .Lclip_e964
	or $a0, $a0, $v0
	ori $a0, $a0, 0x20
.Lclip_e964:
	addiu $t1, $t1, 16
	bne $t1, $t3, .Lclip_e90c
	sb $a0, -1($t1)
	lw $a1, 104($t6)
	lbu $s1, 163($t6)
	lwl $t7, 165($t6)
	lw $t4, 164($t6)
	lui $s0, 0x7700
	addiu $t1, $zero, 2
	addiu $t3, $t2, 8
.Lclip_e98c:
	bne $t1, $zero, .Lclip_e998
	addiu $v1, $t1, -1
	addiu $v1, $zero, 2
.Lclip_e998:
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
	bne $v0, $zero, .Lclip_ea3c
	addiu $v1, $a1, 40
	lwc2 $12, 8($a2)
	lwc2 $13, 8($t0)
	lwc2 $14, 8($a3)
	swc2 $12, 8($a1)
	swc2 $13, 20($a1)
	c2 0x1400006
	lwr $t7, 6($a2)
	lwr $t4, 6($t0)
	sw $t7, 12($a1)
	lwr $v0, 6($a3)
	sw $t4, 24($a1)
	subu $v1, $v1, $s0
	sw $v0, 36($a1)
	sw $v1, 0($a1)
	mfc2 $v0, $24
	lw $a0, 12($a2)
	beq $v0, $zero, .Lclip_ea3c
	swc2 $14, 32($a1)
	lw $v1, 12($t0)
	sw $a0, 4($a1)
	lw $v0, 12($a3)
	sw $v1, 16($a1)
	sw $v0, 28($a1)
	sb $s1, 7($a1)
	sw $a1, 908($t6)
	addiu $a1, $a1, 40
.Lclip_ea3c:
	addiu $t3, $t3, -4
	addiu $t1, $t1, -1
	bgez $t1, .Lclip_e98c
	sw $a1, 104($t6)
	lw $v1, 104($t6)
	lw $v0, 108($t6)
	lw $a0, 904($t6)
	sltu $v0, $v0, $v1
	beq $v0, $zero, .Lclip_ea6c
	addiu $a3, $zero, 3
	j .Lclip_ebf8
	sw $a0, 104($t6)
.Lclip_ea6c:
	addiu $v0, $zero, 3
.Lclip_ea70:
	bne $a3, $v0, .Lclip_ea88
	sll $v0, $a3, 0x2
	addiu $t3, $t2, 16
	addiu $t1, $t2, 32
	j .Lclip_eabc
	addiu $t0, $t2, 48
.Lclip_ea88:
	addu $v0, $t2, $v0
	lw $t3, 0($v0)
	sll $v0, $a3, 0x4
	addiu $v0, $v0, 16
	addu $t1, $t2, $v0
	beq $a3, $zero, .Lclip_eab4
	addiu $v1, $t2, 16
	addiu $v0, $a3, -1
	sll $v0, $v0, 0x4
	j .Lclip_eab8
	addu $v0, $v1, $v0
.Lclip_eab4:
	addiu $v0, $t2, 48
.Lclip_eab8:
	addu $t0, $v0, $zero
.Lclip_eabc:
	lbu $a1, 15($t3)
	lbu $v1, 15($t1)
	lbu $a0, 15($t0)
	and $v0, $a1, $v1
	and $v0, $v0, $a0
	andi $v0, $v0, 0x1f
	bne $v0, $zero, .Lclip_eb94
	or $v0, $a1, $v1
	or $v0, $v0, $a0
	andi $v0, $v0, 0x20
	bne $v0, $zero, .Lclip_eb8c
	addiu $v0, $t6, 808
	lw $a0, 104($t6)
	lwc2 $12, 8($t3)
	lwc2 $13, 8($t1)
	lwc2 $14, 8($t0)
	swc2 $12, 8($a0)
	swc2 $13, 20($a0)
	c2 0x1400006
	addiu $a2, $a0, 40
	lui $v1, 0x7700
	lhu $t4, 916($t6)
	lwl $v0, 165($t6)
	lwr $v0, 6($t3)
	lw $a1, 164($t6)
	lwr $a1, 6($t1)
	sw $v0, 12($a0)
	mfc2 $v0, $24
	swc2 $14, 32($a0)
	bgez $v0, .Lclip_eb3c
	subu $a2, $a2, $v1
	subu $v0, $zero, $v0
.Lclip_eb3c:
	sltu $v0, $t4, $v0
	sw $a2, 0($a0)
	bne $v0, $zero, .Lclip_eb8c
	addiu $v0, $t6, 808
	lwr $v0, 6($t0)
	sw $a1, 24($a0)
	lw $v1, 12($t3)
	sw $v0, 36($a0)
	lw $v0, 12($t1)
	sw $v1, 4($a0)
	lw $v1, 12($t0)
	sw $v0, 16($a0)
	lbu $v0, 163($t6)
	sw $v1, 28($a0)
	sb $v0, 7($a0)
	sw $a0, 908($t6)
	addiu $a0, $a0, 40
	sw $a0, 104($t6)
	j .Lclip_eb98
	addiu $a3, $a3, -1
.Lclip_eb8c:
	bne $t2, $v0, .Lclip_e678
	sll $v0, $a3, 0x6
.Lclip_eb94:
	addiu $a3, $a3, -1
.Lclip_eb98:
	bgez $a3, .Lclip_ea70
	addiu $v0, $zero, 3
	addiu $v0, $t6, 232
	beq $t2, $v0, .Lclip_ebbc
	nop
	lbu $a3, -65($t2)
	addiu $t2, $t2, -96
	j .Lclip_eb94
	srl $a3, $a3, 0x6
.Lclip_ebbc:
	lw $a2, 104($t6)
	lw $v0, 108($t6)
	lw $v1, 904($t6)
	sltu $v0, $v0, $a2
	beq $v0, $zero, .Lclip_ebdc
	nop
	j .Lclip_ebf8
	sw $v1, 104($t6)
.Lclip_ebdc:
	lw $a0, 156($t6)
	beq $a2, $v1, .Lclip_ebf8
	sll $a1, $v1, 0x8
	lw $v1, 908($t6)
	lwl $v0, 2($a0)
	swl $a1, 2($a0)
	swl $v0, 2($v1)
.Lclip_ebf8:
	lw $t2, 104($t5)
	lw $v0, 108($t5)
	lw $t6, 936($t5)
	sltu $v0, $t2, $v0
	bne $v0, $zero, .Lclip_ec68
	nop
	j .Lclip_ec78
	sw $t2, 104($t5)
.Lclip_ec18:
	lw $v0, 108($t5)
	lwl $v1, 2($t3)
	swc2 $20, 4($t2)
	swc2 $21, 16($t2)
	swc2 $22, 28($t2)
	sw $s1, 12($t2)
	sw $s2, 24($t2)
	sw $s3, 36($t2)
	sltu $a1, $v0, $t2
	swc2 $12, 8($t2)
	swc2 $13, 32($t2)
	swc2 $14, 20($t2)
	lui $v0, 0x900
	sll $a0, $t2, 0x8
	srl $v1, $v1, 0x8
	or $v1, $v1, $v0
	sw $v1, 0($t2)
	addiu $t2, $t2, 40
	bne $a1, $zero, .Lclip_ec74
	swl $a0, 2($t3)
.Lclip_ec68:
	addiu $t6, $t6, 32
	bne $t6, $s4, .Lclip_e390
	nop
.Lclip_ec74:
	sw $t2, 104($t5)
.Lclip_ec78:
	lhu $a0, 62($s5)
	lw $s0, 32($s5)
	beq $a0, $zero, .Lclip_f7d0
	lui $t6, 0x1f80
	addiu $v0, $zero, 2048
	sh $v0, 916($t6)
	lw $t7, 104($t6)
	lw $v1, 0($s0)
	sll $v0, $a0, 0x3
	addu $v0, $v0, $a0
	sll $v0, $v0, 0x2
	addu $v0, $s0, $v0
	sw $v1, 944($t6)
	sw $v0, 940($t6)
.Lclip_ecb0:
	lw $a0, 112($t6)
	lw $s2, 944($t6)
	lw $v1, 36($s0)
	sll $t1, $s2, 0x4
	andi $t1, $t1, 0x3ff0
	addu $t1, $t1, $a0
	sw $t1, 232($t6)
	sra $t4, $s2, 0x6
	lw $s1, 4($s0)
	sw $v1, 944($t6)
	andi $t4, $t4, 0x3ff0
	addu $t4, $t4, $a0
	sw $t4, 236($t6)
	sra $t5, $s2, 0x10
	lw $v1, 4($t1)
	andi $t5, $t5, 0x3ff0
	addu $t5, $t5, $a0
	sw $t5, 240($t6)
	sll $t3, $s1, 0x4
	andi $t3, $t3, 0x3ff0
	lw $v0, 4($t4)
	swl $v1, 173($t6)
	sb $v1, 183($t6)
	addu $t3, $t3, $a0
	sw $t3, 244($t6)
	srl $a3, $s2, 0x1e
	lw $t0, 4($t5)
	swl $v0, 189($t6)
	sb $v0, 199($t6)
	and $a0, $v1, $v0
	or $a1, $v1, $v0
	andi $a3, $a3, 0x1
	lw $t2, 4($t3)
	swl $t0, 205($t6)
	sb $t0, 215($t6)
	slt $at, $v1, $v0
	bne $at, $a3, .Lclip_ed4c
	addu $a2, $v1, $zero
	addu $a2, $v0, $zero
.Lclip_ed4c:
	lw $t8, 8($s0)
	swl $t2, 221($t6)
	sb $t2, 231($t6)
	and $v0, $t0, $t2
	or $v1, $t0, $t2
	lw $s3, 8($t1)
	mtc2 $t8, $6
	and $v0, $a0, $v0
	andi $v0, $v0, 0x1f
	bne $v0, $zero, .Lclip_f7bc
	or $t8, $a1, $v1
	lw $a1, 8($t4)
	mtc2 $s3, $14
	addiu $v0, $zero, 1024
	slt $at, $a2, $t0
	bne $at, $a3, .Lclip_ed94
	and $v0, $s1, $v0
	addu $a2, $t0, $zero
.Lclip_ed94:
	slt $at, $a2, $t2
	lw $v1, 152($t6)
	lw $v0, 932($t6)
	lw $a0, 8($t5)
	mtc2 $a1, $12
	sw $a1, 192($t6)
	bne $at, $a3, .Lclip_edb8
	sra $a2, $a2, 0x10
	sra $a2, $t2, 0x10
.Lclip_edb8:
	sllv $a2, $a2, $v1
	sra $a2, $a2, 0xd
	subu $a3, $zero, $a3
	bgez $a2, .Lclip_edd0
	andi $a3, $a3, 0x60
	addu $a2, $zero, $zero
.Lclip_edd0:
	addu $a2, $a2, $a3
	lw $v1, 8($t3)
	mtc2 $a0, $13
	slti $s4, $a2, 4096
	bne $s4, $zero, .Lclip_edec
	sll $a2, $a2, 0x2
	addiu $a2, $zero, 16380
.Lclip_edec:
	c2 0x1400006
	lw $v0, 100($t6)
	lw $t9, 0($t1)
	addu $s4, $v0, $a2
	addiu $v0, $zero, 0
	mfc2 $a2, $24
	mtc2 $v1, $15
	subu $a2, $zero, $a2
	addiu $s1, $a2, -1
	c2 0x1400006
	lw $a1, 24($s0)
	mtc2 $v0, $8
	sw $s3, 176($t6)
	sw $a0, 208($t6)
	sw $v1, 224($t6)
	mfc2 $t0, $24
	lw $a0, 28($s0)
	c2 0x780010
	or $v0, $a2, $t0
	andi $t1, $t8, 0x20
	or $v0, $v0, $t1
	addiu $t2, $t1, -32
	lw $v1, 32($s0)
	beq $v0, $zero, .Lclip_f7bc
	addiu $a3, $t0, -1
	mfc2 $t8, $22
	mtc2 $a1, $20
	mtc2 $a0, $21
	lw $a0, 0($t4)
	mtc2 $v1, $22
	and $v0, $s1, $a3
	and $v0, $v0, $s2
	c2 0xf8002a
	and $v0, $v0, $t2
	lw $v1, 0($t5)
	bltz $v0, .Lclip_f7bc
	nop
	lw $v0, 0($t3)
	sw $t9, 168($t6)
	sw $a0, 184($t6)
	sw $v1, 200($t6)
	addu $v1, $a2, $t0
	bgez $v1, .Lclip_eea0
	sw $v0, 216($t6)
	subu $v1, $zero, $v1
.Lclip_eea0:
	lw $t0, 12($s0)
	lw $t2, 16($s0)
	lw $a3, 20($s0)
	beq $t1, $zero, .Lclip_f0d4
	slti $v0, $v1, 2049
	bgez $s2, .Lclip_efe0
	nop
	lh $v0, 184($t6)
	lh $v1, 186($t6)
	ctc2 $v0, $0
	lh $v0, 188($t6)
	ctc2 $v1, $2
	lh $v1, 216($t6)
	ctc2 $v0, $4
	lh $a0, 218($t6)
	mtc2 $v1, $9
	lh $v0, 220($t6)
	mtc2 $a0, $10
	mtc2 $v0, $11
	lwc2 $0, 168($t6)
	lwc2 $1, 172($t6)
	c2 0x170000c
	lwc2 $2, 200($t6)
	lwc2 $3, 204($t6)
	mfc2 $v0, $25
	mfc2 $v1, $26
	mfc2 $a0, $27
	sra $a2, $v0, 0x18
	andi $a2, $a2, 0xffff
	sra $a1, $v1, 0x18
	sll $a1, $a1, 0x10
	or $a2, $a2, $a1
	ctc2 $a2, $0
	sra $a2, $a0, 0x18
	andi $a2, $a2, 0xffff
	sra $a1, $v0, 0xc
	andi $a1, $a1, 0xfff
	sll $a1, $a1, 0x10
	or $a2, $a2, $a1
	ctc2 $a2, $1
	sra $a2, $v1, 0xc
	andi $a2, $a2, 0xfff
	sra $a1, $a0, 0xc
	andi $a1, $a1, 0xfff
	sll $a1, $a1, 0x10
	or $a2, $a2, $a1
	ctc2 $a2, $2
	andi $a2, $v0, 0xfff
	andi $a1, $v1, 0xfff
	sll $a1, $a1, 0x10
	or $a2, $a2, $a1
	ctc2 $a2, $3
	andi $a2, $a0, 0xfff
	ctc2 $a2, $4
	c2 0x406012
	mfc2 $a0, $27
	mfc2 $v0, $26
	mfc2 $a1, $25
	c2 0x40e012
	sra $a0, $a0, 0xc
	addu $v0, $v0, $a0
	sra $v0, $v0, 0xc
	addu $v1, $a1, $v0
	mfc2 $a0, $27
	mfc2 $v0, $26
	mfc2 $a1, $25
	sra $a0, $a0, 0xc
	addu $v0, $v0, $a0
	sra $v0, $v0, 0xc
	addu $v0, $a1, $v0
	subu $v0, $zero, $v0
	addiu $at, $zero, 4096
	ctc2 $at, $0
	ctc2 $zero, $1
	ctc2 $at, $2
	ctc2 $zero, $3
	ctc2 $at, $4
	or $v1, $v1, $v0
	bgez $v1, .Lclip_f7bc
	nop
.Lclip_efe0:
	lw $t1, 232($t6)
	lw $t4, 236($t6)
	lw $t5, 240($t6)
	lw $t3, 244($t6)
	lh $a1, 12($t1)
	lh $v1, 12($t4)
	lh $a0, 12($t5)
	lh $v0, 12($t3)
	or $v1, $a1, $v1
	or $v0, $a0, $v0
	or $a1, $v1, $v0
	mtc2 $a1, $30
	nop
	nop
	mfc2 $a1, $31
	nop
	addiu $a1, $a1, -17
	blez $a1, .Lclip_f0dc
	nop
	lh $v0, 168($t6)
	lh $v1, 170($t6)
	lh $a0, 172($t6)
	sllv $v0, $v0, $a1
	sllv $v1, $v1, $a1
	sllv $a0, $a0, $a1
	sh $v0, 168($t6)
	sh $v1, 170($t6)
	sh $a0, 172($t6)
	lh $v0, 184($t6)
	lh $v1, 186($t6)
	lh $a0, 188($t6)
	sllv $v0, $v0, $a1
	sllv $v1, $v1, $a1
	sllv $a0, $a0, $a1
	sh $v0, 184($t6)
	sh $v1, 186($t6)
	sh $a0, 188($t6)
	lh $v0, 200($t6)
	lh $v1, 202($t6)
	lh $a0, 204($t6)
	sllv $v0, $v0, $a1
	sllv $v1, $v1, $a1
	sllv $a0, $a0, $a1
	sh $v0, 200($t6)
	sh $v1, 202($t6)
	sh $a0, 204($t6)
	lh $v0, 216($t6)
	lh $v1, 218($t6)
	lh $a0, 220($t6)
	sllv $v0, $v0, $a1
	sllv $v1, $v1, $a1
	sllv $a0, $a0, $a1
	sh $v0, 216($t6)
	sh $v1, 218($t6)
	j .Lclip_f0dc
	sh $a0, 220($t6)
.Lclip_f0c0:
	sw $t1, 0($t5)
	sw $t2, 4($t5)
	sw $t3, 8($t5)
	j .Lclip_f1c0
	sw $t0, 12($t5)
.Lclip_f0d4:
	bne $v0, $zero, .Lclip_f75c
	nop
.Lclip_f0dc:
	sw $t7, 104($t6)
	sw $s0, 936($t6)
	sw $s4, 156($t6)
	sw $t8, 160($t6)
	mfc2 $a1, $20
	sll $t8, $t8, 0x8
	swl $t8, 182($t6)
	mfc2 $a0, $21
	sll $a1, $a1, 0x8
	swl $a1, 198($t6)
	mfc2 $v1, $22
	sll $a0, $a0, 0x8
	swl $a0, 214($t6)
	sll $v1, $v1, 0x8
	swl $v1, 230($t6)
	sw $t2, 164($t6)
	swl $t0, 165($t6)
	srl $v0, $a3, 0x10
	sh $t0, 174($t6)
	sh $t2, 190($t6)
	sh $a3, 206($t6)
	sh $v0, 222($t6)
	lui $a2, 0x1f80
	ori $a2, $a2, 0xa8
	lui $t7, 0x1f80
	lw $a3, 104($t7)
	addu $t5, $t7, $zero
	ori $t5, $t5, 0xe8
	addu $a1, $t7, $zero
	ori $a1, $a1, 0xe8
	addu $t0, $t7, $zero
	ori $t0, $t0, 0xf8
	addu $v1, $t7, $zero
	ori $v1, $v1, 0xb7
.Lclip_f164:
	lbu $a0, 0($v1)
	sw $a2, 0($a1)
	andi $v0, $a0, 0x20
	beq $v0, $zero, .Lclip_f19c
	addiu $a1, $a1, 4
	lwc2 $0, 0($a2)
	lwc2 $1, -11($v1)
	nop
	c2 0x180001
	cfc2 $v0, $31
	swc2 $14, -7($v1)
	bltz $v0, .Lclip_f19c
	andi $a0, $a0, 0x1f
	sb $a0, 0($v1)
.Lclip_f19c:
	addiu $v1, $v1, 16
	bne $a1, $t0, .Lclip_f164
	addiu $a2, $a2, 16
	sw $a3, 904($t7)
	sw $a3, 908($t7)
	sll $a3, $a3, 0x8
	swl $a3, 914($t7)
	addiu $s6, $zero, 12
	sb $s6, 915($t7)
.Lclip_f1c0:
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
	addiu $s0, $t4, 80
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
	lhu $t0, 98($t7)
	lhu $v0, 94($t7)
	lhu $v1, 96($t7)
	addiu $a3, $v0, -1
	addiu $v1, $v1, -1
.Lclip_f408:
	cfc2 $a2, $31
	lwc2 $0, 16($t4)
	lwc2 $1, 20($t4)
	swc2 $14, 8($t4)
	mfc2 $v0, $11
	c2 0x180001
	slt $a0, $v0, $t0
	lh $v0, 8($t4)
	lh $a1, 10($t4)
	bgez $v0, .Lclip_f438
	nop
	ori $a0, $a0, 0x2
.Lclip_f438:
	slt $v0, $a3, $v0
	sll $v0, $v0, 0x2
	bgez $a1, .Lclip_f44c
	or $a0, $a0, $v0
	ori $a0, $a0, 0x8
.Lclip_f44c:
	slt $v0, $v1, $a1
	sll $v0, $v0, 0x4
	bgez $a2, .Lclip_f460
	or $a0, $a0, $v0
	ori $a0, $a0, 0x20
.Lclip_f460:
	addiu $t4, $t4, 16
	bne $t4, $s0, .Lclip_f408
	sb $a0, -1($t4)
	lw $a1, 104($t7)
	lbu $s0, 163($t7)
	lwl $t4, 165($t7)
	lw $t3, 164($t7)
	lui $s1, 0x7700
	addiu $s0, $s0, -8
	addiu $t1, $zero, 3
	addiu $t2, $t5, 12
	addiu $v1, $t1, -1
.Lclip_f490:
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
	bne $v0, $zero, .Lclip_f538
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
	subu $v1, $v1, $s1
	sw $v0, 36($a1)
	sw $v1, 0($a1)
	mfc2 $v0, $24
	lw $a0, 12($a2)
	beq $v0, $zero, .Lclip_f538
	swc2 $14, 32($a1)
	lw $v1, 12($t0)
	sw $a0, 4($a1)
	lw $v0, 12($a3)
	sw $v1, 16($a1)
	sw $v0, 28($a1)
	sb $s0, 7($a1)
	sw $a1, 908($t7)
	addiu $a1, $a1, 40
.Lclip_f538:
	addiu $t2, $t2, -4
	addiu $t1, $t1, -1
	sw $a1, 104($t7)
	bgez $t1, .Lclip_f490
	addiu $v1, $t1, -1
	lw $v1, 104($t7)
	lw $v0, 108($t7)
	lw $a0, 904($t7)
	sltu $v0, $v0, $v1
	beq $v0, $zero, .Lclip_f56c
	addiu $a3, $zero, 3
	j .Lclip_f738
	sw $a0, 104($t7)
.Lclip_f56c:
	addiu $v0, $a3, -1
.Lclip_f570:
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
	bne $v0, $zero, .Lclip_f6d4
	or $v0, $a2, $a1
	or $v0, $v0, $v1
	or $v0, $v0, $a0
	andi $v0, $v0, 0x20
	bne $v0, $zero, .Lclip_f69c
	addiu $v0, $t7, 808
	lw $a2, 104($t7)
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
	lwl $v0, 165($t7)
	lw $v1, 164($t7)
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
	lhu $v1, 916($t7)
	subu $v0, $a1, $v0
	bgez $v0, .Lclip_f660
	swc2 $12, 32($a2)
	subu $v0, $zero, $v0
.Lclip_f660:
	sltu $v0, $v1, $v0
	swc2 $14, 44($a2)
	bne $v0, $zero, .Lclip_f69c
	addiu $v0, $t7, 808
	lbu $v1, 163($t7)
	addiu $v0, $a2, 52
	lui $a0, 0x7400
	subu $v0, $v0, $a0
	sw $v0, 0($a2)
	sb $v1, 7($a2)
	sw $a2, 908($t7)
	addiu $a2, $a2, 52
	sw $a2, 104($t7)
	j .Lclip_f6d8
	addiu $a3, $a3, -1
.Lclip_f69c:
	beq $t5, $v0, .Lclip_f6d4
	sll $v0, $a3, 0x6
	lbu $a0, 31($t5)
	nop
	andi $v1, $a0, 0x3f
	or $a0, $v1, $v0
	sb $a0, 31($t5)
	beq $a0, $zero, .Lclip_f0c0
	addiu $t5, $t5, 96
	sw $t0, 0($t5)
	sw $t1, 4($t5)
	sw $t2, 8($t5)
	j .Lclip_f1c0
	sw $t3, 12($t5)
.Lclip_f6d4:
	addiu $a3, $a3, -1
.Lclip_f6d8:
	bgez $a3, .Lclip_f570
	addiu $v0, $a3, -1
	addiu $v0, $t7, 232
	beq $t5, $v0, .Lclip_f6fc
	nop
	lbu $a3, -65($t5)
	addiu $t5, $t5, -96
	j .Lclip_f6d4
	srl $a3, $a3, 0x6
.Lclip_f6fc:
	lw $a2, 104($t7)
	lw $v0, 108($t7)
	lw $v1, 904($t7)
	sltu $v0, $v0, $a2
	beq $v0, $zero, .Lclip_f71c
	nop
	j .Lclip_f738
	sw $v1, 104($t7)
.Lclip_f71c:
	lw $a0, 156($t7)
	beq $a2, $v1, .Lclip_f738
	sll $a1, $v1, 0x8
	lw $v1, 908($t7)
	lwl $v0, 2($a0)
	swl $a1, 2($a0)
	swl $v0, 2($v1)
.Lclip_f738:
	lw $t7, 104($t6)
	lw $s0, 936($t6)
	lw $v0, 108($t6)
	nop
	sltu $v0, $t7, $v0
	bne $v0, $zero, .Lclip_f7bc
	nop
	j .Lclip_f7d0
	sw $t7, 104($t6)
.Lclip_f75c:
	lw $v0, 108($t6)
	lwl $v1, 2($s4)
	sw $t8, 4($t7)
	sltu $a0, $v0, $t7
	sw $t0, 12($t7)
	sw $t2, 24($t7)
	sw $a3, 48($t7)
	swl $a3, 37($t7)
	swc2 $20, 16($t7)
	swc2 $21, 40($t7)
	swc2 $22, 28($t7)
	lui $v0, 0xc00
	swc2 $12, 44($t7)
	lw $a1, 192($t6)
	swc2 $13, 8($t7)
	srl $v1, $v1, 0x8
	sw $a1, 20($t7)
	or $v1, $v1, $v0
	swc2 $14, 32($t7)
	sll $v0, $t7, 0x8
	sw $v1, 0($t7)
	addiu $t7, $t7, 52
	bne $a0, $zero, .Lclip_f7cc
	swl $v0, 2($s4)
.Lclip_f7bc:
	lw $v0, 940($t6)
	addiu $s0, $s0, 36
	bne $s0, $v0, .Lclip_ecb0
	nop
.Lclip_f7cc:
	sw $t7, 104($t6)
.Lclip_f7d0:
	lw $ra, 16444($sp)
	lw $s6, 16440($sp)
	lw $s5, 16436($sp)
	lw $s4, 16432($sp)
	lw $s3, 16428($sp)
	lw $s2, 16424($sp)
	lw $s1, 16420($sp)
	lw $s0, 16416($sp)
	jr $ra
	addiu $sp, $sp, 16448
.set at
.set reorder
