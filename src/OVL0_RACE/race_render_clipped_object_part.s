/* Hand-written COP2/GTE Scratchpad (0x1f800000) clipped trackside object
 * renderer. Projects all part vertices into a 16 KiB stack cache with 6-bit
 * frustum clip flags, resets GTE RT/TR to identity/zero, and renders eight
 * primitive passes (F3, F4, G3, G4, FT3, FT4, GT3, GT4) with 3D backface
 * culling for overflowed vertices, polygon clipping via clip_and_emit_polygon
 * / ClipAndSubmitGouraudPolygon, and 6-level clipped affine midpoint
 * subdivision with LZCS vertex rescaling in Scratchpad 0x1f8000e8..0x1f800387.
 *
 * Uses numeric GPRs ($0-$31, $sp) and numeric COP2 registers ($0-$31);
 * COP2 $0 (VXY0 / RT11_RT12) is distinct from GPR $0 (zero). */

	.text
	.align	2

/* GTE COP2 command encodings (c2 <imm25>). */
	.equ	GTE_RTPS,		0x180001	/* cmd=0x01 sf=1 lm=0: single-vertex perspective */
	.equ	GTE_NCLIP,		0x1400006	/* cmd=0x06 sf=0 lm=0: 2D normal-clip cross product */
	.equ	GTE_OP,			0x170000c	/* cmd=0x0c sf=0 lm=0: unshifted 3D outer product */
	.equ	GTE_DPCS,		0x780010	/* cmd=0x10 sf=1 lm=0: single-color depth cue */
	.equ	GTE_DPCT,		0xf8002a	/* cmd=0x2a sf=1 lm=0: triple-color depth cue */
	.equ	GTE_MVMVA_LLM_IR_SF1,	0x4be012	/* cmd=0x12 sf=1 mx=LLM v=IR cv=NONE: frustum planes 1-2 */
	.equ	GTE_MVMVA_LCM_V1_SF1,	0x4ce012	/* cmd=0x12 sf=1 mx=LCM v=V1 cv=NONE: frustum planes 3-4 */
	.equ	GTE_MVMVA_RT_V0_SF0,	0x406012	/* cmd=0x12 sf=0 mx=RT v=V0 cv=NONE: 3D quad dot product */
	.equ	GTE_MVMVA_RT_V1_SF0,	0x40e012	/* cmd=0x12 sf=0 mx=RT v=V1 cv=NONE: 3D quad dot product */

/* Scratchpad (0x1f800000) layout shared with race_course_render.c and clippers. */
	.equ	SP_BASE_HI,		0x1f80
	.equ	SP_WIDTH,		94
	.equ	SP_HEIGHT,		96
	.equ	SP_NEAR_Z,		98
	.equ	SP_OT,			100
	.equ	SP_PRIM_OUT,		104
	.equ	SP_PRIM_LIMIT,		108
	.equ	SP_VERT_CACHE,		112
	.equ	SP_DEPTH_SHIFT,		152
	.equ	SP_CLIP_BUCKET,		156
	.equ	SP_CLIP_CODE,		160
	.equ	SP_CLIP_TEX,		164
	.equ	SP_CLIP_INPUT,		168
	.equ	SP_SUBDIV_STACK,	232
	.equ	SP_SUBDIV_FRAME_SIZE,	96
	.equ	SP_SUBDIV_LAST_FRAME,	SP_SUBDIV_STACK + 6 * SP_SUBDIV_FRAME_SIZE
	.equ	SP_SUBDIV_FIRST,	904
	.equ	SP_SUBDIV_LAST,		908
	.equ	SP_SUBDIV_TAG,		912
	.equ	SP_SUBDIV_MAX_AREA,	916
	.equ	SP_RENDER_MODE,		932
	.equ	SP_SAVE_FACE,		936
	.equ	SP_SAVE_END,		940
	.equ	SP_PREFETCH_W0,		944

/* race_render_clipped_object_part(const void *part)
 *   In:        $4 (a0) = trackside object LOD part header (vertex table ptr
 *                        @ +0; F3..GT4 stream ptrs @ +4..+32; u16 vert_count
 *                        @ +44; u16 counts @ +48..+62); Scratchpad camera,
 *                        frustum, OT, prim, depth-shift, and COP2 RT/TR/LLM/
 *                        LCM/fog state loaded by caller
 *   Out:       updates SP_PRIM_OUT and links clipped/subdivided primitives
 *              into SP_OT
 *   Clobbers:  $1-$15, $24-$25, hi/lo; Scratchpad SP_VERT_CACHE and clip/
 *              subdivision workspace (156..944); COP2 RT reset to Q12 identity
 *              (4096), TR zeroed, COP2 data V0-V1/RGBC/IR0-IR3/SXY0-SXYP/
 *              RGB0-RGB2/MAC0-MAC3/LZCS/LZCR and ctrl FLAG
 *   Preserves: $16-$23, $28-$31 */
	.globl	race_render_clipped_object_part
	.ent	race_render_clipped_object_part
race_render_clipped_object_part:
.set noreorder
.set noat
	addiu $sp, $sp, -16448
	sw $21, 16436($sp)
	addu $21, $4, $0
	sw $31, 16444($sp)
	sw $22, 16440($sp)
	sw $20, 16432($sp)
	sw $19, 16428($sp)
	sw $18, 16424($sp)
	sw $17, 16420($sp)
	sw $16, 16416($sp)
	lhu $2, 44($21)
	nop
	beq $2, $0, .Lreturn
	addiu $7, $sp, 16
	lw $10, 0($21)
	addiu $2, $sp, 32
	lui $1, SP_BASE_HI
	sw $2, SP_VERT_CACHE($1)
	lhu $2, 44($21)
	addiu $17, $0, 1
	sll $2, $2, 0x3
	addu $2, $10, $2
	addiu $16, $2, 8
	lwc2 $0, 0($10)
	lwc2 $1, 4($10)
	lw $13, 12($10)
	c2 GTE_RTPS
/* Pipelined vertex transform loop: stores view XYZ, abs-OR, SXY, and 6-bit frustum clip mask. */
.Lvert_loop:
	bgez $8, .Lvert_vx_nonneg
	sh $8, 0($7)
	subu $8, $0, $8
.Lvert_vx_nonneg:
	bgez $3, .Lvert_plane1_in
	addu $2, $8, $0
	ori $5, $5, 0x2
.Lvert_plane1_in:
	bgez $9, .Lvert_vy_nonneg
	sh $9, 2($7)
	subu $9, $0, $9
.Lvert_vy_nonneg:
	bgez $12, .Lvert_plane2_in
	or $2, $2, $9
	ori $5, $5, 0x4
.Lvert_plane2_in:
	bgez $6, .Lvert_vz_nonneg
	sh $6, 6($7)
	subu $6, $0, $6
.Lvert_vz_nonneg:
	bgez $4, .Lvert_plane3_in
	or $2, $2, $6
	ori $5, $5, 0x8
.Lvert_plane3_in:
	bgez $11, .Lvert_plane4_in
	sw $2, 12($7)
	ori $5, $5, 0x10
.Lvert_plane4_in:
	bgez $15, .Lvert_flag_ok
	sw $14, 8($7)
	ori $5, $5, 0x20
.Lvert_flag_ok:
	mfc2 $8, $9
	mfc2 $9, $10
	mfc2 $6, $11
	cfc2 $15, $31
	mfc2 $14, $14
	c2 GTE_MVMVA_LLM_IR_SF1
	andi $2, $8, 0xffff
	lw $4, 8($10)
	sll $3, $9, 0x10
	or $2, $2, $3
	mtc2 $2, $2
	mtc2 $6, $3
	mfc2 $3, $9
	mfc2 $12, $10
	c2 GTE_MVMVA_LCM_V1_SF1
	sh $5, 4($7)
	mtc2 $4, $0
	mtc2 $13, $1
	addiu $10, $10, 8
	addiu $7, $7, 16
	lw $13, 12($10)
	mfc2 $4, $9
	mfc2 $11, $10
	c2 GTE_RTPS
	bne $10, $16, .Lvert_loop
	slt $5, $6, $17
/* Reset GTE TR = 0 and RT = Q12 identity for clip helpers and subdivision. */
	ctc2 $0, $5
	ctc2 $0, $6
	ctc2 $0, $7
	addiu $1, $0, 4096
	ctc2 $1, $0
	ctc2 $0, $1
	ctc2 $1, $2
	ctc2 $0, $3
	ctc2 $1, $4
/* Pass 1: clipped flat-shaded untextured triangles (F3). */
	lhu $3, 48($21)
	lw $17, 4($21)
	beq $3, $0, .Lf4_pass
	lui $16, SP_BASE_HI
	lw $11, SP_PRIM_OUT($16)
	sll $2, $3, 0x1
	addu $2, $2, $3
	sll $2, $2, 0x2
	addu $18, $17, $2
.Lf3_loop:
	lw $2, SP_VERT_CACHE($16)
	lw $13, 0($17)
	lw $12, 4($17)
	sll $7, $13, 0x4
	andi $7, $7, 0x3ff0
	addu $7, $7, $2
	sra $6, $13, 0x6
	andi $6, $6, 0x3ff0
	addu $6, $6, $2
	sra $5, $13, 0x10
	andi $5, $5, 0x3ff0
	addu $5, $5, $2
	lw $8, 4($7)
	lw $9, 4($6)
	lw $10, 4($5)
	sw $7, SP_SUBDIV_STACK($16)
	sw $6, SP_SUBDIV_STACK+4($16)
	sw $5, SP_SUBDIV_STACK+8($16)
	swl $8, SP_CLIP_INPUT+5($16)
	sb $8, SP_CLIP_INPUT+15($16)
	swl $9, SP_CLIP_INPUT+21($16)
	sb $9, SP_CLIP_INPUT+31($16)
	swl $10, SP_CLIP_INPUT+37($16)
	sb $10, SP_CLIP_INPUT+47($16)
	and $2, $8, $9
	and $2, $2, $10
	andi $2, $2, 0x1f
	bne $2, $0, .Lf3_next
	nop
	lw $3, 8($7)
	lw $4, 8($6)
	lw $2, 8($5)
	mtc2 $3, $12
	mtc2 $2, $13
	mtc2 $4, $14
	or $14, $8, $9
	or $14, $14, $10
	c2 GTE_NCLIP
	lw $15, SP_OT($16)
	lw $2, SP_RENDER_MODE($16)
	addiu $2, $0, 1024
	and $2, $12, $2
	mfc2 $3, $24
	andi $12, $14, 0x20
	addiu $4, $12, -32
	or $2, $3, $12
	beq $2, $0, .Lf3_next
	nop
	and $2, $3, $13
	and $2, $2, $4
	bltz $2, .Lf3_next
	nop
	lw $2, SP_DEPTH_SHIFT($16)
	srl $4, $13, 0x1e
	andi $4, $4, 0x1
	slt $1, $8, $9
	bne $1, $4, .Lf3_z_v01
	addu $3, $8, $0
	addu $3, $9, $0
.Lf3_z_v01:
	slt $1, $3, $10
	bne $1, $4, .Lf3_z_done
	sra $3, $3, 0x10
	sra $3, $10, 0x10
.Lf3_z_done:
	sllv $3, $3, $2
	sra $3, $3, 0xd
	subu $4, $0, $4
	bgez $3, .Lf3_z_nonneg
	andi $4, $4, 0x60
	addu $3, $0, $0
.Lf3_z_nonneg:
	addu $3, $3, $4
	slti $9, $3, 4096
	bne $9, $0, .Lf3_ot_clamped
	sll $3, $3, 0x2
	addiu $3, $0, 16380
.Lf3_ot_clamped:
	addu $9, $15, $3
	addiu $2, $0, 0
	lw $3, 8($17)
	mtc2 $2, $8
	mtc2 $3, $6
	nop
	nop
	c2 GTE_DPCS
	lw $2, 0($7)
	lw $3, 0($6)
	lw $4, 0($5)
	sw $2, SP_CLIP_INPUT($16)
	sw $3, SP_CLIP_INPUT+16($16)
	sw $4, SP_CLIP_INPUT+32($16)
	beq $12, $0, .Lf3_clip_check
	andi $2, $14, 0x3f
	bgez $13, .Lf3_clip_check
	nop
	lh $3, SP_CLIP_INPUT+16($16)
	lh $7, SP_CLIP_INPUT+18($16)
	ctc2 $3, $0
	lh $8, SP_CLIP_INPUT+20($16)
	ctc2 $7, $2
	lh $2, SP_CLIP_INPUT+32($16)
	ctc2 $8, $4
	lh $3, SP_CLIP_INPUT+34($16)
	mtc2 $2, $9
	lh $2, SP_CLIP_INPUT+36($16)
	mtc2 $3, $10
	mtc2 $2, $11
	lh $2, SP_CLIP_INPUT($16)
	lh $5, SP_CLIP_INPUT+2($16)
	c2 GTE_OP
	lh $6, SP_CLIP_INPUT+4($16)
	mfc2 $3, $25
	mfc2 $7, $26
	mult $2, $3
	mflo $4
	mfhi $3
	mfc2 $8, $27
	addiu $2, $0, 4096
	mult $5, $7
	ctc2 $2, $0
	ctc2 $2, $2
	ctc2 $2, $4
	mflo $2
	mfhi $5
	addu $4, $4, $2
	sltu $2, $4, $2
	mult $6, $8
	addu $3, $3, $5
	addu $3, $3, $2
	mflo $2
	mfhi $5
	addu $4, $4, $2
	sltu $2, $4, $2
	addu $3, $3, $5
	addu $3, $3, $2
	bgez $3, .Lf3_next
	andi $2, $14, 0x3f
.Lf3_clip_check:
	beq $2, $0, .Lf3_emit
	nop
	sw $11, SP_PRIM_OUT($16)
	sw $9, SP_CLIP_BUCKET($16)
	swc2 $22, SP_CLIP_CODE($16)
	lw $7, SP_SUBDIV_STACK($16)
	lw $6, SP_SUBDIV_STACK+4($16)
	lw $5, SP_SUBDIV_STACK+8($16)
	lh $2, 12($7)
	lh $3, 12($6)
	sh $2, SP_CLIP_INPUT+6($16)
	lh $2, 12($5)
	sh $3, SP_CLIP_INPUT+22($16)
	sh $2, SP_CLIP_INPUT+38($16)
	swc2 $12, SP_CLIP_INPUT+8($16)
	swc2 $13, SP_CLIP_INPUT+40($16)
	swc2 $14, SP_CLIP_INPUT+24($16)
	addu $4, $16, $0
	jal clip_and_emit_polygon
	addiu $5, $0, 3
	lw $11, SP_PRIM_OUT($16)
	lw $3, SP_PRIM_LIMIT($16)
	nop
	sltu $2, $11, $3
	bne $2, $0, .Lf3_next
	nop
	j .Lf4_pass
	sw $11, SP_PRIM_OUT($16)
.Lf3_emit:
	lw $3, SP_PRIM_LIMIT($16)
	lwl $2, 2($9)
	swc2 $22, 4($11)
	sltu $5, $3, $11
	swc2 $12, 8($11)
	swc2 $13, 16($11)
	swc2 $14, 12($11)
	lui $3, 0x400
	sll $4, $11, 0x8
	srl $2, $2, 0x8
	or $2, $2, $3
	sw $2, 0($11)
	addiu $11, $11, 20
	bne $5, $0, .Lf3_save_prim
	swl $4, 2($9)
.Lf3_next:
	addiu $17, $17, 12
	bne $17, $18, .Lf3_loop
	nop
.Lf3_save_prim:
	sw $11, SP_PRIM_OUT($16)
/* Pass 2: clipped flat-shaded untextured quads (F4). */
.Lf4_pass:
	lhu $3, 50($21)
	lw $19, 8($21)
	beq $3, $0, .Lg3_pass
	lui $16, SP_BASE_HI
	lw $15, SP_PRIM_OUT($16)
	lw $5, 0($19)
	sll $2, $3, 0x1
	addu $2, $2, $3
	sll $2, $2, 0x2
	addu $2, $19, $2
	sw $5, SP_PREFETCH_W0($16)
	sw $2, SP_SAVE_END($16)
.Lf4_loop:
	lw $4, SP_VERT_CACHE($16)
	lw $17, SP_PREFETCH_W0($16)
	lw $5, 12($19)
	sll $10, $17, 0x4
	andi $10, $10, 0x3ff0
	addu $10, $10, $4
	sw $10, SP_SUBDIV_STACK($16)
	sra $12, $17, 0x6
	lw $18, 4($19)
	sw $5, SP_PREFETCH_W0($16)
	andi $12, $12, 0x3ff0
	addu $12, $12, $4
	sw $12, SP_SUBDIV_STACK+4($16)
	sra $13, $17, 0x10
	lw $3, 4($10)
	andi $13, $13, 0x3ff0
	addu $13, $13, $4
	sw $13, SP_SUBDIV_STACK+8($16)
	sll $14, $18, 0x4
	andi $14, $14, 0x3ff0
	lw $2, 4($12)
	swl $3, SP_CLIP_INPUT+5($16)
	sb $3, SP_CLIP_INPUT+15($16)
	addu $14, $14, $4
	sw $14, SP_SUBDIV_STACK+12($16)
	srl $8, $17, 0x1e
	lw $9, 4($13)
	swl $2, SP_CLIP_INPUT+21($16)
	sb $2, SP_CLIP_INPUT+31($16)
	and $4, $3, $2
	or $5, $3, $2
	andi $8, $8, 0x1
	lw $11, 4($14)
	swl $9, SP_CLIP_INPUT+37($16)
	sb $9, SP_CLIP_INPUT+47($16)
	slt $1, $3, $2
	bne $1, $8, .Lf4_z_v01
	addu $6, $3, $0
	addu $6, $2, $0
.Lf4_z_v01:
	lw $7, 8($19)
	swl $11, SP_CLIP_INPUT+53($16)
	sb $11, SP_CLIP_INPUT+63($16)
	and $2, $9, $11
	or $3, $9, $11
	lw $24, 8($10)
	mtc2 $7, $6
	and $2, $4, $2
	andi $2, $2, 0x1f
	bne $2, $0, .Lf4_next
	or $25, $5, $3
	lw $20, 8($12)
	mtc2 $24, $14
	addiu $2, $0, 1024
	slt $1, $6, $9
	bne $1, $8, .Lf4_z_v02
	and $2, $18, $2
	addu $6, $9, $0
.Lf4_z_v02:
	slt $1, $6, $11
	lw $3, SP_DEPTH_SHIFT($16)
	lw $2, SP_RENDER_MODE($16)
	lw $5, 8($13)
	mtc2 $20, $12
	sw $20, SP_CLIP_INPUT+24($16)
	bne $1, $8, .Lf4_z_done
	sra $6, $6, 0x10
	sra $6, $11, 0x10
.Lf4_z_done:
	sllv $6, $6, $3
	sra $6, $6, 0xd
	subu $8, $0, $8
	bgez $6, .Lf4_z_nonneg
	andi $8, $8, 0x60
	addu $6, $0, $0
.Lf4_z_nonneg:
	addu $6, $6, $8
	lw $4, 8($14)
	mtc2 $5, $13
	slti $11, $6, 4096
	bne $11, $0, .Lf4_ot_clamped
	sll $6, $6, 0x2
	addiu $6, $0, 16380
.Lf4_ot_clamped:
	c2 GTE_NCLIP
	lw $2, SP_OT($16)
	lw $18, 0($10)
	addu $11, $2, $6
	addiu $3, $0, 0
	mfc2 $2, $24
	mtc2 $4, $15
	subu $2, $0, $2
	addiu $9, $2, -1
	c2 GTE_NCLIP
	lw $10, 0($12)
	mtc2 $3, $8
	sw $24, SP_CLIP_INPUT+8($16)
	sw $5, SP_CLIP_INPUT+40($16)
	sw $4, SP_CLIP_INPUT+56($16)
	mfc2 $3, $24
	lw $8, 0($13)
	c2 GTE_DPCS
	or $2, $2, $3
	andi $4, $25, 0x20
	or $2, $2, $4
	addiu $5, $4, -32
	lw $6, 0($14)
	beq $2, $0, .Lf4_next
	addiu $3, $3, -1
	mfc2 $7, $22
	and $2, $9, $3
	and $2, $2, $17
	and $2, $2, $5
	bltz $2, .Lf4_next
	nop
	sw $18, SP_CLIP_INPUT($16)
	sw $10, SP_CLIP_INPUT+16($16)
	sw $8, SP_CLIP_INPUT+32($16)
	sw $6, SP_CLIP_INPUT+48($16)
	beq $4, $0, .Lf4_clip_check
	andi $2, $25, 0x3f
	bgez $17, .Lf4_clip_check
	nop
	lh $2, SP_CLIP_INPUT+16($16)
	lh $3, SP_CLIP_INPUT+18($16)
	ctc2 $2, $0
	lh $2, SP_CLIP_INPUT+20($16)
	ctc2 $3, $2
	lh $3, SP_CLIP_INPUT+48($16)
	ctc2 $2, $4
	lh $4, SP_CLIP_INPUT+50($16)
	mtc2 $3, $9
	lh $2, SP_CLIP_INPUT+52($16)
	mtc2 $4, $10
	mtc2 $2, $11
	lwc2 $0, SP_CLIP_INPUT($16)
	lwc2 $1, SP_CLIP_INPUT+4($16)
	c2 GTE_OP
	lwc2 $2, SP_CLIP_INPUT+32($16)
	lwc2 $3, SP_CLIP_INPUT+36($16)
	mfc2 $2, $25
	mfc2 $3, $26
	mfc2 $4, $27
	sra $6, $2, 0x18
	andi $6, $6, 0xffff
	sra $5, $3, 0x18
	sll $5, $5, 0x10
	or $6, $6, $5
	ctc2 $6, $0
	sra $6, $4, 0x18
	andi $6, $6, 0xffff
	sra $5, $2, 0xc
	andi $5, $5, 0xfff
	sll $5, $5, 0x10
	or $6, $6, $5
	ctc2 $6, $1
	sra $6, $3, 0xc
	andi $6, $6, 0xfff
	sra $5, $4, 0xc
	andi $5, $5, 0xfff
	sll $5, $5, 0x10
	or $6, $6, $5
	ctc2 $6, $2
	andi $6, $2, 0xfff
	andi $5, $3, 0xfff
	sll $5, $5, 0x10
	or $6, $6, $5
	ctc2 $6, $3
	andi $6, $4, 0xfff
	ctc2 $6, $4
	c2 GTE_MVMVA_RT_V0_SF0
	mfc2 $4, $27
	mfc2 $2, $26
	mfc2 $5, $25
	c2 GTE_MVMVA_RT_V1_SF0
	sra $4, $4, 0xc
	addu $2, $2, $4
	sra $2, $2, 0xc
	addu $3, $5, $2
	mfc2 $4, $27
	mfc2 $2, $26
	mfc2 $5, $25
	sra $4, $4, 0xc
	addu $2, $2, $4
	sra $2, $2, 0xc
	addu $2, $5, $2
	subu $2, $0, $2
	addiu $1, $0, 4096
	ctc2 $1, $0
	ctc2 $0, $1
	ctc2 $1, $2
	ctc2 $0, $3
	ctc2 $1, $4
	or $3, $3, $2
	bgez $3, .Lf4_next
	andi $2, $25, 0x3f
.Lf4_clip_check:
	beq $2, $0, .Lf4_emit
	nop
	sw $15, SP_PRIM_OUT($16)
	sw $11, SP_CLIP_BUCKET($16)
	swc2 $22, SP_CLIP_CODE($16)
	lw $10, SP_SUBDIV_STACK($16)
	lw $12, SP_SUBDIV_STACK+4($16)
	lw $13, SP_SUBDIV_STACK+8($16)
	lw $14, SP_SUBDIV_STACK+12($16)
	lh $2, 12($10)
	lh $3, 12($12)
	sh $2, SP_CLIP_INPUT+6($16)
	lh $4, 12($13)
	sh $3, SP_CLIP_INPUT+22($16)
	lh $2, 12($14)
	sh $4, SP_CLIP_INPUT+38($16)
	sh $2, SP_CLIP_INPUT+54($16)
	addu $4, $16, $0
	jal clip_and_emit_polygon
	addiu $5, $0, 4
	lw $15, SP_PRIM_OUT($16)
	lw $3, SP_PRIM_LIMIT($16)
	nop
	sltu $2, $15, $3
	bne $2, $0, .Lf4_next
	nop
	j .Lg3_pass
	sw $15, SP_PRIM_OUT($16)
.Lf4_emit:
	lw $3, SP_PRIM_LIMIT($16)
	lwl $2, 2($11)
	swc2 $22, 4($15)
	sltu $4, $3, $15
	lui $3, 0x500
	swc2 $12, 20($15)
	swc2 $13, 8($15)
	srl $2, $2, 0x8
	sw $20, 12($15)
	or $2, $2, $3
	swc2 $14, 16($15)
	sll $3, $15, 0x8
	sw $2, 0($15)
	addiu $15, $15, 24
	bne $4, $0, .Lf4_save_prim
	swl $3, 2($11)
.Lf4_next:
	lw $2, SP_SAVE_END($16)
	addiu $19, $19, 12
	bne $19, $2, .Lf4_loop
	nop
.Lf4_save_prim:
	sw $15, SP_PRIM_OUT($16)
/* Pass 3: clipped Gouraud-shaded untextured triangles (G3). */
.Lg3_pass:
	lhu $3, 52($21)
	lw $17, 12($21)
	beq $3, $0, .Lg4_pass
	lui $16, SP_BASE_HI
	lw $11, SP_PRIM_OUT($16)
	sll $2, $3, 0x2
	addu $2, $2, $3
	sll $2, $2, 0x2
	addu $18, $17, $2
.Lg3_loop:
	lw $2, SP_VERT_CACHE($16)
	lw $12, 0($17)
	lw $13, 4($17)
	sll $8, $12, 0x4
	andi $8, $8, 0x3ff0
	addu $8, $8, $2
	sra $7, $12, 0x6
	andi $7, $7, 0x3ff0
	addu $7, $7, $2
	sra $6, $12, 0x10
	andi $6, $6, 0x3ff0
	addu $6, $6, $2
	lw $5, 4($8)
	lw $9, 4($7)
	lw $10, 4($6)
	sw $8, SP_SUBDIV_STACK($16)
	sw $7, SP_SUBDIV_STACK+4($16)
	sw $6, SP_SUBDIV_STACK+8($16)
	swl $5, SP_CLIP_INPUT+5($16)
	sb $5, SP_CLIP_INPUT+15($16)
	swl $9, SP_CLIP_INPUT+21($16)
	sb $9, SP_CLIP_INPUT+31($16)
	swl $10, SP_CLIP_INPUT+37($16)
	sb $10, SP_CLIP_INPUT+47($16)
	and $2, $5, $9
	and $2, $2, $10
	andi $2, $2, 0x1f
	bne $2, $0, .Lg3_next
	nop
	lw $3, 8($8)
	lw $4, 8($7)
	lw $2, 8($6)
	mtc2 $3, $12
	mtc2 $2, $13
	mtc2 $4, $14
	or $14, $5, $9
	or $14, $14, $10
	c2 GTE_NCLIP
	lw $15, SP_OT($16)
	lw $2, SP_RENDER_MODE($16)
	addiu $2, $0, 1024
	and $2, $13, $2
	mfc2 $3, $24
	andi $13, $14, 0x20
	addiu $4, $13, -32
	or $2, $3, $13
	beq $2, $0, .Lg3_next
	nop
	and $2, $3, $12
	and $2, $2, $4
	bltz $2, .Lg3_next
	nop
	lw $2, SP_DEPTH_SHIFT($16)
	srl $4, $12, 0x1e
	andi $4, $4, 0x1
	slt $1, $5, $9
	bne $1, $4, .Lg3_z_v01
	addu $3, $5, $0
	addu $3, $9, $0
.Lg3_z_v01:
	slt $1, $3, $10
	bne $1, $4, .Lg3_z_done
	sra $3, $3, 0x10
	sra $3, $10, 0x10
.Lg3_z_done:
	sllv $3, $3, $2
	sra $3, $3, 0xd
	subu $4, $0, $4
	bgez $3, .Lg3_z_nonneg
	andi $4, $4, 0x60
	addu $3, $0, $0
.Lg3_z_nonneg:
	addu $3, $3, $4
	slti $9, $3, 4096
	bne $9, $0, .Lg3_ot_clamped
	sll $3, $3, 0x2
	addiu $3, $0, 16380
.Lg3_ot_clamped:
	addu $9, $15, $3
	addiu $2, $0, 0
	lw $5, 8($17)
	lw $3, 12($17)
	lw $4, 16($17)
	mtc2 $2, $8
	mtc2 $5, $6
	mtc2 $5, $20
	mtc2 $3, $21
	mtc2 $4, $22
	nop
	nop
	c2 GTE_DPCT
	mfc2 $5, $22
	lw $2, 0($8)
	lw $3, 0($7)
	lw $4, 0($6)
	sw $2, SP_CLIP_INPUT($16)
	sw $3, SP_CLIP_INPUT+16($16)
	sw $4, SP_CLIP_INPUT+32($16)
	beq $13, $0, .Lg3_clip_check
	andi $2, $14, 0x3f
	bgez $12, .Lg3_clip_check
	nop
	lh $3, SP_CLIP_INPUT+16($16)
	lh $7, SP_CLIP_INPUT+18($16)
	ctc2 $3, $0
	lh $8, SP_CLIP_INPUT+20($16)
	ctc2 $7, $2
	lh $2, SP_CLIP_INPUT+32($16)
	ctc2 $8, $4
	lh $3, SP_CLIP_INPUT+34($16)
	mtc2 $2, $9
	lh $2, SP_CLIP_INPUT+36($16)
	mtc2 $3, $10
	mtc2 $2, $11
	lh $2, SP_CLIP_INPUT($16)
	lh $5, SP_CLIP_INPUT+2($16)
	c2 GTE_OP
	lh $6, SP_CLIP_INPUT+4($16)
	mfc2 $3, $25
	mfc2 $7, $26
	mult $2, $3
	mflo $4
	mfhi $3
	mfc2 $8, $27
	addiu $2, $0, 4096
	mult $5, $7
	ctc2 $2, $0
	ctc2 $2, $2
	ctc2 $2, $4
	mflo $2
	mfhi $5
	addu $4, $4, $2
	sltu $2, $4, $2
	mult $6, $8
	addu $3, $3, $5
	addu $3, $3, $2
	mflo $2
	mfhi $5
	addu $4, $4, $2
	sltu $2, $4, $2
	addu $3, $3, $5
	addu $3, $3, $2
	bgez $3, .Lg3_next
	andi $2, $14, 0x3f
.Lg3_clip_check:
	beq $2, $0, .Lg3_emit
	nop
	sw $11, SP_PRIM_OUT($16)
	sw $9, SP_CLIP_BUCKET($16)
	swc2 $20, SP_CLIP_CODE($16)
	swc2 $20, SP_CLIP_INPUT+12($16)
	swc2 $21, SP_CLIP_INPUT+28($16)
	swc2 $22, SP_CLIP_INPUT+44($16)
	lw $8, SP_SUBDIV_STACK($16)
	lw $7, SP_SUBDIV_STACK+4($16)
	lw $6, SP_SUBDIV_STACK+8($16)
	lh $2, 12($8)
	lh $3, 12($7)
	sh $2, SP_CLIP_INPUT+6($16)
	lh $2, 12($6)
	sh $3, SP_CLIP_INPUT+22($16)
	sh $2, SP_CLIP_INPUT+38($16)
	swc2 $12, SP_CLIP_INPUT+8($16)
	swc2 $13, SP_CLIP_INPUT+40($16)
	swc2 $14, SP_CLIP_INPUT+24($16)
	addu $4, $16, $0
	jal ClipAndSubmitGouraudPolygon
	addiu $5, $0, 3
	lw $11, SP_PRIM_OUT($16)
	lw $3, SP_PRIM_LIMIT($16)
	nop
	sltu $2, $11, $3
	bne $2, $0, .Lg3_next
	nop
	j .Lg4_pass
	sw $11, SP_PRIM_OUT($16)
.Lg3_emit:
	lw $3, SP_PRIM_LIMIT($16)
	lwl $2, 2($9)
	swc2 $20, 4($11)
	swc2 $21, 12($11)
	swc2 $22, 20($11)
	sltu $5, $3, $11
	swc2 $12, 8($11)
	swc2 $13, 24($11)
	swc2 $14, 16($11)
	lui $3, 0x600
	sll $4, $11, 0x8
	srl $2, $2, 0x8
	or $2, $2, $3
	sw $2, 0($11)
	addiu $11, $11, 28
	bne $5, $0, .Lg3_save_prim
	swl $4, 2($9)
.Lg3_next:
	addiu $17, $17, 20
	bne $17, $18, .Lg3_loop
	nop
.Lg3_save_prim:
	sw $11, SP_PRIM_OUT($16)
/* Pass 4: clipped Gouraud-shaded untextured quads (G4). */
.Lg4_pass:
	lhu $3, 54($21)
	lw $18, 16($21)
	beq $3, $0, .Lft3_pass
	lui $16, SP_BASE_HI
	lw $14, SP_PRIM_OUT($16)
	lw $5, 0($18)
	sll $2, $3, 0x1
	addu $2, $2, $3
	sll $2, $2, 0x3
	addu $2, $18, $2
	sw $5, SP_PREFETCH_W0($16)
	sw $2, SP_SAVE_END($16)
.Lg4_loop:
	lw $4, SP_VERT_CACHE($16)
	lw $17, SP_PREFETCH_W0($16)
	lw $5, 24($18)
	sll $9, $17, 0x4
	andi $9, $9, 0x3ff0
	addu $9, $9, $4
	sw $9, SP_SUBDIV_STACK($16)
	sra $12, $17, 0x6
	lw $24, 4($18)
	sw $5, SP_PREFETCH_W0($16)
	andi $12, $12, 0x3ff0
	addu $12, $12, $4
	sw $12, SP_SUBDIV_STACK+4($16)
	sra $13, $17, 0x10
	lw $3, 4($9)
	andi $13, $13, 0x3ff0
	addu $13, $13, $4
	sw $13, SP_SUBDIV_STACK+8($16)
	sll $11, $24, 0x4
	andi $11, $11, 0x3ff0
	lw $2, 4($12)
	swl $3, SP_CLIP_INPUT+5($16)
	sb $3, SP_CLIP_INPUT+15($16)
	addu $11, $11, $4
	sw $11, SP_SUBDIV_STACK+12($16)
	srl $7, $17, 0x1e
	lw $8, 4($13)
	swl $2, SP_CLIP_INPUT+21($16)
	sb $2, SP_CLIP_INPUT+31($16)
	and $4, $3, $2
	or $5, $3, $2
	andi $7, $7, 0x1
	lw $10, 4($11)
	swl $8, SP_CLIP_INPUT+37($16)
	sb $8, SP_CLIP_INPUT+47($16)
	slt $1, $3, $2
	bne $1, $7, .Lg4_z_v01
	addu $6, $3, $0
	addu $6, $2, $0
.Lg4_z_v01:
	lw $15, 8($18)
	swl $10, SP_CLIP_INPUT+53($16)
	sb $10, SP_CLIP_INPUT+63($16)
	and $2, $8, $10
	or $3, $8, $10
	lw $25, 8($9)
	mtc2 $15, $6
	and $2, $4, $2
	andi $2, $2, 0x1f
	bne $2, $0, .Lg4_next
	or $20, $5, $3
	lw $19, 8($12)
	mtc2 $25, $14
	addiu $2, $0, 1024
	slt $1, $6, $8
	bne $1, $7, .Lg4_z_v02
	and $2, $24, $2
	addu $6, $8, $0
.Lg4_z_v02:
	slt $1, $6, $10
	lw $3, SP_DEPTH_SHIFT($16)
	lw $2, SP_RENDER_MODE($16)
	lw $5, 8($13)
	mtc2 $19, $12
	sw $19, SP_CLIP_INPUT+24($16)
	bne $1, $7, .Lg4_z_done
	sra $6, $6, 0x10
	sra $6, $10, 0x10
.Lg4_z_done:
	sllv $6, $6, $3
	sra $6, $6, 0xd
	subu $7, $0, $7
	bgez $6, .Lg4_z_nonneg
	andi $7, $7, 0x60
	addu $6, $0, $0
.Lg4_z_nonneg:
	addu $6, $6, $7
	lw $4, 8($11)
	mtc2 $5, $13
	slti $10, $6, 4096
	bne $10, $0, .Lg4_ot_clamped
	sll $6, $6, 0x2
	addiu $6, $0, 16380
.Lg4_ot_clamped:
	c2 GTE_NCLIP
	lw $2, SP_OT($16)
	lw $24, 0($9)
	addu $10, $2, $6
	addiu $3, $0, 0
	mfc2 $2, $24
	mtc2 $4, $15
	subu $2, $0, $2
	addiu $9, $2, -1
	c2 GTE_NCLIP
	lw $8, 12($18)
	mtc2 $3, $8
	sw $25, SP_CLIP_INPUT+8($16)
	sw $5, SP_CLIP_INPUT+40($16)
	sw $4, SP_CLIP_INPUT+56($16)
	mfc2 $3, $24
	lw $6, 16($18)
	c2 GTE_DPCS
	or $2, $2, $3
	andi $4, $20, 0x20
	or $2, $2, $4
	addiu $7, $4, -32
	lw $5, 20($18)
	beq $2, $0, .Lg4_next
	addiu $3, $3, -1
	mfc2 $15, $22
	mtc2 $8, $20
	mtc2 $6, $21
	lw $6, 0($12)
	mtc2 $5, $22
	and $2, $9, $3
	and $2, $2, $17
	c2 GTE_DPCT
	and $2, $2, $7
	lw $3, 0($13)
	bltz $2, .Lg4_next
	nop
	lw $2, 0($11)
	sw $24, SP_CLIP_INPUT($16)
	sw $6, SP_CLIP_INPUT+16($16)
	sw $3, SP_CLIP_INPUT+32($16)
	sw $2, SP_CLIP_INPUT+48($16)
	beq $4, $0, .Lg4_clip_check
	andi $2, $20, 0x3f
	bgez $17, .Lg4_clip_check
	nop
	lh $2, SP_CLIP_INPUT+16($16)
	lh $3, SP_CLIP_INPUT+18($16)
	ctc2 $2, $0
	lh $2, SP_CLIP_INPUT+20($16)
	ctc2 $3, $2
	lh $3, SP_CLIP_INPUT+48($16)
	ctc2 $2, $4
	lh $4, SP_CLIP_INPUT+50($16)
	mtc2 $3, $9
	lh $2, SP_CLIP_INPUT+52($16)
	mtc2 $4, $10
	mtc2 $2, $11
	lwc2 $0, SP_CLIP_INPUT($16)
	lwc2 $1, SP_CLIP_INPUT+4($16)
	c2 GTE_OP
	lwc2 $2, SP_CLIP_INPUT+32($16)
	lwc2 $3, SP_CLIP_INPUT+36($16)
	mfc2 $2, $25
	mfc2 $3, $26
	mfc2 $4, $27
	sra $6, $2, 0x18
	andi $6, $6, 0xffff
	sra $5, $3, 0x18
	sll $5, $5, 0x10
	or $6, $6, $5
	ctc2 $6, $0
	sra $6, $4, 0x18
	andi $6, $6, 0xffff
	sra $5, $2, 0xc
	andi $5, $5, 0xfff
	sll $5, $5, 0x10
	or $6, $6, $5
	ctc2 $6, $1
	sra $6, $3, 0xc
	andi $6, $6, 0xfff
	sra $5, $4, 0xc
	andi $5, $5, 0xfff
	sll $5, $5, 0x10
	or $6, $6, $5
	ctc2 $6, $2
	andi $6, $2, 0xfff
	andi $5, $3, 0xfff
	sll $5, $5, 0x10
	or $6, $6, $5
	ctc2 $6, $3
	andi $6, $4, 0xfff
	ctc2 $6, $4
	c2 GTE_MVMVA_RT_V0_SF0
	mfc2 $4, $27
	mfc2 $2, $26
	mfc2 $5, $25
	c2 GTE_MVMVA_RT_V1_SF0
	sra $4, $4, 0xc
	addu $2, $2, $4
	sra $2, $2, 0xc
	addu $3, $5, $2
	mfc2 $4, $27
	mfc2 $2, $26
	mfc2 $5, $25
	sra $4, $4, 0xc
	addu $2, $2, $4
	sra $2, $2, 0xc
	addu $2, $5, $2
	subu $2, $0, $2
	addiu $1, $0, 4096
	ctc2 $1, $0
	ctc2 $0, $1
	ctc2 $1, $2
	ctc2 $0, $3
	ctc2 $1, $4
	or $3, $3, $2
	bgez $3, .Lg4_next
	andi $2, $20, 0x3f
.Lg4_clip_check:
	beq $2, $0, .Lg4_emit
	nop
	sw $14, SP_PRIM_OUT($16)
	sw $10, SP_CLIP_BUCKET($16)
	sw $15, SP_CLIP_CODE($16)
	sw $15, SP_CLIP_INPUT+12($16)
	swc2 $20, SP_CLIP_INPUT+28($16)
	swc2 $21, SP_CLIP_INPUT+44($16)
	swc2 $22, SP_CLIP_INPUT+60($16)
	lw $9, SP_SUBDIV_STACK($16)
	lw $12, SP_SUBDIV_STACK+4($16)
	lw $13, SP_SUBDIV_STACK+8($16)
	lw $11, SP_SUBDIV_STACK+12($16)
	lh $2, 12($9)
	lh $3, 12($12)
	sh $2, SP_CLIP_INPUT+6($16)
	lh $4, 12($13)
	sh $3, SP_CLIP_INPUT+22($16)
	lh $2, 12($11)
	sh $4, SP_CLIP_INPUT+38($16)
	sh $2, SP_CLIP_INPUT+54($16)
	addu $4, $16, $0
	jal ClipAndSubmitGouraudPolygon
	addiu $5, $0, 4
	lw $14, SP_PRIM_OUT($16)
	lw $2, SP_PRIM_LIMIT($16)
	nop
	sltu $2, $14, $2
	bne $2, $0, .Lg4_next
	nop
	j .Lft3_pass
	sw $14, SP_PRIM_OUT($16)
.Lg4_emit:
	lw $2, SP_PRIM_LIMIT($16)
	lwl $3, 2($10)
	sw $15, 4($14)
	sltu $4, $2, $14
	swc2 $20, 12($14)
	swc2 $21, 28($14)
	swc2 $22, 20($14)
	lui $2, 0x800
	swc2 $12, 32($14)
	swc2 $13, 8($14)
	srl $3, $3, 0x8
	sw $19, 16($14)
	or $3, $3, $2
	swc2 $14, 24($14)
	sll $2, $14, 0x8
	sw $3, 0($14)
	addiu $14, $14, 36
	bne $4, $0, .Lg4_save_prim
	swl $2, 2($10)
.Lg4_next:
	lw $2, SP_SAVE_END($16)
	addiu $18, $18, 24
	bne $18, $2, .Lg4_loop
	nop
.Lg4_save_prim:
	sw $14, SP_PRIM_OUT($16)
/* Pass 5: clipped flat-shaded textured triangles (FT3) with 6-level affine subdivision. */
.Lft3_pass:
	lhu $3, 56($21)
	lw $15, 20($21)
	beq $3, $0, .Lft4_pass
	lui $12, SP_BASE_HI
	addiu $2, $0, 1152
	sh $2, SP_SUBDIV_MAX_AREA($12)
	lw $11, SP_PRIM_OUT($12)
	sll $2, $3, 0x1
	addu $2, $2, $3
	sll $2, $2, 0x3
	addu $19, $15, $2
.Lft3_loop:
	lw $2, SP_VERT_CACHE($12)
	lw $16, 0($15)
	lw $13, 4($15)
	sll $7, $16, 0x4
	andi $7, $7, 0x3ff0
	addu $7, $7, $2
	sra $6, $16, 0x6
	andi $6, $6, 0x3ff0
	addu $6, $6, $2
	sra $5, $16, 0x10
	andi $5, $5, 0x3ff0
	addu $5, $5, $2
	lw $8, 4($7)
	lw $9, 4($6)
	lw $10, 4($5)
	sw $7, SP_SUBDIV_STACK($12)
	sw $6, SP_SUBDIV_STACK+4($12)
	sw $5, SP_SUBDIV_STACK+8($12)
	swl $8, SP_CLIP_INPUT+5($12)
	sb $8, SP_CLIP_INPUT+15($12)
	swl $9, SP_CLIP_INPUT+21($12)
	sb $9, SP_CLIP_INPUT+31($12)
	swl $10, SP_CLIP_INPUT+37($12)
	sb $10, SP_CLIP_INPUT+47($12)
	and $2, $8, $9
	and $2, $2, $10
	andi $2, $2, 0x1f
	bne $2, $0, .Lft3_next
	nop
	lw $3, 8($7)
	lw $4, 8($6)
	lw $2, 8($5)
	mtc2 $3, $12
	mtc2 $2, $13
	mtc2 $4, $14
	or $3, $8, $9
	or $3, $3, $10
	c2 GTE_NCLIP
	lw $17, SP_OT($12)
	lw $2, SP_RENDER_MODE($12)
	addiu $2, $0, 1024
	and $2, $13, $2
	mfc2 $13, $24
	andi $14, $3, 0x20
	addiu $3, $14, -32
	or $2, $13, $14
	beq $2, $0, .Lft3_next
	nop
	and $2, $13, $16
	and $2, $2, $3
	bltz $2, .Lft3_next
	nop
	lw $2, SP_DEPTH_SHIFT($12)
	srl $4, $16, 0x1e
	andi $4, $4, 0x1
	slt $1, $8, $9
	bne $1, $4, .Lft3_z_v01
	addu $3, $8, $0
	addu $3, $9, $0
.Lft3_z_v01:
	slt $1, $3, $10
	bne $1, $4, .Lft3_z_done
	sra $3, $3, 0x10
	sra $3, $10, 0x10
.Lft3_z_done:
	sllv $3, $3, $2
	sra $3, $3, 0xd
	subu $4, $0, $4
	bgez $3, .Lft3_z_nonneg
	andi $4, $4, 0x60
	addu $3, $0, $0
.Lft3_z_nonneg:
	addu $3, $3, $4
	slti $9, $3, 4096
	bne $9, $0, .Lft3_ot_clamped
	sll $3, $3, 0x2
	addiu $3, $0, 16380
.Lft3_ot_clamped:
	addu $9, $17, $3
	addiu $2, $0, 0
	lw $3, 8($15)
	mtc2 $2, $8
	mtc2 $3, $6
	nop
	nop
	c2 GTE_DPCS
	lw $10, 12($15)
	lw $17, 16($15)
	lw $18, 20($15)
	lw $2, 0($7)
	lw $3, 0($6)
	lw $4, 0($5)
	sw $2, SP_CLIP_INPUT($12)
	sw $3, SP_CLIP_INPUT+16($12)
	beq $14, $0, .Lft3_area_check
	sw $4, SP_CLIP_INPUT+32($12)
	bgez $16, .Lft3_rescale_verts
	nop
	lh $3, SP_CLIP_INPUT+16($12)
	lh $7, SP_CLIP_INPUT+18($12)
	ctc2 $3, $0
	lh $8, SP_CLIP_INPUT+20($12)
	ctc2 $7, $2
	lh $2, SP_CLIP_INPUT+32($12)
	ctc2 $8, $4
	lh $3, SP_CLIP_INPUT+34($12)
	mtc2 $2, $9
	lh $2, SP_CLIP_INPUT+36($12)
	mtc2 $3, $10
	mtc2 $2, $11
	lh $2, SP_CLIP_INPUT($12)
	lh $5, SP_CLIP_INPUT+2($12)
	c2 GTE_OP
	lh $6, SP_CLIP_INPUT+4($12)
	mfc2 $3, $25
	mfc2 $7, $26
	mult $2, $3
	mflo $4
	mfhi $3
	mfc2 $8, $27
	addiu $2, $0, 4096
	mult $5, $7
	ctc2 $2, $0
	ctc2 $2, $2
	ctc2 $2, $4
	mflo $2
	mfhi $5
	addu $4, $4, $2
	sltu $2, $4, $2
	mult $6, $8
	addu $3, $3, $5
	addu $3, $3, $2
	mflo $2
	mfhi $5
	addu $4, $4, $2
	sltu $2, $4, $2
	addu $3, $3, $5
	addu $3, $3, $2
	bgez $3, .Lft3_next
	nop
.Lft3_rescale_verts:
	lw $7, SP_SUBDIV_STACK($12)
	lw $6, SP_SUBDIV_STACK+4($12)
	lw $5, SP_SUBDIV_STACK+8($12)
	lh $2, 12($7)
	lh $3, 12($6)
	lh $4, 12($5)
	or $5, $2, $3
	or $5, $5, $4
	mtc2 $5, $30
	nop
	nop
	mfc2 $5, $31
	nop
	addiu $5, $5, -17
	blez $5, .Lft3_subdiv_enter
	nop
	lh $2, SP_CLIP_INPUT($12)
	lh $3, SP_CLIP_INPUT+2($12)
	lh $4, SP_CLIP_INPUT+4($12)
	sllv $2, $2, $5
	sllv $3, $3, $5
	sllv $4, $4, $5
	sh $2, SP_CLIP_INPUT($12)
	sh $3, SP_CLIP_INPUT+2($12)
	sh $4, SP_CLIP_INPUT+4($12)
	lh $2, SP_CLIP_INPUT+16($12)
	lh $3, SP_CLIP_INPUT+18($12)
	lh $4, SP_CLIP_INPUT+20($12)
	sllv $2, $2, $5
	sllv $3, $3, $5
	sllv $4, $4, $5
	sh $2, SP_CLIP_INPUT+16($12)
	sh $3, SP_CLIP_INPUT+18($12)
	sh $4, SP_CLIP_INPUT+20($12)
	lh $2, SP_CLIP_INPUT+32($12)
	lh $3, SP_CLIP_INPUT+34($12)
	lh $4, SP_CLIP_INPUT+36($12)
	sllv $2, $2, $5
	sllv $3, $3, $5
	sllv $4, $4, $5
	sh $2, SP_CLIP_INPUT+32($12)
	sh $3, SP_CLIP_INPUT+34($12)
	j .Lft3_subdiv_enter
	sh $4, SP_CLIP_INPUT+36($12)
.Lft3_subdiv_push_child:
	sb $6, 28($10)
	addiu $10, $10, 96
	sw $11, 0($10)
	sw $9, 4($10)
	j .Lft3_subdiv_push
	sw $7, 8($10)
.Lft3_area_check:
	bgez $13, .Lft3_subdiv_check
	slti $2, $13, 1153
	subu $13, $0, $13
	slti $2, $13, 1153
.Lft3_subdiv_check:
	bne $2, $0, .Lft3_emit
	nop
.Lft3_subdiv_enter:
	sw $11, SP_PRIM_OUT($12)
	sw $15, SP_SAVE_FACE($12)
	sw $9, SP_CLIP_BUCKET($12)
	swc2 $22, SP_CLIP_CODE($12)
	sw $17, SP_CLIP_TEX($12)
	swl $10, SP_CLIP_TEX+1($12)
	sh $10, SP_CLIP_INPUT+6($12)
	sh $17, SP_CLIP_INPUT+22($12)
	sh $18, SP_CLIP_INPUT+38($12)
	swc2 $12, SP_CLIP_INPUT+8($12)
	swc2 $13, SP_CLIP_INPUT+40($12)
	swc2 $14, SP_CLIP_INPUT+24($12)
	lui $6, SP_BASE_HI
	ori $6, $6, SP_CLIP_INPUT
	lui $13, SP_BASE_HI
	lw $7, SP_PRIM_OUT($13)
	addu $10, $13, $0
	ori $10, $10, SP_SUBDIV_STACK
	addu $5, $13, $0
	ori $5, $5, SP_SUBDIV_STACK
	addu $8, $13, $0
	ori $8, $8, SP_SUBDIV_STACK+12
	addu $3, $13, $0
	ori $3, $3, SP_CLIP_INPUT+15
.Lft3_subdiv_reproj_loop:
	lbu $4, 0($3)
	sw $6, 0($5)
	andi $2, $4, 0x20
	beq $2, $0, .Lft3_subdiv_reproj_next
	addiu $5, $5, 4
	lwc2 $0, 0($6)
	lwc2 $1, -11($3)
	nop
	c2 GTE_RTPS
	cfc2 $2, $31
	swc2 $14, -7($3)
	bltz $2, .Lft3_subdiv_reproj_next
	andi $4, $4, 0x1f
	sb $4, 0($3)
.Lft3_subdiv_reproj_next:
	addiu $3, $3, 16
	bne $5, $8, .Lft3_subdiv_reproj_loop
	addiu $6, $6, 16
	sw $7, SP_SUBDIV_FIRST($13)
	sw $7, SP_SUBDIV_LAST($13)
	sll $7, $7, 0x8
	swl $7, SP_SUBDIV_TAG+2($13)
	addiu $22, $0, 7
	sb $22, SP_SUBDIV_TAG+3($13)
.Lft3_subdiv_push:
	addiu $9, $10, 16
	lw $6, 0($10)
	lw $7, 4($10)
	lw $8, 8($10)
	lh $5, 0($6)
	lh $3, 0($7)
	lh $4, 0($8)
	addu $2, $5, $3
	sra $2, $2, 0x1
	sh $2, 16($10)
	addu $2, $3, $4
	sra $2, $2, 0x1
	sh $2, 16($9)
	addu $2, $4, $5
	sra $2, $2, 0x1
	sh $2, 32($9)
	lh $5, 2($6)
	lh $3, 2($7)
	lh $4, 2($8)
	addu $2, $5, $3
	sra $2, $2, 0x1
	sh $2, 2($9)
	addu $2, $3, $4
	sra $2, $2, 0x1
	sh $2, 18($9)
	addu $2, $4, $5
	sra $2, $2, 0x1
	sh $2, 34($9)
	lh $5, 4($6)
	lh $3, 4($7)
	lh $4, 4($8)
	addu $2, $5, $3
	sra $2, $2, 0x1
	sh $2, 4($9)
	addu $2, $3, $4
	sra $2, $2, 0x1
	sh $2, 20($9)
	addu $2, $4, $5
	sra $2, $2, 0x1
	sh $2, 36($9)
	lwc2 $0, 0($9)
	lwc2 $1, 4($9)
	addiu $11, $9, 48
	c2 GTE_RTPS
	lbu $5, 6($6)
	lbu $3, 6($7)
	lbu $4, 6($8)
	addu $2, $5, $3
	sra $2, $2, 0x1
	sb $2, 6($9)
	addu $2, $3, $4
	sra $2, $2, 0x1
	sb $2, 22($9)
	addu $2, $4, $5
	sra $2, $2, 0x1
	sb $2, 38($9)
	lbu $5, 7($6)
	lbu $3, 7($7)
	lbu $4, 7($8)
	addu $2, $5, $3
	sra $2, $2, 0x1
	sb $2, 7($9)
	addu $2, $3, $4
	sra $2, $2, 0x1
	sb $2, 23($9)
	addu $2, $4, $5
	sra $2, $2, 0x1
	sb $2, 39($9)
	lhu $8, SP_NEAR_Z($13)
	lhu $2, SP_WIDTH($13)
	lhu $3, SP_HEIGHT($13)
	addiu $7, $2, -1
	addiu $3, $3, -1
.Lft3_subdiv_proj_loop:
	cfc2 $6, $31
	lwc2 $0, 16($9)
	lwc2 $1, 20($9)
	swc2 $14, 8($9)
	mfc2 $2, $11
	c2 GTE_RTPS
	slt $4, $2, $8
	lh $2, 8($9)
	lh $5, 10($9)
	bgez $2, .Lft3_subdiv_x_nonneg
	nop
	ori $4, $4, 0x2
.Lft3_subdiv_x_nonneg:
	slt $2, $7, $2
	sll $2, $2, 0x2
	bgez $5, .Lft3_subdiv_y_nonneg
	or $4, $4, $2
	ori $4, $4, 0x8
.Lft3_subdiv_y_nonneg:
	slt $2, $3, $5
	sll $2, $2, 0x4
	bgez $6, .Lft3_subdiv_flag_ok
	or $4, $4, $2
	ori $4, $4, 0x20
.Lft3_subdiv_flag_ok:
	addiu $9, $9, 16
	bne $9, $11, .Lft3_subdiv_proj_loop
	sb $4, -1($9)
	lw $5, SP_PRIM_OUT($13)
	lw $17, SP_CLIP_CODE($13)
	lwl $15, SP_CLIP_TEX+1($13)
	lw $14, SP_CLIP_TEX($13)
	lui $16, 0x7900
	addiu $9, $0, 2
	addiu $11, $10, 8
.Lft3_subdiv_seam_loop:
	bne $9, $0, .Lft3_subdiv_seam_wrap
	addiu $3, $9, -1
	addiu $3, $0, 2
.Lft3_subdiv_seam_wrap:
	sll $2, $3, 0x4
	addiu $2, $2, 16
	addu $8, $10, $2
	sll $2, $3, 0x2
	addu $2, $10, $2
	lw $6, 0($11)
	lw $7, 0($2)
	lbu $3, 15($8)
	lbu $2, 15($6)
	lbu $4, 15($7)
	or $2, $2, $3
	or $2, $2, $4
	andi $2, $2, 0x20
	bne $2, $0, .Lft3_subdiv_seam_next
	addiu $3, $5, 32
	lwc2 $12, 8($6)
	lwc2 $13, 8($8)
	lwc2 $14, 8($7)
	swc2 $12, 8($5)
	swc2 $13, 16($5)
	c2 GTE_NCLIP
	lwr $15, 6($6)
	lwr $14, 6($8)
	sw $15, 12($5)
	lwr $2, 6($7)
	sw $14, 20($5)
	subu $3, $3, $16
	sw $2, 28($5)
	sw $3, 0($5)
	mfc2 $2, $24
	swc2 $14, 24($5)
	beq $2, $0, .Lft3_subdiv_seam_next
	sw $17, 4($5)
	sw $5, SP_SUBDIV_LAST($13)
	addiu $5, $5, 32
.Lft3_subdiv_seam_next:
	addiu $11, $11, -4
	addiu $9, $9, -1
	bgez $9, .Lft3_subdiv_seam_loop
	sw $5, SP_PRIM_OUT($13)
	lw $3, SP_PRIM_OUT($13)
	lw $2, SP_PRIM_LIMIT($13)
	lw $4, SP_SUBDIV_FIRST($13)
	sltu $2, $2, $3
	beq $2, $0, .Lft3_subdiv_child_init
	addiu $6, $0, 3
	j .Lft3_subdiv_done
	sw $4, SP_PRIM_OUT($13)
.Lft3_subdiv_child_init:
	addiu $2, $0, 3
.Lft3_subdiv_child_loop:
	bne $6, $2, .Lft3_subdiv_child_corner
	sll $2, $6, 0x2
	addiu $11, $10, 16
	addiu $9, $10, 32
	j .Lft3_subdiv_child_area
	addiu $7, $10, 48
.Lft3_subdiv_child_corner:
	addu $2, $10, $2
	lw $11, 0($2)
	sll $2, $6, 0x4
	addiu $2, $2, 16
	addu $9, $10, $2
	beq $6, $0, .Lft3_subdiv_child_wrap
	addiu $3, $10, 16
	addiu $2, $6, -1
	sll $2, $2, 0x4
	j .Lft3_subdiv_child_v2
	addu $2, $3, $2
.Lft3_subdiv_child_wrap:
	addiu $2, $10, 48
.Lft3_subdiv_child_v2:
	addu $7, $2, $0
.Lft3_subdiv_child_area:
	lbu $5, 15($11)
	lbu $3, 15($9)
	lbu $4, 15($7)
	and $2, $5, $3
	and $2, $2, $4
	andi $2, $2, 0x1f
	bne $2, $0, .Lft3_subdiv_child_next
	or $2, $5, $3
	or $2, $2, $4
	andi $2, $2, 0x20
	bne $2, $0, .Lft3_subdiv_child_recurse
	addiu $2, $13, SP_SUBDIV_LAST_FRAME
	lw $4, SP_PRIM_OUT($13)
	lwc2 $12, 8($11)
	lwc2 $13, 8($9)
	lwc2 $14, 8($7)
	swc2 $12, 8($4)
	swc2 $13, 16($4)
	c2 GTE_NCLIP
	lw $14, SP_CLIP_CODE($13)
	addiu $2, $4, 32
	lui $3, 0x7900
	subu $2, $2, $3
	sw $2, 0($4)
	lhu $8, SP_SUBDIV_MAX_AREA($13)
	lwl $5, SP_CLIP_TEX+1($13)
	lwr $5, 6($11)
	mfc2 $2, $24
	lw $3, SP_CLIP_TEX($13)
	bgez $2, .Lft3_subdiv_child_abs_area
	swc2 $14, 24($4)
	subu $2, $0, $2
.Lft3_subdiv_child_abs_area:
	sltu $2, $8, $2
	sw $14, 4($4)
	bne $2, $0, .Lft3_subdiv_child_recurse
	addiu $2, $13, SP_SUBDIV_LAST_FRAME
	lwr $3, 6($9)
	sw $5, 12($4)
	lwr $2, 6($7)
	sw $3, 20($4)
	sw $2, 28($4)
	sw $4, SP_SUBDIV_LAST($13)
	addiu $4, $4, 32
	sw $4, SP_PRIM_OUT($13)
	j .Lft3_subdiv_child_test
	addiu $6, $6, -1
.Lft3_subdiv_child_recurse:
	bne $10, $2, .Lft3_subdiv_push_child
	nop
.Lft3_subdiv_child_next:
	addiu $6, $6, -1
.Lft3_subdiv_child_test:
	bgez $6, .Lft3_subdiv_child_loop
	addiu $2, $0, 3
	addiu $2, $13, SP_SUBDIV_STACK
	beq $10, $2, .Lft3_subdiv_finish
	nop
	lbu $6, -68($10)
	j .Lft3_subdiv_child_next
	addiu $10, $10, -96
.Lft3_subdiv_finish:
	lw $6, SP_PRIM_OUT($13)
	lw $2, SP_PRIM_LIMIT($13)
	lw $3, SP_SUBDIV_FIRST($13)
	sltu $2, $2, $6
	beq $2, $0, .Lft3_subdiv_splice
	nop
	j .Lft3_subdiv_done
	sw $3, SP_PRIM_OUT($13)
.Lft3_subdiv_splice:
	lw $4, SP_CLIP_BUCKET($13)
	beq $6, $3, .Lft3_subdiv_done
	sll $5, $3, 0x8
	lw $3, SP_SUBDIV_LAST($13)
	lwl $2, 2($4)
	swl $5, 2($4)
	swl $2, 2($3)
.Lft3_subdiv_done:
	lw $11, SP_PRIM_OUT($12)
	lw $3, SP_PRIM_LIMIT($12)
	lw $15, SP_SAVE_FACE($12)
	sltu $2, $11, $3
	bne $2, $0, .Lft3_next
	nop
	j .Lft4_pass
	sw $11, SP_PRIM_OUT($12)
.Lft3_emit:
	lw $3, SP_PRIM_LIMIT($12)
	lwl $2, 2($9)
	swc2 $22, 4($11)
	sw $10, 12($11)
	sw $17, 20($11)
	sw $18, 28($11)
	sltu $5, $3, $11
	swc2 $12, 8($11)
	swc2 $13, 24($11)
	swc2 $14, 16($11)
	lui $3, 0x700
	sll $4, $11, 0x8
	srl $2, $2, 0x8
	or $2, $2, $3
	sw $2, 0($11)
	addiu $11, $11, 32
	bne $5, $0, .Lft3_save_prim
	swl $4, 2($9)
.Lft3_next:
	addiu $15, $15, 24
	bne $15, $19, .Lft3_loop
	nop
.Lft3_save_prim:
	sw $11, SP_PRIM_OUT($12)
/* Pass 6: clipped flat-shaded textured quads (FT4) with 6-level affine subdivision. */
.Lft4_pass:
	lhu $3, 58($21)
	lw $17, 24($21)
	beq $3, $0, .Lgt3_pass
	lui $14, SP_BASE_HI
	addiu $2, $0, 2048
	sh $2, SP_SUBDIV_MAX_AREA($14)
	lw $16, SP_PRIM_OUT($14)
	lw $5, 0($17)
	sll $2, $3, 0x1
	addu $2, $2, $3
	sll $2, $2, 0x3
	addu $2, $17, $2
	sw $5, SP_PREFETCH_W0($14)
	sw $2, SP_SAVE_END($14)
.Lft4_loop:
	lw $4, SP_VERT_CACHE($14)
	lw $24, SP_PREFETCH_W0($14)
	lw $5, 24($17)
	sll $10, $24, 0x4
	andi $10, $10, 0x3ff0
	addu $10, $10, $4
	sw $10, SP_SUBDIV_STACK($14)
	sra $12, $24, 0x6
	lw $18, 4($17)
	sw $5, SP_PREFETCH_W0($14)
	andi $12, $12, 0x3ff0
	addu $12, $12, $4
	sw $12, SP_SUBDIV_STACK+4($14)
	sra $13, $24, 0x10
	lw $3, 4($10)
	andi $13, $13, 0x3ff0
	addu $13, $13, $4
	sw $13, SP_SUBDIV_STACK+8($14)
	sll $15, $18, 0x4
	andi $15, $15, 0x3ff0
	lw $2, 4($12)
	swl $3, SP_CLIP_INPUT+5($14)
	sb $3, SP_CLIP_INPUT+15($14)
	addu $15, $15, $4
	sw $15, SP_SUBDIV_STACK+12($14)
	srl $8, $24, 0x1e
	lw $9, 4($13)
	swl $2, SP_CLIP_INPUT+21($14)
	sb $2, SP_CLIP_INPUT+31($14)
	and $4, $3, $2
	or $5, $3, $2
	andi $8, $8, 0x1
	lw $11, 4($15)
	swl $9, SP_CLIP_INPUT+37($14)
	sb $9, SP_CLIP_INPUT+47($14)
	slt $1, $3, $2
	bne $1, $8, .Lft4_z_v01
	addu $6, $3, $0
	addu $6, $2, $0
.Lft4_z_v01:
	lw $7, 8($17)
	swl $11, SP_CLIP_INPUT+53($14)
	sb $11, SP_CLIP_INPUT+63($14)
	and $2, $9, $11
	or $3, $9, $11
	lw $25, 8($10)
	mtc2 $7, $6
	and $2, $4, $2
	andi $2, $2, 0x1f
	bne $2, $0, .Lft4_next
	or $7, $5, $3
	lw $5, 8($12)
	mtc2 $25, $14
	addiu $2, $0, 1024
	slt $1, $6, $9
	bne $1, $8, .Lft4_z_v02
	and $2, $18, $2
	addu $6, $9, $0
.Lft4_z_v02:
	slt $1, $6, $11
	lw $3, SP_DEPTH_SHIFT($14)
	lw $2, SP_RENDER_MODE($14)
	lw $4, 8($13)
	mtc2 $5, $12
	sw $5, SP_CLIP_INPUT+24($14)
	bne $1, $8, .Lft4_z_done
	sra $6, $6, 0x10
	sra $6, $11, 0x10
.Lft4_z_done:
	sllv $6, $6, $3
	sra $6, $6, 0xd
	subu $8, $0, $8
	bgez $6, .Lft4_z_nonneg
	andi $8, $8, 0x60
	addu $6, $0, $0
.Lft4_z_nonneg:
	addu $6, $6, $8
	lw $3, 8($15)
	mtc2 $4, $13
	slti $19, $6, 4096
	bne $19, $0, .Lft4_ot_clamped
	sll $6, $6, 0x2
	addiu $6, $0, 16380
.Lft4_ot_clamped:
	c2 GTE_NCLIP
	lw $2, SP_OT($14)
	lw $18, 0($10)
	addu $19, $2, $6
	addiu $2, $0, 0
	mfc2 $5, $24
	mtc2 $3, $15
	subu $5, $0, $5
	addiu $11, $5, -1
	c2 GTE_NCLIP
	lw $12, 0($12)
	mtc2 $2, $8
	sw $25, SP_CLIP_INPUT+8($14)
	sw $4, SP_CLIP_INPUT+40($14)
	sw $3, SP_CLIP_INPUT+56($14)
	mfc2 $4, $24
	lw $10, 0($13)
	c2 GTE_DPCS
	or $2, $5, $4
	andi $6, $7, 0x20
	or $2, $2, $6
	addiu $8, $6, -32
	lw $9, 0($15)
	beq $2, $0, .Lft4_next
	addiu $3, $4, -1
	mfc2 $7, $22
	and $2, $11, $3
	and $2, $2, $24
	and $2, $2, $8
	bltz $2, .Lft4_next
	nop
	sw $18, SP_CLIP_INPUT($14)
	sw $12, SP_CLIP_INPUT+16($14)
	sw $10, SP_CLIP_INPUT+32($14)
	addu $2, $5, $4
	bgez $2, .Lft4_area_nonneg
	sw $9, SP_CLIP_INPUT+48($14)
	subu $2, $0, $2
.Lft4_area_nonneg:
	lw $8, 12($17)
	lw $9, 16($17)
	lw $7, 20($17)
	beq $6, $0, .Lft4_subdiv_check
	slti $2, $2, 2049
	bgez $24, .Lft4_rescale_verts
	nop
	lh $2, SP_CLIP_INPUT+16($14)
	lh $3, SP_CLIP_INPUT+18($14)
	ctc2 $2, $0
	lh $2, SP_CLIP_INPUT+20($14)
	ctc2 $3, $2
	lh $3, SP_CLIP_INPUT+48($14)
	ctc2 $2, $4
	lh $4, SP_CLIP_INPUT+50($14)
	mtc2 $3, $9
	lh $2, SP_CLIP_INPUT+52($14)
	mtc2 $4, $10
	mtc2 $2, $11
	lwc2 $0, SP_CLIP_INPUT($14)
	lwc2 $1, SP_CLIP_INPUT+4($14)
	c2 GTE_OP
	lwc2 $2, SP_CLIP_INPUT+32($14)
	lwc2 $3, SP_CLIP_INPUT+36($14)
	mfc2 $2, $25
	mfc2 $3, $26
	mfc2 $4, $27
	sra $6, $2, 0x18
	andi $6, $6, 0xffff
	sra $5, $3, 0x18
	sll $5, $5, 0x10
	or $6, $6, $5
	ctc2 $6, $0
	sra $6, $4, 0x18
	andi $6, $6, 0xffff
	sra $5, $2, 0xc
	andi $5, $5, 0xfff
	sll $5, $5, 0x10
	or $6, $6, $5
	ctc2 $6, $1
	sra $6, $3, 0xc
	andi $6, $6, 0xfff
	sra $5, $4, 0xc
	andi $5, $5, 0xfff
	sll $5, $5, 0x10
	or $6, $6, $5
	ctc2 $6, $2
	andi $6, $2, 0xfff
	andi $5, $3, 0xfff
	sll $5, $5, 0x10
	or $6, $6, $5
	ctc2 $6, $3
	andi $6, $4, 0xfff
	ctc2 $6, $4
	c2 GTE_MVMVA_RT_V0_SF0
	mfc2 $4, $27
	mfc2 $2, $26
	mfc2 $5, $25
	c2 GTE_MVMVA_RT_V1_SF0
	sra $4, $4, 0xc
	addu $2, $2, $4
	sra $2, $2, 0xc
	addu $3, $5, $2
	mfc2 $4, $27
	mfc2 $2, $26
	mfc2 $5, $25
	sra $4, $4, 0xc
	addu $2, $2, $4
	sra $2, $2, 0xc
	addu $2, $5, $2
	subu $2, $0, $2
	addiu $1, $0, 4096
	ctc2 $1, $0
	ctc2 $0, $1
	ctc2 $1, $2
	ctc2 $0, $3
	ctc2 $1, $4
	or $3, $3, $2
	bgez $3, .Lft4_next
	nop
.Lft4_rescale_verts:
	lw $10, SP_SUBDIV_STACK($14)
	lw $12, SP_SUBDIV_STACK+4($14)
	lw $13, SP_SUBDIV_STACK+8($14)
	lw $15, SP_SUBDIV_STACK+12($14)
	lh $5, 12($10)
	lh $3, 12($12)
	lh $4, 12($13)
	lh $2, 12($15)
	or $3, $5, $3
	or $2, $4, $2
	or $5, $3, $2
	mtc2 $5, $30
	nop
	nop
	mfc2 $5, $31
	nop
	addiu $5, $5, -17
	blez $5, .Lft4_subdiv_enter
	nop
	lh $2, SP_CLIP_INPUT($14)
	lh $3, SP_CLIP_INPUT+2($14)
	lh $4, SP_CLIP_INPUT+4($14)
	sllv $2, $2, $5
	sllv $3, $3, $5
	sllv $4, $4, $5
	sh $2, SP_CLIP_INPUT($14)
	sh $3, SP_CLIP_INPUT+2($14)
	sh $4, SP_CLIP_INPUT+4($14)
	lh $2, SP_CLIP_INPUT+16($14)
	lh $3, SP_CLIP_INPUT+18($14)
	lh $4, SP_CLIP_INPUT+20($14)
	sllv $2, $2, $5
	sllv $3, $3, $5
	sllv $4, $4, $5
	sh $2, SP_CLIP_INPUT+16($14)
	sh $3, SP_CLIP_INPUT+18($14)
	sh $4, SP_CLIP_INPUT+20($14)
	lh $2, SP_CLIP_INPUT+32($14)
	lh $3, SP_CLIP_INPUT+34($14)
	lh $4, SP_CLIP_INPUT+36($14)
	sllv $2, $2, $5
	sllv $3, $3, $5
	sllv $4, $4, $5
	sh $2, SP_CLIP_INPUT+32($14)
	sh $3, SP_CLIP_INPUT+34($14)
	sh $4, SP_CLIP_INPUT+36($14)
	lh $2, SP_CLIP_INPUT+48($14)
	lh $3, SP_CLIP_INPUT+50($14)
	lh $4, SP_CLIP_INPUT+52($14)
	sllv $2, $2, $5
	sllv $3, $3, $5
	sllv $4, $4, $5
	sh $2, SP_CLIP_INPUT+48($14)
	sh $3, SP_CLIP_INPUT+50($14)
	j .Lft4_subdiv_enter
	sh $4, SP_CLIP_INPUT+52($14)
.Lft4_subdiv_push_even:
	sw $9, 0($13)
	sw $10, 4($13)
	sw $11, 8($13)
	j .Lft4_subdiv_push
	sw $8, 12($13)
.Lft4_subdiv_check:
	bne $2, $0, .Lft4_emit
	nop
.Lft4_subdiv_enter:
	sw $16, SP_PRIM_OUT($14)
	sw $17, SP_SAVE_FACE($14)
	sw $19, SP_CLIP_BUCKET($14)
	swc2 $22, SP_CLIP_CODE($14)
	sw $9, SP_CLIP_TEX($14)
	swl $8, SP_CLIP_TEX+1($14)
	srl $2, $7, 0x10
	sh $8, SP_CLIP_INPUT+6($14)
	sh $9, SP_CLIP_INPUT+22($14)
	sh $7, SP_CLIP_INPUT+38($14)
	sh $2, SP_CLIP_INPUT+54($14)
	lui $6, SP_BASE_HI
	ori $6, $6, SP_CLIP_INPUT
	lui $15, SP_BASE_HI
	lw $7, SP_PRIM_OUT($15)
	addu $13, $15, $0
	ori $13, $13, SP_SUBDIV_STACK
	addu $5, $15, $0
	ori $5, $5, SP_SUBDIV_STACK
	addu $8, $15, $0
	ori $8, $8, SP_SUBDIV_STACK+16
	addu $3, $15, $0
	ori $3, $3, SP_CLIP_INPUT+15
.Lft4_subdiv_reproj_loop:
	lbu $4, 0($3)
	sw $6, 0($5)
	andi $2, $4, 0x20
	beq $2, $0, .Lft4_subdiv_reproj_next
	addiu $5, $5, 4
	lwc2 $0, 0($6)
	lwc2 $1, -11($3)
	nop
	c2 GTE_RTPS
	cfc2 $2, $31
	swc2 $14, -7($3)
	bltz $2, .Lft4_subdiv_reproj_next
	andi $4, $4, 0x1f
	sb $4, 0($3)
.Lft4_subdiv_reproj_next:
	addiu $3, $3, 16
	bne $5, $8, .Lft4_subdiv_reproj_loop
	addiu $6, $6, 16
	sw $7, SP_SUBDIV_FIRST($15)
	sw $7, SP_SUBDIV_LAST($15)
	sll $7, $7, 0x8
	swl $7, SP_SUBDIV_TAG+2($15)
	addiu $22, $0, 9
	sb $22, SP_SUBDIV_TAG+3($15)
.Lft4_subdiv_push:
	addiu $12, $13, 16
	lw $8, 0($13)
	lw $9, 4($13)
	lw $10, 8($13)
	lw $11, 12($13)
	lh $6, 0($8)
	lh $3, 0($9)
	lh $5, 0($10)
	addu $7, $6, $3
	sra $2, $7, 0x1
	sh $2, 16($12)
	lh $4, 0($11)
	addu $2, $3, $5
	sra $2, $2, 0x1
	sh $2, 32($12)
	addu $3, $5, $4
	sra $2, $3, 0x1
	sh $2, 48($12)
	addu $2, $4, $6
	sra $2, $2, 0x1
	sh $2, 64($12)
	addu $2, $7, $3
	sra $2, $2, 0x2
	sh $2, 16($13)
	lh $6, 2($8)
	lh $3, 2($9)
	lh $5, 2($10)
	addu $7, $6, $3
	sra $2, $7, 0x1
	sh $2, 18($12)
	lh $4, 2($11)
	addu $2, $3, $5
	sra $2, $2, 0x1
	sh $2, 34($12)
	addu $3, $5, $4
	sra $2, $3, 0x1
	sh $2, 50($12)
	addu $2, $4, $6
	sra $2, $2, 0x1
	sh $2, 66($12)
	addu $2, $7, $3
	sra $2, $2, 0x2
	sh $2, 2($12)
	lh $6, 4($8)
	lh $3, 4($9)
	lh $5, 4($10)
	addu $7, $6, $3
	sra $2, $7, 0x1
	sh $2, 20($12)
	lh $4, 4($11)
	addu $2, $3, $5
	sra $2, $2, 0x1
	sh $2, 36($12)
	addu $3, $5, $4
	sra $2, $3, 0x1
	sh $2, 52($12)
	addu $2, $4, $6
	sra $2, $2, 0x1
	sh $2, 68($12)
	addu $2, $7, $3
	sra $2, $2, 0x2
	sh $2, 4($12)
	lwc2 $0, 0($12)
	lwc2 $1, 4($12)
	addiu $16, $12, 80
	c2 GTE_RTPS
	lbu $6, 6($8)
	lbu $3, 6($9)
	lbu $5, 6($10)
	addu $7, $6, $3
	sra $2, $7, 0x1
	sb $2, 22($12)
	lbu $4, 6($11)
	addu $2, $3, $5
	sra $2, $2, 0x1
	sb $2, 38($12)
	addu $3, $5, $4
	sra $2, $3, 0x1
	sb $2, 54($12)
	addu $2, $4, $6
	sra $2, $2, 0x1
	sb $2, 70($12)
	addu $2, $7, $3
	sra $2, $2, 0x2
	sb $2, 6($12)
	lbu $6, 7($8)
	lbu $3, 7($9)
	lbu $5, 7($10)
	addu $7, $6, $3
	sra $2, $7, 0x1
	sb $2, 23($12)
	lbu $4, 7($11)
	addu $2, $3, $5
	sra $2, $2, 0x1
	sb $2, 39($12)
	addu $3, $5, $4
	sra $2, $3, 0x1
	sb $2, 55($12)
	addu $2, $4, $6
	sra $2, $2, 0x1
	sb $2, 71($12)
	addu $2, $7, $3
	sra $2, $2, 0x2
	sb $2, 7($12)
	lhu $8, SP_NEAR_Z($15)
	lhu $2, SP_WIDTH($15)
	lhu $3, SP_HEIGHT($15)
	addiu $7, $2, -1
	addiu $3, $3, -1
.Lft4_subdiv_proj_loop:
	cfc2 $6, $31
	lwc2 $0, 16($12)
	lwc2 $1, 20($12)
	swc2 $14, 8($12)
	mfc2 $2, $11
	c2 GTE_RTPS
	slt $4, $2, $8
	lh $2, 8($12)
	lh $5, 10($12)
	bgez $2, .Lft4_subdiv_x_nonneg
	nop
	ori $4, $4, 0x2
.Lft4_subdiv_x_nonneg:
	slt $2, $7, $2
	sll $2, $2, 0x2
	bgez $5, .Lft4_subdiv_y_nonneg
	or $4, $4, $2
	ori $4, $4, 0x8
.Lft4_subdiv_y_nonneg:
	slt $2, $3, $5
	sll $2, $2, 0x4
	bgez $6, .Lft4_subdiv_flag_ok
	or $4, $4, $2
	ori $4, $4, 0x20
.Lft4_subdiv_flag_ok:
	addiu $12, $12, 16
	bne $12, $16, .Lft4_subdiv_proj_loop
	sb $4, -1($12)
	lw $5, SP_PRIM_OUT($15)
	lw $16, SP_CLIP_CODE($15)
	lwl $12, SP_CLIP_TEX+1($15)
	lw $11, SP_CLIP_TEX($15)
	lui $17, 0x7900
	lui $2, 0xf800
	addu $16, $16, $2
	addiu $9, $0, 3
	addiu $10, $13, 12
	addiu $3, $9, -1
.Lft4_subdiv_seam_loop:
	andi $3, $3, 0x3
	sll $2, $3, 0x4
	addiu $2, $2, 32
	addu $8, $13, $2
	sll $3, $3, 0x2
	addu $3, $13, $3
	lw $6, 0($10)
	lw $7, 0($3)
	lbu $3, 15($8)
	lbu $2, 15($6)
	lbu $4, 15($7)
	or $2, $2, $3
	or $2, $2, $4
	andi $2, $2, 0x20
	bne $2, $0, .Lft4_subdiv_seam_next
	addiu $3, $5, 32
	lwc2 $12, 8($6)
	lwc2 $13, 8($8)
	lwc2 $14, 8($7)
	swc2 $12, 8($5)
	swc2 $13, 16($5)
	c2 GTE_NCLIP
	lwr $12, 6($6)
	lwr $11, 6($8)
	sw $12, 12($5)
	lwr $2, 6($7)
	sw $11, 20($5)
	subu $3, $3, $17
	sw $2, 28($5)
	sw $3, 0($5)
	mfc2 $2, $24
	swc2 $14, 24($5)
	beq $2, $0, .Lft4_subdiv_seam_next
	sw $16, 4($5)
	sw $5, SP_SUBDIV_LAST($15)
	addiu $5, $5, 32
.Lft4_subdiv_seam_next:
	addiu $10, $10, -4
	addiu $9, $9, -1
	sw $5, SP_PRIM_OUT($15)
	bgez $9, .Lft4_subdiv_seam_loop
	addiu $3, $9, -1
	lw $3, SP_PRIM_OUT($15)
	lw $2, SP_PRIM_LIMIT($15)
	lw $4, SP_SUBDIV_FIRST($15)
	sltu $2, $2, $3
	beq $2, $0, .Lft4_subdiv_child_init
	addiu $7, $0, 3
	j .Lft4_subdiv_done
	sw $4, SP_PRIM_OUT($15)
.Lft4_subdiv_child_init:
	addiu $2, $7, -1
.Lft4_subdiv_child_loop:
	andi $4, $2, 0x3
	sll $3, $7, 0x2
	addu $3, $13, $3
	sll $2, $7, 0x4
	addiu $2, $2, 32
	addu $10, $13, $2
	addiu $11, $13, 16
	sll $2, $4, 0x4
	addiu $2, $2, 32
	addu $8, $13, $2
	lw $9, 0($3)
	lbu $5, 15($10)
	lbu $3, 15($11)
	lbu $6, 15($9)
	lbu $4, 15($8)
	and $2, $6, $5
	and $2, $2, $3
	and $2, $2, $4
	andi $2, $2, 0x1f
	bne $2, $0, .Lft4_subdiv_child_next
	or $2, $6, $5
	or $2, $2, $3
	or $2, $2, $4
	andi $2, $2, 0x20
	bne $2, $0, .Lft4_subdiv_child_recurse
	addiu $2, $15, SP_SUBDIV_LAST_FRAME
	lw $6, SP_PRIM_OUT($15)
	lwc2 $12, 8($10)
	lwc2 $13, 8($9)
	lwc2 $14, 8($11)
	swc2 $12, 16($6)
	swc2 $13, 8($6)
	c2 GTE_NCLIP
	lw $3, SP_CLIP_CODE($15)
	addiu $2, $6, 40
	lui $4, 0x7700
	subu $2, $2, $4
	sw $2, 0($6)
	sw $3, 4($6)
	lhu $12, SP_SUBDIV_MAX_AREA($15)
	mfc2 $5, $24
	lwc2 $12, 8($8)
	lwl $2, SP_CLIP_TEX+1($15)
	lw $3, SP_CLIP_TEX($15)
	c2 GTE_NCLIP
	lwr $2, 6($9)
	lwr $3, 6($10)
	sw $2, 12($6)
	lwr $4, 6($11)
	sw $3, 20($6)
	lwr $2, 6($8)
	sw $4, 36($6)
	sw $2, 28($6)
	mfc2 $2, $24
	swc2 $12, 24($6)
	subu $2, $5, $2
	bgez $2, .Lft4_subdiv_child_abs_area
	swc2 $14, 32($6)
	subu $2, $0, $2
.Lft4_subdiv_child_abs_area:
	sltu $2, $12, $2
	bne $2, $0, .Lft4_subdiv_child_recurse
	addiu $2, $15, SP_SUBDIV_LAST_FRAME
	sw $6, SP_SUBDIV_LAST($15)
	addiu $6, $6, 40
	sw $6, SP_PRIM_OUT($15)
	j .Lft4_subdiv_child_test
	addiu $7, $7, -1
.Lft4_subdiv_child_recurse:
	beq $13, $2, .Lft4_subdiv_child_next
	andi $4, $7, 0x1
	sb $7, 28($13)
	beq $4, $0, .Lft4_subdiv_push_even
	addiu $13, $13, 96
	sw $8, 0($13)
	sw $9, 4($13)
	sw $10, 8($13)
	j .Lft4_subdiv_push
	sw $11, 12($13)
.Lft4_subdiv_child_next:
	addiu $7, $7, -1
.Lft4_subdiv_child_test:
	bgez $7, .Lft4_subdiv_child_loop
	addiu $2, $7, -1
	addiu $2, $15, SP_SUBDIV_STACK
	beq $13, $2, .Lft4_subdiv_finish
	nop
	lbu $7, -68($13)
	j .Lft4_subdiv_child_next
	addiu $13, $13, -96
.Lft4_subdiv_finish:
	lw $6, SP_PRIM_OUT($15)
	lw $2, SP_PRIM_LIMIT($15)
	lw $3, SP_SUBDIV_FIRST($15)
	sltu $2, $2, $6
	beq $2, $0, .Lft4_subdiv_splice
	nop
	j .Lft4_subdiv_done
	sw $3, SP_PRIM_OUT($15)
.Lft4_subdiv_splice:
	lw $4, SP_CLIP_BUCKET($15)
	beq $6, $3, .Lft4_subdiv_done
	sll $5, $3, 0x8
	lw $3, SP_SUBDIV_LAST($15)
	lwl $2, 2($4)
	swl $5, 2($4)
	swl $2, 2($3)
.Lft4_subdiv_done:
	lw $16, SP_PRIM_OUT($14)
	lw $17, SP_SAVE_FACE($14)
	lw $2, SP_PRIM_LIMIT($14)
	nop
	sltu $2, $16, $2
	bne $2, $0, .Lft4_next
	nop
	j .Lgt3_pass
	sw $16, SP_PRIM_OUT($14)
.Lft4_emit:
	lw $2, SP_PRIM_LIMIT($14)
	lwl $3, 2($19)
	swc2 $22, 4($16)
	sltu $4, $2, $16
	sw $8, 12($16)
	sw $9, 20($16)
	sw $7, 36($16)
	swl $7, 29($16)
	lui $2, 0x900
	swc2 $12, 32($16)
	lw $5, SP_CLIP_INPUT+24($14)
	swc2 $13, 8($16)
	srl $3, $3, 0x8
	sw $5, 16($16)
	or $3, $3, $2
	swc2 $14, 24($16)
	sll $2, $16, 0x8
	sw $3, 0($16)
	addiu $16, $16, 40
	bne $4, $0, .Lft4_save_prim
	swl $2, 2($19)
.Lft4_next:
	lw $2, SP_SAVE_END($14)
	addiu $17, $17, 24
	bne $17, $2, .Lft4_loop
	nop
.Lft4_save_prim:
	sw $16, SP_PRIM_OUT($14)
/* Pass 7: clipped Gouraud-shaded textured triangles (GT3) with 6-level affine subdivision. */
.Lgt3_pass:
	lhu $3, 60($21)
	lw $14, 28($21)
	beq $3, $0, .Lgt4_pass
	lui $13, SP_BASE_HI
	addiu $2, $0, 1152
	sh $2, SP_SUBDIV_MAX_AREA($13)
	lw $10, SP_PRIM_OUT($13)
	sll $2, $3, 0x5
	addu $20, $14, $2
.Lgt3_loop:
	lw $2, SP_VERT_CACHE($13)
	lw $15, 0($14)
	lw $12, 4($14)
	sll $8, $15, 0x4
	andi $8, $8, 0x3ff0
	addu $8, $8, $2
	sra $6, $15, 0x6
	andi $6, $6, 0x3ff0
	addu $6, $6, $2
	sra $5, $15, 0x10
	andi $5, $5, 0x3ff0
	addu $5, $5, $2
	lw $7, 4($8)
	lw $9, 4($6)
	lw $11, 4($5)
	sw $8, SP_SUBDIV_STACK($13)
	sw $6, SP_SUBDIV_STACK+4($13)
	sw $5, SP_SUBDIV_STACK+8($13)
	swl $7, SP_CLIP_INPUT+5($13)
	sb $7, SP_CLIP_INPUT+15($13)
	swl $9, SP_CLIP_INPUT+21($13)
	sb $9, SP_CLIP_INPUT+31($13)
	swl $11, SP_CLIP_INPUT+37($13)
	sb $11, SP_CLIP_INPUT+47($13)
	and $2, $7, $9
	and $2, $2, $11
	andi $2, $2, 0x1f
	bne $2, $0, .Lgt3_next
	nop
	lw $3, 8($8)
	lw $4, 8($6)
	lw $2, 8($5)
	mtc2 $3, $12
	mtc2 $2, $13
	mtc2 $4, $14
	or $3, $7, $9
	or $3, $3, $11
	c2 GTE_NCLIP
	lw $17, SP_OT($13)
	lw $2, SP_RENDER_MODE($13)
	addiu $2, $0, 1024
	and $2, $12, $2
	mfc2 $12, $24
	andi $16, $3, 0x20
	addiu $3, $16, -32
	or $2, $12, $16
	beq $2, $0, .Lgt3_next
	nop
	and $2, $12, $15
	and $2, $2, $3
	bltz $2, .Lgt3_next
	nop
	lw $2, SP_DEPTH_SHIFT($13)
	srl $4, $15, 0x1e
	andi $4, $4, 0x1
	slt $1, $7, $9
	bne $1, $4, .Lgt3_z_v01
	addu $3, $7, $0
	addu $3, $9, $0
.Lgt3_z_v01:
	slt $1, $3, $11
	bne $1, $4, .Lgt3_z_done
	sra $3, $3, 0x10
	sra $3, $11, 0x10
.Lgt3_z_done:
	sllv $3, $3, $2
	sra $3, $3, 0xd
	subu $4, $0, $4
	bgez $3, .Lgt3_z_nonneg
	andi $4, $4, 0x60
	addu $3, $0, $0
.Lgt3_z_nonneg:
	addu $3, $3, $4
	slti $11, $3, 4096
	bne $11, $0, .Lgt3_ot_clamped
	sll $3, $3, 0x2
	addiu $3, $0, 16380
.Lgt3_ot_clamped:
	addu $11, $17, $3
	addiu $2, $0, 0
	lw $9, 8($14)
	lw $4, 24($14)
	lw $3, 28($14)
	mtc2 $2, $8
	mtc2 $9, $6
	mtc2 $9, $20
	mtc2 $4, $21
	mtc2 $3, $22
	nop
	nop
	c2 GTE_DPCT
	mfc2 $9, $22
	lw $17, 12($14)
	lw $18, 16($14)
	lw $19, 20($14)
	lw $2, 0($8)
	lw $3, 0($6)
	lw $4, 0($5)
	sw $2, SP_CLIP_INPUT($13)
	sw $3, SP_CLIP_INPUT+16($13)
	beq $16, $0, .Lgt3_area_check
	sw $4, SP_CLIP_INPUT+32($13)
	bgez $15, .Lgt3_rescale_verts
	nop
	lh $3, SP_CLIP_INPUT+16($13)
	lh $7, SP_CLIP_INPUT+18($13)
	ctc2 $3, $0
	lh $8, SP_CLIP_INPUT+20($13)
	ctc2 $7, $2
	lh $2, SP_CLIP_INPUT+32($13)
	ctc2 $8, $4
	lh $3, SP_CLIP_INPUT+34($13)
	mtc2 $2, $9
	lh $2, SP_CLIP_INPUT+36($13)
	mtc2 $3, $10
	mtc2 $2, $11
	lh $2, SP_CLIP_INPUT($13)
	lh $5, SP_CLIP_INPUT+2($13)
	c2 GTE_OP
	lh $6, SP_CLIP_INPUT+4($13)
	mfc2 $3, $25
	mfc2 $7, $26
	mult $2, $3
	mflo $4
	mfhi $3
	mfc2 $8, $27
	addiu $2, $0, 4096
	mult $5, $7
	ctc2 $2, $0
	ctc2 $2, $2
	ctc2 $2, $4
	mflo $2
	mfhi $5
	addu $4, $4, $2
	sltu $2, $4, $2
	mult $6, $8
	addu $3, $3, $5
	addu $3, $3, $2
	mflo $2
	mfhi $5
	addu $4, $4, $2
	sltu $2, $4, $2
	addu $3, $3, $5
	addu $3, $3, $2
	bgez $3, .Lgt3_next
	nop
.Lgt3_rescale_verts:
	lw $8, SP_SUBDIV_STACK($13)
	lw $6, SP_SUBDIV_STACK+4($13)
	lw $5, SP_SUBDIV_STACK+8($13)
	lh $2, 12($8)
	lh $3, 12($6)
	lh $4, 12($5)
	or $5, $2, $3
	or $5, $5, $4
	mtc2 $5, $30
	nop
	nop
	mfc2 $5, $31
	nop
	addiu $5, $5, -17
	blez $5, .Lgt3_subdiv_enter
	nop
	lh $2, SP_CLIP_INPUT($13)
	lh $3, SP_CLIP_INPUT+2($13)
	lh $4, SP_CLIP_INPUT+4($13)
	sllv $2, $2, $5
	sllv $3, $3, $5
	sllv $4, $4, $5
	sh $2, SP_CLIP_INPUT($13)
	sh $3, SP_CLIP_INPUT+2($13)
	sh $4, SP_CLIP_INPUT+4($13)
	lh $2, SP_CLIP_INPUT+16($13)
	lh $3, SP_CLIP_INPUT+18($13)
	lh $4, SP_CLIP_INPUT+20($13)
	sllv $2, $2, $5
	sllv $3, $3, $5
	sllv $4, $4, $5
	sh $2, SP_CLIP_INPUT+16($13)
	sh $3, SP_CLIP_INPUT+18($13)
	sh $4, SP_CLIP_INPUT+20($13)
	lh $2, SP_CLIP_INPUT+32($13)
	lh $3, SP_CLIP_INPUT+34($13)
	lh $4, SP_CLIP_INPUT+36($13)
	sllv $2, $2, $5
	sllv $3, $3, $5
	sllv $4, $4, $5
	sh $2, SP_CLIP_INPUT+32($13)
	sh $3, SP_CLIP_INPUT+34($13)
	j .Lgt3_subdiv_enter
	sh $4, SP_CLIP_INPUT+36($13)
.Lgt3_subdiv_push_child:
	lbu $3, 31($10)
	nop
	andi $3, $3, 0x3f
	or $3, $3, $2
	sb $3, 31($10)
	addiu $10, $10, 96
	sw $11, 0($10)
	sw $9, 4($10)
	j .Lgt3_subdiv_push
	sw $8, 8($10)
.Lgt3_area_check:
	bgez $12, .Lgt3_subdiv_check
	slti $2, $12, 1153
	subu $12, $0, $12
	slti $2, $12, 1153
.Lgt3_subdiv_check:
	bne $2, $0, .Lgt3_emit
	nop
.Lgt3_subdiv_enter:
	sw $10, SP_PRIM_OUT($13)
	sw $14, SP_SAVE_FACE($13)
	sw $11, SP_CLIP_BUCKET($13)
	sw $9, SP_CLIP_CODE($13)
	sw $18, SP_CLIP_TEX($13)
	swl $17, SP_CLIP_TEX+1($13)
	mfc2 $4, $20
	sll $9, $9, 0x8
	swl $9, SP_CLIP_INPUT+14($13)
	mfc2 $3, $21
	sll $4, $4, 0x8
	swl $4, SP_CLIP_INPUT+30($13)
	sll $3, $3, 0x8
	swl $3, SP_CLIP_INPUT+46($13)
	sh $17, SP_CLIP_INPUT+6($13)
	sh $18, SP_CLIP_INPUT+22($13)
	sh $19, SP_CLIP_INPUT+38($13)
	swc2 $12, SP_CLIP_INPUT+8($13)
	swc2 $13, SP_CLIP_INPUT+40($13)
	swc2 $14, SP_CLIP_INPUT+24($13)
	lui $6, SP_BASE_HI
	ori $6, $6, SP_CLIP_INPUT
	lui $14, SP_BASE_HI
	lw $7, SP_PRIM_OUT($14)
	addu $10, $14, $0
	ori $10, $10, SP_SUBDIV_STACK
	addu $5, $14, $0
	ori $5, $5, SP_SUBDIV_STACK
	addu $8, $14, $0
	ori $8, $8, SP_SUBDIV_STACK+12
	addu $3, $14, $0
	ori $3, $3, SP_CLIP_INPUT+15
.Lgt3_subdiv_reproj_loop:
	lbu $4, 0($3)
	sw $6, 0($5)
	andi $2, $4, 0x20
	beq $2, $0, .Lgt3_subdiv_reproj_next
	addiu $5, $5, 4
	lwc2 $0, 0($6)
	lwc2 $1, -11($3)
	nop
	c2 GTE_RTPS
	cfc2 $2, $31
	swc2 $14, -7($3)
	bltz $2, .Lgt3_subdiv_reproj_next
	andi $4, $4, 0x1f
	sb $4, 0($3)
.Lgt3_subdiv_reproj_next:
	addiu $3, $3, 16
	bne $5, $8, .Lgt3_subdiv_reproj_loop
	addiu $6, $6, 16
	sw $7, SP_SUBDIV_FIRST($14)
	sw $7, SP_SUBDIV_LAST($14)
	sll $7, $7, 0x8
	swl $7, SP_SUBDIV_TAG+2($14)
	addiu $22, $0, 9
	sb $22, SP_SUBDIV_TAG+3($14)
.Lgt3_subdiv_push:
	addiu $9, $10, 16
	lw $6, 0($10)
	lw $7, 4($10)
	lw $8, 8($10)
	lh $5, 0($6)
	lh $3, 0($7)
	lh $4, 0($8)
	addu $2, $5, $3
	sra $2, $2, 0x1
	sh $2, 16($10)
	addu $2, $3, $4
	sra $2, $2, 0x1
	sh $2, 16($9)
	addu $2, $4, $5
	sra $2, $2, 0x1
	sh $2, 32($9)
	lh $5, 2($6)
	lh $3, 2($7)
	lh $4, 2($8)
	addu $2, $5, $3
	sra $2, $2, 0x1
	sh $2, 2($9)
	addu $2, $3, $4
	sra $2, $2, 0x1
	sh $2, 18($9)
	addu $2, $4, $5
	sra $2, $2, 0x1
	sh $2, 34($9)
	lh $5, 4($6)
	lh $3, 4($7)
	lh $4, 4($8)
	addu $2, $5, $3
	sra $2, $2, 0x1
	sh $2, 4($9)
	addu $2, $3, $4
	sra $2, $2, 0x1
	sh $2, 20($9)
	addu $2, $4, $5
	sra $2, $2, 0x1
	sh $2, 36($9)
	lw $5, 12($6)
	lw $3, 12($7)
	lui $1, 0xfe
	ori $1, $1, 0xfefe
	and $5, $5, $1
	lw $4, 12($8)
	lui $1, 0xfe
	ori $1, $1, 0xfefe
	and $3, $3, $1
	addu $2, $5, $3
	sra $2, $2, 0x1
	sw $2, 12($9)
	lui $1, 0xfe
	ori $1, $1, 0xfefe
	and $4, $4, $1
	addu $2, $3, $4
	sra $2, $2, 0x1
	sw $2, 28($9)
	addu $2, $4, $5
	sra $2, $2, 0x1
	sw $2, 44($9)
	lwc2 $0, 0($9)
	lwc2 $1, 4($9)
	addiu $11, $9, 48
	c2 GTE_RTPS
	lbu $5, 6($6)
	lbu $3, 6($7)
	lbu $4, 6($8)
	addu $2, $5, $3
	sra $2, $2, 0x1
	sb $2, 6($9)
	addu $2, $3, $4
	sra $2, $2, 0x1
	sb $2, 22($9)
	addu $2, $4, $5
	sra $2, $2, 0x1
	sb $2, 38($9)
	lbu $5, 7($6)
	lbu $3, 7($7)
	lbu $4, 7($8)
	addu $2, $5, $3
	sra $2, $2, 0x1
	sb $2, 7($9)
	addu $2, $3, $4
	sra $2, $2, 0x1
	sb $2, 23($9)
	addu $2, $4, $5
	sra $2, $2, 0x1
	sb $2, 39($9)
	lhu $8, SP_NEAR_Z($14)
	lhu $2, SP_WIDTH($14)
	lhu $3, SP_HEIGHT($14)
	addiu $7, $2, -1
	addiu $3, $3, -1
.Lgt3_subdiv_proj_loop:
	cfc2 $6, $31
	lwc2 $0, 16($9)
	lwc2 $1, 20($9)
	swc2 $14, 8($9)
	mfc2 $2, $11
	c2 GTE_RTPS
	slt $4, $2, $8
	lh $2, 8($9)
	lh $5, 10($9)
	bgez $2, .Lgt3_subdiv_x_nonneg
	nop
	ori $4, $4, 0x2
.Lgt3_subdiv_x_nonneg:
	slt $2, $7, $2
	sll $2, $2, 0x2
	bgez $5, .Lgt3_subdiv_y_nonneg
	or $4, $4, $2
	ori $4, $4, 0x8
.Lgt3_subdiv_y_nonneg:
	slt $2, $3, $5
	sll $2, $2, 0x4
	bgez $6, .Lgt3_subdiv_flag_ok
	or $4, $4, $2
	ori $4, $4, 0x20
.Lgt3_subdiv_flag_ok:
	addiu $9, $9, 16
	bne $9, $11, .Lgt3_subdiv_proj_loop
	sb $4, -1($9)
	lw $5, SP_PRIM_OUT($14)
	lbu $17, SP_CLIP_CODE+3($14)
	lwl $15, SP_CLIP_TEX+1($14)
	lw $12, SP_CLIP_TEX($14)
	lui $16, 0x7700
	addiu $9, $0, 2
	addiu $11, $10, 8
.Lgt3_subdiv_seam_loop:
	bne $9, $0, .Lgt3_subdiv_seam_wrap
	addiu $3, $9, -1
	addiu $3, $0, 2
.Lgt3_subdiv_seam_wrap:
	sll $2, $3, 0x4
	addiu $2, $2, 16
	addu $8, $10, $2
	sll $2, $3, 0x2
	addu $2, $10, $2
	lw $6, 0($11)
	lw $7, 0($2)
	lbu $3, 15($8)
	lbu $2, 15($6)
	lbu $4, 15($7)
	or $2, $2, $3
	or $2, $2, $4
	andi $2, $2, 0x20
	bne $2, $0, .Lgt3_subdiv_seam_next
	addiu $3, $5, 40
	lwc2 $12, 8($6)
	lwc2 $13, 8($8)
	lwc2 $14, 8($7)
	swc2 $12, 8($5)
	swc2 $13, 20($5)
	c2 GTE_NCLIP
	lwr $15, 6($6)
	lwr $12, 6($8)
	sw $15, 12($5)
	lwr $2, 6($7)
	sw $12, 24($5)
	subu $3, $3, $16
	sw $2, 36($5)
	sw $3, 0($5)
	mfc2 $2, $24
	lw $4, 12($6)
	beq $2, $0, .Lgt3_subdiv_seam_next
	swc2 $14, 32($5)
	lw $3, 12($8)
	sw $4, 4($5)
	lw $2, 12($7)
	sw $3, 16($5)
	sw $2, 28($5)
	sb $17, 7($5)
	sw $5, SP_SUBDIV_LAST($14)
	addiu $5, $5, 40
.Lgt3_subdiv_seam_next:
	addiu $11, $11, -4
	addiu $9, $9, -1
	bgez $9, .Lgt3_subdiv_seam_loop
	sw $5, SP_PRIM_OUT($14)
	lw $3, SP_PRIM_OUT($14)
	lw $2, SP_PRIM_LIMIT($14)
	lw $4, SP_SUBDIV_FIRST($14)
	sltu $2, $2, $3
	beq $2, $0, .Lgt3_subdiv_child_init
	addiu $7, $0, 3
	j .Lgt3_subdiv_done
	sw $4, SP_PRIM_OUT($14)
.Lgt3_subdiv_child_init:
	addiu $2, $0, 3
.Lgt3_subdiv_child_loop:
	bne $7, $2, .Lgt3_subdiv_child_corner
	sll $2, $7, 0x2
	addiu $11, $10, 16
	addiu $9, $10, 32
	j .Lgt3_subdiv_child_area
	addiu $8, $10, 48
.Lgt3_subdiv_child_corner:
	addu $2, $10, $2
	lw $11, 0($2)
	sll $2, $7, 0x4
	addiu $2, $2, 16
	addu $9, $10, $2
	beq $7, $0, .Lgt3_subdiv_child_wrap
	addiu $3, $10, 16
	addiu $2, $7, -1
	sll $2, $2, 0x4
	j .Lgt3_subdiv_child_v2
	addu $2, $3, $2
.Lgt3_subdiv_child_wrap:
	addiu $2, $10, 48
.Lgt3_subdiv_child_v2:
	addu $8, $2, $0
.Lgt3_subdiv_child_area:
	lbu $5, 15($11)
	lbu $3, 15($9)
	lbu $4, 15($8)
	and $2, $5, $3
	and $2, $2, $4
	andi $2, $2, 0x1f
	bne $2, $0, .Lgt3_subdiv_child_next
	or $2, $5, $3
	or $2, $2, $4
	andi $2, $2, 0x20
	bne $2, $0, .Lgt3_subdiv_child_recurse
	addiu $2, $14, SP_SUBDIV_LAST_FRAME
	lw $4, SP_PRIM_OUT($14)
	lwc2 $12, 8($11)
	lwc2 $13, 8($9)
	lwc2 $14, 8($8)
	swc2 $12, 8($4)
	swc2 $13, 20($4)
	c2 GTE_NCLIP
	addiu $6, $4, 40
	lui $3, 0x7700
	lhu $12, SP_SUBDIV_MAX_AREA($14)
	lwl $2, SP_CLIP_TEX+1($14)
	lwr $2, 6($11)
	lw $5, SP_CLIP_TEX($14)
	lwr $5, 6($9)
	sw $2, 12($4)
	mfc2 $2, $24
	swc2 $14, 32($4)
	bgez $2, .Lgt3_subdiv_child_abs_area
	subu $6, $6, $3
	subu $2, $0, $2
.Lgt3_subdiv_child_abs_area:
	sltu $2, $12, $2
	sw $6, 0($4)
	bne $2, $0, .Lgt3_subdiv_child_recurse
	addiu $2, $14, SP_SUBDIV_LAST_FRAME
	lwr $2, 6($8)
	sw $5, 24($4)
	lw $3, 12($11)
	sw $2, 36($4)
	lw $2, 12($9)
	sw $3, 4($4)
	lw $3, 12($8)
	sw $2, 16($4)
	lbu $2, SP_CLIP_CODE+3($14)
	sw $3, 28($4)
	sb $2, 7($4)
	sw $4, SP_SUBDIV_LAST($14)
	addiu $4, $4, 40
	sw $4, SP_PRIM_OUT($14)
	j .Lgt3_subdiv_child_test
	addiu $7, $7, -1
.Lgt3_subdiv_child_recurse:
	bne $10, $2, .Lgt3_subdiv_push_child
	sll $2, $7, 0x6
.Lgt3_subdiv_child_next:
	addiu $7, $7, -1
.Lgt3_subdiv_child_test:
	bgez $7, .Lgt3_subdiv_child_loop
	addiu $2, $0, 3
	addiu $2, $14, SP_SUBDIV_STACK
	beq $10, $2, .Lgt3_subdiv_finish
	nop
	lbu $7, -65($10)
	addiu $10, $10, -96
	j .Lgt3_subdiv_child_next
	srl $7, $7, 0x6
.Lgt3_subdiv_finish:
	lw $6, SP_PRIM_OUT($14)
	lw $2, SP_PRIM_LIMIT($14)
	lw $3, SP_SUBDIV_FIRST($14)
	sltu $2, $2, $6
	beq $2, $0, .Lgt3_subdiv_splice
	nop
	j .Lgt3_subdiv_done
	sw $3, SP_PRIM_OUT($14)
.Lgt3_subdiv_splice:
	lw $4, SP_CLIP_BUCKET($14)
	beq $6, $3, .Lgt3_subdiv_done
	sll $5, $3, 0x8
	lw $3, SP_SUBDIV_LAST($14)
	lwl $2, 2($4)
	swl $5, 2($4)
	swl $2, 2($3)
.Lgt3_subdiv_done:
	lw $10, SP_PRIM_OUT($13)
	lw $2, SP_PRIM_LIMIT($13)
	lw $14, SP_SAVE_FACE($13)
	sltu $2, $10, $2
	bne $2, $0, .Lgt3_next
	nop
	j .Lgt4_pass
	sw $10, SP_PRIM_OUT($13)
.Lgt3_emit:
	lw $2, SP_PRIM_LIMIT($13)
	lwl $3, 2($11)
	swc2 $20, 4($10)
	swc2 $21, 16($10)
	swc2 $22, 28($10)
	sw $17, 12($10)
	sw $18, 24($10)
	sw $19, 36($10)
	sltu $5, $2, $10
	swc2 $12, 8($10)
	swc2 $13, 32($10)
	swc2 $14, 20($10)
	lui $2, 0x900
	sll $4, $10, 0x8
	srl $3, $3, 0x8
	or $3, $3, $2
	sw $3, 0($10)
	addiu $10, $10, 40
	bne $5, $0, .Lgt3_save_prim
	swl $4, 2($11)
.Lgt3_next:
	addiu $14, $14, 32
	bne $14, $20, .Lgt3_loop
	nop
.Lgt3_save_prim:
	sw $10, SP_PRIM_OUT($13)
/* Pass 8: clipped Gouraud-shaded textured quads (GT4) with 6-level affine subdivision. */
.Lgt4_pass:
	lhu $4, 62($21)
	lw $16, 32($21)
	beq $4, $0, .Lreturn
	lui $14, SP_BASE_HI
	addiu $2, $0, 2048
	sh $2, SP_SUBDIV_MAX_AREA($14)
	lw $15, SP_PRIM_OUT($14)
	lw $3, 0($16)
	sll $2, $4, 0x3
	addu $2, $2, $4
	sll $2, $2, 0x2
	addu $2, $16, $2
	sw $3, SP_PREFETCH_W0($14)
	sw $2, SP_SAVE_END($14)
.Lgt4_loop:
	lw $4, SP_VERT_CACHE($14)
	lw $18, SP_PREFETCH_W0($14)
	lw $3, 36($16)
	sll $9, $18, 0x4
	andi $9, $9, 0x3ff0
	addu $9, $9, $4
	sw $9, SP_SUBDIV_STACK($14)
	sra $12, $18, 0x6
	lw $17, 4($16)
	sw $3, SP_PREFETCH_W0($14)
	andi $12, $12, 0x3ff0
	addu $12, $12, $4
	sw $12, SP_SUBDIV_STACK+4($14)
	sra $13, $18, 0x10
	lw $3, 4($9)
	andi $13, $13, 0x3ff0
	addu $13, $13, $4
	sw $13, SP_SUBDIV_STACK+8($14)
	sll $11, $17, 0x4
	andi $11, $11, 0x3ff0
	lw $2, 4($12)
	swl $3, SP_CLIP_INPUT+5($14)
	sb $3, SP_CLIP_INPUT+15($14)
	addu $11, $11, $4
	sw $11, SP_SUBDIV_STACK+12($14)
	srl $7, $18, 0x1e
	lw $8, 4($13)
	swl $2, SP_CLIP_INPUT+21($14)
	sb $2, SP_CLIP_INPUT+31($14)
	and $4, $3, $2
	or $5, $3, $2
	andi $7, $7, 0x1
	lw $10, 4($11)
	swl $8, SP_CLIP_INPUT+37($14)
	sb $8, SP_CLIP_INPUT+47($14)
	slt $1, $3, $2
	bne $1, $7, .Lgt4_z_v01
	addu $6, $3, $0
	addu $6, $2, $0
.Lgt4_z_v01:
	lw $24, 8($16)
	swl $10, SP_CLIP_INPUT+53($14)
	sb $10, SP_CLIP_INPUT+63($14)
	and $2, $8, $10
	or $3, $8, $10
	lw $19, 8($9)
	mtc2 $24, $6
	and $2, $4, $2
	andi $2, $2, 0x1f
	bne $2, $0, .Lgt4_next
	or $24, $5, $3
	lw $5, 8($12)
	mtc2 $19, $14
	addiu $2, $0, 1024
	slt $1, $6, $8
	bne $1, $7, .Lgt4_z_v02
	and $2, $17, $2
	addu $6, $8, $0
.Lgt4_z_v02:
	slt $1, $6, $10
	lw $3, SP_DEPTH_SHIFT($14)
	lw $2, SP_RENDER_MODE($14)
	lw $4, 8($13)
	mtc2 $5, $12
	sw $5, SP_CLIP_INPUT+24($14)
	bne $1, $7, .Lgt4_z_done
	sra $6, $6, 0x10
	sra $6, $10, 0x10
.Lgt4_z_done:
	sllv $6, $6, $3
	sra $6, $6, 0xd
	subu $7, $0, $7
	bgez $6, .Lgt4_z_nonneg
	andi $7, $7, 0x60
	addu $6, $0, $0
.Lgt4_z_nonneg:
	addu $6, $6, $7
	lw $3, 8($11)
	mtc2 $4, $13
	slti $20, $6, 4096
	bne $20, $0, .Lgt4_ot_clamped
	sll $6, $6, 0x2
	addiu $6, $0, 16380
.Lgt4_ot_clamped:
	c2 GTE_NCLIP
	lw $2, SP_OT($14)
	lw $25, 0($9)
	addu $20, $2, $6
	addiu $2, $0, 0
	mfc2 $6, $24
	mtc2 $3, $15
	subu $6, $0, $6
	addiu $17, $6, -1
	c2 GTE_NCLIP
	lw $5, 24($16)
	mtc2 $2, $8
	sw $19, SP_CLIP_INPUT+8($14)
	sw $4, SP_CLIP_INPUT+40($14)
	sw $3, SP_CLIP_INPUT+56($14)
	mfc2 $8, $24
	lw $4, 28($16)
	c2 GTE_DPCS
	or $2, $6, $8
	andi $9, $24, 0x20
	or $2, $2, $9
	addiu $10, $9, -32
	lw $3, 32($16)
	beq $2, $0, .Lgt4_next
	addiu $7, $8, -1
	mfc2 $24, $22
	mtc2 $5, $20
	mtc2 $4, $21
	lw $4, 0($12)
	mtc2 $3, $22
	and $2, $17, $7
	and $2, $2, $18
	c2 GTE_DPCT
	and $2, $2, $10
	lw $3, 0($13)
	bltz $2, .Lgt4_next
	nop
	lw $2, 0($11)
	sw $25, SP_CLIP_INPUT($14)
	sw $4, SP_CLIP_INPUT+16($14)
	sw $3, SP_CLIP_INPUT+32($14)
	addu $3, $6, $8
	bgez $3, .Lgt4_area_nonneg
	sw $2, SP_CLIP_INPUT+48($14)
	subu $3, $0, $3
.Lgt4_area_nonneg:
	lw $8, 12($16)
	lw $10, 16($16)
	lw $7, 20($16)
	beq $9, $0, .Lgt4_subdiv_check
	slti $2, $3, 2049
	bgez $18, .Lgt4_rescale_verts
	nop
	lh $2, SP_CLIP_INPUT+16($14)
	lh $3, SP_CLIP_INPUT+18($14)
	ctc2 $2, $0
	lh $2, SP_CLIP_INPUT+20($14)
	ctc2 $3, $2
	lh $3, SP_CLIP_INPUT+48($14)
	ctc2 $2, $4
	lh $4, SP_CLIP_INPUT+50($14)
	mtc2 $3, $9
	lh $2, SP_CLIP_INPUT+52($14)
	mtc2 $4, $10
	mtc2 $2, $11
	lwc2 $0, SP_CLIP_INPUT($14)
	lwc2 $1, SP_CLIP_INPUT+4($14)
	c2 GTE_OP
	lwc2 $2, SP_CLIP_INPUT+32($14)
	lwc2 $3, SP_CLIP_INPUT+36($14)
	mfc2 $2, $25
	mfc2 $3, $26
	mfc2 $4, $27
	sra $6, $2, 0x18
	andi $6, $6, 0xffff
	sra $5, $3, 0x18
	sll $5, $5, 0x10
	or $6, $6, $5
	ctc2 $6, $0
	sra $6, $4, 0x18
	andi $6, $6, 0xffff
	sra $5, $2, 0xc
	andi $5, $5, 0xfff
	sll $5, $5, 0x10
	or $6, $6, $5
	ctc2 $6, $1
	sra $6, $3, 0xc
	andi $6, $6, 0xfff
	sra $5, $4, 0xc
	andi $5, $5, 0xfff
	sll $5, $5, 0x10
	or $6, $6, $5
	ctc2 $6, $2
	andi $6, $2, 0xfff
	andi $5, $3, 0xfff
	sll $5, $5, 0x10
	or $6, $6, $5
	ctc2 $6, $3
	andi $6, $4, 0xfff
	ctc2 $6, $4
	c2 GTE_MVMVA_RT_V0_SF0
	mfc2 $4, $27
	mfc2 $2, $26
	mfc2 $5, $25
	c2 GTE_MVMVA_RT_V1_SF0
	sra $4, $4, 0xc
	addu $2, $2, $4
	sra $2, $2, 0xc
	addu $3, $5, $2
	mfc2 $4, $27
	mfc2 $2, $26
	mfc2 $5, $25
	sra $4, $4, 0xc
	addu $2, $2, $4
	sra $2, $2, 0xc
	addu $2, $5, $2
	subu $2, $0, $2
	addiu $1, $0, 4096
	ctc2 $1, $0
	ctc2 $0, $1
	ctc2 $1, $2
	ctc2 $0, $3
	ctc2 $1, $4
	or $3, $3, $2
	bgez $3, .Lgt4_next
	nop
.Lgt4_rescale_verts:
	lw $9, SP_SUBDIV_STACK($14)
	lw $12, SP_SUBDIV_STACK+4($14)
	lw $13, SP_SUBDIV_STACK+8($14)
	lw $11, SP_SUBDIV_STACK+12($14)
	lh $5, 12($9)
	lh $3, 12($12)
	lh $4, 12($13)
	lh $2, 12($11)
	or $3, $5, $3
	or $2, $4, $2
	or $5, $3, $2
	mtc2 $5, $30
	nop
	nop
	mfc2 $5, $31
	nop
	addiu $5, $5, -17
	blez $5, .Lgt4_subdiv_enter
	nop
	lh $2, SP_CLIP_INPUT($14)
	lh $3, SP_CLIP_INPUT+2($14)
	lh $4, SP_CLIP_INPUT+4($14)
	sllv $2, $2, $5
	sllv $3, $3, $5
	sllv $4, $4, $5
	sh $2, SP_CLIP_INPUT($14)
	sh $3, SP_CLIP_INPUT+2($14)
	sh $4, SP_CLIP_INPUT+4($14)
	lh $2, SP_CLIP_INPUT+16($14)
	lh $3, SP_CLIP_INPUT+18($14)
	lh $4, SP_CLIP_INPUT+20($14)
	sllv $2, $2, $5
	sllv $3, $3, $5
	sllv $4, $4, $5
	sh $2, SP_CLIP_INPUT+16($14)
	sh $3, SP_CLIP_INPUT+18($14)
	sh $4, SP_CLIP_INPUT+20($14)
	lh $2, SP_CLIP_INPUT+32($14)
	lh $3, SP_CLIP_INPUT+34($14)
	lh $4, SP_CLIP_INPUT+36($14)
	sllv $2, $2, $5
	sllv $3, $3, $5
	sllv $4, $4, $5
	sh $2, SP_CLIP_INPUT+32($14)
	sh $3, SP_CLIP_INPUT+34($14)
	sh $4, SP_CLIP_INPUT+36($14)
	lh $2, SP_CLIP_INPUT+48($14)
	lh $3, SP_CLIP_INPUT+50($14)
	lh $4, SP_CLIP_INPUT+52($14)
	sllv $2, $2, $5
	sllv $3, $3, $5
	sllv $4, $4, $5
	sh $2, SP_CLIP_INPUT+48($14)
	sh $3, SP_CLIP_INPUT+50($14)
	j .Lgt4_subdiv_enter
	sh $4, SP_CLIP_INPUT+52($14)
.Lgt4_subdiv_push_even:
	sw $9, 0($13)
	sw $10, 4($13)
	sw $11, 8($13)
	j .Lgt4_subdiv_push
	sw $8, 12($13)
.Lgt4_subdiv_check:
	bne $2, $0, .Lgt4_emit
	nop
.Lgt4_subdiv_enter:
	sw $15, SP_PRIM_OUT($14)
	sw $16, SP_SAVE_FACE($14)
	sw $20, SP_CLIP_BUCKET($14)
	sw $24, SP_CLIP_CODE($14)
	mfc2 $5, $20
	sll $24, $24, 0x8
	swl $24, SP_CLIP_INPUT+14($14)
	mfc2 $4, $21
	sll $5, $5, 0x8
	swl $5, SP_CLIP_INPUT+30($14)
	mfc2 $3, $22
	sll $4, $4, 0x8
	swl $4, SP_CLIP_INPUT+46($14)
	sll $3, $3, 0x8
	swl $3, SP_CLIP_INPUT+62($14)
	sw $10, SP_CLIP_TEX($14)
	swl $8, SP_CLIP_TEX+1($14)
	srl $2, $7, 0x10
	sh $8, SP_CLIP_INPUT+6($14)
	sh $10, SP_CLIP_INPUT+22($14)
	sh $7, SP_CLIP_INPUT+38($14)
	sh $2, SP_CLIP_INPUT+54($14)
	lui $6, SP_BASE_HI
	ori $6, $6, SP_CLIP_INPUT
	lui $15, SP_BASE_HI
	lw $7, SP_PRIM_OUT($15)
	addu $13, $15, $0
	ori $13, $13, SP_SUBDIV_STACK
	addu $5, $15, $0
	ori $5, $5, SP_SUBDIV_STACK
	addu $8, $15, $0
	ori $8, $8, SP_SUBDIV_STACK+16
	addu $3, $15, $0
	ori $3, $3, SP_CLIP_INPUT+15
.Lgt4_subdiv_reproj_loop:
	lbu $4, 0($3)
	sw $6, 0($5)
	andi $2, $4, 0x20
	beq $2, $0, .Lgt4_subdiv_reproj_next
	addiu $5, $5, 4
	lwc2 $0, 0($6)
	lwc2 $1, -11($3)
	nop
	c2 GTE_RTPS
	cfc2 $2, $31
	swc2 $14, -7($3)
	bltz $2, .Lgt4_subdiv_reproj_next
	andi $4, $4, 0x1f
	sb $4, 0($3)
.Lgt4_subdiv_reproj_next:
	addiu $3, $3, 16
	bne $5, $8, .Lgt4_subdiv_reproj_loop
	addiu $6, $6, 16
	sw $7, SP_SUBDIV_FIRST($15)
	sw $7, SP_SUBDIV_LAST($15)
	sll $7, $7, 0x8
	swl $7, SP_SUBDIV_TAG+2($15)
	addiu $22, $0, 12
	sb $22, SP_SUBDIV_TAG+3($15)
.Lgt4_subdiv_push:
	addiu $12, $13, 16
	lw $8, 0($13)
	lw $9, 4($13)
	lw $10, 8($13)
	lw $11, 12($13)
	lh $6, 0($8)
	lh $3, 0($9)
	lh $5, 0($10)
	addu $7, $6, $3
	sra $2, $7, 0x1
	sh $2, 16($12)
	lh $4, 0($11)
	addu $2, $3, $5
	sra $2, $2, 0x1
	sh $2, 32($12)
	addu $3, $5, $4
	sra $2, $3, 0x1
	sh $2, 48($12)
	addu $2, $4, $6
	sra $2, $2, 0x1
	sh $2, 64($12)
	addu $2, $7, $3
	sra $2, $2, 0x2
	sh $2, 16($13)
	lh $6, 2($8)
	lh $3, 2($9)
	lh $5, 2($10)
	addu $7, $6, $3
	sra $2, $7, 0x1
	sh $2, 18($12)
	lh $4, 2($11)
	addu $2, $3, $5
	sra $2, $2, 0x1
	sh $2, 34($12)
	addu $3, $5, $4
	sra $2, $3, 0x1
	sh $2, 50($12)
	addu $2, $4, $6
	sra $2, $2, 0x1
	sh $2, 66($12)
	addu $2, $7, $3
	sra $2, $2, 0x2
	sh $2, 2($12)
	lh $6, 4($8)
	lh $3, 4($9)
	lh $5, 4($10)
	addu $7, $6, $3
	sra $2, $7, 0x1
	sh $2, 20($12)
	lh $4, 4($11)
	addu $2, $3, $5
	sra $2, $2, 0x1
	sh $2, 36($12)
	addu $3, $5, $4
	sra $2, $3, 0x1
	sh $2, 52($12)
	addu $2, $4, $6
	sra $2, $2, 0x1
	sh $2, 68($12)
	addu $2, $7, $3
	sra $2, $2, 0x2
	sh $2, 4($12)
	lw $6, 12($8)
	lw $2, 12($9)
	lui $1, 0xfe
	ori $1, $1, 0xfefe
	and $6, $6, $1
	lw $3, 12($10)
	lui $1, 0xfe
	ori $1, $1, 0xfefe
	and $2, $2, $1
	addu $5, $6, $2
	sra $5, $5, 0x1
	sw $5, 28($12)
	lw $4, 12($11)
	lui $1, 0xfe
	ori $1, $1, 0xfefe
	and $3, $3, $1
	addu $2, $2, $3
	sra $2, $2, 0x1
	sw $2, 44($12)
	lui $1, 0xfe
	ori $1, $1, 0xfefe
	and $4, $4, $1
	addu $3, $3, $4
	sra $3, $3, 0x1
	sw $3, 60($12)
	lui $1, 0xfe
	ori $1, $1, 0xfefe
	and $5, $5, $1
	addu $2, $4, $6
	sra $2, $2, 0x1
	sw $2, 76($12)
	lui $1, 0xfe
	ori $1, $1, 0xfefe
	and $3, $3, $1
	addu $2, $5, $3
	sra $2, $2, 0x1
	sw $2, 12($12)
	lwc2 $0, 0($12)
	lwc2 $1, 4($12)
	addiu $16, $12, 80
	c2 GTE_RTPS
	lbu $6, 6($8)
	lbu $3, 6($9)
	lbu $5, 6($10)
	addu $7, $6, $3
	sra $2, $7, 0x1
	sb $2, 22($12)
	lbu $4, 6($11)
	addu $2, $3, $5
	sra $2, $2, 0x1
	sb $2, 38($12)
	addu $3, $5, $4
	sra $2, $3, 0x1
	sb $2, 54($12)
	addu $2, $4, $6
	sra $2, $2, 0x1
	sb $2, 70($12)
	addu $2, $7, $3
	sra $2, $2, 0x2
	sb $2, 6($12)
	lbu $6, 7($8)
	lbu $3, 7($9)
	lbu $5, 7($10)
	addu $7, $6, $3
	sra $2, $7, 0x1
	sb $2, 23($12)
	lbu $4, 7($11)
	addu $2, $3, $5
	sra $2, $2, 0x1
	sb $2, 39($12)
	addu $3, $5, $4
	sra $2, $3, 0x1
	sb $2, 55($12)
	addu $2, $4, $6
	sra $2, $2, 0x1
	sb $2, 71($12)
	addu $2, $7, $3
	sra $2, $2, 0x2
	sb $2, 7($12)
	lhu $8, SP_NEAR_Z($15)
	lhu $2, SP_WIDTH($15)
	lhu $3, SP_HEIGHT($15)
	addiu $7, $2, -1
	addiu $3, $3, -1
.Lgt4_subdiv_proj_loop:
	cfc2 $6, $31
	lwc2 $0, 16($12)
	lwc2 $1, 20($12)
	swc2 $14, 8($12)
	mfc2 $2, $11
	c2 GTE_RTPS
	slt $4, $2, $8
	lh $2, 8($12)
	lh $5, 10($12)
	bgez $2, .Lgt4_subdiv_x_nonneg
	nop
	ori $4, $4, 0x2
.Lgt4_subdiv_x_nonneg:
	slt $2, $7, $2
	sll $2, $2, 0x2
	bgez $5, .Lgt4_subdiv_y_nonneg
	or $4, $4, $2
	ori $4, $4, 0x8
.Lgt4_subdiv_y_nonneg:
	slt $2, $3, $5
	sll $2, $2, 0x4
	bgez $6, .Lgt4_subdiv_flag_ok
	or $4, $4, $2
	ori $4, $4, 0x20
.Lgt4_subdiv_flag_ok:
	addiu $12, $12, 16
	bne $12, $16, .Lgt4_subdiv_proj_loop
	sb $4, -1($12)
	lw $5, SP_PRIM_OUT($15)
	lbu $16, SP_CLIP_CODE+3($15)
	lwl $12, SP_CLIP_TEX+1($15)
	lw $11, SP_CLIP_TEX($15)
	lui $17, 0x7700
	addiu $16, $16, -8
	addiu $9, $0, 3
	addiu $10, $13, 12
	addiu $3, $9, -1
.Lgt4_subdiv_seam_loop:
	andi $3, $3, 0x3
	sll $2, $3, 0x4
	addiu $2, $2, 32
	addu $8, $13, $2
	sll $3, $3, 0x2
	addu $3, $13, $3
	lw $6, 0($10)
	lw $7, 0($3)
	lbu $3, 15($8)
	lbu $2, 15($6)
	lbu $4, 15($7)
	or $2, $2, $3
	or $2, $2, $4
	andi $2, $2, 0x20
	bne $2, $0, .Lgt4_subdiv_seam_next
	addiu $3, $5, 40
	lwc2 $12, 8($6)
	lwc2 $13, 8($8)
	lwc2 $14, 8($7)
	swc2 $12, 8($5)
	swc2 $13, 20($5)
	c2 GTE_NCLIP
	lwr $12, 6($6)
	lwr $11, 6($8)
	sw $12, 12($5)
	lwr $2, 6($7)
	sw $11, 24($5)
	subu $3, $3, $17
	sw $2, 36($5)
	sw $3, 0($5)
	mfc2 $2, $24
	lw $4, 12($6)
	beq $2, $0, .Lgt4_subdiv_seam_next
	swc2 $14, 32($5)
	lw $3, 12($8)
	sw $4, 4($5)
	lw $2, 12($7)
	sw $3, 16($5)
	sw $2, 28($5)
	sb $16, 7($5)
	sw $5, SP_SUBDIV_LAST($15)
	addiu $5, $5, 40
.Lgt4_subdiv_seam_next:
	addiu $10, $10, -4
	addiu $9, $9, -1
	sw $5, SP_PRIM_OUT($15)
	bgez $9, .Lgt4_subdiv_seam_loop
	addiu $3, $9, -1
	lw $3, SP_PRIM_OUT($15)
	lw $2, SP_PRIM_LIMIT($15)
	lw $4, SP_SUBDIV_FIRST($15)
	sltu $2, $2, $3
	beq $2, $0, .Lgt4_subdiv_child_init
	addiu $7, $0, 3
	j .Lgt4_subdiv_done
	sw $4, SP_PRIM_OUT($15)
.Lgt4_subdiv_child_init:
	addiu $2, $7, -1
.Lgt4_subdiv_child_loop:
	andi $4, $2, 0x3
	sll $3, $7, 0x2
	addu $3, $13, $3
	sll $2, $7, 0x4
	addiu $2, $2, 32
	addu $10, $13, $2
	addiu $11, $13, 16
	sll $2, $4, 0x4
	addiu $2, $2, 32
	addu $8, $13, $2
	lw $9, 0($3)
	lbu $5, 15($10)
	lbu $3, 15($11)
	lbu $6, 15($9)
	lbu $4, 15($8)
	and $2, $6, $5
	and $2, $2, $3
	and $2, $2, $4
	andi $2, $2, 0x1f
	bne $2, $0, .Lgt4_subdiv_child_next
	or $2, $6, $5
	or $2, $2, $3
	or $2, $2, $4
	andi $2, $2, 0x20
	bne $2, $0, .Lgt4_subdiv_child_recurse
	addiu $2, $15, SP_SUBDIV_LAST_FRAME
	lw $6, SP_PRIM_OUT($15)
	lwc2 $12, 8($10)
	lwc2 $13, 8($9)
	lwc2 $14, 8($11)
	swc2 $12, 20($6)
	swc2 $13, 8($6)
	c2 GTE_NCLIP
	lw $2, 12($9)
	lw $3, 12($10)
	sw $2, 4($6)
	lw $4, 12($11)
	sw $3, 16($6)
	lw $2, 12($8)
	sw $4, 40($6)
	sw $2, 28($6)
	mfc2 $5, $24
	lwc2 $12, 8($8)
	lwl $2, SP_CLIP_TEX+1($15)
	lw $3, SP_CLIP_TEX($15)
	c2 GTE_NCLIP
	lwr $2, 6($9)
	lwr $3, 6($10)
	sw $2, 12($6)
	lwr $4, 6($11)
	sw $3, 24($6)
	lwr $2, 6($8)
	sw $4, 48($6)
	sw $2, 36($6)
	mfc2 $2, $24
	lhu $3, SP_SUBDIV_MAX_AREA($15)
	subu $2, $5, $2
	bgez $2, .Lgt4_subdiv_child_abs_area
	swc2 $12, 32($6)
	subu $2, $0, $2
.Lgt4_subdiv_child_abs_area:
	sltu $2, $3, $2
	swc2 $14, 44($6)
	bne $2, $0, .Lgt4_subdiv_child_recurse
	addiu $2, $15, SP_SUBDIV_LAST_FRAME
	lbu $3, SP_CLIP_CODE+3($15)
	addiu $2, $6, 52
	lui $4, 0x7400
	subu $2, $2, $4
	sw $2, 0($6)
	sb $3, 7($6)
	sw $6, SP_SUBDIV_LAST($15)
	addiu $6, $6, 52
	sw $6, SP_PRIM_OUT($15)
	j .Lgt4_subdiv_child_test
	addiu $7, $7, -1
.Lgt4_subdiv_child_recurse:
	beq $13, $2, .Lgt4_subdiv_child_next
	sll $2, $7, 0x6
	lbu $4, 31($13)
	nop
	andi $3, $4, 0x3f
	or $4, $3, $2
	sb $4, 31($13)
	beq $4, $0, .Lgt4_subdiv_push_even
	addiu $13, $13, 96
	sw $8, 0($13)
	sw $9, 4($13)
	sw $10, 8($13)
	j .Lgt4_subdiv_push
	sw $11, 12($13)
.Lgt4_subdiv_child_next:
	addiu $7, $7, -1
.Lgt4_subdiv_child_test:
	bgez $7, .Lgt4_subdiv_child_loop
	addiu $2, $7, -1
	addiu $2, $15, SP_SUBDIV_STACK
	beq $13, $2, .Lgt4_subdiv_finish
	nop
	lbu $7, -65($13)
	addiu $13, $13, -96
	j .Lgt4_subdiv_child_next
	srl $7, $7, 0x6
.Lgt4_subdiv_finish:
	lw $6, SP_PRIM_OUT($15)
	lw $2, SP_PRIM_LIMIT($15)
	lw $3, SP_SUBDIV_FIRST($15)
	sltu $2, $2, $6
	beq $2, $0, .Lgt4_subdiv_splice
	nop
	j .Lgt4_subdiv_done
	sw $3, SP_PRIM_OUT($15)
.Lgt4_subdiv_splice:
	lw $4, SP_CLIP_BUCKET($15)
	beq $6, $3, .Lgt4_subdiv_done
	sll $5, $3, 0x8
	lw $3, SP_SUBDIV_LAST($15)
	lwl $2, 2($4)
	swl $5, 2($4)
	swl $2, 2($3)
.Lgt4_subdiv_done:
	lw $15, SP_PRIM_OUT($14)
	lw $16, SP_SAVE_FACE($14)
	lw $2, SP_PRIM_LIMIT($14)
	nop
	sltu $2, $15, $2
	bne $2, $0, .Lgt4_next
	nop
	j .Lreturn
	sw $15, SP_PRIM_OUT($14)
.Lgt4_emit:
	lw $2, SP_PRIM_LIMIT($14)
	lwl $3, 2($20)
	sw $24, 4($15)
	sltu $4, $2, $15
	sw $8, 12($15)
	sw $10, 24($15)
	sw $7, 48($15)
	swl $7, 37($15)
	swc2 $20, 16($15)
	swc2 $21, 40($15)
	swc2 $22, 28($15)
	lui $2, 0xc00
	swc2 $12, 44($15)
	lw $5, SP_CLIP_INPUT+24($14)
	swc2 $13, 8($15)
	srl $3, $3, 0x8
	sw $5, 20($15)
	or $3, $3, $2
	swc2 $14, 32($15)
	sll $2, $15, 0x8
	sw $3, 0($15)
	addiu $15, $15, 52
	bne $4, $0, .Lgt4_save_prim
	swl $2, 2($20)
.Lgt4_next:
	lw $2, SP_SAVE_END($14)
	addiu $16, $16, 36
	bne $16, $2, .Lgt4_loop
	nop
.Lgt4_save_prim:
	sw $15, SP_PRIM_OUT($14)
.Lreturn:
	lw $31, 16444($sp)
	lw $22, 16440($sp)
	lw $21, 16436($sp)
	lw $20, 16432($sp)
	lw $19, 16428($sp)
	lw $18, 16424($sp)
	lw $17, 16420($sp)
	lw $16, 16416($sp)
	jr $31
	addiu $sp, $sp, 16448
.set at
.set reorder
	.end	race_render_clipped_object_part
