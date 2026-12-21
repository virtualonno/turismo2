/* Hand-written COP2/GTE 3x3 matrix and 32-bit fixed-point vector routines.
 *
 * GNU as 2.9.1 MIPS takes numeric GPRs ($0-$31) and COP2 registers ($0-$31);
 * COP2 register roles are annotated inline so COP2 $0 (VXY0 / RT11_RT12) stays
 * distinct from GPR $0 (zero). */

	.text
	.align	2

/* GTE COP2 MVMVA command encodings (c2 <imm25>, cmd=0x12, mx=RT, cv=NONE, lm=0). */
	.equ	GTE_MVMVA_RT_V0_SF1,	0x486012	/* (RT * V0) >> 12 */
	.equ	GTE_MVMVA_RT_V1_SF0,	0x40e012	/* (RT * V1) */
	.equ	GTE_MVMVA_RT_V2_SF0,	0x416012	/* (RT * V2) */

/* TransformLongVector3x3Add(long *dst, const MATRIX *mat, const long *vec, const long *add)
 *   Splits 32-bit (vx, vy, vz) into low 12 bits (V0, sf=1), top 8 signed bits
 *   (V2, sf=0, << 12), and middle 12 bits (V1, sf=0), accumulates RT * vec + add,
 *   and stores the 32-bit result to dst.
 *   In:        $4 (a0) = dst, $5 (a1) = mat (R11..R33), $6 (a2) = vec, $7 (a3) = add
 *   Out:       $2 (v0) = dst; dst[0..2] updated
 *   Clobbers:  $2-$6, $8-$12; COP2 ctrl $0-$4 (RT), data $0-$5 (V0-V2),
 *              $9-$11 (IR1-IR3), $25-$27 (MAC1-MAC3), ctrl $31 (FLAG)
 *   Preserves: $7, $13-$31; COP2 TR/LLM/LCM/BK/FC */
	.globl	TransformLongVector3x3Add
	.ent	TransformLongVector3x3Add
TransformLongVector3x3Add:
	.set	noreorder
	.set	noat
	addu	$2, $4, $0
	lw	$3, 0($5)
	lw	$4, 4($5)
	ctc2	$3, $0			/* RT11 | (RT12 << 16) */
	lw	$3, 8($5)
	ctc2	$4, $1			/* RT13 | (RT21 << 16) */
	lw	$4, 12($5)
	ctc2	$3, $2			/* RT22 | (RT23 << 16) */
	lw	$3, 16($5)
	ctc2	$4, $3			/* RT31 | (RT32 << 16) */
	ctc2	$3, $4			/* RT33 */
	lw	$12, 0($6)		/* vx */
	lw	$11, 4($6)		/* vy */
	andi	$8, $12, 0xfff
	lw	$10, 8($6)		/* vz */
	andi	$3, $11, 0xfff
	sll	$3, $3, 0x10
	or	$8, $8, $3
	andi	$3, $10, 0xfff
	mtc2	$8, $0			/* VXY0 = low 12 bits of (vx, vy) */
	mtc2	$3, $1			/* VZ0  = low 12 bits of vz */
	sra	$8, $12, 0x18
	c2	GTE_MVMVA_RT_V0_SF1	/* IR1..IR3 = (RT * V0) >> 12 */
	andi	$8, $8, 0xffff
	sra	$3, $11, 0x18
	sll	$3, $3, 0x10
	or	$8, $8, $3
	sra	$3, $10, 0x18
	mtc2	$8, $4			/* VXY2 = top 8 signed bits of (vx, vy) */
	mtc2	$3, $5			/* VZ2  = top 8 signed bits of vz */
	mfc2	$4, $9			/* IR1 (low contribution x) */
	mfc2	$5, $10			/* IR2 (low contribution y) */
	mfc2	$6, $11			/* IR3 (low contribution z) */
	c2	GTE_MVMVA_RT_V2_SF0	/* IR1..IR3 = RT * V2 */
	sra	$8, $12, 0xc
	andi	$8, $8, 0xfff
	sra	$3, $11, 0xc
	andi	$3, $3, 0xfff
	sll	$3, $3, 0x10
	or	$8, $8, $3
	sra	$3, $10, 0xc
	andi	$3, $3, 0xfff
	mtc2	$8, $2			/* VXY1 = middle 12 bits of (vx, vy) */
	mtc2	$3, $3			/* VZ1  = middle 12 bits of vz */
	mfc2	$3, $9			/* IR1 (high contribution x) */
	mfc2	$8, $10			/* IR2 (high contribution y) */
	mfc2	$9, $11			/* IR3 (high contribution z) */
	lw	$12, 0($7)		/* add.vx */
	c2	GTE_MVMVA_RT_V1_SF0	/* MAC1..MAC3 = RT * V1 */
	sll	$3, $3, 0xc
	addu	$4, $4, $3
	sll	$3, $8, 0xc
	addu	$5, $5, $3
	lw	$11, 4($7)		/* add.vy */
	sll	$3, $9, 0xc
	addu	$6, $6, $3
	mfc2	$3, $25			/* MAC1 (mid contribution x) */
	mfc2	$8, $26			/* MAC2 (mid contribution y) */
	mfc2	$9, $27			/* MAC3 (mid contribution z) */
	lw	$10, 8($7)		/* add.vz */
	addu	$4, $4, $3
	addu	$4, $4, $12
	addu	$5, $5, $8
	addu	$5, $5, $11
	addu	$6, $6, $9
	addu	$6, $6, $10
	sw	$4, 0($2)
	sw	$5, 4($2)
	jr	$31
	sw	$6, 8($2)
	.set	at
	.set	reorder
	.end	TransformLongVector3x3Add

/* TransposeMatrix3x3(short dst[3][3], const MATRIX *src)
 *   Copies the transpose of the 3x3 16-bit matrix from src to dst.
 *   In:        $4 (a0) = dst, $5 (a1) = src
 *   Out:       dst[r][c] = src[c][r] when dst != src
 *   Clobbers:  $2, $3, $6 (out-of-place only)
 *   Preserves: $4, $5, $7-$31; all COP2 regs */
	.globl	TransposeMatrix3x3
	.ent	TransposeMatrix3x3
TransposeMatrix3x3:
	.set	noreorder
	.set	noat
	beq	$5, $4, .Ltranspose_in_place
	nop
	lh	$2, 0($5)
	lh	$3, 6($5)
	lh	$6, 12($5)
	sh	$2, 0($4)
	sh	$3, 2($4)
	sh	$6, 4($4)
	lh	$2, 2($5)
	lh	$3, 8($5)
	lh	$6, 14($5)
	sh	$2, 6($4)
	sh	$3, 8($4)
	sh	$6, 10($4)
	lh	$2, 4($5)
	lh	$3, 10($5)
	lh	$6, 16($5)
	sh	$2, 12($4)
	sh	$3, 14($4)
	jr	$31
	sh	$6, 16($4)
/* Retail quirk: loads off-diagonal pairs (2,6), (4,12), (10,14) and stores each
 * halfword back to its original offset rather than swapping, making in-place a no-op. */
.Ltranspose_in_place:
	lh	$3, 2($5)
	lh	$2, 6($5)
	sh	$3, 2($5)
	lh	$3, 4($5)
	sh	$2, 6($5)
	lh	$2, 12($5)
	sh	$3, 4($5)
	lh	$3, 10($5)
	sh	$2, 12($5)
	lh	$2, 14($5)
	sh	$3, 10($5)
	jr	$31
	sh	$2, 14($5)
	.set	at
	.set	reorder
	.end	TransposeMatrix3x3

/* TransformLongVector3x3(long *dst, const short mat[3][3], const long *vec)
 *   32-bit fixed-point RT * vec product via the same 12/12/8-bit GTE MVMVA split
 *   as TransformLongVector3x3Add, without an additive translation vector.
 *   In:        $4 (a0) = dst, $5 (a1) = mat (R11..R33), $6 (a2) = vec
 *   Out:       $2 (v0) = dst; dst[0..2] updated
 *   Clobbers:  $2-$10; COP2 ctrl $0-$4 (RT), data $0-$5 (V0-V2),
 *              $9-$11 (IR1-IR3), $25-$27 (MAC1-MAC3), ctrl $31 (FLAG)
 *   Preserves: $11-$31; COP2 TR/LLM/LCM/BK/FC */
	.globl	TransformLongVector3x3
	.ent	TransformLongVector3x3
TransformLongVector3x3:
	.set	noreorder
	.set	noat
	addu	$2, $4, $0
	lw	$3, 0($5)
	lw	$4, 4($5)
	ctc2	$3, $0			/* RT11 | (RT12 << 16) */
	lw	$3, 8($5)
	ctc2	$4, $1			/* RT13 | (RT21 << 16) */
	lw	$4, 12($5)
	ctc2	$3, $2			/* RT22 | (RT23 << 16) */
	lw	$3, 16($5)
	ctc2	$4, $3			/* RT31 | (RT32 << 16) */
	ctc2	$3, $4			/* RT33 */
	lw	$3, 0($6)		/* vx */
	lw	$7, 4($6)		/* vy */
	andi	$10, $3, 0xfff
	lw	$8, 8($6)		/* vz */
	andi	$9, $7, 0xfff
	sll	$9, $9, 0x10
	or	$10, $10, $9
	andi	$9, $8, 0xfff
	mtc2	$10, $0			/* VXY0 = low 12 bits of (vx, vy) */
	mtc2	$9, $1			/* VZ0  = low 12 bits of vz */
	sra	$10, $3, 0x18
	c2	GTE_MVMVA_RT_V0_SF1	/* IR1..IR3 = (RT * V0) >> 12 */
	andi	$10, $10, 0xffff
	sra	$9, $7, 0x18
	sll	$9, $9, 0x10
	or	$10, $10, $9
	sra	$9, $8, 0x18
	mtc2	$10, $4			/* VXY2 = top 8 signed bits of (vx, vy) */
	mtc2	$9, $5			/* VZ2  = top 8 signed bits of vz */
	mfc2	$4, $9			/* IR1 (low contribution x) */
	mfc2	$5, $10			/* IR2 (low contribution y) */
	mfc2	$6, $11			/* IR3 (low contribution z) */
	c2	GTE_MVMVA_RT_V2_SF0	/* IR1..IR3 = RT * V2 */
	sra	$10, $3, 0xc
	andi	$10, $10, 0xfff
	sra	$9, $7, 0xc
	andi	$9, $9, 0xfff
	sll	$9, $9, 0x10
	or	$10, $10, $9
	sra	$9, $8, 0xc
	andi	$9, $9, 0xfff
	mtc2	$10, $2			/* VXY1 = middle 12 bits of (vx, vy) */
	mtc2	$9, $3			/* VZ1  = middle 12 bits of vz */
	mfc2	$3, $9			/* IR1 (high contribution x) */
	mfc2	$7, $10			/* IR2 (high contribution y) */
	mfc2	$8, $11			/* IR3 (high contribution z) */
	c2	GTE_MVMVA_RT_V1_SF0	/* MAC1..MAC3 = RT * V1 */
	sll	$3, $3, 0xc
	addu	$4, $4, $3
	sll	$3, $7, 0xc
	addu	$5, $5, $3
	sll	$3, $8, 0xc
	addu	$6, $6, $3
	mfc2	$3, $25			/* MAC1 (mid contribution x) */
	mfc2	$7, $26			/* MAC2 (mid contribution y) */
	mfc2	$8, $27			/* MAC3 (mid contribution z) */
	addu	$4, $4, $3
	addu	$5, $5, $7
	addu	$6, $6, $8
	sw	$4, 0($2)
	sw	$5, 4($2)
	jr	$31
	sw	$6, 8($2)
	.set	at
	.set	reorder
	.end	TransformLongVector3x3
