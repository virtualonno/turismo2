/* Hand-written COP2/GTE Scratchpad (0x1f800000) unclipped packed model renderer.
 * Renders eight primitive passes in order: F3, F4, G3, G4 (with optional
 * reflection/specular FT3/FT4 overlay) and FT3, FT4, GT3, GT4 (with optional
 * reflection overlay and 6-level affine midpoint subdivision in Scratchpad
 * 0x1f8000e8..0x1f800328).
 *
 * Uses numeric GPRs ($0-$31) and numeric COP2 registers ($0-$31);
 * COP2 $0 (VXY0 / RT11_RT12) is distinct from GPR $0 (zero). */

	.text
	.align	2

/* GTE COP2 command encodings (c2 <imm25>). */
	.equ	GTE_RTPS,	0x180001	/* cmd=0x01 sf=1 lm=0: single-vertex perspective */
	.equ	GTE_RTPT,	0x280030	/* cmd=0x30 sf=1 lm=0: triple-vertex perspective */
	.equ	GTE_NCLIP,	0x1400006	/* cmd=0x06 sf=0 lm=0: 2D normal-clip cross product */

/* render_packed_model_gte(const void *model)
 *   In:        $4 (a0) = packed model header (u16 counts at +4..+18 for F3, F4,
 *                        G3, G4, FT3, FT4, GT3, GT4; vertex table ptr at +20;
 *                        primitive streams at +28..+56); Scratchpad camera/OT/
 *                        prim state loaded by caller
 *   Out:       updates Scratchpad SP_PRIM_OUT (104) and links primitives into OT
 *   Clobbers:  $1-$15, $24-$25; COP2 RT/TR loaded from Scratchpad 120..148,
 *              COP2 data V0-V2/SXY/SZ/MAC and ctrl FLAG clobbered
 *   Preserves: $16-$23, $28-$31 */
	.globl	render_packed_model_gte
	.ent	render_packed_model_gte
render_packed_model_gte:
.set noreorder
.set noat
	addiu $29, $29, -1080
	sw $18, 1056($29)
	addu $18, $4, $0
	sw $16, 1048($29)
	lui $16, 0x1f80
	sw $31, 1076($29)
	sw $22, 1072($29)
	sw $21, 1068($29)
	sw $20, 1064($29)
	sw $19, 1060($29)
	sw $17, 1052($29)
	lw $2, 20($18)
	addiu $6, $29, 16
	jal transform_packed_model_vectors_to_xy
	sw $2, 112($16)
	lw $3, 120($16)
	lw $2, 124($16)
	ctc2 $3, $5
	lw $3, 128($16)
	ctc2 $2, $6
	ctc2 $3, $7
	lw $2, 132($16)
	lw $3, 136($16)
	ctc2 $2, $0
	lw $2, 140($16)
	ctc2 $3, $1
	lw $3, 144($16)
	ctc2 $2, $2
	lw $2, 148($16)
	ctc2 $3, $3
	ctc2 $2, $4
	lhu $2, 4($18)
	lw $10, 28($18)
	beq $2, $0, .Lf4_pass
	addu $12, $16, $0
	sll $2, $2, 0x4
	addu $13, $10, $2
	lw $9, 104($12)
.Lf3_loop:
	lw $4, 112($12)
	lw $3, 0($10)
	lw $11, 4($10)
	sll $2, $3, 0x3
	andi $2, $2, 0x7f8
	addu $2, $2, $4
	lw $7, 0($2)
	lw $8, 4($2)
	sra $2, $3, 0x5
	andi $2, $2, 0x7f8
	addu $2, $2, $4
	lw $5, 0($2)
	lw $6, 4($2)
	sra $2, $3, 0xd
	andi $2, $2, 0x7f8
	addu $2, $2, $4
	lw $3, 0($2)
	lw $2, 4($2)
	mtc2 $7, $0
	mtc2 $8, $1
	mtc2 $5, $4
	mtc2 $6, $5
	mtc2 $3, $2
	mtc2 $2, $3
	c2 GTE_RTPT
	cfc2 $2, $31
	mfc2 $5, $17
	mfc2 $6, $18
	mfc2 $7, $19
	c2 GTE_NCLIP
	mfc2 $3, $24
	lb $4, 920($12)
	bltz $2, .Lf3_next
	nop
	bgez $4, .Lf3_cull_check
	nop
	subu $3, $0, $3
.Lf3_cull_check:
	blez $3, .Lf3_next
	nop
	lw $3, 152($12)
	andi $2, $11, 0x1
	lw $4, 100($12)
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
	slti $7, $5, 4096
	bne $7, $0, .Lf3_ot_clamped
	sll $5, $5, 0x2
	addiu $5, $0, 16380
.Lf3_ot_clamped:
	addu $7, $4, $5
	sll $2, $11, 0x1
	andi $2, $2, 0x3c
	addu $7, $7, $2
	addiu $7, $7, -32
	lb $2, 921($12)
	nop
	and $2, $11, $2
	bgez $2, .Lf3_emit
	nop
	lw $3, 116($12)
	lw $4, 8($10)
	srl $2, $11, 0x4
	andi $2, $2, 0x3fe
	addu $2, $2, $3
	lh $6, 0($2)
	srl $2, $4, 0x0
	andi $2, $2, 0x3fe
	addu $2, $2, $3
	lh $5, 0($2)
	srl $2, $4, 0x9
	andi $2, $2, 0x3fe
	addu $2, $2, $3
	lh $2, 0($2)
	sh $6, 12($9)
	sh $5, 20($9)
	sh $2, 28($9)
	swc2 $12, 8($9)
	swc2 $14, 16($9)
	swc2 $13, 24($9)
	lw $2, 932($12)
	lh $3, 940($12)
	lh $4, 942($12)
	sw $2, 4($9)
	sh $3, 14($9)
	sh $4, 22($9)
	addiu $24, $0, 7
	sb $24, 3($9)
	sll $2, $9, 0x8
	lwl $3, 2($7)
	swl $2, 2($7)
	swl $3, 2($9)
	addiu $9, $9, 32
.Lf3_emit:
	lw $2, 12($10)
	lw $3, 108($12)
	lwl $4, 2($7)
	sw $2, 4($9)
	sll $2, $9, 0x8
	swl $2, 2($7)
	swc2 $12, 8($9)
	swc2 $13, 16($9)
	swc2 $14, 12($9)
	addiu $2, $0, 4
	sb $2, 3($9)
	sltu $2, $3, $9
	swl $4, 2($9)
	bne $2, $0, .Lf3_save_prim
	addiu $9, $9, 20
.Lf3_next:
	addiu $10, $10, 16
	bne $10, $13, .Lf3_loop
	nop
.Lf3_save_prim:
	sw $9, 104($12)
/* Pass 2: flat-shaded untextured quads (F4). */
.Lf4_pass:
	lhu $2, 6($18)
	lw $11, 32($18)
	beq $2, $0, .Lg3_pass
	lui $12, 0x1f80
	sll $2, $2, 0x4
	addu $15, $11, $2
	lw $10, 104($12)
.Lf4_loop:
	lw $5, 112($12)
	lw $4, 0($11)
	lw $13, 4($11)
	sll $2, $4, 0x3
	andi $2, $2, 0x7f8
	addu $2, $2, $5
	lw $8, 0($2)
	lw $9, 4($2)
	sra $2, $4, 0x5
	andi $2, $2, 0x7f8
	addu $2, $2, $5
	lw $6, 0($2)
	lw $7, 4($2)
	sra $2, $4, 0xd
	andi $2, $2, 0x7f8
	addu $2, $2, $5
	lw $3, 0($2)
	lw $2, 4($2)
	mtc2 $8, $4
	mtc2 $9, $5
	mtc2 $6, $0
	mtc2 $7, $1
	mtc2 $3, $2
	mtc2 $2, $3
	c2 GTE_RTPT
	sra $2, $4, 0x15
	andi $2, $2, 0x7f8
	addu $2, $2, $5
	lw $3, 0($2)
	lw $2, 4($2)
	cfc2 $4, $31
	swc2 $12, 192($12)
	mfc2 $5, $17
	mfc2 $8, $18
	mfc2 $9, $19
	c2 GTE_NCLIP
	mtc2 $3, $0
	mtc2 $2, $1
	mfc2 $3, $24
	c2 GTE_RTPS
	cfc2 $2, $31
	mfc2 $14, $19
	c2 GTE_NCLIP
	mfc2 $6, $24
	or $2, $4, $2
	bltz $2, .Lf4_next
	nop
	subu $3, $0, $3
	addiu $7, $3, -1
	or $2, $3, $6
	lb $4, 920($12)
	beq $2, $0, .Lf4_next
	addiu $3, $6, -1
	bgez $4, .Lf4_cull_check
	and $2, $7, $3
	nor $2, $7, $3
.Lf4_cull_check:
	bltz $2, .Lf4_next
	nop
	andi $2, $13, 0x1
	slt $1, $5, $8
	bne $1, $2, .Lf4_z_v01
	nop
	addu $5, $8, $0
.Lf4_z_v01:
	slt $1, $5, $9
	bne $1, $2, .Lf4_z_v02
	nop
	addu $5, $9, $0
.Lf4_z_v02:
	slt $1, $5, $14
	bne $1, $2, .Lf4_z_done
	sra $5, $5, 0x0
	sra $5, $14, 0x0
.Lf4_z_done:
	lw $2, 152($12)
	lw $3, 100($12)
	sllv $5, $5, $2
	srl $5, $5, 0xd
	slti $8, $5, 4096
	bne $8, $0, .Lf4_ot_clamped
	sll $5, $5, 0x2
	addiu $5, $0, 16380
.Lf4_ot_clamped:
	addu $8, $3, $5
	sll $2, $13, 0x1
	andi $2, $2, 0x3c
	addu $8, $8, $2
	addiu $8, $8, -32
	lb $2, 921($12)
	nop
	and $2, $13, $2
	bgez $2, .Lf4_emit
	nop
	lw $3, 116($12)
	lw $4, 8($11)
	srl $2, $13, 0x4
	andi $2, $2, 0x3fe
	addu $2, $2, $3
	lh $7, 0($2)
	srl $2, $4, 0x0
	andi $2, $2, 0x3fe
	addu $2, $2, $3
	lh $6, 0($2)
	srl $2, $4, 0x9
	andi $2, $2, 0x3fe
	addu $2, $2, $3
	lh $5, 0($2)
	srl $2, $4, 0x12
	andi $2, $2, 0x3fe
	addu $2, $2, $3
	lh $2, 0($2)
	sh $7, 12($10)
	sh $6, 20($10)
	sh $5, 36($10)
	sh $2, 28($10)
	lw $3, 192($12)
	swc2 $13, 8($10)
	sw $3, 16($10)
	swc2 $14, 24($10)
	swc2 $12, 32($10)
	lw $2, 936($12)
	lh $3, 940($12)
	lh $4, 942($12)
	sw $2, 4($10)
	sh $3, 14($10)
	sh $4, 22($10)
	addiu $24, $0, 9
	sb $24, 3($10)
	sll $2, $10, 0x8
	lwl $3, 2($8)
	swl $2, 2($8)
	swl $3, 2($10)
	addiu $10, $10, 40
.Lf4_emit:
	lw $2, 12($11)
	lw $4, 108($12)
	sw $2, 4($10)
	lw $3, 192($12)
	lwl $2, 2($8)
	swc2 $13, 8($10)
	sw $3, 12($10)
	swc2 $14, 16($10)
	swc2 $12, 20($10)
	lui $3, 0x500
	srl $2, $2, 0x8
	or $2, $2, $3
	sw $2, 0($10)
	sll $2, $10, 0x8
	swl $2, 2($8)
	sltu $2, $4, $10
	bne $2, $0, .Lf4_save_prim
	addiu $10, $10, 24
.Lf4_next:
	addiu $11, $11, 16
	bne $11, $15, .Lf4_loop
	nop
.Lf4_save_prim:
	sw $10, 104($12)
/* Pass 3: Gouraud-shaded untextured triangles (G3). */
.Lg3_pass:
	lhu $3, 8($18)
	lw $10, 36($18)
	beq $3, $0, .Lg4_pass
	lui $12, 0x1f80
	sll $2, $3, 0x1
	addu $2, $2, $3
	sll $2, $2, 0x3
	addu $13, $10, $2
	lw $9, 104($12)
.Lg3_loop:
	lw $4, 112($12)
	lw $3, 0($10)
	lw $11, 4($10)
	sll $2, $3, 0x3
	andi $2, $2, 0x7f8
	addu $2, $2, $4
	lw $7, 0($2)
	lw $8, 4($2)
	sra $2, $3, 0x5
	andi $2, $2, 0x7f8
	addu $2, $2, $4
	lw $5, 0($2)
	lw $6, 4($2)
	sra $2, $3, 0xd
	andi $2, $2, 0x7f8
	addu $2, $2, $4
	lw $3, 0($2)
	lw $2, 4($2)
	mtc2 $7, $0
	mtc2 $8, $1
	mtc2 $5, $4
	mtc2 $6, $5
	mtc2 $3, $2
	mtc2 $2, $3
	c2 GTE_RTPT
	cfc2 $2, $31
	mfc2 $5, $17
	mfc2 $6, $18
	mfc2 $7, $19
	c2 GTE_NCLIP
	mfc2 $3, $24
	lb $4, 920($12)
	bltz $2, .Lg3_next
	nop
	bgez $4, .Lg3_cull_check
	nop
	subu $3, $0, $3
.Lg3_cull_check:
	blez $3, .Lg3_next
	nop
	lw $3, 152($12)
	andi $2, $11, 0x1
	lw $4, 100($12)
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
	slti $7, $5, 4096
	bne $7, $0, .Lg3_ot_clamped
	sll $5, $5, 0x2
	addiu $5, $0, 16380
.Lg3_ot_clamped:
	addu $7, $4, $5
	sll $2, $11, 0x1
	andi $2, $2, 0x3c
	addu $7, $7, $2
	addiu $7, $7, -32
	lb $2, 921($12)
	nop
	and $2, $11, $2
	bgez $2, .Lg3_emit
	nop
	lw $3, 116($12)
	lw $4, 8($10)
	srl $2, $11, 0x4
	andi $2, $2, 0x3fe
	addu $2, $2, $3
	lh $6, 0($2)
	srl $2, $4, 0x0
	andi $2, $2, 0x3fe
	addu $2, $2, $3
	lh $5, 0($2)
	srl $2, $4, 0x9
	andi $2, $2, 0x3fe
	addu $2, $2, $3
	lh $2, 0($2)
	sh $6, 12($9)
	sh $5, 20($9)
	sh $2, 28($9)
	swc2 $12, 8($9)
	swc2 $14, 16($9)
	swc2 $13, 24($9)
	lw $2, 932($12)
	lh $3, 940($12)
	lh $4, 942($12)
	sw $2, 4($9)
	sh $3, 14($9)
	sh $4, 22($9)
	addiu $24, $0, 7
	sb $24, 3($9)
	sll $2, $9, 0x8
	lwl $3, 2($7)
	swl $2, 2($7)
	swl $3, 2($9)
	addiu $9, $9, 32
.Lg3_emit:
	lw $2, 12($10)
	lw $3, 16($10)
	lw $4, 20($10)
	lw $5, 108($12)
	lwl $6, 2($7)
	sw $2, 4($9)
	sw $3, 12($9)
	sw $4, 20($9)
	sll $2, $9, 0x8
	swl $2, 2($7)
	swc2 $12, 8($9)
	swc2 $13, 24($9)
	swc2 $14, 16($9)
	addiu $2, $0, 6
	sb $2, 3($9)
	sltu $2, $5, $9
	swl $6, 2($9)
	bne $2, $0, .Lg3_save_prim
	addiu $9, $9, 28
.Lg3_next:
	addiu $10, $10, 24
	bne $10, $13, .Lg3_loop
	nop
.Lg3_save_prim:
	sw $9, 104($12)
/* Pass 4: Gouraud-shaded untextured quads (G4). */
.Lg4_pass:
	lhu $3, 10($18)
	lw $11, 40($18)
	beq $3, $0, .Lft3_pass
	lui $12, 0x1f80
	sll $2, $3, 0x3
	subu $2, $2, $3
	sll $2, $2, 0x2
	addu $15, $11, $2
	lw $10, 104($12)
.Lg4_loop:
	lw $5, 112($12)
	lw $4, 0($11)
	lw $13, 4($11)
	sll $2, $4, 0x3
	andi $2, $2, 0x7f8
	addu $2, $2, $5
	lw $8, 0($2)
	lw $9, 4($2)
	sra $2, $4, 0x5
	andi $2, $2, 0x7f8
	addu $2, $2, $5
	lw $6, 0($2)
	lw $7, 4($2)
	sra $2, $4, 0xd
	andi $2, $2, 0x7f8
	addu $2, $2, $5
	lw $3, 0($2)
	lw $2, 4($2)
	mtc2 $8, $4
	mtc2 $9, $5
	mtc2 $6, $0
	mtc2 $7, $1
	mtc2 $3, $2
	mtc2 $2, $3
	c2 GTE_RTPT
	sra $2, $4, 0x15
	andi $2, $2, 0x7f8
	addu $2, $2, $5
	lw $3, 0($2)
	lw $2, 4($2)
	cfc2 $4, $31
	swc2 $12, 192($12)
	mfc2 $5, $17
	mfc2 $8, $18
	mfc2 $9, $19
	c2 GTE_NCLIP
	mtc2 $3, $0
	mtc2 $2, $1
	mfc2 $3, $24
	c2 GTE_RTPS
	cfc2 $2, $31
	mfc2 $14, $19
	c2 GTE_NCLIP
	mfc2 $6, $24
	or $2, $4, $2
	bltz $2, .Lg4_next
	nop
	subu $3, $0, $3
	addiu $7, $3, -1
	or $2, $3, $6
	lb $4, 920($12)
	beq $2, $0, .Lg4_next
	addiu $3, $6, -1
	bgez $4, .Lg4_cull_check
	and $2, $7, $3
	nor $2, $7, $3
.Lg4_cull_check:
	bltz $2, .Lg4_next
	nop
	andi $2, $13, 0x1
	slt $1, $5, $8
	bne $1, $2, .Lg4_z_v01
	nop
	addu $5, $8, $0
.Lg4_z_v01:
	slt $1, $5, $9
	bne $1, $2, .Lg4_z_v02
	nop
	addu $5, $9, $0
.Lg4_z_v02:
	slt $1, $5, $14
	bne $1, $2, .Lg4_z_done
	sra $5, $5, 0x0
	sra $5, $14, 0x0
.Lg4_z_done:
	lw $2, 152($12)
	lw $3, 100($12)
	sllv $5, $5, $2
	srl $5, $5, 0xd
	slti $8, $5, 4096
	bne $8, $0, .Lg4_ot_clamped
	sll $5, $5, 0x2
	addiu $5, $0, 16380
.Lg4_ot_clamped:
	addu $8, $3, $5
	sll $2, $13, 0x1
	andi $2, $2, 0x3c
	addu $8, $8, $2
	addiu $8, $8, -32
	lb $2, 921($12)
	nop
	and $2, $13, $2
	bgez $2, .Lg4_emit
	nop
	lw $3, 116($12)
	lw $4, 8($11)
	srl $2, $13, 0x4
	andi $2, $2, 0x3fe
	addu $2, $2, $3
	lh $7, 0($2)
	srl $2, $4, 0x0
	andi $2, $2, 0x3fe
	addu $2, $2, $3
	lh $6, 0($2)
	srl $2, $4, 0x9
	andi $2, $2, 0x3fe
	addu $2, $2, $3
	lh $5, 0($2)
	srl $2, $4, 0x12
	andi $2, $2, 0x3fe
	addu $2, $2, $3
	lh $2, 0($2)
	sh $7, 12($10)
	sh $6, 20($10)
	sh $5, 36($10)
	sh $2, 28($10)
	lw $3, 192($12)
	swc2 $13, 8($10)
	sw $3, 16($10)
	swc2 $14, 24($10)
	swc2 $12, 32($10)
	lw $2, 936($12)
	lh $3, 940($12)
	lh $4, 942($12)
	sw $2, 4($10)
	sh $3, 14($10)
	sh $4, 22($10)
	addiu $24, $0, 9
	sb $24, 3($10)
	sll $2, $10, 0x8
	lwl $3, 2($8)
	swl $2, 2($8)
	swl $3, 2($10)
	addiu $10, $10, 40
.Lg4_emit:
	lw $2, 12($11)
	lw $3, 16($11)
	lw $4, 20($11)
	lw $5, 24($11)
	lw $6, 108($12)
	sw $2, 4($10)
	sw $3, 12($10)
	sw $4, 28($10)
	sw $5, 20($10)
	lw $3, 192($12)
	lwl $2, 2($8)
	swc2 $13, 8($10)
	sw $3, 16($10)
	swc2 $14, 24($10)
	swc2 $12, 32($10)
	lui $3, 0x800
	srl $2, $2, 0x8
	or $2, $2, $3
	sw $2, 0($10)
	sll $2, $10, 0x8
	swl $2, 2($8)
	sltu $2, $6, $10
	bne $2, $0, .Lg4_save_prim
	addiu $10, $10, 36
.Lg4_next:
	addiu $11, $11, 28
	bne $11, $15, .Lg4_loop
	nop
.Lg4_save_prim:
	sw $10, 104($12)
/* Pass 5: flat-shaded textured triangles (FT3) with 6-level affine subdivision. */
.Lft3_pass:
	lhu $3, 12($18)
	lw $16, 44($18)
	beq $3, $0, .Lft4_pass
	lui $14, 0x1f80
	addiu $2, $0, 1152
	sh $2, 916($14)
	sll $2, $3, 0x3
	subu $2, $2, $3
	sll $2, $2, 0x2
	addu $17, $16, $2
	lw $9, 104($14)
.Lft3_loop:
	lw $4, 112($14)
	lw $3, 0($16)
	lw $12, 4($16)
	sll $2, $3, 0x3
	andi $2, $2, 0x7f8
	addu $2, $2, $4
	lw $7, 0($2)
	lw $8, 4($2)
	sra $2, $3, 0x5
	andi $2, $2, 0x7f8
	addu $2, $2, $4
	lw $5, 0($2)
	lw $6, 4($2)
	sra $2, $3, 0xd
	andi $2, $2, 0x7f8
	addu $2, $2, $4
	lw $3, 0($2)
	lw $2, 4($2)
	mtc2 $7, $0
	mtc2 $8, $1
	mtc2 $5, $4
	mtc2 $6, $5
	mtc2 $3, $2
	mtc2 $2, $3
	c2 GTE_RTPT
	cfc2 $2, $31
	mfc2 $5, $17
	mfc2 $6, $18
	mfc2 $7, $19
	c2 GTE_NCLIP
	mfc2 $11, $24
	lb $3, 920($14)
	bltz $2, .Lft3_next
	nop
	bgez $3, .Lft3_cull_check
	nop
	subu $11, $0, $11
.Lft3_cull_check:
	blez $11, .Lft3_next
	nop
	lw $3, 152($14)
	andi $2, $12, 0x1
	lw $4, 100($14)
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
	slti $7, $5, 4096
	bne $7, $0, .Lft3_ot_clamped
	sll $5, $5, 0x2
	addiu $5, $0, 16380
.Lft3_ot_clamped:
	addu $7, $4, $5
	sll $2, $12, 0x1
	andi $2, $2, 0x3c
	addu $7, $7, $2
	addiu $7, $7, -32
	lb $2, 921($14)
	nop
	and $2, $12, $2
	bgez $2, .Lft3_subdiv_check
	nop
	lw $3, 116($14)
	lw $4, 8($16)
	srl $2, $12, 0x4
	andi $2, $2, 0x3fe
	addu $2, $2, $3
	lh $6, 0($2)
	srl $2, $4, 0x0
	andi $2, $2, 0x3fe
	addu $2, $2, $3
	lh $5, 0($2)
	srl $2, $4, 0x9
	andi $2, $2, 0x3fe
	addu $2, $2, $3
	lh $2, 0($2)
	sh $6, 12($9)
	sh $5, 20($9)
	sh $2, 28($9)
	swc2 $12, 8($9)
	swc2 $14, 16($9)
	swc2 $13, 24($9)
	lw $2, 932($14)
	lh $3, 940($14)
	lh $4, 942($14)
	sw $2, 4($9)
	sh $3, 14($9)
	sh $4, 22($9)
	addiu $24, $0, 7
	sb $24, 3($9)
	sll $2, $9, 0x8
	lwl $3, 2($7)
	swl $2, 2($7)
	swl $3, 2($9)
	addiu $9, $9, 32
.Lft3_subdiv_check:
	lw $8, 12($16)
	lw $5, 16($16)
	lw $6, 20($16)
	lw $10, 24($16)
	lw $4, 924($14)
	lw $3, 928($14)
	sra $2, $12, 0xe
	and $2, $2, $3
	addu $5, $5, $2
	addu $5, $5, $4
	slti $2, $11, 1153
	bne $2, $0, .Lft3_emit
	nop
	sw $9, 104($14)
	sw $7, 156($14)
	sw $6, 164($14)
	swl $5, 165($14)
	sw $8, 160($14)
	swc2 $0, 168($14)
	swc2 $1, 172($14)
	swc2 $4, 184($14)
	swc2 $5, 188($14)
	swc2 $2, 200($14)
	swc2 $3, 204($14)
	sh $5, 174($14)
	sh $6, 190($14)
	sh $10, 206($14)
	swc2 $12, 176($14)
	swc2 $14, 192($14)
	swc2 $13, 208($14)
	lui $3, 0x1f80
	ori $3, $3, 0xa8
	lui $10, 0x1f80
	addu $12, $10, $0
	lw $2, 104($12)
	ori $10, $10, 0xe8
	sw $3, 0($10)
	lui $3, 0x1f80
	ori $3, $3, 0xb8
	sw $3, 4($10)
	lui $3, 0x1f80
	ori $3, $3, 0xc8
	sw $3, 8($10)
	sw $2, 904($12)
	sw $2, 908($12)
	sll $2, $2, 0x8
	swl $2, 914($12)
	addiu $24, $0, 7
	sb $24, 915($12)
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
	addiu $3, $10, 24
.Lft3_subdiv_proj_loop:
	cfc2 $2, $31
	lwc2 $0, 8($3)
	lwc2 $1, 12($3)
	swc2 $14, 0($3)
	c2 GTE_RTPS
	addiu $9, $9, 16
	bne $9, $11, .Lft3_subdiv_proj_loop
	addiu $3, $3, 16
	lw $6, 104($12)
	lw $15, 160($12)
	lwl $11, 165($12)
	lw $9, 164($12)
	lui $13, 0x7900
	addiu $7, $0, 2
	addiu $8, $10, 8
.Lft3_subdiv_seam_loop:
	bne $7, $0, .Lft3_subdiv_seam_wrap
	addiu $2, $7, -1
	addiu $2, $0, 2
.Lft3_subdiv_seam_wrap:
	sll $3, $2, 0x4
	addiu $3, $3, 16
	addu $3, $10, $3
	sll $2, $2, 0x2
	addu $2, $10, $2
	lw $4, 0($8)
	lw $2, 0($2)
	addiu $5, $6, 32
	lwc2 $12, 8($4)
	lwc2 $13, 8($3)
	lwc2 $14, 8($2)
	swc2 $12, 8($6)
	swc2 $13, 16($6)
	c2 GTE_NCLIP
	lwr $11, 6($4)
	lwr $9, 6($3)
	sw $11, 12($6)
	lwr $2, 6($2)
	sw $9, 20($6)
	subu $5, $5, $13
	sw $2, 28($6)
	sw $5, 0($6)
	mfc2 $2, $24
	swc2 $14, 24($6)
	beq $2, $0, .Lft3_subdiv_seam_next
	sw $15, 4($6)
	sw $6, 908($12)
	addiu $6, $6, 32
.Lft3_subdiv_seam_next:
	addiu $8, $8, -4
	addiu $7, $7, -1
	bgez $7, .Lft3_subdiv_seam_loop
	sw $6, 104($12)
	lw $3, 104($12)
	lw $2, 108($12)
	lw $4, 904($12)
	sltu $2, $2, $3
	beq $2, $0, .Lft3_subdiv_child_init
	addiu $6, $0, 3
	j .Lft3_subdiv_done
	sw $4, 104($12)
.Lft3_subdiv_child_init:
	addiu $2, $0, 3
.Lft3_subdiv_child_loop:
	bne $6, $2, .Lft3_subdiv_child_corner
	sll $2, $6, 0x2
	addiu $11, $10, 16
	addiu $9, $10, 32
	j .Lft3_subdiv_child_area
	addiu $8, $10, 48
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
	addu $8, $2, $0
.Lft3_subdiv_child_area:
	lw $4, 104($12)
	lwc2 $12, 8($11)
	lwc2 $13, 8($9)
	lwc2 $14, 8($8)
	swc2 $12, 8($4)
	swc2 $13, 16($4)
	c2 GTE_NCLIP
	lw $13, 160($12)
	addiu $2, $4, 32
	lui $3, 0x7900
	subu $2, $2, $3
	sw $2, 0($4)
	lhu $7, 916($12)
	lwl $5, 165($12)
	lwr $5, 6($11)
	mfc2 $2, $24
	lw $3, 164($12)
	bgez $2, .Lft3_subdiv_child_abs_area
	swc2 $14, 24($4)
	subu $2, $0, $2
.Lft3_subdiv_child_abs_area:
	sltu $2, $7, $2
	sw $13, 4($4)
	beq $2, $0, .Lft3_subdiv_child_emit
	addiu $2, $12, 808
	beq $10, $2, .Lft3_subdiv_child_next
	nop
	sb $6, 28($10)
	addiu $10, $10, 96
	sw $11, 0($10)
	sw $9, 4($10)
	j .Lft3_subdiv_push
	sw $8, 8($10)
.Lft3_subdiv_child_emit:
	lwr $3, 6($9)
	sw $5, 12($4)
	lwr $2, 6($8)
	sw $3, 20($4)
	sw $2, 28($4)
	sw $4, 908($12)
	addiu $4, $4, 32
	sw $4, 104($12)
.Lft3_subdiv_child_next:
	addiu $6, $6, -1
	bgez $6, .Lft3_subdiv_child_loop
	addiu $2, $0, 3
	addiu $2, $12, 232
	beq $10, $2, .Lft3_subdiv_finish
	nop
	lbu $6, -68($10)
	j .Lft3_subdiv_child_next
	addiu $10, $10, -96
.Lft3_subdiv_finish:
	lw $6, 104($12)
	lw $2, 108($12)
	lw $3, 904($12)
	sltu $2, $2, $6
	beq $2, $0, .Lft3_subdiv_splice
	nop
	j .Lft3_subdiv_done
	sw $3, 104($12)
.Lft3_subdiv_splice:
	lw $4, 156($12)
	beq $6, $3, .Lft3_subdiv_done
	sll $5, $3, 0x8
	lw $3, 908($12)
	lwl $2, 2($4)
	swl $5, 2($4)
	swl $2, 2($3)
.Lft3_subdiv_done:
	lw $9, 104($14)
	lw $4, 108($14)
	nop
	sltu $2, $9, $4
	bne $2, $0, .Lft3_next
	nop
	j .Lft4_pass
	sw $9, 104($14)
.Lft3_emit:
	lw $4, 108($14)
	lwl $3, 2($7)
	sw $8, 4($9)
	sw $5, 12($9)
	sw $6, 20($9)
	sw $10, 28($9)
	sll $2, $9, 0x8
	swl $2, 2($7)
	swc2 $12, 8($9)
	swc2 $13, 24($9)
	swc2 $14, 16($9)
	addiu $2, $0, 7
	sb $2, 3($9)
	sltu $2, $4, $9
	swl $3, 2($9)
	bne $2, $0, .Lft3_save_prim
	addiu $9, $9, 32
.Lft3_next:
	addiu $16, $16, 28
	bne $16, $17, .Lft3_loop
	nop
.Lft3_save_prim:
	sw $9, 104($14)
/* Pass 6: flat-shaded textured quads (FT4) with 6-level affine subdivision. */
.Lft4_pass:
	lhu $3, 14($18)
	lw $17, 48($18)
	beq $3, $0, .Lgt3_pass
	lui $15, 0x1f80
	sll $2, $3, 0x3
	subu $2, $2, $3
	sll $2, $2, 0x2
	addu $3, $17, $2
	addiu $2, $0, 2048
	sh $2, 916($15)
	lw $10, 104($15)
	sw $3, 948($15)
.Lft4_loop:
	lw $5, 112($15)
	lw $4, 0($17)
	lw $13, 4($17)
	sll $2, $4, 0x3
	andi $2, $2, 0x7f8
	addu $2, $2, $5
	lw $8, 0($2)
	lw $9, 4($2)
	sra $2, $4, 0x5
	andi $2, $2, 0x7f8
	addu $2, $2, $5
	lw $6, 0($2)
	lw $7, 4($2)
	sra $2, $4, 0xd
	andi $2, $2, 0x7f8
	addu $2, $2, $5
	lw $3, 0($2)
	lw $2, 4($2)
	mtc2 $8, $4
	mtc2 $9, $5
	mtc2 $6, $0
	mtc2 $7, $1
	mtc2 $3, $2
	mtc2 $2, $3
	c2 GTE_RTPT
	sw $6, 184($15)
	sw $7, 188($15)
	sra $2, $4, 0x15
	andi $2, $2, 0x7f8
	addu $2, $2, $5
	lw $3, 0($2)
	lw $2, 4($2)
	cfc2 $4, $31
	swc2 $12, 192($15)
	mfc2 $5, $17
	mfc2 $8, $18
	mfc2 $9, $19
	c2 GTE_NCLIP
	mtc2 $3, $0
	mtc2 $2, $1
	mfc2 $3, $24
	c2 GTE_RTPS
	cfc2 $2, $31
	mfc2 $12, $19
	c2 GTE_NCLIP
	mfc2 $6, $24
	or $2, $4, $2
	bltz $2, .Lft4_next
	nop
	subu $3, $0, $3
	addiu $7, $3, -1
	addu $11, $3, $6
	or $2, $3, $6
	lb $4, 920($15)
	beq $2, $0, .Lft4_next
	addiu $3, $6, -1
	bgez $4, .Lft4_cull_check
	and $2, $7, $3
	nor $2, $7, $3
.Lft4_cull_check:
	bltz $2, .Lft4_next
	nop
	andi $2, $13, 0x1
	slt $1, $5, $8
	bne $1, $2, .Lft4_z_v01
	nop
	addu $5, $8, $0
.Lft4_z_v01:
	slt $1, $5, $9
	bne $1, $2, .Lft4_z_v02
	nop
	addu $5, $9, $0
.Lft4_z_v02:
	slt $1, $5, $12
	bne $1, $2, .Lft4_z_done
	sra $5, $5, 0x0
	sra $5, $12, 0x0
.Lft4_z_done:
	lw $2, 152($15)
	lw $3, 100($15)
	sllv $5, $5, $2
	srl $5, $5, 0xd
	slti $8, $5, 4096
	bne $8, $0, .Lft4_ot_clamped
	sll $5, $5, 0x2
	addiu $5, $0, 16380
.Lft4_ot_clamped:
	addu $8, $3, $5
	sll $2, $13, 0x1
	andi $2, $2, 0x3c
	addu $8, $8, $2
	addiu $8, $8, -32
	lb $2, 921($15)
	nop
	and $2, $13, $2
	bgez $2, .Lft4_subdiv_check
	nop
	lw $3, 116($15)
	lw $4, 8($17)
	srl $2, $13, 0x4
	andi $2, $2, 0x3fe
	addu $2, $2, $3
	lh $7, 0($2)
	srl $2, $4, 0x0
	andi $2, $2, 0x3fe
	addu $2, $2, $3
	lh $6, 0($2)
	srl $2, $4, 0x9
	andi $2, $2, 0x3fe
	addu $2, $2, $3
	lh $5, 0($2)
	srl $2, $4, 0x12
	andi $2, $2, 0x3fe
	addu $2, $2, $3
	lh $2, 0($2)
	sh $7, 12($10)
	sh $6, 20($10)
	sh $5, 36($10)
	sh $2, 28($10)
	lw $3, 192($15)
	swc2 $13, 8($10)
	sw $3, 16($10)
	swc2 $14, 24($10)
	swc2 $12, 32($10)
	lw $2, 936($15)
	lh $3, 940($15)
	lh $4, 942($15)
	sw $2, 4($10)
	sh $3, 14($10)
	sh $4, 22($10)
	addiu $24, $0, 9
	sb $24, 3($10)
	sll $2, $10, 0x8
	lwl $3, 2($8)
	swl $2, 2($8)
	swl $3, 2($10)
	addiu $10, $10, 40
.Lft4_subdiv_check:
	lw $9, 12($17)
	lw $5, 16($17)
	lw $7, 20($17)
	lw $6, 24($17)
	lw $4, 924($15)
	lw $3, 928($15)
	sra $2, $13, 0xe
	and $2, $2, $3
	addu $5, $5, $2
	addu $5, $5, $4
	bgez $11, .Lft4_subdiv_test
	slti $2, $11, 2049
	subu $11, $0, $11
	slti $2, $11, 2049
.Lft4_subdiv_test:
	bne $2, $0, .Lft4_emit
	nop
	sw $10, 104($15)
	sw $8, 156($15)
	sw $9, 160($15)
	swc2 $4, 168($15)
	swc2 $5, 172($15)
	swc2 $2, 200($15)
	swc2 $3, 204($15)
	swc2 $0, 216($15)
	swc2 $1, 220($15)
	swc2 $13, 176($15)
	swc2 $12, 208($15)
	swc2 $14, 224($15)
	sw $7, 164($15)
	swl $5, 165($15)
	srl $2, $6, 0x10
	sh $5, 174($15)
	sh $7, 190($15)
	sh $6, 206($15)
	sh $2, 222($15)
	lui $3, 0x1f80
	ori $3, $3, 0xa8
	lui $13, 0x1f80
	addu $14, $13, $0
	lw $2, 104($14)
	ori $13, $13, 0xe8
	sw $3, 0($13)
	lui $3, 0x1f80
	ori $3, $3, 0xb8
	sw $3, 4($13)
	lui $3, 0x1f80
	ori $3, $3, 0xc8
	sw $3, 8($13)
	lui $3, 0x1f80
	ori $3, $3, 0xd8
	sw $3, 12($13)
	sw $2, 904($14)
	sw $2, 908($14)
	sll $2, $2, 0x8
	swl $2, 914($14)
	addiu $24, $0, 9
	sb $24, 915($14)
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
	addiu $3, $13, 24
.Lft4_subdiv_proj_loop:
	cfc2 $2, $31
	lwc2 $0, 8($3)
	lwc2 $1, 12($3)
	swc2 $14, 0($3)
	c2 GTE_RTPS
	addiu $12, $12, 16
	bne $12, $16, .Lft4_subdiv_proj_loop
	addiu $3, $3, 16
	lw $6, 104($14)
	lw $10, 160($14)
	lwl $9, 165($14)
	lw $7, 164($14)
	lui $11, 0x7900
	lui $2, 0xf800
	addu $10, $10, $2
	addiu $4, $0, 3
	addiu $8, $4, -1
.Lft4_subdiv_seam_loop:
	andi $2, $8, 0x3
	sll $4, $4, 0x2
	addu $4, $13, $4
	sll $3, $2, 0x4
	addiu $3, $3, 32
	addu $3, $13, $3
	sll $2, $2, 0x2
	addu $2, $13, $2
	lw $4, 0($4)
	lw $2, 0($2)
	addiu $5, $6, 32
	lwc2 $12, 8($4)
	lwc2 $13, 8($3)
	lwc2 $14, 8($2)
	swc2 $12, 8($6)
	swc2 $13, 16($6)
	c2 GTE_NCLIP
	lwr $9, 6($4)
	lwr $7, 6($3)
	sw $9, 12($6)
	lwr $2, 6($2)
	sw $7, 20($6)
	subu $5, $5, $11
	sw $2, 28($6)
	sw $5, 0($6)
	mfc2 $2, $24
	swc2 $14, 24($6)
	sw $10, 4($6)
	beq $2, $0, .Lft4_subdiv_seam_next
	addu $4, $8, $0
	sw $6, 908($14)
	addiu $6, $6, 32
	addu $4, $8, $0
.Lft4_subdiv_seam_next:
	sw $6, 104($14)
	bgez $4, .Lft4_subdiv_seam_loop
	addiu $8, $4, -1
	lw $3, 104($14)
	lw $2, 108($14)
	lw $4, 904($14)
	sltu $2, $2, $3
	beq $2, $0, .Lft4_subdiv_child_init
	addiu $7, $0, 3
	j .Lft4_subdiv_done
	sw $4, 104($14)
.Lft4_subdiv_push_even:
	sw $10, 0($13)
	sw $9, 4($13)
	sw $11, 8($13)
	j .Lft4_subdiv_push
	sw $8, 12($13)
.Lft4_subdiv_child_init:
	addiu $2, $7, -1
.Lft4_subdiv_child_loop:
	andi $4, $2, 0x3
	sll $2, $7, 0x2
	addu $2, $13, $2
	lw $10, 0($2)
	sll $2, $7, 0x4
	addiu $2, $2, 32
	addu $9, $13, $2
	addiu $11, $13, 16
	sll $2, $4, 0x4
	addiu $2, $2, 32
	addu $8, $13, $2
	lw $6, 104($14)
	lwc2 $12, 8($9)
	lwc2 $13, 8($10)
	lwc2 $14, 8($11)
	swc2 $12, 16($6)
	swc2 $13, 8($6)
	c2 GTE_NCLIP
	lw $3, 160($14)
	addiu $2, $6, 40
	lui $4, 0x7700
	subu $2, $2, $4
	sw $2, 0($6)
	sw $3, 4($6)
	lhu $12, 916($14)
	mfc2 $5, $24
	lwc2 $12, 8($8)
	lwl $2, 165($14)
	lw $3, 164($14)
	c2 GTE_NCLIP
	lwr $2, 6($10)
	lwr $3, 6($9)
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
	addiu $2, $14, 808
	sw $6, 908($14)
	addiu $6, $6, 40
	sw $6, 104($14)
	j .Lft4_subdiv_child_next
	addiu $7, $7, -1
.Lft4_subdiv_child_recurse:
	beq $13, $2, .Lft4_subdiv_child_dec
	andi $4, $7, 0x1
	sb $7, 28($13)
	beq $4, $0, .Lft4_subdiv_push_even
	addiu $13, $13, 96
	sw $8, 0($13)
	sw $10, 4($13)
	sw $9, 8($13)
	j .Lft4_subdiv_push
	sw $11, 12($13)
.Lft4_subdiv_child_dec:
	addiu $7, $7, -1
.Lft4_subdiv_child_next:
	bgez $7, .Lft4_subdiv_child_loop
	addiu $2, $7, -1
	addiu $2, $14, 232
	beq $13, $2, .Lft4_subdiv_finish
	nop
	lbu $7, -68($13)
	j .Lft4_subdiv_child_dec
	addiu $13, $13, -96
.Lft4_subdiv_finish:
	lw $6, 104($14)
	lw $2, 108($14)
	lw $3, 904($14)
	sltu $2, $2, $6
	beq $2, $0, .Lft4_subdiv_splice
	nop
	j .Lft4_subdiv_done
	sw $3, 104($14)
.Lft4_subdiv_splice:
	lw $4, 156($14)
	beq $6, $3, .Lft4_subdiv_done
	sll $5, $3, 0x8
	lw $3, 908($14)
	lwl $2, 2($4)
	swl $5, 2($4)
	swl $2, 2($3)
.Lft4_subdiv_done:
	lw $10, 104($15)
	lw $4, 108($15)
	nop
	sltu $2, $10, $4
	bne $2, $0, .Lft4_next
	nop
	j .Lgt3_pass
	sw $10, 104($15)
.Lft4_emit:
	lw $4, 108($15)
	sw $5, 12($10)
	sw $7, 20($10)
	sw $6, 36($10)
	swl $6, 29($10)
	sw $9, 4($10)
	lw $3, 192($15)
	lwl $2, 2($8)
	swc2 $13, 8($10)
	sw $3, 16($10)
	swc2 $14, 24($10)
	swc2 $12, 32($10)
	lui $3, 0x900
	srl $2, $2, 0x8
	or $2, $2, $3
	sw $2, 0($10)
	sll $2, $10, 0x8
	swl $2, 2($8)
	sltu $2, $4, $10
	bne $2, $0, .Lft4_save_prim
	addiu $10, $10, 40
.Lft4_next:
	lw $3, 948($15)
	addiu $17, $17, 28
	bne $17, $3, .Lft4_loop
	nop
.Lft4_save_prim:
	sw $10, 104($15)
/* Pass 7: Gouraud-shaded textured triangles (GT3) with 6-level affine subdivision. */
.Lgt3_pass:
	lhu $3, 16($18)
	lw $16, 52($18)
	beq $3, $0, .Lgt4_pass
	lui $14, 0x1f80
	addiu $2, $0, 1152
	sh $2, 916($14)
	sll $2, $3, 0x3
	addu $2, $2, $3
	sll $2, $2, 0x2
	addu $19, $16, $2
	lw $9, 104($14)
.Lgt3_loop:
	lw $4, 112($14)
	lw $3, 0($16)
	lw $15, 4($16)
	sll $2, $3, 0x3
	andi $2, $2, 0x7f8
	addu $2, $2, $4
	lw $7, 0($2)
	lw $8, 4($2)
	sra $2, $3, 0x5
	andi $2, $2, 0x7f8
	addu $2, $2, $4
	lw $5, 0($2)
	lw $6, 4($2)
	sra $2, $3, 0xd
	andi $2, $2, 0x7f8
	addu $2, $2, $4
	lw $3, 0($2)
	lw $2, 4($2)
	mtc2 $7, $0
	mtc2 $8, $1
	mtc2 $5, $4
	mtc2 $6, $5
	mtc2 $3, $2
	mtc2 $2, $3
	c2 GTE_RTPT
	cfc2 $2, $31
	mfc2 $5, $17
	mfc2 $6, $18
	mfc2 $7, $19
	c2 GTE_NCLIP
	mfc2 $12, $24
	lb $3, 920($14)
	bltz $2, .Lgt3_next
	nop
	bgez $3, .Lgt3_cull_check
	nop
	subu $12, $0, $12
.Lgt3_cull_check:
	blez $12, .Lgt3_next
	nop
	lw $3, 152($14)
	andi $2, $15, 0x1
	lw $4, 100($14)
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
	slti $7, $5, 4096
	bne $7, $0, .Lgt3_ot_clamped
	sll $5, $5, 0x2
	addiu $5, $0, 16380
.Lgt3_ot_clamped:
	addu $7, $4, $5
	sll $2, $15, 0x1
	andi $2, $2, 0x3c
	addu $7, $7, $2
	addiu $7, $7, -32
	lb $2, 921($14)
	nop
	and $2, $15, $2
	bgez $2, .Lgt3_subdiv_check
	nop
	lw $3, 116($14)
	lw $4, 8($16)
	srl $2, $15, 0x4
	andi $2, $2, 0x3fe
	addu $2, $2, $3
	lh $6, 0($2)
	srl $2, $4, 0x0
	andi $2, $2, 0x3fe
	addu $2, $2, $3
	lh $5, 0($2)
	srl $2, $4, 0x9
	andi $2, $2, 0x3fe
	addu $2, $2, $3
	lh $2, 0($2)
	sh $6, 12($9)
	sh $5, 20($9)
	sh $2, 28($9)
	swc2 $12, 8($9)
	swc2 $14, 16($9)
	swc2 $13, 24($9)
	lw $2, 932($14)
	lh $3, 940($14)
	lh $4, 942($14)
	sw $2, 4($9)
	sh $3, 14($9)
	sh $4, 22($9)
	addiu $24, $0, 7
	sb $24, 3($9)
	sll $2, $9, 0x8
	lwl $3, 2($7)
	swl $2, 2($7)
	swl $3, 2($9)
	addiu $9, $9, 32
.Lgt3_subdiv_check:
	lw $6, 12($16)
	lw $10, 16($16)
	lw $11, 20($16)
	lw $5, 24($16)
	lw $8, 28($16)
	lw $13, 32($16)
	lw $4, 924($14)
	lw $3, 928($14)
	sra $2, $15, 0xe
	and $2, $2, $3
	addu $5, $5, $2
	addu $5, $5, $4
	slti $2, $12, 1153
	bne $2, $0, .Lgt3_emit
	nop
	sw $9, 104($14)
	sw $7, 156($14)
	sw $8, 164($14)
	swl $5, 165($14)
	sw $6, 160($14)
	sw $6, 180($14)
	sw $10, 196($14)
	sw $11, 212($14)
	swc2 $0, 168($14)
	swc2 $1, 172($14)
	swc2 $4, 184($14)
	swc2 $5, 188($14)
	swc2 $2, 200($14)
	swc2 $3, 204($14)
	sh $5, 174($14)
	sh $8, 190($14)
	sh $13, 206($14)
	swc2 $12, 176($14)
	swc2 $14, 192($14)
	swc2 $13, 208($14)
	lui $3, 0x1f80
	ori $3, $3, 0xa8
	lui $10, 0x1f80
	addu $13, $10, $0
	lw $2, 104($13)
	ori $10, $10, 0xe8
	sw $3, 0($10)
	lui $3, 0x1f80
	ori $3, $3, 0xb8
	sw $3, 4($10)
	lui $3, 0x1f80
	ori $3, $3, 0xc8
	sw $3, 8($10)
	sw $2, 904($13)
	sw $2, 908($13)
	sll $2, $2, 0x8
	swl $2, 914($13)
	addiu $24, $0, 9
	sb $24, 915($13)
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
	addiu $3, $10, 24
.Lgt3_subdiv_proj_loop:
	cfc2 $2, $31
	lwc2 $0, 8($3)
	lwc2 $1, 12($3)
	swc2 $14, 0($3)
	c2 GTE_RTPS
	addiu $9, $9, 16
	bne $9, $11, .Lgt3_subdiv_proj_loop
	addiu $3, $3, 16
	lw $5, 104($13)
	lbu $17, 163($13)
	lwl $12, 165($13)
	lw $11, 164($13)
	lui $15, 0x7700
	addiu $6, $0, 2
	addiu $9, $10, 8
.Lgt3_subdiv_seam_loop:
	bne $6, $0, .Lgt3_subdiv_seam_wrap
	addiu $3, $6, -1
	addiu $3, $0, 2
.Lgt3_subdiv_seam_wrap:
	sll $2, $3, 0x4
	addiu $2, $2, 16
	addu $8, $10, $2
	sll $2, $3, 0x2
	addu $2, $10, $2
	lw $4, 0($9)
	lw $7, 0($2)
	addiu $3, $5, 40
	lwc2 $12, 8($4)
	lwc2 $13, 8($8)
	lwc2 $14, 8($7)
	swc2 $12, 8($5)
	swc2 $13, 20($5)
	c2 GTE_NCLIP
	lwr $12, 6($4)
	lwr $11, 6($8)
	sw $12, 12($5)
	lwr $2, 6($7)
	sw $11, 24($5)
	subu $3, $3, $15
	sw $2, 36($5)
	sw $3, 0($5)
	mfc2 $2, $24
	lw $4, 12($4)
	beq $2, $0, .Lgt3_subdiv_seam_next
	swc2 $14, 32($5)
	lw $3, 12($8)
	sw $4, 4($5)
	lw $2, 12($7)
	sw $3, 16($5)
	sw $2, 28($5)
	sb $17, 7($5)
	sw $5, 908($13)
	addiu $5, $5, 40
.Lgt3_subdiv_seam_next:
	addiu $9, $9, -4
	addiu $6, $6, -1
	bgez $6, .Lgt3_subdiv_seam_loop
	sw $5, 104($13)
	lw $3, 104($13)
	lw $2, 108($13)
	lw $4, 904($13)
	sltu $2, $2, $3
	beq $2, $0, .Lgt3_subdiv_child_init
	addiu $6, $0, 3
	j .Lgt3_subdiv_done
	sw $4, 104($13)
.Lgt3_subdiv_child_init:
	addiu $2, $0, 3
.Lgt3_subdiv_child_loop:
	bne $6, $2, .Lgt3_subdiv_child_corner
	sll $2, $6, 0x2
	addiu $11, $10, 16
	addiu $9, $10, 32
	j .Lgt3_subdiv_child_area
	addiu $8, $10, 48
.Lgt3_subdiv_child_corner:
	addu $2, $10, $2
	lw $11, 0($2)
	sll $2, $6, 0x4
	addiu $2, $2, 16
	addu $9, $10, $2
	beq $6, $0, .Lgt3_subdiv_child_wrap
	addiu $3, $10, 16
	addiu $2, $6, -1
	sll $2, $2, 0x4
	j .Lgt3_subdiv_child_v2
	addu $2, $3, $2
.Lgt3_subdiv_child_wrap:
	addiu $2, $10, 48
.Lgt3_subdiv_child_v2:
	addu $8, $2, $0
.Lgt3_subdiv_child_area:
	lw $4, 104($13)
	lwc2 $12, 8($11)
	lwc2 $13, 8($9)
	lwc2 $14, 8($8)
	swc2 $12, 8($4)
	swc2 $13, 20($4)
	c2 GTE_NCLIP
	addiu $7, $4, 40
	lui $3, 0x7700
	lhu $12, 916($13)
	lwl $2, 165($13)
	lwr $2, 6($11)
	lw $5, 164($13)
	lwr $5, 6($9)
	sw $2, 12($4)
	mfc2 $2, $24
	swc2 $14, 32($4)
	bgez $2, .Lgt3_subdiv_child_abs_area
	subu $7, $7, $3
	subu $2, $0, $2
.Lgt3_subdiv_child_abs_area:
	sltu $2, $12, $2
	sw $7, 0($4)
	beq $2, $0, .Lgt3_subdiv_child_emit
	addiu $2, $13, 808
	beq $10, $2, .Lgt3_subdiv_child_next
	sll $2, $6, 0x6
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
.Lgt3_subdiv_child_emit:
	lwr $2, 6($8)
	sw $5, 24($4)
	lw $3, 12($11)
	sw $2, 36($4)
	lw $2, 12($9)
	sw $3, 4($4)
	lw $3, 12($8)
	sw $2, 16($4)
	lbu $2, 163($13)
	sw $3, 28($4)
	sb $2, 7($4)
	sw $4, 908($13)
	addiu $4, $4, 40
	sw $4, 104($13)
.Lgt3_subdiv_child_next:
	addiu $6, $6, -1
	bgez $6, .Lgt3_subdiv_child_loop
	addiu $2, $0, 3
	addiu $2, $13, 232
	beq $10, $2, .Lgt3_subdiv_finish
	nop
	lbu $6, -65($10)
	addiu $10, $10, -96
	j .Lgt3_subdiv_child_next
	srl $6, $6, 0x6
.Lgt3_subdiv_finish:
	lw $6, 104($13)
	lw $2, 108($13)
	lw $3, 904($13)
	sltu $2, $2, $6
	beq $2, $0, .Lgt3_subdiv_splice
	nop
	j .Lgt3_subdiv_done
	sw $3, 104($13)
.Lgt3_subdiv_splice:
	lw $4, 156($13)
	beq $6, $3, .Lgt3_subdiv_done
	sll $5, $3, 0x8
	lw $3, 908($13)
	lwl $2, 2($4)
	swl $5, 2($4)
	swl $2, 2($3)
.Lgt3_subdiv_done:
	lw $9, 104($14)
	lw $4, 108($14)
	nop
	sltu $2, $9, $4
	bne $2, $0, .Lgt3_next
	nop
	j .Lgt4_pass
	sw $9, 104($14)
.Lgt3_emit:
	lw $4, 108($14)
	lwl $3, 2($7)
	sw $6, 4($9)
	sw $10, 16($9)
	sw $11, 28($9)
	sw $5, 12($9)
	sw $8, 24($9)
	sw $13, 36($9)
	sll $2, $9, 0x8
	swl $2, 2($7)
	swc2 $12, 8($9)
	swc2 $13, 32($9)
	swc2 $14, 20($9)
	addiu $2, $0, 9
	sb $2, 3($9)
	sltu $2, $4, $9
	swl $3, 2($9)
	bne $2, $0, .Lgt3_save_prim
	addiu $9, $9, 40
.Lgt3_next:
	addiu $16, $16, 36
	bne $16, $19, .Lgt3_loop
	nop
.Lgt3_save_prim:
	sw $9, 104($14)
/* Pass 8: Gouraud-shaded textured quads (GT4) with 6-level affine subdivision. */
.Lgt4_pass:
	lhu $4, 18($18)
	lw $21, 56($18)
	beq $4, $0, .Lreturn
	lui $20, 0x1f80
	sll $2, $4, 0x2
	addu $2, $2, $4
	sll $2, $2, 0x3
	addu $3, $21, $2
	addiu $2, $0, 2048
	sh $2, 916($20)
	lw $10, 104($20)
	sw $3, 948($20)
.Lgt4_loop:
	lw $5, 112($20)
	lw $4, 0($21)
	lw $15, 4($21)
	sll $2, $4, 0x3
	andi $2, $2, 0x7f8
	addu $2, $2, $5
	lw $8, 0($2)
	lw $9, 4($2)
	sra $2, $4, 0x5
	andi $2, $2, 0x7f8
	addu $2, $2, $5
	lw $6, 0($2)
	lw $7, 4($2)
	sra $2, $4, 0xd
	andi $2, $2, 0x7f8
	addu $2, $2, $5
	lw $3, 0($2)
	lw $2, 4($2)
	mtc2 $8, $4
	mtc2 $9, $5
	mtc2 $6, $0
	mtc2 $7, $1
	mtc2 $3, $2
	mtc2 $2, $3
	c2 GTE_RTPT
	sw $6, 184($20)
	sw $7, 188($20)
	sra $2, $4, 0x15
	andi $2, $2, 0x7f8
	addu $2, $2, $5
	lw $3, 0($2)
	lw $2, 4($2)
	cfc2 $4, $31
	swc2 $12, 192($20)
	mfc2 $5, $17
	mfc2 $8, $18
	mfc2 $9, $19
	c2 GTE_NCLIP
	mtc2 $3, $0
	mtc2 $2, $1
	mfc2 $3, $24
	c2 GTE_RTPS
	cfc2 $2, $31
	mfc2 $11, $19
	c2 GTE_NCLIP
	mfc2 $6, $24
	or $2, $4, $2
	bltz $2, .Lgt4_next
	nop
	subu $3, $0, $3
	addiu $7, $3, -1
	addu $14, $3, $6
	or $2, $3, $6
	lb $4, 920($20)
	beq $2, $0, .Lgt4_next
	addiu $3, $6, -1
	bgez $4, .Lgt4_cull_check
	and $2, $7, $3
	nor $2, $7, $3
.Lgt4_cull_check:
	bltz $2, .Lgt4_next
	nop
	andi $2, $15, 0x1
	slt $1, $5, $8
	bne $1, $2, .Lgt4_z_v01
	nop
	addu $5, $8, $0
.Lgt4_z_v01:
	slt $1, $5, $9
	bne $1, $2, .Lgt4_z_v02
	nop
	addu $5, $9, $0
.Lgt4_z_v02:
	slt $1, $5, $11
	bne $1, $2, .Lgt4_z_done
	sra $5, $5, 0x0
	sra $5, $11, 0x0
.Lgt4_z_done:
	lw $2, 152($20)
	lw $3, 100($20)
	sllv $5, $5, $2
	srl $5, $5, 0xd
	slti $8, $5, 4096
	bne $8, $0, .Lgt4_ot_clamped
	sll $5, $5, 0x2
	addiu $5, $0, 16380
.Lgt4_ot_clamped:
	addu $8, $3, $5
	sll $2, $15, 0x1
	andi $2, $2, 0x3c
	addu $8, $8, $2
	addiu $8, $8, -32
	lb $2, 921($20)
	nop
	and $2, $15, $2
	bgez $2, .Lgt4_subdiv_check
	nop
	lw $3, 116($20)
	lw $4, 8($21)
	srl $2, $15, 0x4
	andi $2, $2, 0x3fe
	addu $2, $2, $3
	lh $7, 0($2)
	srl $2, $4, 0x0
	andi $2, $2, 0x3fe
	addu $2, $2, $3
	lh $6, 0($2)
	srl $2, $4, 0x9
	andi $2, $2, 0x3fe
	addu $2, $2, $3
	lh $5, 0($2)
	srl $2, $4, 0x12
	andi $2, $2, 0x3fe
	addu $2, $2, $3
	lh $2, 0($2)
	sh $7, 12($10)
	sh $6, 20($10)
	sh $5, 36($10)
	sh $2, 28($10)
	lw $3, 192($20)
	swc2 $13, 8($10)
	sw $3, 16($10)
	swc2 $14, 24($10)
	swc2 $12, 32($10)
	lw $2, 936($20)
	lh $3, 940($20)
	lh $4, 942($20)
	sw $2, 4($10)
	sh $3, 14($10)
	sh $4, 22($10)
	addiu $24, $0, 9
	sb $24, 3($10)
	sll $2, $10, 0x8
	lwl $3, 2($8)
	swl $2, 2($8)
	swl $3, 2($10)
	addiu $10, $10, 40
.Lgt4_subdiv_check:
	lw $9, 12($21)
	lw $11, 16($21)
	lw $12, 20($21)
	lw $13, 24($21)
	lw $5, 28($21)
	lw $7, 32($21)
	lw $6, 36($21)
	lw $4, 924($20)
	lw $3, 928($20)
	sra $2, $15, 0xe
	and $2, $2, $3
	addu $5, $5, $2
	addu $5, $5, $4
	bgez $14, .Lgt4_subdiv_test
	slti $2, $14, 2049
	subu $14, $0, $14
	slti $2, $14, 2049
.Lgt4_subdiv_test:
	bne $2, $0, .Lgt4_emit
	nop
	sw $10, 104($20)
	sw $8, 156($20)
	sw $9, 160($20)
	sw $9, 180($20)
	sw $11, 196($20)
	sw $12, 212($20)
	sw $13, 228($20)
	swc2 $4, 168($20)
	swc2 $5, 172($20)
	swc2 $2, 200($20)
	swc2 $3, 204($20)
	swc2 $0, 216($20)
	swc2 $1, 220($20)
	swc2 $13, 176($20)
	swc2 $12, 208($20)
	swc2 $14, 224($20)
	sw $7, 164($20)
	swl $5, 165($20)
	srl $2, $6, 0x10
	sh $5, 174($20)
	sh $7, 190($20)
	sh $6, 206($20)
	sh $2, 222($20)
	sw $9, 180($20)
	swc2 $20, 196($20)
	swc2 $21, 212($20)
	swc2 $22, 228($20)
	lui $3, 0x1f80
	ori $3, $3, 0xa8
	lui $18, 0x1f80
	addu $19, $18, $0
	lw $2, 104($19)
	ori $18, $18, 0xe8
	sw $3, 0($18)
	lui $3, 0x1f80
	ori $3, $3, 0xb8
	sw $3, 4($18)
	lui $3, 0x1f80
	ori $3, $3, 0xc8
	sw $3, 8($18)
	lui $3, 0x1f80
	ori $3, $3, 0xd8
	sw $3, 12($18)
	sw $2, 904($19)
	sw $2, 908($19)
	sll $2, $2, 0x8
	swl $2, 914($19)
	addiu $24, $0, 12
	sb $24, 915($19)
.Lgt4_subdiv_push:
	addiu $17, $18, 16
	lw $8, 0($18)
	lw $9, 4($18)
	lw $10, 8($18)
	lw $11, 12($18)
	lh $6, 0($8)
	lh $3, 0($9)
	lh $5, 0($10)
	addu $7, $6, $3
	sra $2, $7, 0x1
	sh $2, 16($17)
	lh $4, 0($11)
	addu $2, $3, $5
	sra $2, $2, 0x1
	sh $2, 32($17)
	addu $3, $5, $4
	sra $2, $3, 0x1
	sh $2, 48($17)
	addu $2, $4, $6
	sra $2, $2, 0x1
	sh $2, 64($17)
	addu $2, $7, $3
	sra $2, $2, 0x2
	sh $2, 16($18)
	lh $6, 2($8)
	lh $3, 2($9)
	lh $5, 2($10)
	addu $7, $6, $3
	sra $2, $7, 0x1
	sh $2, 18($17)
	lh $4, 2($11)
	addu $2, $3, $5
	sra $2, $2, 0x1
	sh $2, 34($17)
	addu $3, $5, $4
	sra $2, $3, 0x1
	sh $2, 50($17)
	addu $2, $4, $6
	sra $2, $2, 0x1
	sh $2, 66($17)
	addu $2, $7, $3
	sra $2, $2, 0x2
	sh $2, 2($17)
	lh $6, 4($8)
	lh $3, 4($9)
	lh $5, 4($10)
	addu $7, $6, $3
	sra $2, $7, 0x1
	sh $2, 20($17)
	lh $4, 4($11)
	addu $2, $3, $5
	sra $2, $2, 0x1
	sh $2, 36($17)
	addu $3, $5, $4
	sra $2, $3, 0x1
	sh $2, 52($17)
	addu $2, $4, $6
	sra $2, $2, 0x1
	sh $2, 68($17)
	addu $2, $7, $3
	sra $2, $2, 0x2
	sh $2, 4($17)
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
	sw $5, 28($17)
	lw $4, 12($11)
	lui $1, 0xfe
	ori $1, $1, 0xfefe
	and $3, $3, $1
	addu $2, $2, $3
	sra $2, $2, 0x1
	sw $2, 44($17)
	lui $1, 0xfe
	ori $1, $1, 0xfefe
	and $4, $4, $1
	addu $3, $3, $4
	sra $3, $3, 0x1
	sw $3, 60($17)
	lui $1, 0xfe
	ori $1, $1, 0xfefe
	and $5, $5, $1
	addu $2, $4, $6
	sra $2, $2, 0x1
	sw $2, 76($17)
	lui $1, 0xfe
	ori $1, $1, 0xfefe
	and $3, $3, $1
	addu $2, $5, $3
	sra $2, $2, 0x1
	sw $2, 12($17)
	lwc2 $0, 0($17)
	lwc2 $1, 4($17)
	addiu $22, $17, 80
	c2 GTE_RTPS
	lbu $6, 6($8)
	lbu $3, 6($9)
	lbu $5, 6($10)
	addu $7, $6, $3
	sra $2, $7, 0x1
	sb $2, 22($17)
	lbu $4, 6($11)
	addu $2, $3, $5
	sra $2, $2, 0x1
	sb $2, 38($17)
	addu $3, $5, $4
	sra $2, $3, 0x1
	sb $2, 54($17)
	addu $2, $4, $6
	sra $2, $2, 0x1
	sb $2, 70($17)
	addu $2, $7, $3
	sra $2, $2, 0x2
	sb $2, 6($17)
	lbu $6, 7($8)
	lbu $3, 7($9)
	lbu $5, 7($10)
	addu $7, $6, $3
	sra $2, $7, 0x1
	sb $2, 23($17)
	lbu $4, 7($11)
	addu $2, $3, $5
	sra $2, $2, 0x1
	sb $2, 39($17)
	addu $3, $5, $4
	sra $2, $3, 0x1
	sb $2, 55($17)
	addu $2, $4, $6
	sra $2, $2, 0x1
	sb $2, 71($17)
	addu $2, $7, $3
	sra $2, $2, 0x2
	sb $2, 7($17)
	addiu $16, $18, 24
.Lgt4_subdiv_proj_loop:
	jal gpu_dma_sync			/* retail quirk: stray call instead of cfc2 $2, $31 */
	nop
	lwc2 $0, 8($16)
	lwc2 $1, 12($16)
	swc2 $14, 0($16)
	c2 GTE_RTPS
	addiu $17, $17, 16
	bne $17, $22, .Lgt4_subdiv_proj_loop
	addiu $16, $16, 16
	lw $5, 104($19)
	lbu $11, 163($19)
	lwl $9, 165($19)
	lw $8, 164($19)
	lui $12, 0x7700
	addiu $11, $11, -8
	addiu $4, $0, 3
	addiu $10, $4, -1
.Lgt4_subdiv_seam_loop:
	andi $3, $10, 0x3
	sll $4, $4, 0x2
	addu $4, $18, $4
	sll $2, $3, 0x4
	addiu $2, $2, 32
	addu $7, $18, $2
	sll $3, $3, 0x2
	addu $3, $18, $3
	lw $4, 0($4)
	lw $6, 0($3)
	addiu $3, $5, 40
	lwc2 $12, 8($4)
	lwc2 $13, 8($7)
	lwc2 $14, 8($6)
	swc2 $12, 8($5)
	swc2 $13, 20($5)
	c2 GTE_NCLIP
	lwr $9, 6($4)
	lwr $8, 6($7)
	sw $9, 12($5)
	lwr $2, 6($6)
	sw $8, 24($5)
	subu $3, $3, $12
	sw $2, 36($5)
	sw $3, 0($5)
	mfc2 $2, $24
	lw $4, 12($4)
	beq $2, $0, .Lgt4_subdiv_seam_next
	swc2 $14, 32($5)
	lw $3, 12($7)
	sw $4, 4($5)
	lw $2, 12($6)
	sw $3, 16($5)
	sw $2, 28($5)
	sb $11, 7($5)
	sw $5, 908($19)
	addiu $5, $5, 40
.Lgt4_subdiv_seam_next:
	addu $4, $10, $0
	sw $5, 104($19)
	bgez $4, .Lgt4_subdiv_seam_loop
	addiu $10, $4, -1
	lw $3, 104($19)
	lw $2, 108($19)
	lw $4, 904($19)
	sltu $2, $2, $3
	beq $2, $0, .Lgt4_subdiv_child_init
	addiu $7, $0, 3
	j .Lgt4_subdiv_done
	sw $4, 104($19)
.Lgt4_subdiv_push_even:
	sw $10, 0($18)
	sw $9, 4($18)
	sw $11, 8($18)
	j .Lgt4_subdiv_push
	sw $8, 12($18)
.Lgt4_subdiv_child_init:
	addiu $2, $7, -1
.Lgt4_subdiv_child_loop:
	andi $4, $2, 0x3
	sll $2, $7, 0x2
	addu $2, $18, $2
	lw $10, 0($2)
	sll $2, $7, 0x4
	addiu $2, $2, 32
	addu $9, $18, $2
	addiu $11, $18, 16
	sll $2, $4, 0x4
	addiu $2, $2, 32
	addu $8, $18, $2
	lw $6, 104($19)
	lwc2 $12, 8($9)
	lwc2 $13, 8($10)
	lwc2 $14, 8($11)
	swc2 $12, 20($6)
	swc2 $13, 8($6)
	c2 GTE_NCLIP
	lw $2, 12($10)
	lw $3, 12($9)
	sw $2, 4($6)
	lw $4, 12($11)
	sw $3, 16($6)
	lw $2, 12($8)
	sw $4, 28($6)
	sw $2, 40($6)
	mfc2 $5, $24
	lwc2 $12, 8($8)
	lwl $2, 165($19)
	lw $3, 164($19)
	c2 GTE_NCLIP
	lwr $2, 6($10)
	lwr $3, 6($9)
	sw $2, 12($6)
	lwr $4, 6($11)
	sw $3, 24($6)
	lwr $2, 6($8)
	sw $4, 48($6)
	sw $2, 36($6)
	mfc2 $2, $24
	lhu $3, 916($19)
	subu $2, $5, $2
	bgez $2, .Lgt4_subdiv_child_abs_area
	swc2 $12, 32($6)
	subu $2, $0, $2
.Lgt4_subdiv_child_abs_area:
	sltu $2, $3, $2
	swc2 $14, 44($6)
	bne $2, $0, .Lgt4_subdiv_child_recurse
	addiu $2, $19, 808
	lbu $3, 163($19)
	addiu $2, $6, 52
	lui $4, 0x7400
	subu $2, $2, $4
	sw $2, 0($6)
	sb $3, 7($6)
	sw $6, 908($19)
	addiu $6, $6, 52
	sw $6, 104($19)
	j .Lgt4_subdiv_child_next
	addiu $7, $7, -1
.Lgt4_subdiv_child_recurse:
	beq $18, $2, .Lgt4_subdiv_child_dec
	sll $2, $7, 0x6
	lbu $4, 31($18)
	nop
	andi $3, $4, 0x3f
	or $4, $3, $2
	sb $4, 31($18)
	beq $4, $0, .Lgt4_subdiv_push_even
	addiu $18, $18, 96
	sw $8, 0($18)
	sw $10, 4($18)
	sw $9, 8($18)
	j .Lgt4_subdiv_push
	sw $11, 12($18)
.Lgt4_subdiv_child_dec:
	addiu $7, $7, -1
.Lgt4_subdiv_child_next:
	bgez $7, .Lgt4_subdiv_child_loop
	addiu $2, $7, -1
	addiu $2, $19, 232
	beq $18, $2, .Lgt4_subdiv_finish
	nop
	lbu $7, -65($18)
	addiu $18, $18, -96
	j .Lgt4_subdiv_child_dec
	srl $7, $7, 0x6
.Lgt4_subdiv_finish:
	lw $6, 104($19)
	lw $2, 108($19)
	lw $3, 904($19)
	sltu $2, $2, $6
	beq $2, $0, .Lgt4_subdiv_splice
	nop
	j .Lgt4_subdiv_done
	sw $3, 104($19)
.Lgt4_subdiv_splice:
	lw $4, 156($19)
	beq $6, $3, .Lgt4_subdiv_done
	sll $5, $3, 0x8
	lw $3, 908($19)
	lwl $2, 2($4)
	swl $5, 2($4)
	swl $2, 2($3)
.Lgt4_subdiv_done:
	lw $10, 104($20)
	lw $4, 108($20)
	nop
	sltu $2, $10, $4
	bne $2, $0, .Lgt4_next
	nop
	j .Lreturn
	sw $10, 104($20)
.Lgt4_emit:
	lw $4, 108($20)
	sw $5, 12($10)
	sw $7, 24($10)
	sw $6, 48($10)
	swl $6, 37($10)
	sw $9, 4($10)
	sw $11, 16($10)
	sw $12, 40($10)
	sw $13, 28($10)
	lw $3, 192($20)
	lwl $2, 2($8)
	swc2 $13, 8($10)
	sw $3, 20($10)
	swc2 $14, 32($10)
	swc2 $12, 44($10)
	lui $3, 0xc00
	srl $2, $2, 0x8
	or $2, $2, $3
	sw $2, 0($10)
	sll $2, $10, 0x8
	swl $2, 2($8)
	sltu $2, $4, $10
	bne $2, $0, .Lgt4_save_prim
	addiu $10, $10, 52
.Lgt4_next:
	lw $3, 948($20)
	addiu $21, $21, 40
	bne $21, $3, .Lgt4_loop
	nop
.Lgt4_save_prim:
	sw $10, 104($20)
.Lreturn:
	lw $31, 1076($29)
	lw $22, 1072($29)
	lw $21, 1068($29)
	lw $20, 1064($29)
	lw $19, 1060($29)
	lw $18, 1056($29)
	lw $17, 1052($29)
	lw $16, 1048($29)
	jr $31
	addiu $29, $29, 1080
.set at
.set reorder
	.end	render_packed_model_gte
