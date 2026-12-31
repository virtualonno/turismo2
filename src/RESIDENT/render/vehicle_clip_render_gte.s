/* Hand-written COP2/GTE Scratchpad (0x1f800000) clipped vehicle ground-shadow
 * renderer. Projects all model vertices into a stack cache with 6-bit frustum
 * clip flags, submits unclipped Gouraud triangles/quads directly or routes
 * clipped polygons through ClipAndSubmitGouraudPolygon, and appends a GP0
 * 0xE1000240 (subtractive semi-transparency) draw-mode packet per polygon.
 *
 * GNU as 2.9.1 MIPS takes numeric GPRs ($0-$31, $sp) and COP2 registers ($0-$31);
 * COP2 register roles are annotated inline so COP2 $0 (VXY0 / RT11_RT12) stays
 * distinct from GPR $0 (zero). */

	.text
	.align	2

/* GTE COP2 command encodings (c2 <imm25>). */
	.equ	GTE_RTPS,		0x180001	/* cmd=0x01 sf=1 lm=0: single-vertex perspective */
	.equ	GTE_MVMVA_LLM_IR_SF1,	0x4be012	/* cmd=0x12 sf=1 mx=LLM v=IR cv=NONE: frustum planes 1-2 */
	.equ	GTE_MVMVA_LCM_V1_SF1,	0x4ce012	/* cmd=0x12 sf=1 mx=LCM v=V1 cv=NONE: frustum planes 3-4 */

/* Scratchpad (0x1f800000) layout shared with ClipAndSubmitGouraudPolygon. */
	.equ	SP_BASE_HI,		0x1f80
	.equ	SP_NEAR_Z,		98
	.equ	SP_OT,			100
	.equ	SP_PRIM_OUT,		104
	.equ	SP_VERT_CACHE,		112
	.equ	SP_DEPTH_SHIFT,		152
	.equ	SP_CLIP_BUCKET,		156
	.equ	SP_CLIP_CODE,		160
	.equ	SP_CLIP_INPUT,		168
	.equ	SP_CLIP_VERTS,		232
	.equ	SP_SAVE_FACE,		920
	.equ	SP_SAVE_END,		924

/* render_vehicle_model_with_clip_parameters(const void *model)
 *   In:        $4 (a0) = model header (u16 vert_count @ +0, u16 tri_count @ +2,
 *                        u16 quad_count @ +4, packed vertices @ +28 followed by
 *                        tri and quad index words); Scratchpad camera/OT/prim
 *                        state and COP2 RT/TR/LLM/LCM loaded by caller
 *   Out:       updates SP_PRIM_OUT and links shadow polygons + GP0 0xE1000240
 *              into the Scratchpad ordering table
 *   Clobbers:  $1-$15, $24-$25; COP2 RT set to Q12 identity (4096), TR zeroed,
 *              COP2 data V0-V1/IR/SXY/SZ/MAC and ctrl FLAG clobbered
 *   Preserves: $16-$23, $28-$31 */
	.macro gt2_render_vehicle_model_with_clip_parameters zero=$0,at=$1,v0=$2,v1=$3,a0=$4,a1=$5,a2=$6,a3=$7,t0=$8,t1=$9,t2=$10,t3=$11,t4=$12,t5=$13,t6=$14,t7=$15,s0=$16,s1=$17,s2=$18,s3=$19,s4=$20,s5=$21,s6=$22,s7=$23,t8=$24,t9=$25,k0=$26,k1=$27,gp=$28,sp=$29,fp=$30,ra=$31,GTE_VXY0=$0,GTE_VZ0=$1,GTE_VXY1=$2,GTE_VZ1=$3,GTE_VXY2=$4,GTE_VZ2=$5,GTE_RGBC=$6,GTE_IR0=$8,GTE_IR1=$9,GTE_IR2=$10,GTE_IR3=$11,GTE_SXY0=$12,GTE_SXY1=$13,GTE_SXY2=$14,GTE_SXYP=$15,GTE_RGB0=$16,GTE_SZ1=$17,GTE_SZ2=$18,GTE_SZ3=$19,GTE_RGB1=$21,GTE_RGB2=$22,GTE_MAC0=$24,GTE_MAC1=$25,GTE_MAC2=$26,GTE_MAC3=$27,GTE_IRGB=$28,GTE_ORGB=$29,GTE_LZCS=$30,GTE_LZCR=$31,GTE_RT11_RT12=$0,GTE_RT13_RT21=$1,GTE_RT22_RT23=$2,GTE_RT31_RT32=$3,GTE_RT33=$4,GTE_TRX=$5,GTE_TRY=$6,GTE_TRZ=$7,GTE_LIGHT0=$8,GTE_LIGHT1=$9,GTE_LIGHT2=$10,GTE_LIGHT3=$11,GTE_LIGHT4=$12,GTE_COLOR0=$16,GTE_COLOR1=$17,GTE_COLOR2=$18,GTE_COLOR3=$19,GTE_COLOR4=$20,GTE_RFC=$21,GTE_GFC=$22,GTE_BFC=$23,GTE_OFX=$24,GTE_OFY=$25,GTE_H=$26,GTE_DQA=$27,GTE_DQB=$28,GTE_FLAG=$31
	.set push
	.set	noreorder
	.set	noat
	addiu	$sp, $sp, -1088
	sw	\s4, 1072($sp)
	addu	\s4, \a0, \zero
	sw	\ra, 1084($sp)
	sw	\s6, 1080($sp)
	sw	\s5, 1076($sp)
	sw	\s3, 1068($sp)
	sw	\s2, 1064($sp)
	sw	\s1, 1060($sp)
	sw	\s0, 1056($sp)
	lhu	\v0, 0(\s4)		/* vert_count */
	nop
	beq	\v0, \zero, .Lreturn
	lui	\s0, SP_BASE_HI
	addiu	\a3, $sp, 16		/* pre-incremented vertex cache write cursor */
	addiu	\t3, \s4, 28		/* packed vertex stream */
	lhu	\s2, SP_NEAR_Z(\s0)
	addiu	\v0, $sp, 32		/* vertex[0] base stored in Scratchpad */
	sw	\v0, SP_VERT_CACHE(\s0)
	lhu	\v0, 0(\s4)
	sra	\s2, \s2, 0x1		/* half near-Z threshold for clip bit 0 */
	sll	\v0, \v0, 0x2
	addu	\v0, \t3, \v0
	addiu	\s3, \v0, 4		/* pipelined end pointer (+1 dummy iter) */
	lw	\v0, 28(\s4)
	nop
	andi	\v1, \v0, 0xffff
	srl	\v0, \v0, 0x10
	mtc2 \v1, \GTE_VXY0			/* VXY0 */
	mtc2 \v0, \GTE_VZ0			/* VZ0 */
	lw	\t2, 4(\t3)
	c2	GTE_RTPS
/* Pipelined vertex transform loop: drains previous vertex's view XYZ, abs-max,
 * SXY, and 6-bit clip mask while projecting and frustum-testing the next vertex. */
.Lvert_loop:
	bgez	\t0, .Lvert_vx_nonneg
	sh	\t0, 0(\a3)
	subu	\t0, \zero, \t0
.Lvert_vx_nonneg:
	bgez	\t4, .Lvert_plane1_in
	addu	\v0, \t0, \zero
	ori	\a1, \a1, 0x2
.Lvert_plane1_in:
	bgez	\t1, .Lvert_vy_nonneg
	sh	\t1, 2(\a3)
	subu	\t1, \zero, \t1
.Lvert_vy_nonneg:
	bgez	\t6, .Lvert_plane2_in
	or	\v0, \v0, \t1
	ori	\a1, \a1, 0x4
.Lvert_plane2_in:
	bgez	\a2, .Lvert_vz_nonneg
	sh	\a2, 6(\a3)
	subu	\a2, \zero, \a2
.Lvert_vz_nonneg:
	bgez	\a0, .Lvert_plane3_in
	or	\v0, \v0, \a2
	ori	\a1, \a1, 0x8
.Lvert_plane3_in:
	bgez	\t5, .Lvert_plane4_in
	sw	\v0, 12(\a3)		/* abs_or_xyz for ClipAndSubmitGouraudPolygon LZCS */
	ori	\a1, \a1, 0x10
.Lvert_plane4_in:
	bgez	\s1, .Lvert_flag_ok
	sw	\t7, 8(\a3)		/* projected SXY2 */
	ori	\a1, \a1, 0x20
.Lvert_flag_ok:
	mfc2 \t0, \GTE_IR1			/* IR1 (view x) */
	mfc2 \t1, \GTE_IR2			/* IR2 (view y) */
	mfc2 \a2, \GTE_IR3			/* IR3 (view z) */
	cfc2 \s1, \GTE_FLAG		/* FLAG */
	mfc2 \t7, \GTE_SXY2		/* SXY2 */
	c2	GTE_MVMVA_LLM_IR_SF1	/* frustum planes 1-2 */
	andi	\v0, \t0, 0xffff
	andi	\a0, \t2, 0xffff
	srl	\t2, \t2, 0x10
	sll	\v1, \t1, 0x10
	or	\v0, \v0, \v1
	mtc2 \v0, \GTE_VXY1			/* VXY1 = (vx, vy) */
	mtc2 \a2, \GTE_VZ1			/* VZ1  = vz */
	mfc2 \t4, \GTE_IR1			/* plane 1 signed distance */
	mfc2 \t6, \GTE_IR2		/* plane 2 signed distance */
	c2	GTE_MVMVA_LCM_V1_SF1	/* frustum planes 3-4 */
	sh	\a1, 4(\a3)		/* clip_flags */
	mtc2 \a0, \GTE_VXY0			/* next VXY0 */
	mtc2 \t2, \GTE_VZ0			/* next VZ0 */
	addiu	\t3, \t3, 4
	addiu	\a3, \a3, 16
	lw	\t2, 4(\t3)
	mfc2 \a0, \GTE_IR1			/* plane 3 signed distance */
	mfc2 \t5, \GTE_IR2		/* plane 4 signed distance */
	c2	GTE_RTPS
	bne	\t3, \s3, .Lvert_loop
	slt	\a1, \a2, \s2		/* clip bit 0: vz < near_z/2 */

/* Reset GTE TR = 0 and RT = Q12 identity for ClipAndSubmitGouraudPolygon. */
	ctc2 \zero, \GTE_TRX			/* TRX */
	ctc2 \zero, \GTE_TRY			/* TRY */
	ctc2 \zero, \GTE_TRZ			/* TRZ */
	addiu	\at, \zero, 4096
	ctc2 \at, \GTE_RT11_RT12			/* RT11=4096, RT12=0 */
	ctc2 \zero, \GTE_RT13_RT21			/* RT13=0,    RT21=0 */
	ctc2 \at, \GTE_RT22_RT23			/* RT22=4096, RT23=0 */
	ctc2 \zero, \GTE_RT31_RT32			/* RT31=0,    RT32=0 */
	ctc2 \at, \GTE_RT33			/* RT33=4096 */

/* Triangle pass: packed 3x6-bit vertex indices + sign-bit shade flag per word. */
	lhu	\v0, 0(\s4)		/* vert_count */
	lhu	\v1, 2(\s4)		/* tri_count */
	sll	\v0, \v0, 0x2
	addiu	\v0, \v0, 28
	addu	\t7, \s4, \v0		/* tri stream start */
	sll	\v1, \v1, 0x2
	lw	\v0, SP_OT(\s0)
	addu	\t8, \t7, \v1		/* tri stream end */
	beq	\t7, \t8, .Lquad_pass
	addiu	\s6, \v0, 16		/* OT base + 4 buckets bias */
	lw	\a1, SP_PRIM_OUT(\s0)
.Ltri_loop:
	lw	\v0, SP_VERT_CACHE(\s0)
	lw	\a0, 0(\t7)
	nop
	sll	\t0, \a0, 0x4
	andi	\t0, \t0, 0x3f0
	addu	\t0, \t0, \v0		/* v0 ptr */
	sra	\a3, \a0, 0x2
	andi	\a3, \a3, 0x3f0
	addu	\a3, \a3, \v0		/* v1 ptr */
	sra	\a2, \a0, 0x8
	andi	\a2, \a2, 0x3f0
	addu	\a2, \a2, \v0		/* v2 ptr */
	lw	\t2, 4(\t0)		/* (vz0 << 16) | clip0 */
	lw	\t3, 4(\a3)		/* (vz1 << 16) | clip1 */
	lw	\t4, 4(\a2)		/* (vz2 << 16) | clip2 */
	and	\v0, \t2, \t3
	and	\v0, \v0, \t4
	andi	\v0, \v0, 0x1f
	bne	\v0, \zero, .Ltri_next	/* trivially outside one frustum plane */
	nop
	lw	\t6, 8(\t0)		/* sxy0 */
	lw	\s2, 8(\a3)		/* sxy1 */
	lw	\s3, 8(\a2)		/* sxy2 */
	or	\t1, \t2, \t3
	or	\t1, \t1, \t4		/* combined clip flags */
	lw	\t5, SP_DEPTH_SHIFT(\s0)
	slt	\v0, \t2, \t3
	beq	\v0, \zero, .Ltri_maxz_v01
	addu	\v1, \t2, \zero
	addu	\v1, \t3, \zero
.Ltri_maxz_v01:
	slt	\v0, \v1, \t4
	beq	\v0, \zero, .Ltri_maxz_done
	nop
	addu	\v1, \t4, \zero
.Ltri_maxz_done:
	bgez	\v1, .Ltri_z_nonneg
	sra	\v1, \v1, 0x10
	addu	\v1, \zero, \zero
	sra	\v1, \v1, 0x10
.Ltri_z_nonneg:
	sllv	\v1, \v1, \t5
	sra	\s1, \v1, 0xd
	slti	\at, \s1, 4096
	bne	\at, \zero, .Ltri_ot_clamped
	sll	\s1, \s1, 0x2
	addiu	\s1, \zero, 16380
.Ltri_ot_clamped:
	addu	\s1, \s1, \s6		/* OT bucket pointer */
	sra	\a0, \a0, 0x1f
	srl	\a0, \a0, 0x8		/* 0x00ffffff or 0x00000000 vertex shade */
	addiu	\t5, \zero, -1
	lui	\v1, 0x3200		/* semi-transparent POLY_G3 code */
	andi	\v0, \t1, 0x3f
	beq	\v0, \zero, .Ltri_unclipped
	nop
	sw	\a1, SP_PRIM_OUT(\s0)
	sw	\t7, SP_SAVE_FACE(\s0)
	sw	\t8, SP_SAVE_END(\s0)
	sw	\s1, SP_CLIP_BUCKET(\s0)
	sw	\v1, SP_CLIP_CODE(\s0)
	sw	\a0, SP_CLIP_INPUT+12(\s0)
	sw	\a0, SP_CLIP_INPUT+28(\s0)
	sw	\t5, SP_CLIP_INPUT+44(\s0)
	sw	\t6, SP_CLIP_INPUT+8(\s0)
	sw	\s2, SP_CLIP_INPUT+24(\s0)
	sw	\s3, SP_CLIP_INPUT+40(\s0)
	swl	\t2, SP_CLIP_INPUT+5(\s0)
	sb	\t2, SP_CLIP_INPUT+15(\s0)
	swl	\t3, SP_CLIP_INPUT+21(\s0)
	sb	\t3, SP_CLIP_INPUT+31(\s0)
	swl	\t4, SP_CLIP_INPUT+37(\s0)
	sb	\t4, SP_CLIP_INPUT+47(\s0)
	lw	\v0, 0(\t0)
	lw	\v1, 0(\a3)
	lw	\a0, 0(\a2)
	sw	\v0, SP_CLIP_INPUT+0(\s0)
	sw	\v1, SP_CLIP_INPUT+16(\s0)
	sw	\a0, SP_CLIP_INPUT+32(\s0)
	sw	\t0, SP_CLIP_VERTS+0(\s0)
	sw	\a3, SP_CLIP_VERTS+4(\s0)
	sw	\a2, SP_CLIP_VERTS+8(\s0)
	lh	\v0, 12(\t0)
	lh	\v1, 12(\a3)
	sh	\v0, SP_CLIP_INPUT+6(\s0)
	lh	\v0, 12(\a2)
	sh	\v1, SP_CLIP_INPUT+22(\s0)
	sh	\v0, SP_CLIP_INPUT+38(\s0)
	addu	\a0, \s0, \zero
	jal	ClipAndSubmitGouraudPolygon
	addiu	\a1, \zero, 3
	lw	\a1, SP_PRIM_OUT(\s0)
	lw	\t7, SP_SAVE_FACE(\s0)
	lw	\t8, SP_SAVE_END(\s0)
	j	.Ltri_emit_tpage
	nop
.Ltri_unclipped:
	lui	\v0, 0x600		/* POLY_G3 length = 6 words */
	or	\v1, \v1, \a0
	sw	\v0, 0(\a1)
	sll	\v0, \a1, 0x8
	sw	\v1, 4(\a1)
	sw	\a0, 12(\a1)
	sw	\t5, 20(\a1)
	sw	\t6, 8(\a1)
	sw	\s2, 16(\a1)
	sw	\s3, 24(\a1)
	lwl	\v1, 2(\s1)
	swl	\v0, 2(\s1)
	swl	\v1, 2(\a1)
	addiu	\a1, \a1, 28
.Ltri_emit_tpage:
	lui	\v0, 0x100		/* DR_TPAGE length = 1 word */
	lui	\v1, 0xe100
	ori	\v1, \v1, 0x240		/* GP0 0xE1000240 (subtractive shadow blend) */
	sw	\v0, 0(\a1)
	sll	\v0, \a1, 0x8
	sw	\v1, 4(\a1)
	lwl	\v1, 2(\s1)
	swl	\v0, 2(\s1)
	swl	\v1, 2(\a1)
	addiu	\a1, \a1, 8
.Ltri_next:
	addiu	\t7, \t7, 4
	bne	\t7, \t8, .Ltri_loop
	nop
	sw	\a1, SP_PRIM_OUT(\s0)

/* Quad pass: packed 4x6-bit vertex indices + sign-bit shade flag per word. */
.Lquad_pass:
	lhu	\v0, 4(\s4)		/* quad_count */
	nop
	sll	\v0, \v0, 0x2
	addu	\t8, \t7, \v0		/* quad stream end */
	beq	\t7, \t8, .Lreturn
	nop
	lw	\a2, SP_PRIM_OUT(\s0)
.Lquad_loop:
	lw	\v0, SP_VERT_CACHE(\s0)
	lw	\a0, 0(\t7)
	nop
	sll	\t2, \a0, 0x4
	andi	\t2, \t2, 0x3f0
	addu	\t2, \t2, \v0		/* v0 ptr */
	sra	\t1, \a0, 0x2
	andi	\t1, \t1, 0x3f0
	addu	\t1, \t1, \v0		/* v1 ptr */
	sra	\t0, \a0, 0x8
	andi	\t0, \t0, 0x3f0
	addu	\t0, \t0, \v0		/* v2 ptr */
	sra	\a3, \a0, 0xe
	andi	\a3, \a3, 0x3f0
	addu	\a3, \a3, \v0		/* v3 ptr */
	lw	\t3, 4(\t2)		/* (vz0 << 16) | clip0 */
	lw	\t4, 4(\t1)		/* (vz1 << 16) | clip1 */
	lw	\t5, 4(\t0)		/* (vz2 << 16) | clip2 */
	lw	\t6, 4(\a3)		/* (vz3 << 16) | clip3 */
	and	\v1, \t3, \t4
	and	\v0, \t5, \t6
	and	\v0, \v1, \v0
	andi	\v0, \v0, 0x1f
	bne	\v0, \zero, .Lquad_next	/* trivially outside one frustum plane */
	nop
	lw	\s2, 8(\t2)		/* sxy0 */
	lw	\s3, 8(\t1)		/* sxy1 */
	lw	\s5, 8(\t0)		/* sxy2 */
	lw	\s4, 8(\a3)		/* sxy3 */
	or	\v0, \t3, \t4
	or	\v1, \t5, \t6
	or	\t9, \v0, \v1		/* combined clip flags */
	lw	\a1, SP_DEPTH_SHIFT(\s0)
	slt	\v0, \t3, \t4
	beq	\v0, \zero, .Lquad_maxz_v01
	addu	\v1, \t3, \zero
	addu	\v1, \t4, \zero
.Lquad_maxz_v01:
	slt	\v0, \v1, \t5
	beq	\v0, \zero, .Lquad_maxz_v2
	slt	\v0, \v1, \t6
	addu	\v1, \t5, \zero
	slt	\v0, \v1, \t6
.Lquad_maxz_v2:
	beq	\v0, \zero, .Lquad_maxz_done
	nop
	addu	\v1, \t6, \zero
.Lquad_maxz_done:
	bgez	\v1, .Lquad_z_nonneg
	sra	\v1, \v1, 0x10
	addu	\v1, \zero, \zero
	sra	\v1, \v1, 0x10
.Lquad_z_nonneg:
	sllv	\v1, \v1, \a1
	sra	\s1, \v1, 0xd
	slti	\at, \s1, 4096
	bne	\at, \zero, .Lquad_ot_clamped
	sll	\s1, \s1, 0x2
	addiu	\s1, \zero, 16380
.Lquad_ot_clamped:
	addu	\s1, \s1, \s6		/* OT bucket pointer */
	sra	\a0, \a0, 0x1f
	srl	\a0, \a0, 0x8		/* 0x00ffffff or 0x00000000 vertex shade */
	addiu	\a1, \zero, -1
	lui	\v1, 0x3a00		/* semi-transparent POLY_G4 code */
	andi	\v0, \t9, 0x3f
	beq	\v0, \zero, .Lquad_unclipped
	nop
	sw	\a2, SP_PRIM_OUT(\s0)
	sw	\t7, SP_SAVE_FACE(\s0)
	sw	\t8, SP_SAVE_END(\s0)
	sw	\s1, SP_CLIP_BUCKET(\s0)
	sw	\s2, SP_CLIP_INPUT+8(\s0)
	sw	\s3, SP_CLIP_INPUT+24(\s0)
	sw	\s5, SP_CLIP_INPUT+40(\s0)
	sw	\s4, SP_CLIP_INPUT+56(\s0)
	sw	\v1, SP_CLIP_CODE(\s0)
	sw	\a0, SP_CLIP_INPUT+12(\s0)
	sw	\a0, SP_CLIP_INPUT+28(\s0)
	sw	\a1, SP_CLIP_INPUT+44(\s0)
	sw	\a1, SP_CLIP_INPUT+60(\s0)
	swl	\t3, SP_CLIP_INPUT+5(\s0)
	sb	\t3, SP_CLIP_INPUT+15(\s0)
	swl	\t4, SP_CLIP_INPUT+21(\s0)
	sb	\t4, SP_CLIP_INPUT+31(\s0)
	swl	\t5, SP_CLIP_INPUT+37(\s0)
	sb	\t5, SP_CLIP_INPUT+47(\s0)
	swl	\t6, SP_CLIP_INPUT+53(\s0)
	sb	\t6, SP_CLIP_INPUT+63(\s0)
	lw	\v0, 0(\t2)
	lw	\v1, 0(\t1)
	lw	\a0, 0(\t0)
	lw	\a1, 0(\a3)
	sw	\v0, SP_CLIP_INPUT+0(\s0)
	sw	\v1, SP_CLIP_INPUT+16(\s0)
	sw	\a0, SP_CLIP_INPUT+32(\s0)
	sw	\a1, SP_CLIP_INPUT+48(\s0)
	sw	\t2, SP_CLIP_VERTS+0(\s0)
	sw	\t1, SP_CLIP_VERTS+4(\s0)
	sw	\t0, SP_CLIP_VERTS+8(\s0)
	sw	\a3, SP_CLIP_VERTS+12(\s0)
	lh	\v0, 12(\t2)
	lh	\v1, 12(\t1)
	sh	\v0, SP_CLIP_INPUT+6(\s0)
	lh	\a0, 12(\t0)
	sh	\v1, SP_CLIP_INPUT+22(\s0)
	lh	\v0, 12(\a3)
	sh	\a0, SP_CLIP_INPUT+38(\s0)
	sh	\v0, SP_CLIP_INPUT+54(\s0)
	addu	\a0, \s0, \zero
	jal	ClipAndSubmitGouraudPolygon
	addiu	\a1, \zero, 4
	lw	\a2, SP_PRIM_OUT(\s0)
	lw	\t7, SP_SAVE_FACE(\s0)
	lw	\t8, SP_SAVE_END(\s0)
	j	.Lquad_emit_tpage
	nop
.Lquad_unclipped:
	lui	\v0, 0x800		/* POLY_G4 length = 8 words */
	or	\v1, \v1, \a0
	sw	\v0, 0(\a2)
	sll	\v0, \a2, 0x8
	sw	\v1, 4(\a2)
	sw	\s2, 8(\a2)
	sw	\a0, 12(\a2)
	sw	\s3, 16(\a2)
	sw	\a1, 20(\a2)
	sw	\s4, 24(\a2)
	sw	\a1, 28(\a2)
	sw	\s5, 32(\a2)
	lwl	\v1, 2(\s1)
	swl	\v0, 2(\s1)
	swl	\v1, 2(\a2)
	addiu	\a2, \a2, 36
.Lquad_emit_tpage:
	lui	\v0, 0x100		/* DR_TPAGE length = 1 word */
	lui	\v1, 0xe100
	ori	\v1, \v1, 0x240		/* GP0 0xE1000240 (subtractive shadow blend) */
	sw	\v0, 0(\a2)
	sll	\v0, \a2, 0x8
	sw	\v1, 4(\a2)
	lwl	\v1, 2(\s1)
	swl	\v0, 2(\s1)
	swl	\v1, 2(\a2)
	addiu	\a2, \a2, 8
.Lquad_next:
	addiu	\t7, \t7, 4
	bne	\t7, \t8, .Lquad_loop
	nop
	sw	\a2, SP_PRIM_OUT(\s0)
.Lreturn:
	lw	\ra, 1084($sp)
	lw	\s6, 1080($sp)
	lw	\s5, 1076($sp)
	lw	\s4, 1072($sp)
	lw	\s3, 1068($sp)
	lw	\s2, 1064($sp)
	lw	\s1, 1060($sp)
	lw	\s0, 1056($sp)
	jr	\ra
	addiu	$sp, $sp, 1088
	.set	at
	.set	reorder
	.set pop
	.endm

	.globl	render_vehicle_model_with_clip_parameters
	.ent	render_vehicle_model_with_clip_parameters
render_vehicle_model_with_clip_parameters:
	gt2_render_vehicle_model_with_clip_parameters
	.end	render_vehicle_model_with_clip_parameters
