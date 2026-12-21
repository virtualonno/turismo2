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
	.globl	render_vehicle_model_with_clip_parameters
	.ent	render_vehicle_model_with_clip_parameters
render_vehicle_model_with_clip_parameters:
	.set	noreorder
	.set	noat
	addiu	$sp, $sp, -1088
	sw	$20, 1072($sp)
	addu	$20, $4, $0
	sw	$31, 1084($sp)
	sw	$22, 1080($sp)
	sw	$21, 1076($sp)
	sw	$19, 1068($sp)
	sw	$18, 1064($sp)
	sw	$17, 1060($sp)
	sw	$16, 1056($sp)
	lhu	$2, 0($20)		/* vert_count */
	nop
	beq	$2, $0, .Lreturn
	lui	$16, SP_BASE_HI
	addiu	$7, $sp, 16		/* pre-incremented vertex cache write cursor */
	addiu	$11, $20, 28		/* packed vertex stream */
	lhu	$18, SP_NEAR_Z($16)
	addiu	$2, $sp, 32		/* vertex[0] base stored in Scratchpad */
	sw	$2, SP_VERT_CACHE($16)
	lhu	$2, 0($20)
	sra	$18, $18, 0x1		/* half near-Z threshold for clip bit 0 */
	sll	$2, $2, 0x2
	addu	$2, $11, $2
	addiu	$19, $2, 4		/* pipelined end pointer (+1 dummy iter) */
	lw	$2, 28($20)
	nop
	andi	$3, $2, 0xffff
	srl	$2, $2, 0x10
	mtc2	$3, $0			/* VXY0 */
	mtc2	$2, $1			/* VZ0 */
	lw	$10, 4($11)
	c2	GTE_RTPS
/* Pipelined vertex transform loop: drains previous vertex's view XYZ, abs-max,
 * SXY, and 6-bit clip mask while projecting and frustum-testing the next vertex. */
.Lvert_loop:
	bgez	$8, .Lvert_vx_nonneg
	sh	$8, 0($7)
	subu	$8, $0, $8
.Lvert_vx_nonneg:
	bgez	$12, .Lvert_plane1_in
	addu	$2, $8, $0
	ori	$5, $5, 0x2
.Lvert_plane1_in:
	bgez	$9, .Lvert_vy_nonneg
	sh	$9, 2($7)
	subu	$9, $0, $9
.Lvert_vy_nonneg:
	bgez	$14, .Lvert_plane2_in
	or	$2, $2, $9
	ori	$5, $5, 0x4
.Lvert_plane2_in:
	bgez	$6, .Lvert_vz_nonneg
	sh	$6, 6($7)
	subu	$6, $0, $6
.Lvert_vz_nonneg:
	bgez	$4, .Lvert_plane3_in
	or	$2, $2, $6
	ori	$5, $5, 0x8
.Lvert_plane3_in:
	bgez	$13, .Lvert_plane4_in
	sw	$2, 12($7)		/* abs_or_xyz for ClipAndSubmitGouraudPolygon LZCS */
	ori	$5, $5, 0x10
.Lvert_plane4_in:
	bgez	$17, .Lvert_flag_ok
	sw	$15, 8($7)		/* projected SXY2 */
	ori	$5, $5, 0x20
.Lvert_flag_ok:
	mfc2	$8, $9			/* IR1 (view x) */
	mfc2	$9, $10			/* IR2 (view y) */
	mfc2	$6, $11			/* IR3 (view z) */
	cfc2	$17, $31		/* FLAG */
	mfc2	$15, $14		/* SXY2 */
	c2	GTE_MVMVA_LLM_IR_SF1	/* frustum planes 1-2 */
	andi	$2, $8, 0xffff
	andi	$4, $10, 0xffff
	srl	$10, $10, 0x10
	sll	$3, $9, 0x10
	or	$2, $2, $3
	mtc2	$2, $2			/* VXY1 = (vx, vy) */
	mtc2	$6, $3			/* VZ1  = vz */
	mfc2	$12, $9			/* plane 1 signed distance */
	mfc2	$14, $10		/* plane 2 signed distance */
	c2	GTE_MVMVA_LCM_V1_SF1	/* frustum planes 3-4 */
	sh	$5, 4($7)		/* clip_flags */
	mtc2	$4, $0			/* next VXY0 */
	mtc2	$10, $1			/* next VZ0 */
	addiu	$11, $11, 4
	addiu	$7, $7, 16
	lw	$10, 4($11)
	mfc2	$4, $9			/* plane 3 signed distance */
	mfc2	$13, $10		/* plane 4 signed distance */
	c2	GTE_RTPS
	bne	$11, $19, .Lvert_loop
	slt	$5, $6, $18		/* clip bit 0: vz < near_z/2 */

/* Reset GTE TR = 0 and RT = Q12 identity for ClipAndSubmitGouraudPolygon. */
	ctc2	$0, $5			/* TRX */
	ctc2	$0, $6			/* TRY */
	ctc2	$0, $7			/* TRZ */
	addiu	$1, $0, 4096
	ctc2	$1, $0			/* RT11=4096, RT12=0 */
	ctc2	$0, $1			/* RT13=0,    RT21=0 */
	ctc2	$1, $2			/* RT22=4096, RT23=0 */
	ctc2	$0, $3			/* RT31=0,    RT32=0 */
	ctc2	$1, $4			/* RT33=4096 */

/* Triangle pass: packed 3x6-bit vertex indices + sign-bit shade flag per word. */
	lhu	$2, 0($20)		/* vert_count */
	lhu	$3, 2($20)		/* tri_count */
	sll	$2, $2, 0x2
	addiu	$2, $2, 28
	addu	$15, $20, $2		/* tri stream start */
	sll	$3, $3, 0x2
	lw	$2, SP_OT($16)
	addu	$24, $15, $3		/* tri stream end */
	beq	$15, $24, .Lquad_pass
	addiu	$22, $2, 16		/* OT base + 4 buckets bias */
	lw	$5, SP_PRIM_OUT($16)
.Ltri_loop:
	lw	$2, SP_VERT_CACHE($16)
	lw	$4, 0($15)
	nop
	sll	$8, $4, 0x4
	andi	$8, $8, 0x3f0
	addu	$8, $8, $2		/* v0 ptr */
	sra	$7, $4, 0x2
	andi	$7, $7, 0x3f0
	addu	$7, $7, $2		/* v1 ptr */
	sra	$6, $4, 0x8
	andi	$6, $6, 0x3f0
	addu	$6, $6, $2		/* v2 ptr */
	lw	$10, 4($8)		/* (vz0 << 16) | clip0 */
	lw	$11, 4($7)		/* (vz1 << 16) | clip1 */
	lw	$12, 4($6)		/* (vz2 << 16) | clip2 */
	and	$2, $10, $11
	and	$2, $2, $12
	andi	$2, $2, 0x1f
	bne	$2, $0, .Ltri_next	/* trivially outside one frustum plane */
	nop
	lw	$14, 8($8)		/* sxy0 */
	lw	$18, 8($7)		/* sxy1 */
	lw	$19, 8($6)		/* sxy2 */
	or	$9, $10, $11
	or	$9, $9, $12		/* combined clip flags */
	lw	$13, SP_DEPTH_SHIFT($16)
	slt	$2, $10, $11
	beq	$2, $0, .Ltri_maxz_v01
	addu	$3, $10, $0
	addu	$3, $11, $0
.Ltri_maxz_v01:
	slt	$2, $3, $12
	beq	$2, $0, .Ltri_maxz_done
	nop
	addu	$3, $12, $0
.Ltri_maxz_done:
	bgez	$3, .Ltri_z_nonneg
	sra	$3, $3, 0x10
	addu	$3, $0, $0
	sra	$3, $3, 0x10
.Ltri_z_nonneg:
	sllv	$3, $3, $13
	sra	$17, $3, 0xd
	slti	$1, $17, 4096
	bne	$1, $0, .Ltri_ot_clamped
	sll	$17, $17, 0x2
	addiu	$17, $0, 16380
.Ltri_ot_clamped:
	addu	$17, $17, $22		/* OT bucket pointer */
	sra	$4, $4, 0x1f
	srl	$4, $4, 0x8		/* 0x00ffffff or 0x00000000 vertex shade */
	addiu	$13, $0, -1
	lui	$3, 0x3200		/* semi-transparent POLY_G3 code */
	andi	$2, $9, 0x3f
	beq	$2, $0, .Ltri_unclipped
	nop
	sw	$5, SP_PRIM_OUT($16)
	sw	$15, SP_SAVE_FACE($16)
	sw	$24, SP_SAVE_END($16)
	sw	$17, SP_CLIP_BUCKET($16)
	sw	$3, SP_CLIP_CODE($16)
	sw	$4, SP_CLIP_INPUT+12($16)
	sw	$4, SP_CLIP_INPUT+28($16)
	sw	$13, SP_CLIP_INPUT+44($16)
	sw	$14, SP_CLIP_INPUT+8($16)
	sw	$18, SP_CLIP_INPUT+24($16)
	sw	$19, SP_CLIP_INPUT+40($16)
	swl	$10, SP_CLIP_INPUT+5($16)
	sb	$10, SP_CLIP_INPUT+15($16)
	swl	$11, SP_CLIP_INPUT+21($16)
	sb	$11, SP_CLIP_INPUT+31($16)
	swl	$12, SP_CLIP_INPUT+37($16)
	sb	$12, SP_CLIP_INPUT+47($16)
	lw	$2, 0($8)
	lw	$3, 0($7)
	lw	$4, 0($6)
	sw	$2, SP_CLIP_INPUT+0($16)
	sw	$3, SP_CLIP_INPUT+16($16)
	sw	$4, SP_CLIP_INPUT+32($16)
	sw	$8, SP_CLIP_VERTS+0($16)
	sw	$7, SP_CLIP_VERTS+4($16)
	sw	$6, SP_CLIP_VERTS+8($16)
	lh	$2, 12($8)
	lh	$3, 12($7)
	sh	$2, SP_CLIP_INPUT+6($16)
	lh	$2, 12($6)
	sh	$3, SP_CLIP_INPUT+22($16)
	sh	$2, SP_CLIP_INPUT+38($16)
	addu	$4, $16, $0
	jal	ClipAndSubmitGouraudPolygon
	addiu	$5, $0, 3
	lw	$5, SP_PRIM_OUT($16)
	lw	$15, SP_SAVE_FACE($16)
	lw	$24, SP_SAVE_END($16)
	j	.Ltri_emit_tpage
	nop
.Ltri_unclipped:
	lui	$2, 0x600		/* POLY_G3 length = 6 words */
	or	$3, $3, $4
	sw	$2, 0($5)
	sll	$2, $5, 0x8
	sw	$3, 4($5)
	sw	$4, 12($5)
	sw	$13, 20($5)
	sw	$14, 8($5)
	sw	$18, 16($5)
	sw	$19, 24($5)
	lwl	$3, 2($17)
	swl	$2, 2($17)
	swl	$3, 2($5)
	addiu	$5, $5, 28
.Ltri_emit_tpage:
	lui	$2, 0x100		/* DR_TPAGE length = 1 word */
	lui	$3, 0xe100
	ori	$3, $3, 0x240		/* GP0 0xE1000240 (subtractive shadow blend) */
	sw	$2, 0($5)
	sll	$2, $5, 0x8
	sw	$3, 4($5)
	lwl	$3, 2($17)
	swl	$2, 2($17)
	swl	$3, 2($5)
	addiu	$5, $5, 8
.Ltri_next:
	addiu	$15, $15, 4
	bne	$15, $24, .Ltri_loop
	nop
	sw	$5, SP_PRIM_OUT($16)

/* Quad pass: packed 4x6-bit vertex indices + sign-bit shade flag per word. */
.Lquad_pass:
	lhu	$2, 4($20)		/* quad_count */
	nop
	sll	$2, $2, 0x2
	addu	$24, $15, $2		/* quad stream end */
	beq	$15, $24, .Lreturn
	nop
	lw	$6, SP_PRIM_OUT($16)
.Lquad_loop:
	lw	$2, SP_VERT_CACHE($16)
	lw	$4, 0($15)
	nop
	sll	$10, $4, 0x4
	andi	$10, $10, 0x3f0
	addu	$10, $10, $2		/* v0 ptr */
	sra	$9, $4, 0x2
	andi	$9, $9, 0x3f0
	addu	$9, $9, $2		/* v1 ptr */
	sra	$8, $4, 0x8
	andi	$8, $8, 0x3f0
	addu	$8, $8, $2		/* v2 ptr */
	sra	$7, $4, 0xe
	andi	$7, $7, 0x3f0
	addu	$7, $7, $2		/* v3 ptr */
	lw	$11, 4($10)		/* (vz0 << 16) | clip0 */
	lw	$12, 4($9)		/* (vz1 << 16) | clip1 */
	lw	$13, 4($8)		/* (vz2 << 16) | clip2 */
	lw	$14, 4($7)		/* (vz3 << 16) | clip3 */
	and	$3, $11, $12
	and	$2, $13, $14
	and	$2, $3, $2
	andi	$2, $2, 0x1f
	bne	$2, $0, .Lquad_next	/* trivially outside one frustum plane */
	nop
	lw	$18, 8($10)		/* sxy0 */
	lw	$19, 8($9)		/* sxy1 */
	lw	$21, 8($8)		/* sxy2 */
	lw	$20, 8($7)		/* sxy3 */
	or	$2, $11, $12
	or	$3, $13, $14
	or	$25, $2, $3		/* combined clip flags */
	lw	$5, SP_DEPTH_SHIFT($16)
	slt	$2, $11, $12
	beq	$2, $0, .Lquad_maxz_v01
	addu	$3, $11, $0
	addu	$3, $12, $0
.Lquad_maxz_v01:
	slt	$2, $3, $13
	beq	$2, $0, .Lquad_maxz_v2
	slt	$2, $3, $14
	addu	$3, $13, $0
	slt	$2, $3, $14
.Lquad_maxz_v2:
	beq	$2, $0, .Lquad_maxz_done
	nop
	addu	$3, $14, $0
.Lquad_maxz_done:
	bgez	$3, .Lquad_z_nonneg
	sra	$3, $3, 0x10
	addu	$3, $0, $0
	sra	$3, $3, 0x10
.Lquad_z_nonneg:
	sllv	$3, $3, $5
	sra	$17, $3, 0xd
	slti	$1, $17, 4096
	bne	$1, $0, .Lquad_ot_clamped
	sll	$17, $17, 0x2
	addiu	$17, $0, 16380
.Lquad_ot_clamped:
	addu	$17, $17, $22		/* OT bucket pointer */
	sra	$4, $4, 0x1f
	srl	$4, $4, 0x8		/* 0x00ffffff or 0x00000000 vertex shade */
	addiu	$5, $0, -1
	lui	$3, 0x3a00		/* semi-transparent POLY_G4 code */
	andi	$2, $25, 0x3f
	beq	$2, $0, .Lquad_unclipped
	nop
	sw	$6, SP_PRIM_OUT($16)
	sw	$15, SP_SAVE_FACE($16)
	sw	$24, SP_SAVE_END($16)
	sw	$17, SP_CLIP_BUCKET($16)
	sw	$18, SP_CLIP_INPUT+8($16)
	sw	$19, SP_CLIP_INPUT+24($16)
	sw	$21, SP_CLIP_INPUT+40($16)
	sw	$20, SP_CLIP_INPUT+56($16)
	sw	$3, SP_CLIP_CODE($16)
	sw	$4, SP_CLIP_INPUT+12($16)
	sw	$4, SP_CLIP_INPUT+28($16)
	sw	$5, SP_CLIP_INPUT+44($16)
	sw	$5, SP_CLIP_INPUT+60($16)
	swl	$11, SP_CLIP_INPUT+5($16)
	sb	$11, SP_CLIP_INPUT+15($16)
	swl	$12, SP_CLIP_INPUT+21($16)
	sb	$12, SP_CLIP_INPUT+31($16)
	swl	$13, SP_CLIP_INPUT+37($16)
	sb	$13, SP_CLIP_INPUT+47($16)
	swl	$14, SP_CLIP_INPUT+53($16)
	sb	$14, SP_CLIP_INPUT+63($16)
	lw	$2, 0($10)
	lw	$3, 0($9)
	lw	$4, 0($8)
	lw	$5, 0($7)
	sw	$2, SP_CLIP_INPUT+0($16)
	sw	$3, SP_CLIP_INPUT+16($16)
	sw	$4, SP_CLIP_INPUT+32($16)
	sw	$5, SP_CLIP_INPUT+48($16)
	sw	$10, SP_CLIP_VERTS+0($16)
	sw	$9, SP_CLIP_VERTS+4($16)
	sw	$8, SP_CLIP_VERTS+8($16)
	sw	$7, SP_CLIP_VERTS+12($16)
	lh	$2, 12($10)
	lh	$3, 12($9)
	sh	$2, SP_CLIP_INPUT+6($16)
	lh	$4, 12($8)
	sh	$3, SP_CLIP_INPUT+22($16)
	lh	$2, 12($7)
	sh	$4, SP_CLIP_INPUT+38($16)
	sh	$2, SP_CLIP_INPUT+54($16)
	addu	$4, $16, $0
	jal	ClipAndSubmitGouraudPolygon
	addiu	$5, $0, 4
	lw	$6, SP_PRIM_OUT($16)
	lw	$15, SP_SAVE_FACE($16)
	lw	$24, SP_SAVE_END($16)
	j	.Lquad_emit_tpage
	nop
.Lquad_unclipped:
	lui	$2, 0x800		/* POLY_G4 length = 8 words */
	or	$3, $3, $4
	sw	$2, 0($6)
	sll	$2, $6, 0x8
	sw	$3, 4($6)
	sw	$18, 8($6)
	sw	$4, 12($6)
	sw	$19, 16($6)
	sw	$5, 20($6)
	sw	$20, 24($6)
	sw	$5, 28($6)
	sw	$21, 32($6)
	lwl	$3, 2($17)
	swl	$2, 2($17)
	swl	$3, 2($6)
	addiu	$6, $6, 36
.Lquad_emit_tpage:
	lui	$2, 0x100		/* DR_TPAGE length = 1 word */
	lui	$3, 0xe100
	ori	$3, $3, 0x240		/* GP0 0xE1000240 (subtractive shadow blend) */
	sw	$2, 0($6)
	sll	$2, $6, 0x8
	sw	$3, 4($6)
	lwl	$3, 2($17)
	swl	$2, 2($17)
	swl	$3, 2($6)
	addiu	$6, $6, 8
.Lquad_next:
	addiu	$15, $15, 4
	bne	$15, $24, .Lquad_loop
	nop
	sw	$6, SP_PRIM_OUT($16)
.Lreturn:
	lw	$31, 1084($sp)
	lw	$22, 1080($sp)
	lw	$21, 1076($sp)
	lw	$20, 1072($sp)
	lw	$19, 1068($sp)
	lw	$18, 1064($sp)
	lw	$17, 1060($sp)
	lw	$16, 1056($sp)
	jr	$31
	addiu	$sp, $sp, 1088
	.set	at
	.set	reorder
	.end	render_vehicle_model_with_clip_parameters
