/* Hand-written COP2/GTE Scratchpad (0x1f800000) unclipped trackside object
 * renderer. Renders eight primitive passes in order: F3, F4, G3, G4 and
 * FT3, FT4, GT3, GT4 (with GTE depth-cued lighting via DPCS/DPCT and 6-level
 * affine midpoint subdivision with T-junction seam fillers in Scratchpad
 * 0x1f8000e8..0x1f800387).
 *
 * Uses numeric GPRs ($0-$31, $sp) and numeric COP2 registers ($0-$31);
 * COP2 $0 (VXY0 / RT11_RT12) is distinct from GPR $0 (zero). */

	.text
	.align	2

/* GTE COP2 command encodings (c2 <imm25>). */
	.equ	GTE_RTPS,		0x180001	/* cmd=0x01 sf=1 lm=0: single-vertex perspective */
	.equ	GTE_RTPT,		0x280030	/* cmd=0x30 sf=1 lm=0: triple-vertex perspective */
	.equ	GTE_NCLIP,		0x1400006	/* cmd=0x06 sf=0 lm=0: 2D normal-clip cross product */
	.equ	GTE_DPCS,		0x780010	/* cmd=0x10 sf=1 lm=0: single-color depth cue */
	.equ	GTE_DPCT,		0xf8002a	/* cmd=0x2a sf=1 lm=0: triple-color depth cue */

/* Scratchpad (0x1f800000) layout shared with race_course_render.c. */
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

/* race_render_unclipped_object_part(const void *part)
 *   In:        $4 (a0) = trackside object LOD part header (vertex table ptr
 *                        @ +0; F3, F4, G3, G4, FT3, FT4, GT3, GT4 stream ptrs
 *                        @ +4..+32; u16 counts @ +48..+62); Scratchpad camera,
 *                        OT, prim, depth-shift, and COP2 RT/TR/fog state
 *                        loaded by caller
 *   Out:       updates SP_PRIM_OUT and links primitives into SP_OT
 *   Clobbers:  $1-$15, $24-$25; Scratchpad SP_VERT_CACHE and subdivision
 *              workspace (156..940); COP2 data V0-V2/RGBC/IR0/SXY0-SXY2/
 *              SZ1-SZ3/RGB0-RGB2/MAC0 and ctrl FLAG
 *   Preserves: $16-$23, $28-$31; COP2 RT/TR/LLM/LCM/BK/FC */
	.globl	race_render_unclipped_object_part
	.ent	race_render_unclipped_object_part
race_render_unclipped_object_part:
.set noreorder
.set noat
	addiu $sp, $sp, -16
	sw $16, 0($sp)
	addu $16, $4, $0
	sw $18, 8($sp)
	sw $17, 4($sp)
	lw $2, 0($16)
	lui $1, SP_BASE_HI
	sw $2, SP_VERT_CACHE($1)
/* Pass 1: flat-shaded untextured triangles (F3). */
	lhu $3, 48($16)
	lw $10, 4($16)
	beq $3, $0, .Lf4_pass
	lui $12, SP_BASE_HI
	lw $8, SP_PRIM_OUT($12)
	sll $2, $3, 0x1
	addu $2, $2, $3
	sll $2, $2, 0x2
	addu $13, $10, $2
.Lf3_loop:
	lw $3, SP_VERT_CACHE($12)
	lw $9, 0($10)
	lw $11, 4($10)
	sll $2, $9, 0x3
	andi $2, $2, 0x1ff8
	addu $2, $2, $3
	lw $6, 0($2)
	lw $7, 4($2)
	sra $2, $9, 0x7
	andi $2, $2, 0x1ff8
	addu $2, $2, $3
	lw $4, 0($2)
	lw $5, 4($2)
	sra $2, $9, 0x11
	andi $2, $2, 0x1ff8
	addu $2, $2, $3
	lw $3, 0($2)
	lw $2, 4($2)
	mtc2 $6, $0
	mtc2 $7, $1
	mtc2 $4, $4
	mtc2 $5, $5
	mtc2 $3, $2
	mtc2 $2, $3
	c2 GTE_RTPT
	lw $2, 8($10)
	nop
	mtc2 $2, $6
	cfc2 $2, $31
	mfc2 $5, $17
	mfc2 $7, $18
	mfc2 $6, $19
	c2 GTE_NCLIP
	mfc2 $3, $24
	nop
	bltz $2, .Lf3_next
	and $4, $3, $9
	beq $3, $0, .Lf3_next
	nop
	bltz $4, .Lf3_next
	nop
	lw $2, SP_RENDER_MODE($12)
	addiu $2, $0, 1024
	and $2, $11, $2
	addiu $2, $0, 0
	mtc2 $2, $8
	c2 GTE_DPCS
	lw $3, SP_DEPTH_SHIFT($12)
	srl $2, $9, 0x1e
	andi $2, $2, 0x1
	lw $4, SP_OT($12)
	slt $1, $5, $6
	bne $1, $2, .Lf3_z_v01
	nop
	addu $5, $6, $0
.Lf3_z_v01:
	slt $1, $5, $7
	bne $1, $2, .Lf3_z_done
	sra $5, $5, 0x0
	sra $5, $7, 0x0
.Lf3_z_done:
	sllv $5, $5, $3
	srl $5, $5, 0xd
	subu $2, $0, $2
	andi $2, $2, 0x60
	addu $5, $5, $2
	slti $6, $5, 4096
	bne $6, $0, .Lf3_ot_clamped
	sll $5, $5, 0x2
	addiu $5, $0, 16380
.Lf3_ot_clamped:
	addu $6, $4, $5
	lw $3, SP_PRIM_LIMIT($12)
	lwl $4, 2($6)
	swc2 $22, 4($8)
	sll $2, $8, 0x8
	swl $2, 2($6)
	swc2 $12, 8($8)
	swc2 $13, 16($8)
	swc2 $14, 12($8)
	addiu $2, $0, 4
	sb $2, 3($8)
	sltu $2, $3, $8
	swl $4, 2($8)
	bne $2, $0, .Lf3_save_prim
	addiu $8, $8, 20
.Lf3_next:
	addiu $10, $10, 12
	bne $10, $13, .Lf3_loop
	nop
.Lf3_save_prim:
	sw $8, SP_PRIM_OUT($12)
/* Pass 2: flat-shaded untextured quads (F4). */
.Lf4_pass:
	lhu $3, 50($16)
	lw $13, 8($16)
	beq $3, $0, .Lg3_pass
	lui $14, SP_BASE_HI
	lw $11, SP_PRIM_OUT($14)
	sll $2, $3, 0x1
	addu $2, $2, $3
	sll $2, $2, 0x2
	addu $24, $13, $2
.Lf4_loop:
	lw $3, SP_VERT_CACHE($14)
	lw $12, 0($13)
	lw $15, 4($13)
	sll $2, $12, 0x3
	andi $2, $2, 0x1ff8
	addu $2, $2, $3
	lw $9, 0($2)
	lw $10, 4($2)
	sra $2, $12, 0x7
	andi $2, $2, 0x1ff8
	addu $2, $2, $3
	lw $6, 0($2)
	lw $7, 4($2)
	sra $2, $12, 0x11
	andi $2, $2, 0x1ff8
	addu $2, $2, $3
	lw $4, 0($2)
	lw $5, 4($2)
	sll $2, $15, 0x3
	andi $2, $2, 0x1ff8
	addu $2, $2, $3
	lw $8, 0($2)
	lw $2, 4($2)
	mtc2 $9, $4
	mtc2 $10, $5
	mtc2 $6, $0
	mtc2 $7, $1
	mtc2 $4, $2
	mtc2 $5, $3
	c2 GTE_RTPT
	cfc2 $3, $31
	swc2 $12, SP_CLIP_INPUT+24($14)
	mfc2 $5, $17
	mfc2 $9, $18
	mfc2 $10, $19
	c2 GTE_NCLIP
	mtc2 $8, $0
	mtc2 $2, $1
	mfc2 $4, $24
	c2 GTE_RTPS
	cfc2 $2, $31
	mfc2 $8, $19
	c2 GTE_NCLIP
	mfc2 $6, $24
	or $2, $3, $2
	bltz $2, .Lf4_next
	nop
	subu $4, $0, $4
	addiu $7, $4, -1
	or $2, $4, $6
	beq $2, $0, .Lf4_next
	addiu $3, $6, -1
	and $2, $7, $3
	and $2, $2, $12
	bltz $2, .Lf4_next
	nop
	srl $3, $12, 0x1e
	andi $3, $3, 0x1
	slt $1, $5, $9
	bne $1, $3, .Lf4_z_v01
	nop
	addu $5, $9, $0
.Lf4_z_v01:
	slt $1, $5, $10
	bne $1, $3, .Lf4_z_v02
	nop
	addu $5, $10, $0
.Lf4_z_v02:
	slt $1, $5, $8
	bne $1, $3, .Lf4_z_done
	sra $5, $5, 0x0
	sra $5, $8, 0x0
.Lf4_z_done:
	lw $2, SP_DEPTH_SHIFT($14)
	lw $4, SP_OT($14)
	sllv $5, $5, $2
	srl $5, $5, 0xd
	subu $3, $0, $3
	andi $3, $3, 0x60
	addu $5, $5, $3
	slti $6, $5, 4096
	bne $6, $0, .Lf4_ot_clamped
	sll $5, $5, 0x2
	addiu $5, $0, 16380
.Lf4_ot_clamped:
	addu $6, $4, $5
	lw $3, 8($13)
	lw $2, SP_RENDER_MODE($14)
	addiu $2, $0, 1024
	and $2, $15, $2
	addiu $2, $0, 0
	mtc2 $3, $6
	mtc2 $2, $8
	nop
	c2 GTE_DPCS
	mfc2 $3, $22
	lw $4, SP_PRIM_LIMIT($14)
	sw $3, 4($11)
	lw $3, SP_CLIP_INPUT+24($14)
	lwl $2, 2($6)
	swc2 $13, 8($11)
	sw $3, 12($11)
	swc2 $14, 16($11)
	swc2 $12, 20($11)
	lui $3, 0x500
	srl $2, $2, 0x8
	or $2, $2, $3
	sw $2, 0($11)
	sll $2, $11, 0x8
	swl $2, 2($6)
	sltu $2, $4, $11
	bne $2, $0, .Lf4_save_prim
	addiu $11, $11, 24
.Lf4_next:
	addiu $13, $13, 12
	bne $13, $24, .Lf4_loop
	nop
.Lf4_save_prim:
	sw $11, SP_PRIM_OUT($14)
/* Pass 3: Gouraud-shaded untextured triangles (G3). */
.Lg3_pass:
	lhu $3, 52($16)
	lw $10, 12($16)
	beq $3, $0, .Lg4_pass
	lui $11, SP_BASE_HI
	lw $8, SP_PRIM_OUT($11)
	sll $2, $3, 0x2
	addu $2, $2, $3
	sll $2, $2, 0x2
	addu $13, $10, $2
.Lg3_loop:
	lw $3, SP_VERT_CACHE($11)
	lw $9, 0($10)
	lw $12, 4($10)
	sll $2, $9, 0x3
	andi $2, $2, 0x1ff8
	addu $2, $2, $3
	lw $6, 0($2)
	lw $7, 4($2)
	sra $2, $9, 0x7
	andi $2, $2, 0x1ff8
	addu $2, $2, $3
	lw $4, 0($2)
	lw $5, 4($2)
	sra $2, $9, 0x11
	andi $2, $2, 0x1ff8
	addu $2, $2, $3
	lw $3, 0($2)
	lw $2, 4($2)
	mtc2 $6, $0
	mtc2 $7, $1
	mtc2 $4, $4
	mtc2 $5, $5
	mtc2 $3, $2
	mtc2 $2, $3
	c2 GTE_RTPT
	lw $2, 8($10)
	lw $3, 12($10)
	lw $4, 16($10)
	mtc2 $2, $6
	mtc2 $2, $20
	mtc2 $3, $21
	mtc2 $4, $22
	cfc2 $2, $31
	mfc2 $5, $17
	mfc2 $7, $18
	mfc2 $6, $19
	c2 GTE_NCLIP
	mfc2 $3, $24
	nop
	bltz $2, .Lg3_next
	and $4, $3, $9
	beq $3, $0, .Lg3_next
	nop
	bltz $4, .Lg3_next
	nop
	lw $2, SP_RENDER_MODE($11)
	addiu $2, $0, 1024
	and $2, $12, $2
	addiu $2, $0, 0
	mtc2 $2, $8
	c2 GTE_DPCT
	lw $3, SP_DEPTH_SHIFT($11)
	srl $2, $9, 0x1e
	andi $2, $2, 0x1
	lw $4, SP_OT($11)
	slt $1, $5, $6
	bne $1, $2, .Lg3_z_v01
	nop
	addu $5, $6, $0
.Lg3_z_v01:
	slt $1, $5, $7
	bne $1, $2, .Lg3_z_done
	sra $5, $5, 0x0
	sra $5, $7, 0x0
.Lg3_z_done:
	sllv $5, $5, $3
	srl $5, $5, 0xd
	subu $2, $0, $2
	andi $2, $2, 0x60
	addu $5, $5, $2
	slti $6, $5, 4096
	bne $6, $0, .Lg3_ot_clamped
	sll $5, $5, 0x2
	addiu $5, $0, 16380
.Lg3_ot_clamped:
	addu $6, $4, $5
	lw $3, SP_PRIM_LIMIT($11)
	lwl $4, 2($6)
	swc2 $20, 4($8)
	swc2 $21, 12($8)
	swc2 $22, 20($8)
	sll $2, $8, 0x8
	swl $2, 2($6)
	swc2 $12, 8($8)
	swc2 $13, 24($8)
	swc2 $14, 16($8)
	addiu $2, $0, 6
	sb $2, 3($8)
	sltu $2, $3, $8
	swl $4, 2($8)
	bne $2, $0, .Lg3_save_prim
	addiu $8, $8, 28
.Lg3_next:
	addiu $10, $10, 20
	bne $10, $13, .Lg3_loop
	nop
.Lg3_save_prim:
	sw $8, SP_PRIM_OUT($11)
/* Pass 4: Gouraud-shaded untextured quads (G4). */
.Lg4_pass:
	lhu $3, 54($16)
	lw $13, 16($16)
	beq $3, $0, .Lft3_pass
	lui $14, SP_BASE_HI
	lw $11, SP_PRIM_OUT($14)
	sll $2, $3, 0x1
	addu $2, $2, $3
	sll $2, $2, 0x3
	addu $24, $13, $2
.Lg4_loop:
	lw $3, SP_VERT_CACHE($14)
	lw $12, 0($13)
	lw $15, 4($13)
	sll $2, $12, 0x3
	andi $2, $2, 0x1ff8
	addu $2, $2, $3
	lw $9, 0($2)
	lw $10, 4($2)
	sra $2, $12, 0x7
	andi $2, $2, 0x1ff8
	addu $2, $2, $3
	lw $6, 0($2)
	lw $7, 4($2)
	sra $2, $12, 0x11
	andi $2, $2, 0x1ff8
	addu $2, $2, $3
	lw $4, 0($2)
	lw $5, 4($2)
	sll $2, $15, 0x3
	andi $2, $2, 0x1ff8
	addu $2, $2, $3
	lw $8, 0($2)
	lw $2, 4($2)
	mtc2 $9, $4
	mtc2 $10, $5
	mtc2 $6, $0
	mtc2 $7, $1
	mtc2 $4, $2
	mtc2 $5, $3
	c2 GTE_RTPT
	cfc2 $3, $31
	swc2 $12, SP_CLIP_INPUT+24($14)
	mfc2 $5, $17
	mfc2 $9, $18
	mfc2 $10, $19
	c2 GTE_NCLIP
	mtc2 $8, $0
	mtc2 $2, $1
	mfc2 $4, $24
	c2 GTE_RTPS
	cfc2 $2, $31
	mfc2 $8, $19
	c2 GTE_NCLIP
	mfc2 $6, $24
	or $2, $3, $2
	bltz $2, .Lg4_next
	nop
	subu $4, $0, $4
	addiu $7, $4, -1
	or $2, $4, $6
	beq $2, $0, .Lg4_next
	addiu $3, $6, -1
	and $2, $7, $3
	and $2, $2, $12
	bltz $2, .Lg4_next
	nop
	srl $3, $12, 0x1e
	andi $3, $3, 0x1
	slt $1, $5, $9
	bne $1, $3, .Lg4_z_v01
	nop
	addu $5, $9, $0
.Lg4_z_v01:
	slt $1, $5, $10
	bne $1, $3, .Lg4_z_v02
	nop
	addu $5, $10, $0
.Lg4_z_v02:
	slt $1, $5, $8
	bne $1, $3, .Lg4_z_done
	sra $5, $5, 0x0
	sra $5, $8, 0x0
.Lg4_z_done:
	lw $2, SP_DEPTH_SHIFT($14)
	lw $4, SP_OT($14)
	sllv $5, $5, $2
	srl $5, $5, 0xd
	subu $3, $0, $3
	andi $3, $3, 0x60
	addu $5, $5, $3
	slti $7, $5, 4096
	bne $7, $0, .Lg4_ot_clamped
	sll $5, $5, 0x2
	addiu $5, $0, 16380
.Lg4_ot_clamped:
	addu $7, $4, $5
	lw $6, 8($13)
	lw $3, 12($13)
	lw $4, 16($13)
	lw $5, 20($13)
	lw $2, SP_RENDER_MODE($14)
	addiu $2, $0, 1024
	and $2, $15, $2
	addiu $2, $0, 0
	mtc2 $6, $6
	mtc2 $2, $8
	nop
	c2 GTE_DPCS
	mfc2 $6, $22
	mtc2 $3, $20
	mtc2 $4, $21
	mtc2 $5, $22
	nop
	nop
	c2 GTE_DPCT
	lw $4, SP_PRIM_LIMIT($14)
	sw $6, 4($11)
	swc2 $20, 12($11)
	swc2 $21, 28($11)
	swc2 $22, 20($11)
	lw $3, SP_CLIP_INPUT+24($14)
	lwl $2, 2($7)
	swc2 $13, 8($11)
	sw $3, 16($11)
	swc2 $14, 24($11)
	swc2 $12, 32($11)
	lui $3, 0x800
	srl $2, $2, 0x8
	or $2, $2, $3
	sw $2, 0($11)
	sll $2, $11, 0x8
	swl $2, 2($7)
	sltu $2, $4, $11
	bne $2, $0, .Lg4_save_prim
	addiu $11, $11, 36
.Lg4_next:
	addiu $13, $13, 24
	bne $13, $24, .Lg4_loop
	nop
.Lg4_save_prim:
	sw $11, SP_PRIM_OUT($14)
/* Pass 5: flat-shaded textured triangles (FT3) with 6-level affine subdivision. */
.Lft3_pass:
	lhu $3, 56($16)
	lw $10, 20($16)
	beq $3, $0, .Lft4_pass
	lui $15, SP_BASE_HI
	addiu $2, $0, 1152
	sh $2, SP_SUBDIV_MAX_AREA($15)
	lw $8, SP_PRIM_OUT($15)
	sll $2, $3, 0x1
	addu $2, $2, $3
	sll $2, $2, 0x3
	addu $17, $10, $2
.Lft3_loop:
	lw $3, SP_VERT_CACHE($15)
	lw $11, 0($10)
	lw $12, 4($10)
	sll $2, $11, 0x3
	andi $2, $2, 0x1ff8
	addu $2, $2, $3
	lw $6, 0($2)
	lw $7, 4($2)
	sra $2, $11, 0x7
	andi $2, $2, 0x1ff8
	addu $2, $2, $3
	lw $4, 0($2)
	lw $5, 4($2)
	sra $2, $11, 0x11
	andi $2, $2, 0x1ff8
	addu $2, $2, $3
	lw $3, 0($2)
	lw $2, 4($2)
	mtc2 $6, $0
	mtc2 $7, $1
	mtc2 $4, $4
	mtc2 $5, $5
	mtc2 $3, $2
	mtc2 $2, $3
	c2 GTE_RTPT
	lw $2, 8($10)
	nop
	mtc2 $2, $6
	cfc2 $2, $31
	mfc2 $5, $17
	mfc2 $7, $18
	mfc2 $6, $19
	c2 GTE_NCLIP
	mfc2 $9, $24
	nop
	bltz $2, .Lft3_next
	and $3, $9, $11
	beq $9, $0, .Lft3_next
	nop
	bltz $3, .Lft3_next
	nop
	lw $2, SP_RENDER_MODE($15)
	addiu $2, $0, 1024
	and $2, $12, $2
	addiu $2, $0, 0
	mtc2 $2, $8
	c2 GTE_DPCS
	lw $3, SP_DEPTH_SHIFT($15)
	srl $2, $11, 0x1e
	andi $2, $2, 0x1
	lw $4, SP_OT($15)
	slt $1, $5, $6
	bne $1, $2, .Lft3_z_v01
	nop
	addu $5, $6, $0
.Lft3_z_v01:
	slt $1, $5, $7
	bne $1, $2, .Lft3_z_done
	sra $5, $5, 0x0
	sra $5, $7, 0x0
.Lft3_z_done:
	sllv $5, $5, $3
	srl $5, $5, 0xd
	subu $2, $0, $2
	andi $2, $2, 0x60
	addu $5, $5, $2
	slti $6, $5, 4096
	bne $6, $0, .Lft3_ot_clamped
	sll $5, $5, 0x2
	addiu $5, $0, 16380
.Lft3_ot_clamped:
	addu $6, $4, $5
	lw $5, 12($10)
	lw $7, 16($10)
	lw $11, 20($10)
	bgez $9, .Lft3_subdiv_check
	slti $2, $9, 1153
	subu $9, $0, $9
	slti $2, $9, 1153
.Lft3_subdiv_check:
	bne $2, $0, .Lft3_emit
	nop
	sw $8, SP_PRIM_OUT($15)
	sw $10, SP_SAVE_FACE($15)
	sw $6, SP_CLIP_BUCKET($15)
	sw $7, SP_CLIP_TEX($15)
	swl $5, SP_CLIP_TEX+1($15)
	swc2 $0, SP_CLIP_INPUT($15)
	swc2 $1, SP_CLIP_INPUT+4($15)
	swc2 $4, SP_CLIP_INPUT+16($15)
	swc2 $5, SP_CLIP_INPUT+20($15)
	swc2 $2, SP_CLIP_INPUT+32($15)
	swc2 $3, SP_CLIP_INPUT+36($15)
	sh $5, SP_CLIP_INPUT+6($15)
	sh $7, SP_CLIP_INPUT+22($15)
	sh $11, SP_CLIP_INPUT+38($15)
	swc2 $12, SP_CLIP_INPUT+8($15)
	swc2 $14, SP_CLIP_INPUT+24($15)
	swc2 $13, SP_CLIP_INPUT+40($15)
	swc2 $22, SP_CLIP_CODE($15)
	lui $6, SP_BASE_HI
	ori $6, $6, SP_CLIP_INPUT
	lui $12, SP_BASE_HI
	lw $7, SP_PRIM_OUT($12)
	addu $10, $12, $0
	ori $10, $10, SP_SUBDIV_STACK
	addu $5, $12, $0
	ori $5, $5, SP_SUBDIV_STACK
	addu $8, $12, $0
	ori $8, $8, SP_SUBDIV_STACK+12
	addu $3, $12, $0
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
	sw $7, SP_SUBDIV_FIRST($12)
	sw $7, SP_SUBDIV_LAST($12)
	sll $7, $7, 0x8
	swl $7, SP_SUBDIV_TAG+2($12)
	addiu $18, $0, 7
	sb $18, SP_SUBDIV_TAG+3($12)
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
	lhu $8, SP_NEAR_Z($12)
	lhu $2, SP_WIDTH($12)
	lhu $3, SP_HEIGHT($12)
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
	lw $5, SP_PRIM_OUT($12)
	lw $25, SP_CLIP_CODE($12)
	lwl $14, SP_CLIP_TEX+1($12)
	lw $13, SP_CLIP_TEX($12)
	lui $24, 0x7900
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
	lwr $14, 6($6)
	lwr $13, 6($8)
	sw $14, 12($5)
	lwr $2, 6($7)
	sw $13, 20($5)
	subu $3, $3, $24
	sw $2, 28($5)
	sw $3, 0($5)
	mfc2 $2, $24
	swc2 $14, 24($5)
	beq $2, $0, .Lft3_subdiv_seam_next
	sw $25, 4($5)
	sw $5, SP_SUBDIV_LAST($12)
	addiu $5, $5, 32
.Lft3_subdiv_seam_next:
	addiu $11, $11, -4
	addiu $9, $9, -1
	bgez $9, .Lft3_subdiv_seam_loop
	sw $5, SP_PRIM_OUT($12)
	lw $3, SP_PRIM_OUT($12)
	lw $2, SP_PRIM_LIMIT($12)
	lw $4, SP_SUBDIV_FIRST($12)
	sltu $2, $2, $3
	beq $2, $0, .Lft3_subdiv_child_init
	addiu $6, $0, 3
	j .Lft3_subdiv_done
	sw $4, SP_PRIM_OUT($12)
.Lft3_subdiv_push_child:
	sb $6, 28($10)
	addiu $10, $10, 96
	sw $11, 0($10)
	sw $9, 4($10)
	j .Lft3_subdiv_push
	sw $7, 8($10)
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
	addiu $2, $12, SP_SUBDIV_LAST_FRAME
	lw $4, SP_PRIM_OUT($12)
	lwc2 $12, 8($11)
	lwc2 $13, 8($9)
	lwc2 $14, 8($7)
	swc2 $12, 8($4)
	swc2 $13, 16($4)
	c2 GTE_NCLIP
	lw $13, SP_CLIP_CODE($12)
	addiu $2, $4, 32
	lui $3, 0x7900
	subu $2, $2, $3
	sw $2, 0($4)
	lhu $8, SP_SUBDIV_MAX_AREA($12)
	lwl $5, SP_CLIP_TEX+1($12)
	lwr $5, 6($11)
	mfc2 $2, $24
	lw $3, SP_CLIP_TEX($12)
	bgez $2, .Lft3_subdiv_child_abs_area
	swc2 $14, 24($4)
	subu $2, $0, $2
.Lft3_subdiv_child_abs_area:
	sltu $2, $8, $2
	sw $13, 4($4)
	bne $2, $0, .Lft3_subdiv_child_recurse
	addiu $2, $12, SP_SUBDIV_LAST_FRAME
	lwr $3, 6($9)
	sw $5, 12($4)
	lwr $2, 6($7)
	sw $3, 20($4)
	sw $2, 28($4)
	sw $4, SP_SUBDIV_LAST($12)
	addiu $4, $4, 32
	sw $4, SP_PRIM_OUT($12)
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
	addiu $2, $12, SP_SUBDIV_STACK
	beq $10, $2, .Lft3_subdiv_finish
	nop
	lbu $6, -68($10)
	j .Lft3_subdiv_child_next
	addiu $10, $10, -96
.Lft3_subdiv_finish:
	lw $6, SP_PRIM_OUT($12)
	lw $2, SP_PRIM_LIMIT($12)
	lw $3, SP_SUBDIV_FIRST($12)
	sltu $2, $2, $6
	beq $2, $0, .Lft3_subdiv_splice
	nop
	j .Lft3_subdiv_done
	sw $3, SP_PRIM_OUT($12)
.Lft3_subdiv_splice:
	lw $4, SP_CLIP_BUCKET($12)
	beq $6, $3, .Lft3_subdiv_done
	sll $5, $3, 0x8
	lw $3, SP_SUBDIV_LAST($12)
	lwl $2, 2($4)
	swl $5, 2($4)
	swl $2, 2($3)
.Lft3_subdiv_done:
	lw $8, SP_PRIM_OUT($15)
	lw $4, SP_PRIM_LIMIT($15)
	lw $10, SP_SAVE_FACE($15)
	sltu $2, $8, $4
	bne $2, $0, .Lft3_next
	nop
	j .Lft4_pass
	sw $8, SP_PRIM_OUT($15)
.Lft3_emit:
	lw $4, SP_PRIM_LIMIT($15)
	lwl $3, 2($6)
	swc2 $22, 4($8)
	sw $5, 12($8)
	sw $7, 20($8)
	sw $11, 28($8)
	sll $2, $8, 0x8
	swl $2, 2($6)
	swc2 $12, 8($8)
	swc2 $13, 24($8)
	swc2 $14, 16($8)
	addiu $2, $0, 7
	sb $2, 3($8)
	sltu $2, $4, $8
	swl $3, 2($8)
	bne $2, $0, .Lft3_save_prim
	addiu $8, $8, 32
.Lft3_next:
	addiu $10, $10, 24
	bne $10, $17, .Lft3_loop
	nop
.Lft3_save_prim:
	sw $8, SP_PRIM_OUT($15)
/* Pass 6: flat-shaded textured quads (FT4) with 6-level affine subdivision. */
.Lft4_pass:
	lhu $3, 58($16)
	lw $12, 24($16)
	beq $3, $0, .Lgt3_pass
	lui $24, SP_BASE_HI
	addiu $2, $0, 2048
	sh $2, SP_SUBDIV_MAX_AREA($24)
	lw $11, SP_PRIM_OUT($24)
	sll $2, $3, 0x1
	addu $2, $2, $3
	sll $2, $2, 0x3
	addu $2, $12, $2
	sw $2, SP_SAVE_END($24)
.Lft4_loop:
	lw $3, SP_VERT_CACHE($24)
	lw $13, 0($12)
	lw $15, 4($12)
	sll $2, $13, 0x3
	andi $2, $2, 0x1ff8
	addu $2, $2, $3
	lw $9, 0($2)
	lw $10, 4($2)
	sra $2, $13, 0x7
	andi $2, $2, 0x1ff8
	addu $2, $2, $3
	lw $4, 0($2)
	lw $5, 4($2)
	sw $4, SP_CLIP_INPUT+16($24)
	sw $5, SP_CLIP_INPUT+20($24)
	sra $2, $13, 0x11
	andi $2, $2, 0x1ff8
	addu $2, $2, $3
	lw $6, 0($2)
	lw $7, 4($2)
	sll $2, $15, 0x3
	andi $2, $2, 0x1ff8
	addu $2, $2, $3
	lw $8, 0($2)
	lw $2, 4($2)
	mtc2 $9, $4
	mtc2 $10, $5
	mtc2 $4, $0
	mtc2 $5, $1
	mtc2 $6, $2
	mtc2 $7, $3
	c2 GTE_RTPT
	cfc2 $3, $31
	swc2 $12, SP_CLIP_INPUT+24($24)
	mfc2 $5, $17
	mfc2 $9, $18
	mfc2 $10, $19
	c2 GTE_NCLIP
	mtc2 $8, $0
	mtc2 $2, $1
	mfc2 $4, $24
	c2 GTE_RTPS
	cfc2 $2, $31
	mfc2 $14, $19
	c2 GTE_NCLIP
	mfc2 $6, $24
	or $2, $3, $2
	bltz $2, .Lft4_next
	nop
	subu $4, $0, $4
	addiu $7, $4, -1
	addu $8, $4, $6
	or $2, $4, $6
	beq $2, $0, .Lft4_next
	addiu $3, $6, -1
	and $2, $7, $3
	and $2, $2, $13
	bltz $2, .Lft4_next
	nop
	srl $3, $13, 0x1e
	andi $3, $3, 0x1
	slt $1, $5, $9
	bne $1, $3, .Lft4_z_v01
	nop
	addu $5, $9, $0
.Lft4_z_v01:
	slt $1, $5, $10
	bne $1, $3, .Lft4_z_v02
	nop
	addu $5, $10, $0
.Lft4_z_v02:
	slt $1, $5, $14
	bne $1, $3, .Lft4_z_done
	sra $5, $5, 0x0
	sra $5, $14, 0x0
.Lft4_z_done:
	lw $2, SP_DEPTH_SHIFT($24)
	lw $4, SP_OT($24)
	sllv $5, $5, $2
	srl $5, $5, 0xd
	subu $3, $0, $3
	andi $3, $3, 0x60
	addu $5, $5, $3
	slti $7, $5, 4096
	bne $7, $0, .Lft4_ot_clamped
	sll $5, $5, 0x2
	addiu $5, $0, 16380
.Lft4_ot_clamped:
	addu $7, $4, $5
	lw $3, 8($12)
	lw $2, SP_RENDER_MODE($24)
	addiu $2, $0, 1024
	and $2, $15, $2
	addiu $2, $0, 0
	mtc2 $3, $6
	mtc2 $2, $8
	nop
	c2 GTE_DPCS
	mfc2 $3, $22
	lw $5, 12($12)
	lw $6, 16($12)
	lw $4, 20($12)
	bgez $8, .Lft4_subdiv_check
	slti $2, $8, 2049
	subu $8, $0, $8
	slti $2, $8, 2049
.Lft4_subdiv_check:
	bne $2, $0, .Lft4_emit
	nop
	sw $11, SP_PRIM_OUT($24)
	sw $12, SP_SAVE_FACE($24)
	sw $7, SP_CLIP_BUCKET($24)
	swc2 $22, SP_CLIP_CODE($24)
	swc2 $4, SP_CLIP_INPUT($24)
	swc2 $5, SP_CLIP_INPUT+4($24)
	swc2 $2, SP_CLIP_INPUT+32($24)
	swc2 $3, SP_CLIP_INPUT+36($24)
	swc2 $0, SP_CLIP_INPUT+48($24)
	swc2 $1, SP_CLIP_INPUT+52($24)
	swc2 $13, SP_CLIP_INPUT+8($24)
	swc2 $12, SP_CLIP_INPUT+40($24)
	swc2 $14, SP_CLIP_INPUT+56($24)
	sw $6, SP_CLIP_TEX($24)
	swl $5, SP_CLIP_TEX+1($24)
	srl $2, $4, 0x10
	sh $5, SP_CLIP_INPUT+6($24)
	sh $6, SP_CLIP_INPUT+22($24)
	sh $4, SP_CLIP_INPUT+38($24)
	sh $2, SP_CLIP_INPUT+54($24)
	lui $6, SP_BASE_HI
	ori $6, $6, SP_CLIP_INPUT
	lui $14, SP_BASE_HI
	lw $7, SP_PRIM_OUT($14)
	addu $13, $14, $0
	ori $13, $13, SP_SUBDIV_STACK
	addu $5, $14, $0
	ori $5, $5, SP_SUBDIV_STACK
	addu $8, $14, $0
	ori $8, $8, SP_SUBDIV_STACK+16
	addu $3, $14, $0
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
	sw $7, SP_SUBDIV_FIRST($14)
	sw $7, SP_SUBDIV_LAST($14)
	sll $7, $7, 0x8
	swl $7, SP_SUBDIV_TAG+2($14)
	addiu $18, $0, 9
	sb $18, SP_SUBDIV_TAG+3($14)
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
	addiu $15, $12, 80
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
	lhu $8, SP_NEAR_Z($14)
	lhu $2, SP_WIDTH($14)
	lhu $3, SP_HEIGHT($14)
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
	bne $12, $15, .Lft4_subdiv_proj_loop
	sb $4, -1($12)
	lw $5, SP_PRIM_OUT($14)
	lw $15, SP_CLIP_CODE($14)
	lwl $12, SP_CLIP_TEX+1($14)
	lw $11, SP_CLIP_TEX($14)
	lui $25, 0x7900
	lui $2, 0xf800
	addu $15, $15, $2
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
	subu $3, $3, $25
	sw $2, 28($5)
	sw $3, 0($5)
	mfc2 $2, $24
	swc2 $14, 24($5)
	beq $2, $0, .Lft4_subdiv_seam_next
	sw $15, 4($5)
	sw $5, SP_SUBDIV_LAST($14)
	addiu $5, $5, 32
.Lft4_subdiv_seam_next:
	addiu $10, $10, -4
	addiu $9, $9, -1
	sw $5, SP_PRIM_OUT($14)
	bgez $9, .Lft4_subdiv_seam_loop
	addiu $3, $9, -1
	lw $3, SP_PRIM_OUT($14)
	lw $2, SP_PRIM_LIMIT($14)
	lw $4, SP_SUBDIV_FIRST($14)
	sltu $2, $2, $3
	beq $2, $0, .Lft4_subdiv_child_init
	addiu $7, $0, 3
	j .Lft4_subdiv_done
	sw $4, SP_PRIM_OUT($14)
.Lft4_subdiv_push_even:
	sw $9, 0($13)
	sw $10, 4($13)
	sw $11, 8($13)
	j .Lft4_subdiv_push
	sw $8, 12($13)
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
	addiu $2, $14, SP_SUBDIV_LAST_FRAME
	lw $6, SP_PRIM_OUT($14)
	lwc2 $12, 8($10)
	lwc2 $13, 8($9)
	lwc2 $14, 8($11)
	swc2 $12, 16($6)
	swc2 $13, 8($6)
	c2 GTE_NCLIP
	lw $3, SP_CLIP_CODE($14)
	addiu $2, $6, 40
	lui $4, 0x7700
	subu $2, $2, $4
	sw $2, 0($6)
	sw $3, 4($6)
	lhu $12, SP_SUBDIV_MAX_AREA($14)
	mfc2 $5, $24
	lwc2 $12, 8($8)
	lwl $2, SP_CLIP_TEX+1($14)
	lw $3, SP_CLIP_TEX($14)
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
	addiu $2, $14, SP_SUBDIV_LAST_FRAME
	sw $6, SP_SUBDIV_LAST($14)
	addiu $6, $6, 40
	sw $6, SP_PRIM_OUT($14)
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
	addiu $2, $14, SP_SUBDIV_STACK
	beq $13, $2, .Lft4_subdiv_finish
	nop
	lbu $7, -68($13)
	j .Lft4_subdiv_child_next
	addiu $13, $13, -96
.Lft4_subdiv_finish:
	lw $6, SP_PRIM_OUT($14)
	lw $2, SP_PRIM_LIMIT($14)
	lw $3, SP_SUBDIV_FIRST($14)
	sltu $2, $2, $6
	beq $2, $0, .Lft4_subdiv_splice
	nop
	j .Lft4_subdiv_done
	sw $3, SP_PRIM_OUT($14)
.Lft4_subdiv_splice:
	lw $4, SP_CLIP_BUCKET($14)
	beq $6, $3, .Lft4_subdiv_done
	sll $5, $3, 0x8
	lw $3, SP_SUBDIV_LAST($14)
	lwl $2, 2($4)
	swl $5, 2($4)
	swl $2, 2($3)
.Lft4_subdiv_done:
	lw $11, SP_PRIM_OUT($24)
	lw $4, SP_PRIM_LIMIT($24)
	lw $12, SP_SAVE_FACE($24)
	sltu $2, $11, $4
	bne $2, $0, .Lft4_next
	nop
	j .Lgt3_pass
	sw $11, SP_PRIM_OUT($24)
.Lft4_emit:
	sw $5, 12($11)
	sw $6, 20($11)
	sw $4, 36($11)
	swl $4, 29($11)
	lw $4, SP_PRIM_LIMIT($24)
	sw $3, 4($11)
	lw $3, SP_CLIP_INPUT+24($24)
	lwl $2, 2($7)
	swc2 $13, 8($11)
	sw $3, 16($11)
	swc2 $14, 24($11)
	swc2 $12, 32($11)
	lui $3, 0x900
	srl $2, $2, 0x8
	or $2, $2, $3
	sw $2, 0($11)
	sll $2, $11, 0x8
	swl $2, 2($7)
	sltu $2, $4, $11
	bne $2, $0, .Lft4_save_prim
	addiu $11, $11, 40
.Lft4_next:
	lw $2, SP_SAVE_END($24)
	addiu $12, $12, 24
	bne $12, $2, .Lft4_loop
	nop
.Lft4_save_prim:
	sw $11, SP_PRIM_OUT($24)
/* Pass 7: Gouraud-shaded textured triangles (GT3) with 6-level affine subdivision. */
.Lgt3_pass:
	lhu $3, 60($16)
	lw $9, 28($16)
	beq $3, $0, .Lgt4_pass
	lui $15, SP_BASE_HI
	addiu $2, $0, 1152
	sh $2, SP_SUBDIV_MAX_AREA($15)
	lw $8, SP_PRIM_OUT($15)
	sll $2, $3, 0x5
	addu $17, $9, $2
.Lgt3_loop:
	lw $3, SP_VERT_CACHE($15)
	lw $11, 0($9)
	lw $12, 4($9)
	sll $2, $11, 0x3
	andi $2, $2, 0x1ff8
	addu $2, $2, $3
	lw $6, 0($2)
	lw $7, 4($2)
	sra $2, $11, 0x7
	andi $2, $2, 0x1ff8
	addu $2, $2, $3
	lw $4, 0($2)
	lw $5, 4($2)
	sra $2, $11, 0x11
	andi $2, $2, 0x1ff8
	addu $2, $2, $3
	lw $3, 0($2)
	lw $2, 4($2)
	mtc2 $6, $0
	mtc2 $7, $1
	mtc2 $4, $4
	mtc2 $5, $5
	mtc2 $3, $2
	mtc2 $2, $3
	c2 GTE_RTPT
	lw $2, 8($9)
	lw $3, 24($9)
	lw $4, 28($9)
	mtc2 $2, $6
	mtc2 $2, $20
	mtc2 $3, $21
	mtc2 $4, $22
	cfc2 $2, $31
	mfc2 $5, $17
	mfc2 $7, $18
	mfc2 $6, $19
	c2 GTE_NCLIP
	mfc2 $10, $24
	nop
	bltz $2, .Lgt3_next
	and $3, $10, $11
	beq $10, $0, .Lgt3_next
	nop
	bltz $3, .Lgt3_next
	nop
	lw $2, SP_RENDER_MODE($15)
	addiu $2, $0, 1024
	and $2, $12, $2
	addiu $2, $0, 0
	mtc2 $2, $8
	c2 GTE_DPCT
	lw $3, SP_DEPTH_SHIFT($15)
	srl $2, $11, 0x1e
	andi $2, $2, 0x1
	lw $4, SP_OT($15)
	slt $1, $5, $6
	bne $1, $2, .Lgt3_z_v01
	nop
	addu $5, $6, $0
.Lgt3_z_v01:
	slt $1, $5, $7
	bne $1, $2, .Lgt3_z_done
	sra $5, $5, 0x0
	sra $5, $7, 0x0
.Lgt3_z_done:
	sllv $5, $5, $3
	srl $5, $5, 0xd
	subu $2, $0, $2
	andi $2, $2, 0x60
	addu $5, $5, $2
	slti $6, $5, 4096
	bne $6, $0, .Lgt3_ot_clamped
	sll $5, $5, 0x2
	addiu $5, $0, 16380
.Lgt3_ot_clamped:
	addu $6, $4, $5
	lw $5, 12($9)
	lw $7, 16($9)
	lw $11, 20($9)
	bgez $10, .Lgt3_subdiv_check
	slti $2, $10, 1153
	subu $10, $0, $10
	slti $2, $10, 1153
.Lgt3_subdiv_check:
	bne $2, $0, .Lgt3_emit
	nop
	sw $8, SP_PRIM_OUT($15)
	sw $9, SP_SAVE_FACE($15)
	sw $6, SP_CLIP_BUCKET($15)
	sw $7, SP_CLIP_TEX($15)
	swl $5, SP_CLIP_TEX+1($15)
	swc2 $0, SP_CLIP_INPUT($15)
	swc2 $1, SP_CLIP_INPUT+4($15)
	swc2 $4, SP_CLIP_INPUT+16($15)
	swc2 $5, SP_CLIP_INPUT+20($15)
	swc2 $2, SP_CLIP_INPUT+32($15)
	swc2 $3, SP_CLIP_INPUT+36($15)
	sh $5, SP_CLIP_INPUT+6($15)
	sh $7, SP_CLIP_INPUT+22($15)
	sh $11, SP_CLIP_INPUT+38($15)
	swc2 $12, SP_CLIP_INPUT+8($15)
	swc2 $14, SP_CLIP_INPUT+24($15)
	swc2 $13, SP_CLIP_INPUT+40($15)
	swc2 $22, SP_CLIP_CODE($15)
	swc2 $22, SP_CLIP_INPUT+12($15)
	swc2 $20, SP_CLIP_INPUT+28($15)
	swc2 $21, SP_CLIP_INPUT+44($15)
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
	sw $7, SP_SUBDIV_FIRST($13)
	sw $7, SP_SUBDIV_LAST($13)
	sll $7, $7, 0x8
	swl $7, SP_SUBDIV_TAG+2($13)
	addiu $18, $0, 9
	sb $18, SP_SUBDIV_TAG+3($13)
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
	lhu $8, SP_NEAR_Z($13)
	lhu $2, SP_WIDTH($13)
	lhu $3, SP_HEIGHT($13)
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
	lw $5, SP_PRIM_OUT($13)
	lbu $25, SP_CLIP_CODE+3($13)
	lwl $14, SP_CLIP_TEX+1($13)
	lw $12, SP_CLIP_TEX($13)
	lui $24, 0x7700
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
	lwr $14, 6($6)
	lwr $12, 6($8)
	sw $14, 12($5)
	lwr $2, 6($7)
	sw $12, 24($5)
	subu $3, $3, $24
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
	sb $25, 7($5)
	sw $5, SP_SUBDIV_LAST($13)
	addiu $5, $5, 40
.Lgt3_subdiv_seam_next:
	addiu $11, $11, -4
	addiu $9, $9, -1
	bgez $9, .Lgt3_subdiv_seam_loop
	sw $5, SP_PRIM_OUT($13)
	lw $3, SP_PRIM_OUT($13)
	lw $2, SP_PRIM_LIMIT($13)
	lw $4, SP_SUBDIV_FIRST($13)
	sltu $2, $2, $3
	beq $2, $0, .Lgt3_subdiv_child_init
	addiu $7, $0, 3
	j .Lgt3_subdiv_done
	sw $4, SP_PRIM_OUT($13)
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
	addiu $2, $13, SP_SUBDIV_LAST_FRAME
	lw $4, SP_PRIM_OUT($13)
	lwc2 $12, 8($11)
	lwc2 $13, 8($9)
	lwc2 $14, 8($8)
	swc2 $12, 8($4)
	swc2 $13, 20($4)
	c2 GTE_NCLIP
	addiu $6, $4, 40
	lui $3, 0x7700
	lhu $12, SP_SUBDIV_MAX_AREA($13)
	lwl $2, SP_CLIP_TEX+1($13)
	lwr $2, 6($11)
	lw $5, SP_CLIP_TEX($13)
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
	addiu $2, $13, SP_SUBDIV_LAST_FRAME
	lwr $2, 6($8)
	sw $5, 24($4)
	lw $3, 12($11)
	sw $2, 36($4)
	lw $2, 12($9)
	sw $3, 4($4)
	lw $3, 12($8)
	sw $2, 16($4)
	lbu $2, SP_CLIP_CODE+3($13)
	sw $3, 28($4)
	sb $2, 7($4)
	sw $4, SP_SUBDIV_LAST($13)
	addiu $4, $4, 40
	sw $4, SP_PRIM_OUT($13)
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
	addiu $2, $13, SP_SUBDIV_STACK
	beq $10, $2, .Lgt3_subdiv_finish
	nop
	lbu $7, -65($10)
	addiu $10, $10, -96
	j .Lgt3_subdiv_child_next
	srl $7, $7, 0x6
.Lgt3_subdiv_finish:
	lw $6, SP_PRIM_OUT($13)
	lw $2, SP_PRIM_LIMIT($13)
	lw $3, SP_SUBDIV_FIRST($13)
	sltu $2, $2, $6
	beq $2, $0, .Lgt3_subdiv_splice
	nop
	j .Lgt3_subdiv_done
	sw $3, SP_PRIM_OUT($13)
.Lgt3_subdiv_splice:
	lw $4, SP_CLIP_BUCKET($13)
	beq $6, $3, .Lgt3_subdiv_done
	sll $5, $3, 0x8
	lw $3, SP_SUBDIV_LAST($13)
	lwl $2, 2($4)
	swl $5, 2($4)
	swl $2, 2($3)
.Lgt3_subdiv_done:
	lw $8, SP_PRIM_OUT($15)
	lw $4, SP_PRIM_LIMIT($15)
	lw $9, SP_SAVE_FACE($15)
	sltu $2, $8, $4
	bne $2, $0, .Lgt3_next
	nop
	j .Lgt4_pass
	sw $8, SP_PRIM_OUT($15)
.Lgt3_emit:
	lw $4, SP_PRIM_LIMIT($15)
	lwl $3, 2($6)
	swc2 $20, 4($8)
	swc2 $21, 16($8)
	swc2 $22, 28($8)
	sw $5, 12($8)
	sw $7, 24($8)
	sw $11, 36($8)
	sll $2, $8, 0x8
	swl $2, 2($6)
	swc2 $12, 8($8)
	swc2 $13, 32($8)
	swc2 $14, 20($8)
	addiu $2, $0, 9
	sb $2, 3($8)
	sltu $2, $4, $8
	swl $3, 2($8)
	bne $2, $0, .Lgt3_save_prim
	addiu $8, $8, 40
.Lgt3_next:
	addiu $9, $9, 32
	bne $9, $17, .Lgt3_loop
	nop
.Lgt3_save_prim:
	sw $8, SP_PRIM_OUT($15)
/* Pass 8: Gouraud-shaded textured quads (GT4) with 6-level affine subdivision. */
.Lgt4_pass:
	lhu $4, 62($16)
	lw $12, 32($16)
	beq $4, $0, .Lreturn
	lui $24, SP_BASE_HI
	addiu $2, $0, 2048
	sh $2, SP_SUBDIV_MAX_AREA($24)
	lw $11, SP_PRIM_OUT($24)
	sll $2, $4, 0x3
	addu $2, $2, $4
	sll $2, $2, 0x2
	addu $2, $12, $2
	sw $2, SP_SAVE_END($24)
.Lgt4_loop:
	lw $3, SP_VERT_CACHE($24)
	lw $13, 0($12)
	lw $15, 4($12)
	sll $2, $13, 0x3
	andi $2, $2, 0x1ff8
	addu $2, $2, $3
	lw $9, 0($2)
	lw $10, 4($2)
	sra $2, $13, 0x7
	andi $2, $2, 0x1ff8
	addu $2, $2, $3
	lw $4, 0($2)
	lw $5, 4($2)
	sw $4, SP_CLIP_INPUT+16($24)
	sw $5, SP_CLIP_INPUT+20($24)
	sra $2, $13, 0x11
	andi $2, $2, 0x1ff8
	addu $2, $2, $3
	lw $6, 0($2)
	lw $7, 4($2)
	sll $2, $15, 0x3
	andi $2, $2, 0x1ff8
	addu $2, $2, $3
	lw $8, 0($2)
	lw $2, 4($2)
	mtc2 $9, $4
	mtc2 $10, $5
	mtc2 $4, $0
	mtc2 $5, $1
	mtc2 $6, $2
	mtc2 $7, $3
	c2 GTE_RTPT
	cfc2 $3, $31
	swc2 $12, SP_CLIP_INPUT+24($24)
	mfc2 $5, $17
	mfc2 $9, $18
	mfc2 $10, $19
	c2 GTE_NCLIP
	mtc2 $8, $0
	mtc2 $2, $1
	mfc2 $4, $24
	c2 GTE_RTPS
	cfc2 $2, $31
	mfc2 $14, $19
	c2 GTE_NCLIP
	mfc2 $6, $24
	or $2, $3, $2
	bltz $2, .Lgt4_next
	nop
	subu $4, $0, $4
	addiu $7, $4, -1
	addu $8, $4, $6
	or $2, $4, $6
	beq $2, $0, .Lgt4_next
	addiu $3, $6, -1
	and $2, $7, $3
	and $2, $2, $13
	bltz $2, .Lgt4_next
	nop
	srl $3, $13, 0x1e
	andi $3, $3, 0x1
	slt $1, $5, $9
	bne $1, $3, .Lgt4_z_v01
	nop
	addu $5, $9, $0
.Lgt4_z_v01:
	slt $1, $5, $10
	bne $1, $3, .Lgt4_z_v02
	nop
	addu $5, $10, $0
.Lgt4_z_v02:
	slt $1, $5, $14
	bne $1, $3, .Lgt4_z_done
	sra $5, $5, 0x0
	sra $5, $14, 0x0
.Lgt4_z_done:
	lw $2, SP_DEPTH_SHIFT($24)
	lw $4, SP_OT($24)
	sllv $5, $5, $2
	srl $5, $5, 0xd
	subu $3, $0, $3
	andi $3, $3, 0x60
	addu $5, $5, $3
	slti $7, $5, 4096
	bne $7, $0, .Lgt4_ot_clamped
	sll $5, $5, 0x2
	addiu $5, $0, 16380
.Lgt4_ot_clamped:
	addu $7, $4, $5
	lw $6, 8($12)
	lw $3, 24($12)
	lw $4, 28($12)
	lw $5, 32($12)
	lw $2, SP_RENDER_MODE($24)
	addiu $2, $0, 1024
	and $2, $15, $2
	addiu $2, $0, 0
	mtc2 $6, $6
	mtc2 $2, $8
	nop
	c2 GTE_DPCS
	mfc2 $6, $22
	mtc2 $3, $20
	mtc2 $4, $21
	mtc2 $5, $22
	nop
	nop
	c2 GTE_DPCT
	lw $4, 12($12)
	lw $5, 16($12)
	lw $3, 20($12)
	bgez $8, .Lgt4_subdiv_check
	slti $2, $8, 2049
	subu $8, $0, $8
	slti $2, $8, 2049
.Lgt4_subdiv_check:
	bne $2, $0, .Lgt4_emit
	nop
	sw $11, SP_PRIM_OUT($24)
	sw $12, SP_SAVE_FACE($24)
	sw $7, SP_CLIP_BUCKET($24)
	sw $6, SP_CLIP_CODE($24)
	swc2 $4, SP_CLIP_INPUT($24)
	swc2 $5, SP_CLIP_INPUT+4($24)
	swc2 $2, SP_CLIP_INPUT+32($24)
	swc2 $3, SP_CLIP_INPUT+36($24)
	swc2 $0, SP_CLIP_INPUT+48($24)
	swc2 $1, SP_CLIP_INPUT+52($24)
	swc2 $13, SP_CLIP_INPUT+8($24)
	swc2 $12, SP_CLIP_INPUT+40($24)
	swc2 $14, SP_CLIP_INPUT+56($24)
	sw $5, SP_CLIP_TEX($24)
	swl $4, SP_CLIP_TEX+1($24)
	srl $2, $3, 0x10
	sh $4, SP_CLIP_INPUT+6($24)
	sh $5, SP_CLIP_INPUT+22($24)
	sh $3, SP_CLIP_INPUT+38($24)
	sh $2, SP_CLIP_INPUT+54($24)
	sw $6, SP_CLIP_INPUT+12($24)
	swc2 $20, SP_CLIP_INPUT+28($24)
	swc2 $21, SP_CLIP_INPUT+44($24)
	swc2 $22, SP_CLIP_INPUT+60($24)
	lui $6, SP_BASE_HI
	ori $6, $6, SP_CLIP_INPUT
	lui $14, SP_BASE_HI
	lw $7, SP_PRIM_OUT($14)
	addu $13, $14, $0
	ori $13, $13, SP_SUBDIV_STACK
	addu $5, $14, $0
	ori $5, $5, SP_SUBDIV_STACK
	addu $8, $14, $0
	ori $8, $8, SP_SUBDIV_STACK+16
	addu $3, $14, $0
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
	sw $7, SP_SUBDIV_FIRST($14)
	sw $7, SP_SUBDIV_LAST($14)
	sll $7, $7, 0x8
	swl $7, SP_SUBDIV_TAG+2($14)
	addiu $18, $0, 12
	sb $18, SP_SUBDIV_TAG+3($14)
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
	addiu $15, $12, 80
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
	lhu $8, SP_NEAR_Z($14)
	lhu $2, SP_WIDTH($14)
	lhu $3, SP_HEIGHT($14)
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
	bne $12, $15, .Lgt4_subdiv_proj_loop
	sb $4, -1($12)
	lw $5, SP_PRIM_OUT($14)
	lbu $15, SP_CLIP_CODE+3($14)
	lwl $12, SP_CLIP_TEX+1($14)
	lw $11, SP_CLIP_TEX($14)
	lui $25, 0x7700
	addiu $15, $15, -8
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
	subu $3, $3, $25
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
	sb $15, 7($5)
	sw $5, SP_SUBDIV_LAST($14)
	addiu $5, $5, 40
.Lgt4_subdiv_seam_next:
	addiu $10, $10, -4
	addiu $9, $9, -1
	sw $5, SP_PRIM_OUT($14)
	bgez $9, .Lgt4_subdiv_seam_loop
	addiu $3, $9, -1
	lw $3, SP_PRIM_OUT($14)
	lw $2, SP_PRIM_LIMIT($14)
	lw $4, SP_SUBDIV_FIRST($14)
	sltu $2, $2, $3
	beq $2, $0, .Lgt4_subdiv_child_init
	addiu $7, $0, 3
	j .Lgt4_subdiv_done
	sw $4, SP_PRIM_OUT($14)
.Lgt4_subdiv_push_even:
	sw $9, 0($13)
	sw $10, 4($13)
	sw $11, 8($13)
	j .Lgt4_subdiv_push
	sw $8, 12($13)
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
	addiu $2, $14, SP_SUBDIV_LAST_FRAME
	lw $6, SP_PRIM_OUT($14)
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
	lwl $2, SP_CLIP_TEX+1($14)
	lw $3, SP_CLIP_TEX($14)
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
	lhu $3, SP_SUBDIV_MAX_AREA($14)
	subu $2, $5, $2
	bgez $2, .Lgt4_subdiv_child_abs_area
	swc2 $12, 32($6)
	subu $2, $0, $2
.Lgt4_subdiv_child_abs_area:
	sltu $2, $3, $2
	swc2 $14, 44($6)
	bne $2, $0, .Lgt4_subdiv_child_recurse
	addiu $2, $14, SP_SUBDIV_LAST_FRAME
	lbu $3, SP_CLIP_CODE+3($14)
	addiu $2, $6, 52
	lui $4, 0x7400
	subu $2, $2, $4
	sw $2, 0($6)
	sb $3, 7($6)
	sw $6, SP_SUBDIV_LAST($14)
	addiu $6, $6, 52
	sw $6, SP_PRIM_OUT($14)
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
	addiu $2, $14, SP_SUBDIV_STACK
	beq $13, $2, .Lgt4_subdiv_finish
	nop
	lbu $7, -65($13)
	addiu $13, $13, -96
	j .Lgt4_subdiv_child_next
	srl $7, $7, 0x6
.Lgt4_subdiv_finish:
	lw $6, SP_PRIM_OUT($14)
	lw $2, SP_PRIM_LIMIT($14)
	lw $3, SP_SUBDIV_FIRST($14)
	sltu $2, $2, $6
	beq $2, $0, .Lgt4_subdiv_splice
	nop
	j .Lgt4_subdiv_done
	sw $3, SP_PRIM_OUT($14)
.Lgt4_subdiv_splice:
	lw $4, SP_CLIP_BUCKET($14)
	beq $6, $3, .Lgt4_subdiv_done
	sll $5, $3, 0x8
	lw $3, SP_SUBDIV_LAST($14)
	lwl $2, 2($4)
	swl $5, 2($4)
	swl $2, 2($3)
.Lgt4_subdiv_done:
	lw $11, SP_PRIM_OUT($24)
	lw $4, SP_PRIM_LIMIT($24)
	lw $12, SP_SAVE_FACE($24)
	sltu $2, $11, $4
	bne $2, $0, .Lgt4_next
	nop
	j .Lreturn
	sw $11, SP_PRIM_OUT($24)
.Lgt4_emit:
	sw $4, 12($11)
	sw $5, 24($11)
	sw $3, 48($11)
	swl $3, 37($11)
	lw $4, SP_PRIM_LIMIT($24)
	sw $6, 4($11)
	swc2 $20, 16($11)
	swc2 $21, 40($11)
	swc2 $22, 28($11)
	lw $3, SP_CLIP_INPUT+24($24)
	lwl $2, 2($7)
	swc2 $13, 8($11)
	sw $3, 20($11)
	swc2 $14, 32($11)
	swc2 $12, 44($11)
	lui $3, 0xc00
	srl $2, $2, 0x8
	or $2, $2, $3
	sw $2, 0($11)
	sll $2, $11, 0x8
	swl $2, 2($7)
	sltu $2, $4, $11
	bne $2, $0, .Lgt4_save_prim
	addiu $11, $11, 52
.Lgt4_next:
	lw $2, SP_SAVE_END($24)
	addiu $12, $12, 36
	bne $12, $2, .Lgt4_loop
	nop
.Lgt4_save_prim:
	sw $11, SP_PRIM_OUT($24)
.Lreturn:
	lw $18, 8($sp)
	lw $17, 4($sp)
	lw $16, 0($sp)
	jr $31
	addiu $sp, $sp, 16
.set at
.set reorder
	.end	race_render_unclipped_object_part
