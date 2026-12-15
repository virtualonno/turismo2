.text
.align 2
.globl render_vehicle_model_with_clip_parameters
render_vehicle_model_with_clip_parameters:
.set noreorder
.set noat
	addiu $29, $29, -1088
	sw $20, 1072($29)
	addu $20, $4, $0
	sw $31, 1084($29)
	sw $22, 1080($29)
	sw $21, 1076($29)
	sw $19, 1068($29)
	sw $18, 1064($29)
	sw $17, 1060($29)
	sw $16, 1056($29)
	lhu $2, 0($20)
	nop
	beq $2, $0, .Lres7a0c_7fdc
	lui $16, 0x1f80
	addiu $7, $29, 16
	addiu $11, $20, 28
	lhu $18, 98($16)
	addiu $2, $29, 32
	sw $2, 112($16)
	lhu $2, 0($20)
	sra $18, $18, 0x1
	sll $2, $2, 0x2
	addu $2, $11, $2
	addiu $19, $2, 4
	lw $2, 28($20)
	nop
	andi $3, $2, 0xffff
	srl $2, $2, 0x10
	mtc2 $3, $0
	mtc2 $2, $1
	lw $10, 4($11)
	c2 0x180001
.Lres7a0c_7a8c:
	bgez $8, .Lres7a0c_7a98
	sh $8, 0($7)
	subu $8, $0, $8
.Lres7a0c_7a98:
	bgez $12, .Lres7a0c_7aa4
	addu $2, $8, $0
	ori $5, $5, 0x2
.Lres7a0c_7aa4:
	bgez $9, .Lres7a0c_7ab0
	sh $9, 2($7)
	subu $9, $0, $9
.Lres7a0c_7ab0:
	bgez $14, .Lres7a0c_7abc
	or $2, $2, $9
	ori $5, $5, 0x4
.Lres7a0c_7abc:
	bgez $6, .Lres7a0c_7ac8
	sh $6, 6($7)
	subu $6, $0, $6
.Lres7a0c_7ac8:
	bgez $4, .Lres7a0c_7ad4
	or $2, $2, $6
	ori $5, $5, 0x8
.Lres7a0c_7ad4:
	bgez $13, .Lres7a0c_7ae0
	sw $2, 12($7)
	ori $5, $5, 0x10
.Lres7a0c_7ae0:
	bgez $17, .Lres7a0c_7aec
	sw $15, 8($7)
	ori $5, $5, 0x20
.Lres7a0c_7aec:
	mfc2 $8, $9
	mfc2 $9, $10
	mfc2 $6, $11
	cfc2 $17, $31
	mfc2 $15, $14
	c2 0x4be012
	andi $2, $8, 0xffff
	andi $4, $10, 0xffff
	srl $10, $10, 0x10
	sll $3, $9, 0x10
	or $2, $2, $3
	mtc2 $2, $2
	mtc2 $6, $3
	mfc2 $12, $9
	mfc2 $14, $10
	c2 0x4ce012
	sh $5, 4($7)
	mtc2 $4, $0
	mtc2 $10, $1
	addiu $11, $11, 4
	addiu $7, $7, 16
	lw $10, 4($11)
	mfc2 $4, $9
	mfc2 $13, $10
	c2 0x180001
	bne $11, $19, .Lres7a0c_7a8c
	slt $5, $6, $18
	ctc2 $0, $5
	ctc2 $0, $6
	ctc2 $0, $7
	addiu $1, $0, 4096
	ctc2 $1, $0
	ctc2 $0, $1
	ctc2 $1, $2
	ctc2 $0, $3
	ctc2 $1, $4
	lhu $2, 0($20)
	lhu $3, 2($20)
	sll $2, $2, 0x2
	addiu $2, $2, 28
	addu $15, $20, $2
	sll $3, $3, 0x2
	lw $2, 100($16)
	addu $24, $15, $3
	beq $15, $24, .Lres7a0c_7d88
	addiu $22, $2, 16
	lw $5, 104($16)
.Lres7a0c_7ba8:
	lw $2, 112($16)
	lw $4, 0($15)
	nop
	sll $8, $4, 0x4
	andi $8, $8, 0x3f0
	addu $8, $8, $2
	sra $7, $4, 0x2
	andi $7, $7, 0x3f0
	addu $7, $7, $2
	sra $6, $4, 0x8
	andi $6, $6, 0x3f0
	addu $6, $6, $2
	lw $10, 4($8)
	lw $11, 4($7)
	lw $12, 4($6)
	and $2, $10, $11
	and $2, $2, $12
	andi $2, $2, 0x1f
	bne $2, $0, .Lres7a0c_7d78
	nop
	lw $14, 8($8)
	lw $18, 8($7)
	lw $19, 8($6)
	or $9, $10, $11
	or $9, $9, $12
	lw $13, 152($16)
	slt $2, $10, $11
	beq $2, $0, .Lres7a0c_7c20
	addu $3, $10, $0
	addu $3, $11, $0
.Lres7a0c_7c20:
	slt $2, $3, $12
	beq $2, $0, .Lres7a0c_7c30
	nop
	addu $3, $12, $0
.Lres7a0c_7c30:
	bgez $3, .Lres7a0c_7c40
	sra $3, $3, 0x10
	addu $3, $0, $0
	sra $3, $3, 0x10
.Lres7a0c_7c40:
	sllv $3, $3, $13
	sra $17, $3, 0xd
	slti $1, $17, 4096
	bne $1, $0, .Lres7a0c_7c58
	sll $17, $17, 0x2
	addiu $17, $0, 16380
.Lres7a0c_7c58:
	addu $17, $17, $22
	sra $4, $4, 0x1f
	srl $4, $4, 0x8
	addiu $13, $0, -1
	lui $3, 0x3200
	andi $2, $9, 0x3f
	beq $2, $0, .Lres7a0c_7d18
	nop
	sw $5, 104($16)
	sw $15, 920($16)
	sw $24, 924($16)
	sw $17, 156($16)
	sw $3, 160($16)
	sw $4, 180($16)
	sw $4, 196($16)
	sw $13, 212($16)
	sw $14, 176($16)
	sw $18, 192($16)
	sw $19, 208($16)
	swl $10, 173($16)
	sb $10, 183($16)
	swl $11, 189($16)
	sb $11, 199($16)
	swl $12, 205($16)
	sb $12, 215($16)
	lw $2, 0($8)
	lw $3, 0($7)
	lw $4, 0($6)
	sw $2, 168($16)
	sw $3, 184($16)
	sw $4, 200($16)
	sw $8, 232($16)
	sw $7, 236($16)
	sw $6, 240($16)
	lh $2, 12($8)
	lh $3, 12($7)
	sh $2, 174($16)
	lh $2, 12($6)
	sh $3, 190($16)
	sh $2, 206($16)
	addu $4, $16, $0
	jal ClipAndSubmitGouraudPolygon
	addiu $5, $0, 3
	lw $5, 104($16)
	lw $15, 920($16)
	lw $24, 924($16)
	j .Lres7a0c_7d50
	nop
.Lres7a0c_7d18:
	lui $2, 0x600
	or $3, $3, $4
	sw $2, 0($5)
	sll $2, $5, 0x8
	sw $3, 4($5)
	sw $4, 12($5)
	sw $13, 20($5)
	sw $14, 8($5)
	sw $18, 16($5)
	sw $19, 24($5)
	lwl $3, 2($17)
	swl $2, 2($17)
	swl $3, 2($5)
	addiu $5, $5, 28
.Lres7a0c_7d50:
	lui $2, 0x100
	lui $3, 0xe100
	ori $3, $3, 0x240
	sw $2, 0($5)
	sll $2, $5, 0x8
	sw $3, 4($5)
	lwl $3, 2($17)
	swl $2, 2($17)
	swl $3, 2($5)
	addiu $5, $5, 8
.Lres7a0c_7d78:
	addiu $15, $15, 4
	bne $15, $24, .Lres7a0c_7ba8
	nop
	sw $5, 104($16)
.Lres7a0c_7d88:
	lhu $2, 4($20)
	nop
	sll $2, $2, 0x2
	addu $24, $15, $2
	beq $15, $24, .Lres7a0c_7fdc
	nop
	lw $6, 104($16)
.Lres7a0c_7da4:
	lw $2, 112($16)
	lw $4, 0($15)
	nop
	sll $10, $4, 0x4
	andi $10, $10, 0x3f0
	addu $10, $10, $2
	sra $9, $4, 0x2
	andi $9, $9, 0x3f0
	addu $9, $9, $2
	sra $8, $4, 0x8
	andi $8, $8, 0x3f0
	addu $8, $8, $2
	sra $7, $4, 0xe
	andi $7, $7, 0x3f0
	addu $7, $7, $2
	lw $11, 4($10)
	lw $12, 4($9)
	lw $13, 4($8)
	lw $14, 4($7)
	and $3, $11, $12
	and $2, $13, $14
	and $2, $3, $2
	andi $2, $2, 0x1f
	bne $2, $0, .Lres7a0c_7fcc
	nop
	lw $18, 8($10)
	lw $19, 8($9)
	lw $21, 8($8)
	lw $20, 8($7)
	or $2, $11, $12
	or $3, $13, $14
	or $25, $2, $3
	lw $5, 152($16)
	slt $2, $11, $12
	beq $2, $0, .Lres7a0c_7e38
	addu $3, $11, $0
	addu $3, $12, $0
.Lres7a0c_7e38:
	slt $2, $3, $13
	beq $2, $0, .Lres7a0c_7e4c
	slt $2, $3, $14
	addu $3, $13, $0
	slt $2, $3, $14
.Lres7a0c_7e4c:
	beq $2, $0, .Lres7a0c_7e58
	nop
	addu $3, $14, $0
.Lres7a0c_7e58:
	bgez $3, .Lres7a0c_7e68
	sra $3, $3, 0x10
	addu $3, $0, $0
	sra $3, $3, 0x10
.Lres7a0c_7e68:
	sllv $3, $3, $5
	sra $17, $3, 0xd
	slti $1, $17, 4096
	bne $1, $0, .Lres7a0c_7e80
	sll $17, $17, 0x2
	addiu $17, $0, 16380
.Lres7a0c_7e80:
	addu $17, $17, $22
	sra $4, $4, 0x1f
	srl $4, $4, 0x8
	addiu $5, $0, -1
	lui $3, 0x3a00
	andi $2, $25, 0x3f
	beq $2, $0, .Lres7a0c_7f64
	nop
	sw $6, 104($16)
	sw $15, 920($16)
	sw $24, 924($16)
	sw $17, 156($16)
	sw $18, 176($16)
	sw $19, 192($16)
	sw $21, 208($16)
	sw $20, 224($16)
	sw $3, 160($16)
	sw $4, 180($16)
	sw $4, 196($16)
	sw $5, 212($16)
	sw $5, 228($16)
	swl $11, 173($16)
	sb $11, 183($16)
	swl $12, 189($16)
	sb $12, 199($16)
	swl $13, 205($16)
	sb $13, 215($16)
	swl $14, 221($16)
	sb $14, 231($16)
	lw $2, 0($10)
	lw $3, 0($9)
	lw $4, 0($8)
	lw $5, 0($7)
	sw $2, 168($16)
	sw $3, 184($16)
	sw $4, 200($16)
	sw $5, 216($16)
	sw $10, 232($16)
	sw $9, 236($16)
	sw $8, 240($16)
	sw $7, 244($16)
	lh $2, 12($10)
	lh $3, 12($9)
	sh $2, 174($16)
	lh $4, 12($8)
	sh $3, 190($16)
	lh $2, 12($7)
	sh $4, 206($16)
	sh $2, 222($16)
	addu $4, $16, $0
	jal ClipAndSubmitGouraudPolygon
	addiu $5, $0, 4
	lw $6, 104($16)
	lw $15, 920($16)
	lw $24, 924($16)
	j .Lres7a0c_7fa4
	nop
.Lres7a0c_7f64:
	lui $2, 0x800
	or $3, $3, $4
	sw $2, 0($6)
	sll $2, $6, 0x8
	sw $3, 4($6)
	sw $18, 8($6)
	sw $4, 12($6)
	sw $19, 16($6)
	sw $5, 20($6)
	sw $20, 24($6)
	sw $5, 28($6)
	sw $21, 32($6)
	lwl $3, 2($17)
	swl $2, 2($17)
	swl $3, 2($6)
	addiu $6, $6, 36
.Lres7a0c_7fa4:
	lui $2, 0x100
	lui $3, 0xe100
	ori $3, $3, 0x240
	sw $2, 0($6)
	sll $2, $6, 0x8
	sw $3, 4($6)
	lwl $3, 2($17)
	swl $2, 2($17)
	swl $3, 2($6)
	addiu $6, $6, 8
.Lres7a0c_7fcc:
	addiu $15, $15, 4
	bne $15, $24, .Lres7a0c_7da4
	nop
	sw $6, 104($16)
.Lres7a0c_7fdc:
	lw $31, 1084($29)
	lw $22, 1080($29)
	lw $21, 1076($29)
	lw $20, 1072($29)
	lw $19, 1068($29)
	lw $18, 1064($29)
	lw $17, 1060($29)
	lw $16, 1056($29)
	jr $31
	addiu $29, $29, 1088
.set at
.set reorder
