.text
.align 2

.globl TransformLongVector3x3Add
TransformLongVector3x3Add:
.set noreorder
.set noat
	addu $2, $4, $0
	lw $3, 0($5)
	lw $4, 4($5)
	ctc2 $3, $0
	lw $3, 8($5)
	ctc2 $4, $1
	lw $4, 12($5)
	ctc2 $3, $2
	lw $3, 16($5)
	ctc2 $4, $3
	ctc2 $3, $4
	lw $12, 0($6)
	lw $11, 4($6)
	andi $8, $12, 0xfff
	lw $10, 8($6)
	andi $3, $11, 0xfff
	sll $3, $3, 0x10
	or $8, $8, $3
	andi $3, $10, 0xfff
	mtc2 $8, $0
	mtc2 $3, $1
	sra $8, $12, 0x18
	.word 0x4a486012
	andi $8, $8, 0xffff
	sra $3, $11, 0x18
	sll $3, $3, 0x10
	or $8, $8, $3
	sra $3, $10, 0x18
	mtc2 $8, $4
	mtc2 $3, $5
	mfc2 $4, $9
	mfc2 $5, $10
	mfc2 $6, $11
	.word 0x4a416012
	sra $8, $12, 0xc
	andi $8, $8, 0xfff
	sra $3, $11, 0xc
	andi $3, $3, 0xfff
	sll $3, $3, 0x10
	or $8, $8, $3
	sra $3, $10, 0xc
	andi $3, $3, 0xfff
	mtc2 $8, $2
	mtc2 $3, $3
	mfc2 $3, $9
	mfc2 $8, $10
	mfc2 $9, $11
	lw $12, 0($7)
	.word 0x4a40e012
	sll $3, $3, 0xc
	addu $4, $4, $3
	sll $3, $8, 0xc
	addu $5, $5, $3
	lw $11, 4($7)
	sll $3, $9, 0xc
	addu $6, $6, $3
	mfc2 $3, $25
	mfc2 $8, $26
	mfc2 $9, $27
	lw $10, 8($7)
	addu $4, $4, $3
	addu $4, $4, $12
	addu $5, $5, $8
	addu $5, $5, $11
	addu $6, $6, $9
	addu $6, $6, $10
	sw $4, 0($2)
	sw $5, 4($2)
	jr $31
	sw $6, 8($2)
.set at
.set reorder

.globl TransposeMatrix3x3
TransposeMatrix3x3:
.set noreorder
.set noat
	beq $5, $4, .L_matrix_gte_done
	nop
	lh $2, 0($5)
	lh $3, 6($5)
	lh $6, 12($5)
	sh $2, 0($4)
	sh $3, 2($4)
	sh $6, 4($4)
	lh $2, 2($5)
	lh $3, 8($5)
	lh $6, 14($5)
	sh $2, 6($4)
	sh $3, 8($4)
	sh $6, 10($4)
	lh $2, 4($5)
	lh $3, 10($5)
	lh $6, 16($5)
	sh $2, 12($4)
	sh $3, 14($4)
	jr $31
	sh $6, 16($4)
.L_matrix_gte_done:
	lh $3, 2($5)
	lh $2, 6($5)
	sh $3, 2($5)
	lh $3, 4($5)
	sh $2, 6($5)
	lh $2, 12($5)
	sh $3, 4($5)
	lh $3, 10($5)
	sh $2, 12($5)
	lh $2, 14($5)
	sh $3, 10($5)
	jr $31
	sh $2, 14($5)
.set at
.set reorder

.globl TransformLongVector3x3
TransformLongVector3x3:
.set noreorder
.set noat
	addu $2, $4, $0
	lw $3, 0($5)
	lw $4, 4($5)
	ctc2 $3, $0
	lw $3, 8($5)
	ctc2 $4, $1
	lw $4, 12($5)
	ctc2 $3, $2
	lw $3, 16($5)
	ctc2 $4, $3
	ctc2 $3, $4
	lw $3, 0($6)
	lw $7, 4($6)
	andi $10, $3, 0xfff
	lw $8, 8($6)
	andi $9, $7, 0xfff
	sll $9, $9, 0x10
	or $10, $10, $9
	andi $9, $8, 0xfff
	mtc2 $10, $0
	mtc2 $9, $1
	sra $10, $3, 0x18
	.word 0x4a486012
	andi $10, $10, 0xffff
	sra $9, $7, 0x18
	sll $9, $9, 0x10
	or $10, $10, $9
	sra $9, $8, 0x18
	mtc2 $10, $4
	mtc2 $9, $5
	mfc2 $4, $9
	mfc2 $5, $10
	mfc2 $6, $11
	.word 0x4a416012
	sra $10, $3, 0xc
	andi $10, $10, 0xfff
	sra $9, $7, 0xc
	andi $9, $9, 0xfff
	sll $9, $9, 0x10
	or $10, $10, $9
	sra $9, $8, 0xc
	andi $9, $9, 0xfff
	mtc2 $10, $2
	mtc2 $9, $3
	mfc2 $3, $9
	mfc2 $7, $10
	mfc2 $8, $11
	.word 0x4a40e012
	sll $3, $3, 0xc
	addu $4, $4, $3
	sll $3, $7, 0xc
	addu $5, $5, $3
	sll $3, $8, 0xc
	addu $6, $6, $3
	mfc2 $3, $25
	mfc2 $7, $26
	mfc2 $8, $27
	addu $4, $4, $3
	addu $5, $5, $7
	addu $6, $6, $8
	sw $4, 0($2)
	sw $5, 4($2)
	jr $31
	sw $6, 8($2)
.set at
.set reorder
