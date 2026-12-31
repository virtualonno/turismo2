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
	.macro gt2_TransformLongVector3x3 zero=$0,at=$1,v0=$2,v1=$3,a0=$4,a1=$5,a2=$6,a3=$7,t0=$8,t1=$9,t2=$10,t3=$11,t4=$12,t5=$13,t6=$14,t7=$15,s0=$16,s1=$17,s2=$18,s3=$19,s4=$20,s5=$21,s6=$22,s7=$23,t8=$24,t9=$25,k0=$26,k1=$27,gp=$28,sp=$29,fp=$30,ra=$31,GTE_VXY0=$0,GTE_VZ0=$1,GTE_VXY1=$2,GTE_VZ1=$3,GTE_VXY2=$4,GTE_VZ2=$5,GTE_RGBC=$6,GTE_IR0=$8,GTE_IR1=$9,GTE_IR2=$10,GTE_IR3=$11,GTE_SXY0=$12,GTE_SXY1=$13,GTE_SXY2=$14,GTE_SXYP=$15,GTE_RGB0=$16,GTE_SZ1=$17,GTE_SZ2=$18,GTE_SZ3=$19,GTE_RGB1=$21,GTE_RGB2=$22,GTE_MAC0=$24,GTE_MAC1=$25,GTE_MAC2=$26,GTE_MAC3=$27,GTE_IRGB=$28,GTE_ORGB=$29,GTE_LZCS=$30,GTE_LZCR=$31,GTE_RT11_RT12=$0,GTE_RT13_RT21=$1,GTE_RT22_RT23=$2,GTE_RT31_RT32=$3,GTE_RT33=$4,GTE_TRX=$5,GTE_TRY=$6,GTE_TRZ=$7,GTE_LIGHT0=$8,GTE_LIGHT1=$9,GTE_LIGHT2=$10,GTE_LIGHT3=$11,GTE_LIGHT4=$12,GTE_COLOR0=$16,GTE_COLOR1=$17,GTE_COLOR2=$18,GTE_COLOR3=$19,GTE_COLOR4=$20,GTE_RFC=$21,GTE_GFC=$22,GTE_BFC=$23,GTE_OFX=$24,GTE_OFY=$25,GTE_H=$26,GTE_DQA=$27,GTE_DQB=$28,GTE_FLAG=$31
	.set push
	.set	noreorder
	.set	noat
	addu	\v0, \a0, \zero
	lw	\v1, 0(\a1)
	lw	\a0, 4(\a1)
	ctc2 \v1, \GTE_RT11_RT12			/* RT11 | (RT12 << 16) */
	lw	\v1, 8(\a1)
	ctc2 \a0, \GTE_RT13_RT21			/* RT13 | (RT21 << 16) */
	lw	\a0, 12(\a1)
	ctc2 \v1, \GTE_RT22_RT23			/* RT22 | (RT23 << 16) */
	lw	\v1, 16(\a1)
	ctc2 \a0, \GTE_RT31_RT32			/* RT31 | (RT32 << 16) */
	ctc2 \v1, \GTE_RT33			/* RT33 */
	lw	\v1, 0(\a2)		/* vx */
	lw	\a3, 4(\a2)		/* vy */
	andi	\t2, \v1, 0xfff
	lw	\t0, 8(\a2)		/* vz */
	andi	\t1, \a3, 0xfff
	sll	\t1, \t1, 0x10
	or	\t2, \t2, \t1
	andi	\t1, \t0, 0xfff
	mtc2 \t2, \GTE_VXY0			/* VXY0 = low 12 bits of (vx, vy) */
	mtc2 \t1, \GTE_VZ0			/* VZ0  = low 12 bits of vz */
	sra	\t2, \v1, 0x18
	c2	GTE_MVMVA_RT_V0_SF1	/* IR1..IR3 = (RT * V0) >> 12 */
	andi	\t2, \t2, 0xffff
	sra	\t1, \a3, 0x18
	sll	\t1, \t1, 0x10
	or	\t2, \t2, \t1
	sra	\t1, \t0, 0x18
	mtc2 \t2, \GTE_VXY2			/* VXY2 = top 8 signed bits of (vx, vy) */
	mtc2 \t1, \GTE_VZ2			/* VZ2  = top 8 signed bits of vz */
	mfc2 \a0, \GTE_IR1			/* IR1 (low contribution x) */
	mfc2 \a1, \GTE_IR2			/* IR2 (low contribution y) */
	mfc2 \a2, \GTE_IR3			/* IR3 (low contribution z) */
	c2	GTE_MVMVA_RT_V2_SF0	/* IR1..IR3 = RT * V2 */
	sra	\t2, \v1, 0xc
	andi	\t2, \t2, 0xfff
	sra	\t1, \a3, 0xc
	andi	\t1, \t1, 0xfff
	sll	\t1, \t1, 0x10
	or	\t2, \t2, \t1
	sra	\t1, \t0, 0xc
	andi	\t1, \t1, 0xfff
	mtc2 \t2, \GTE_VXY1			/* VXY1 = middle 12 bits of (vx, vy) */
	mtc2 \t1, \GTE_VZ1			/* VZ1  = middle 12 bits of vz */
	mfc2 \v1, \GTE_IR1			/* IR1 (high contribution x) */
	mfc2 \a3, \GTE_IR2			/* IR2 (high contribution y) */
	mfc2 \t0, \GTE_IR3			/* IR3 (high contribution z) */
	c2	GTE_MVMVA_RT_V1_SF0	/* MAC1..MAC3 = RT * V1 */
	sll	\v1, \v1, 0xc
	addu	\a0, \a0, \v1
	sll	\v1, \a3, 0xc
	addu	\a1, \a1, \v1
	sll	\v1, \t0, 0xc
	addu	\a2, \a2, \v1
	mfc2 \v1, \GTE_MAC1			/* MAC1 (mid contribution x) */
	mfc2 \a3, \GTE_MAC2			/* MAC2 (mid contribution y) */
	mfc2 \t0, \GTE_MAC3			/* MAC3 (mid contribution z) */
	addu	\a0, \a0, \v1
	addu	\a1, \a1, \a3
	addu	\a2, \a2, \t0
	sw	\a0, 0(\v0)
	sw	\a1, 4(\v0)
	jr	\ra
	sw	\a2, 8(\v0)
	.set	at
	.set	reorder
	.set pop
	.endm

	.macro gt2_TransformLongVector3x3Add zero=$0,at=$1,v0=$2,v1=$3,a0=$4,a1=$5,a2=$6,a3=$7,t0=$8,t1=$9,t2=$10,t3=$11,t4=$12,t5=$13,t6=$14,t7=$15,s0=$16,s1=$17,s2=$18,s3=$19,s4=$20,s5=$21,s6=$22,s7=$23,t8=$24,t9=$25,k0=$26,k1=$27,gp=$28,sp=$29,fp=$30,ra=$31,GTE_VXY0=$0,GTE_VZ0=$1,GTE_VXY1=$2,GTE_VZ1=$3,GTE_VXY2=$4,GTE_VZ2=$5,GTE_RGBC=$6,GTE_IR0=$8,GTE_IR1=$9,GTE_IR2=$10,GTE_IR3=$11,GTE_SXY0=$12,GTE_SXY1=$13,GTE_SXY2=$14,GTE_SXYP=$15,GTE_RGB0=$16,GTE_SZ1=$17,GTE_SZ2=$18,GTE_SZ3=$19,GTE_RGB1=$21,GTE_RGB2=$22,GTE_MAC0=$24,GTE_MAC1=$25,GTE_MAC2=$26,GTE_MAC3=$27,GTE_IRGB=$28,GTE_ORGB=$29,GTE_LZCS=$30,GTE_LZCR=$31,GTE_RT11_RT12=$0,GTE_RT13_RT21=$1,GTE_RT22_RT23=$2,GTE_RT31_RT32=$3,GTE_RT33=$4,GTE_TRX=$5,GTE_TRY=$6,GTE_TRZ=$7,GTE_LIGHT0=$8,GTE_LIGHT1=$9,GTE_LIGHT2=$10,GTE_LIGHT3=$11,GTE_LIGHT4=$12,GTE_COLOR0=$16,GTE_COLOR1=$17,GTE_COLOR2=$18,GTE_COLOR3=$19,GTE_COLOR4=$20,GTE_RFC=$21,GTE_GFC=$22,GTE_BFC=$23,GTE_OFX=$24,GTE_OFY=$25,GTE_H=$26,GTE_DQA=$27,GTE_DQB=$28,GTE_FLAG=$31
	.set push
	.set	noreorder
	.set	noat
	addu	\v0, \a0, \zero
	lw	\v1, 0(\a1)
	lw	\a0, 4(\a1)
	ctc2 \v1, \GTE_RT11_RT12			/* RT11 | (RT12 << 16) */
	lw	\v1, 8(\a1)
	ctc2 \a0, \GTE_RT13_RT21			/* RT13 | (RT21 << 16) */
	lw	\a0, 12(\a1)
	ctc2 \v1, \GTE_RT22_RT23			/* RT22 | (RT23 << 16) */
	lw	\v1, 16(\a1)
	ctc2 \a0, \GTE_RT31_RT32			/* RT31 | (RT32 << 16) */
	ctc2 \v1, \GTE_RT33			/* RT33 */
	lw	\t4, 0(\a2)		/* vx */
	lw	\t3, 4(\a2)		/* vy */
	andi	\t0, \t4, 0xfff
	lw	\t2, 8(\a2)		/* vz */
	andi	\v1, \t3, 0xfff
	sll	\v1, \v1, 0x10
	or	\t0, \t0, \v1
	andi	\v1, \t2, 0xfff
	mtc2 \t0, \GTE_VXY0			/* VXY0 = low 12 bits of (vx, vy) */
	mtc2 \v1, \GTE_VZ0			/* VZ0  = low 12 bits of vz */
	sra	\t0, \t4, 0x18
	c2	GTE_MVMVA_RT_V0_SF1	/* IR1..IR3 = (RT * V0) >> 12 */
	andi	\t0, \t0, 0xffff
	sra	\v1, \t3, 0x18
	sll	\v1, \v1, 0x10
	or	\t0, \t0, \v1
	sra	\v1, \t2, 0x18
	mtc2 \t0, \GTE_VXY2			/* VXY2 = top 8 signed bits of (vx, vy) */
	mtc2 \v1, \GTE_VZ2			/* VZ2  = top 8 signed bits of vz */
	mfc2 \a0, \GTE_IR1			/* IR1 (low contribution x) */
	mfc2 \a1, \GTE_IR2			/* IR2 (low contribution y) */
	mfc2 \a2, \GTE_IR3			/* IR3 (low contribution z) */
	c2	GTE_MVMVA_RT_V2_SF0	/* IR1..IR3 = RT * V2 */
	sra	\t0, \t4, 0xc
	andi	\t0, \t0, 0xfff
	sra	\v1, \t3, 0xc
	andi	\v1, \v1, 0xfff
	sll	\v1, \v1, 0x10
	or	\t0, \t0, \v1
	sra	\v1, \t2, 0xc
	andi	\v1, \v1, 0xfff
	mtc2 \t0, \GTE_VXY1			/* VXY1 = middle 12 bits of (vx, vy) */
	mtc2 \v1, \GTE_VZ1			/* VZ1  = middle 12 bits of vz */
	mfc2 \v1, \GTE_IR1			/* IR1 (high contribution x) */
	mfc2 \t0, \GTE_IR2			/* IR2 (high contribution y) */
	mfc2 \t1, \GTE_IR3			/* IR3 (high contribution z) */
	lw	\t4, 0(\a3)		/* add.vx */
	c2	GTE_MVMVA_RT_V1_SF0	/* MAC1..MAC3 = RT * V1 */
	sll	\v1, \v1, 0xc
	addu	\a0, \a0, \v1
	sll	\v1, \t0, 0xc
	addu	\a1, \a1, \v1
	lw	\t3, 4(\a3)		/* add.vy */
	sll	\v1, \t1, 0xc
	addu	\a2, \a2, \v1
	mfc2 \v1, \GTE_MAC1			/* MAC1 (mid contribution x) */
	mfc2 \t0, \GTE_MAC2			/* MAC2 (mid contribution y) */
	mfc2 \t1, \GTE_MAC3			/* MAC3 (mid contribution z) */
	lw	\t2, 8(\a3)		/* add.vz */
	addu	\a0, \a0, \v1
	addu	\a0, \a0, \t4
	addu	\a1, \a1, \t0
	addu	\a1, \a1, \t3
	addu	\a2, \a2, \t1
	addu	\a2, \a2, \t2
	sw	\a0, 0(\v0)
	sw	\a1, 4(\v0)
	jr	\ra
	sw	\a2, 8(\v0)
	.set	at
	.set	reorder
	.set pop
	.endm

	.globl	TransformLongVector3x3Add
	.ent	TransformLongVector3x3Add
TransformLongVector3x3Add:
	gt2_TransformLongVector3x3Add
	.end	TransformLongVector3x3Add

/* TransposeMatrix3x3(short dst[3][3], const MATRIX *src)
 *   Copies the transpose of the 3x3 16-bit matrix from src to dst.
 *   In:        $4 (a0) = dst, $5 (a1) = src
 *   Out:       dst[r][c] = src[c][r] when dst != src
 *   Clobbers:  $2, $3, $6 (out-of-place only)
 *   Preserves: $4, $5, $7-$31; all COP2 regs */
	.macro gt2_TransposeMatrix3x3 zero=$0,at=$1,v0=$2,v1=$3,a0=$4,a1=$5,a2=$6,a3=$7,t0=$8,t1=$9,t2=$10,t3=$11,t4=$12,t5=$13,t6=$14,t7=$15,s0=$16,s1=$17,s2=$18,s3=$19,s4=$20,s5=$21,s6=$22,s7=$23,t8=$24,t9=$25,k0=$26,k1=$27,gp=$28,sp=$29,fp=$30,ra=$31,GTE_VXY0=$0,GTE_VZ0=$1,GTE_VXY1=$2,GTE_VZ1=$3,GTE_VXY2=$4,GTE_VZ2=$5,GTE_RGBC=$6,GTE_IR0=$8,GTE_IR1=$9,GTE_IR2=$10,GTE_IR3=$11,GTE_SXY0=$12,GTE_SXY1=$13,GTE_SXY2=$14,GTE_SXYP=$15,GTE_RGB0=$16,GTE_SZ1=$17,GTE_SZ2=$18,GTE_SZ3=$19,GTE_RGB1=$21,GTE_RGB2=$22,GTE_MAC0=$24,GTE_MAC1=$25,GTE_MAC2=$26,GTE_MAC3=$27,GTE_IRGB=$28,GTE_ORGB=$29,GTE_LZCS=$30,GTE_LZCR=$31,GTE_RT11_RT12=$0,GTE_RT13_RT21=$1,GTE_RT22_RT23=$2,GTE_RT31_RT32=$3,GTE_RT33=$4,GTE_TRX=$5,GTE_TRY=$6,GTE_TRZ=$7,GTE_LIGHT0=$8,GTE_LIGHT1=$9,GTE_LIGHT2=$10,GTE_LIGHT3=$11,GTE_LIGHT4=$12,GTE_COLOR0=$16,GTE_COLOR1=$17,GTE_COLOR2=$18,GTE_COLOR3=$19,GTE_COLOR4=$20,GTE_RFC=$21,GTE_GFC=$22,GTE_BFC=$23,GTE_OFX=$24,GTE_OFY=$25,GTE_H=$26,GTE_DQA=$27,GTE_DQB=$28,GTE_FLAG=$31
	.set push
	.set	noreorder
	.set	noat
	beq	\a1, \a0, .Ltranspose_in_place
	nop
	lh	\v0, 0(\a1)
	lh	\v1, 6(\a1)
	lh	\a2, 12(\a1)
	sh	\v0, 0(\a0)
	sh	\v1, 2(\a0)
	sh	\a2, 4(\a0)
	lh	\v0, 2(\a1)
	lh	\v1, 8(\a1)
	lh	\a2, 14(\a1)
	sh	\v0, 6(\a0)
	sh	\v1, 8(\a0)
	sh	\a2, 10(\a0)
	lh	\v0, 4(\a1)
	lh	\v1, 10(\a1)
	lh	\a2, 16(\a1)
	sh	\v0, 12(\a0)
	sh	\v1, 14(\a0)
	jr	\ra
	sh	\a2, 16(\a0)
/* Retail quirk: loads off-diagonal pairs (2,6), (4,12), (10,14) and stores each
 * halfword back to its original offset rather than swapping, making in-place a no-op. */
.Ltranspose_in_place:
	lh	\v1, 2(\a1)
	lh	\v0, 6(\a1)
	sh	\v1, 2(\a1)
	lh	\v1, 4(\a1)
	sh	\v0, 6(\a1)
	lh	\v0, 12(\a1)
	sh	\v1, 4(\a1)
	lh	\v1, 10(\a1)
	sh	\v0, 12(\a1)
	lh	\v0, 14(\a1)
	sh	\v1, 10(\a1)
	jr	\ra
	sh	\v0, 14(\a1)
	.set	at
	.set	reorder
	.set pop
	.endm

	.globl	TransposeMatrix3x3
	.ent	TransposeMatrix3x3
TransposeMatrix3x3:
	gt2_TransposeMatrix3x3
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
	gt2_TransformLongVector3x3
	.end	TransformLongVector3x3
