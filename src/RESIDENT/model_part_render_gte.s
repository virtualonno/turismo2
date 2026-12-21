/* Hand-written COP2/GTE Scratchpad (0x1f800000) clipped LOD car/wheel/preview
 * model part renderer. Projects all model vertices into a 5 KiB stack cache
 * with 6-bit frustum clip masks, projects environment-map normals via
 * transform_packed_model_vectors_to_xy, resets GTE RT/TR to identity/zero, and
 * renders eight primitive passes (F3, F4, G3, G4, FT3, FT4, GT3, GT4) with
 * per-primitive frustum culling, optional reflection overlay, and 6-level
 * clipped affine midpoint subdivision in Scratchpad 0x1f8000e8..0x1f800328.
 *
 * Uses numeric GPRs ($0-$31) and numeric COP2 registers ($0-$31);
 * COP2 $0 (VXY0 / RT11_RT12) is distinct from GPR $0 (zero). */

	.text
	.align	2

/* GTE COP2 command encodings (c2 <imm25>). */
	.equ	GTE_RTPS,		0x180001	/* cmd=0x01 sf=1 lm=0: single-vertex perspective */
	.equ	GTE_NCLIP,		0x1400006	/* cmd=0x06 sf=0 lm=0: 2D normal-clip cross product */
	.equ	GTE_MVMVA_LLM_IR_SF1,	0x4be012	/* cmd=0x12 sf=1 mx=LLM v=IR cv=NONE: frustum planes 1-2 */
	.equ	GTE_MVMVA_LCM_V1_SF1,	0x4ce012	/* cmd=0x12 sf=1 mx=LCM v=V1 cv=NONE: frustum planes 3-4 */

/* render_visible_model_part(const void *model)
 *   In:        $4 (a0) = packed model header (u16 vert_count @ +0, counts at
 *                        +4..+18 for F3, F4, G3, G4, FT3, FT4, GT3, GT4;
 *                        vertex table ptr @ +20; primitive streams @ +28..+56);
 *                        Scratchpad camera/frustum/OT/prim state and COP2
 *                        RT/TR/LLM/LCM loaded by caller
 *   Out:       updates Scratchpad SP_PRIM_OUT (104) and links primitives into OT
 *   Clobbers:  $1-$15, $24-$25; COP2 RT set to Q12 identity (4096), TR zeroed,
 *              COP2 data V0-V1/IR/SXY/SZ/MAC and ctrl FLAG clobbered
 *   Preserves: $16-$23, $28-$31 */
	.globl	render_visible_model_part
	.ent	render_visible_model_part
render_visible_model_part:
.set noreorder
.set noat
	addiu $29, $29, -5184
	sw $18, 5168($29)
	addu $18, $4, $0
	sw $31, 5180($29)
	sw $20, 5176($29)
	sw $19, 5172($29)
	sw $17, 5164($29)
	sw $16, 5160($29)
	lhu $2, 0($18)
	nop
	beq $2, $0, .Lreturn
	lui $14, 0x1f80
	addiu $8, $29, 16
	lw $11, 20($18)
	lhu $24, 98($14)
	addiu $2, $29, 32
	sw $2, 112($14)
	lhu $2, 0($18)
	sra $24, $24, 0x1
	sll $2, $2, 0x3
	addu $2, $11, $2
	addiu $17, $2, 8
	lwc2 $0, 0($11)
	lwc2 $1, 4($11)
	lw $14, 12($11)
	c2 GTE_RTPS
.Lvert_loop:
	bgez $9, .Lvert_vx_nonneg
	sh $9, 0($8)
	subu $9, $0, $9
.Lvert_vx_nonneg:
	bgez $3, .Lvert_plane1_in
	addu $2, $9, $0
	ori $6, $6, 0x2
.Lvert_plane1_in:
	bgez $10, .Lvert_vy_nonneg
	sh $10, 2($8)
	subu $10, $0, $10
.Lvert_vy_nonneg:
	bgez $13, .Lvert_plane2_in
	or $2, $2, $10
	ori $6, $6, 0x4
.Lvert_plane2_in:
	bgez $7, .Lvert_vz_nonneg
	sh $7, 6($8)
	subu $7, $0, $7
.Lvert_vz_nonneg:
	bgez $4, .Lvert_plane3_in
	or $2, $2, $7
	ori $6, $6, 0x8
.Lvert_plane3_in:
	bgez $12, .Lvert_plane4_in
	sw $2, 12($8)
	ori $6, $6, 0x10
.Lvert_plane4_in:
	bgez $16, .Lvert_flag_ok
	sw $15, 8($8)
	ori $6, $6, 0x20
.Lvert_flag_ok:
	mfc2 $9, $9
	mfc2 $10, $10
	mfc2 $7, $11
	cfc2 $16, $31
	mfc2 $15, $14
	c2 GTE_MVMVA_LLM_IR_SF1
	andi $2, $9, 0xffff
	lw $4, 8($11)
	sll $3, $10, 0x10
	or $2, $2, $3
	mtc2 $2, $2
	mtc2 $7, $3
	mfc2 $3, $9
	mfc2 $13, $10
	c2 GTE_MVMVA_LCM_V1_SF1
	sh $6, 4($8)
	mtc2 $4, $0
	mtc2 $14, $1
	addiu $11, $11, 8
	addiu $8, $8, 16
	lw $14, 12($11)
	mfc2 $4, $9
	mfc2 $12, $10
	c2 GTE_RTPS
	bne $11, $17, .Lvert_loop
	slt $6, $7, $24
	addu $4, $18, $0
	jal transform_packed_model_vectors_to_xy
	addiu $6, $29, 4128
	ctc2 $0, $5
	ctc2 $0, $6
	ctc2 $0, $7
	addiu $1, $0, 4096
	ctc2 $1, $0
	ctc2 $0, $1
	ctc2 $1, $2
	ctc2 $0, $3
	ctc2 $1, $4
	lhu $2, 4($18)
	lw $15, 28($18)
	beq $2, $0, .Lf4_pass
	lui $8, 0x1f80
	lw $7, 104($8)
	sll $2, $2, 0x4
	addu $16, $15, $2
.Lf3_loop:
	lw $3, 112($8)
	lw $2, 0($15)
	lw $24, 4($15)
	sll $13, $2, 0x4
	andi $13, $13, 0xff0
	addu $13, $13, $3
	sra $12, $2, 0x4
	andi $12, $12, 0xff0
	addu $12, $12, $3
	sra $11, $2, 0xc
	andi $11, $11, 0xff0
	addu $11, $11, $3
	lw $4, 4($13)
	lw $9, 4($12)
	lw $10, 4($11)
	sw $13, 232($8)
	sw $12, 236($8)
	sw $11, 240($8)
	swl $4, 173($8)
	sb $4, 183($8)
	swl $9, 189($8)
	sb $9, 199($8)
	swl $10, 205($8)
	sb $10, 215($8)
	and $2, $4, $9
	and $2, $2, $10
	andi $2, $2, 0x1f
	bne $2, $0, .Lf3_next
	nop
	lw $2, 8($13)
	lw $5, 8($12)
	lw $6, 8($11)
	mtc2 $2, $12
	mtc2 $6, $13
	mtc2 $5, $14
	or $14, $4, $9
	or $14, $14, $10
	c2 GTE_NCLIP
	sw $2, 176($8)
	sw $5, 192($8)
	sw $6, 208($8)
	lw $3, 152($8)
	andi $2, $24, 0x1
	slt $1, $4, $9
	bne $1, $2, .Lf3_z_v01
	addu $4, $4, $0
	addu $4, $9, $0
.Lf3_z_v01:
	slt $1, $4, $10
	bne $1, $2, .Lf3_z_done
	sra $4, $4, 0x10
	sra $4, $10, 0x10
.Lf3_z_done:
	sllv $4, $4, $3
	bgez $4, .Lf3_z_nonneg
	nop
	addu $4, $0, $0
.Lf3_z_nonneg:
	srl $4, $4, 0xd
	lw $2, 100($8)
	slti $9, $4, 4096
	bne $9, $0, .Lf3_ot_clamped
	sll $4, $4, 0x2
	addiu $4, $0, 16380
.Lf3_ot_clamped:
	addu $9, $2, $4
	sll $2, $24, 0x1
	andi $2, $2, 0x3c
	addu $9, $9, $2
	addiu $9, $9, -32
	mfc2 $3, $24
	andi $5, $14, 0x20
	addiu $4, $5, -32
	or $2, $3, $5
	beq $2, $0, .Lf3_next
	nop
	lb $2, 920($8)
	addiu $3, $3, -1
	bgez $2, .Lf3_cull_check
	nop
	subu $3, $0, $3
.Lf3_cull_check:
	and $3, $3, $4
	bltz $3, .Lf3_next
	nop
	lw $2, 0($13)
	lw $3, 0($12)
	lw $4, 0($11)
	sw $2, 168($8)
	sw $3, 184($8)
	bne $5, $0, .Lf3_next
	sw $4, 200($8)
	lb $2, 921($8)
	nop
	and $2, $24, $2
	bgez $2, .Lf3_emit
	nop
	lw $3, 116($8)
	lw $4, 8($15)
	srl $2, $24, 0x4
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
	sh $6, 12($7)
	sh $5, 20($7)
	sh $2, 28($7)
	lw $2, 176($8)
	lw $5, 192($8)
	lw $6, 208($8)
	sw $2, 8($7)
	sw $5, 16($7)
	sw $6, 24($7)
	lw $2, 932($8)
	lh $3, 940($8)
	lh $4, 942($8)
	sw $2, 4($7)
	sh $3, 14($7)
	sh $4, 22($7)
	addiu $20, $0, 7
	sb $20, 3($7)
	sll $2, $7, 0x8
	lwl $3, 2($9)
	swl $2, 2($9)
	swl $3, 2($7)
	addiu $7, $7, 32
.Lf3_emit:
	lw $4, 108($8)
	lwl $3, 2($9)
	lw $2, 12($15)
	nop
	sw $2, 4($7)
	lw $2, 176($8)
	lw $5, 192($8)
	lw $6, 208($8)
	sw $2, 8($7)
	sw $5, 12($7)
	sw $6, 16($7)
	lui $2, 0x400
	srl $3, $3, 0x8
	or $3, $3, $2
	sll $2, $7, 0x8
	sw $3, 0($7)
	sltu $3, $4, $7
	swl $2, 2($9)
	bne $3, $0, .Lf3_save_prim
	addiu $7, $7, 20
.Lf3_next:
	addiu $15, $15, 16
	bne $15, $16, .Lf3_loop
	nop
.Lf3_save_prim:
	sw $7, 104($8)
/* Pass 2: clipped flat-shaded untextured quads (F4). */
.Lf4_pass:
	lhu $2, 6($18)
	lw $25, 32($18)
	beq $2, $0, .Lg3_pass
	lui $9, 0x1f80
	lw $8, 104($9)
	sll $2, $2, 0x4
	addu $19, $25, $2
.Lf4_loop:
	lw $3, 112($9)
	lw $2, 0($25)
	lw $16, 4($25)
	sll $15, $2, 0x4
	andi $15, $15, 0xff0
	addu $15, $15, $3
	sra $14, $2, 0x4
	andi $14, $14, 0xff0
	addu $14, $14, $3
	sra $13, $2, 0xc
	andi $13, $13, 0xff0
	addu $13, $13, $3
	sra $12, $2, 0x14
	andi $12, $12, 0xff0
	addu $12, $12, $3
	lw $4, 4($15)
	lw $10, 4($14)
	lw $11, 4($13)
	lw $24, 4($12)
	sw $15, 232($9)
	sw $14, 328($9)
	sw $13, 424($9)
	sw $12, 520($9)
	swl $4, 173($9)
	sb $4, 183($9)
	swl $10, 189($9)
	sb $10, 199($9)
	swl $11, 205($9)
	sb $11, 215($9)
	swl $24, 221($9)
	sb $24, 231($9)
	and $3, $4, $10
	and $2, $11, $24
	and $2, $3, $2
	andi $2, $2, 0x1f
	bne $2, $0, .Lf4_next
	nop
	or $3, $4, $10
	or $2, $11, $24
	or $17, $3, $2
	lw $2, 8($15)
	lw $5, 8($14)
	lw $6, 8($13)
	lw $7, 8($12)
	mtc2 $5, $12
	mtc2 $6, $13
	mtc2 $2, $14
	sw $2, 176($9)
	sw $5, 192($9)
	c2 GTE_NCLIP
	lw $3, 152($9)
	andi $2, $16, 0x1
	slt $1, $4, $10
	bne $1, $2, .Lf4_z_v01
	addu $4, $4, $0
	addu $4, $10, $0
.Lf4_z_v01:
	slt $1, $4, $11
	bne $1, $2, .Lf4_z_v02
	nop
	addu $4, $11, $0
.Lf4_z_v02:
	mfc2 $5, $24
	mtc2 $7, $15
	subu $5, $0, $5
	sw $6, 208($9)
	sw $7, 224($9)
	c2 GTE_NCLIP
	slt $1, $4, $24
	bne $1, $2, .Lf4_z_done
	sra $4, $4, 0x10
	sra $4, $24, 0x10
.Lf4_z_done:
	sllv $4, $4, $3
	bgez $4, .Lf4_z_nonneg
	nop
	addu $4, $0, $0
.Lf4_z_nonneg:
	srl $4, $4, 0xd
	lw $2, 100($9)
	slti $10, $4, 4096
	bne $10, $0, .Lf4_ot_clamped
	sll $4, $4, 0x2
	addiu $4, $0, 16380
.Lf4_ot_clamped:
	addu $10, $2, $4
	sll $2, $16, 0x1
	andi $2, $2, 0x3c
	addu $10, $10, $2
	addiu $10, $10, -32
	mfc2 $3, $24
	andi $6, $17, 0x20
	addiu $7, $6, -32
	or $2, $5, $3
	or $2, $2, $6
	beq $2, $0, .Lf4_next
	nop
	lb $2, 920($9)
	addiu $5, $5, -1
	addiu $4, $3, -1
	bgez $2, .Lf4_cull_check
	and $3, $5, $4
	nor $3, $5, $4
.Lf4_cull_check:
	and $3, $3, $7
	bltz $3, .Lf4_next
	nop
	lw $2, 0($15)
	lw $3, 0($14)
	lw $4, 0($13)
	lw $5, 0($12)
	sw $2, 168($9)
	sw $3, 184($9)
	sw $4, 200($9)
	bne $6, $0, .Lf4_next
	sw $5, 216($9)
	lb $2, 921($9)
	nop
	and $2, $16, $2
	bgez $2, .Lf4_emit
	nop
	lw $3, 116($9)
	lw $4, 8($25)
	srl $2, $16, 0x4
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
	sh $7, 12($8)
	sh $6, 20($8)
	sh $5, 36($8)
	sh $2, 28($8)
	lw $2, 176($9)
	lw $5, 192($9)
	lw $6, 208($9)
	lw $7, 224($9)
	sw $2, 8($8)
	sw $5, 16($8)
	sw $6, 32($8)
	sw $7, 24($8)
	lw $2, 936($9)
	lh $3, 940($9)
	lh $4, 942($9)
	sw $2, 4($8)
	sh $3, 14($8)
	sh $4, 22($8)
	addiu $20, $0, 9
	sb $20, 3($8)
	sll $2, $8, 0x8
	lwl $3, 2($10)
	swl $2, 2($10)
	swl $3, 2($8)
	addiu $8, $8, 40
.Lf4_emit:
	lw $4, 108($9)
	lwl $3, 2($10)
	lw $2, 12($25)
	nop
	sw $2, 4($8)
	lw $2, 176($9)
	lw $5, 192($9)
	lw $6, 208($9)
	lw $7, 224($9)
	sw $2, 8($8)
	sw $5, 12($8)
	sw $6, 20($8)
	sw $7, 16($8)
	lui $2, 0x500
	srl $3, $3, 0x8
	or $3, $3, $2
	sll $2, $8, 0x8
	sw $3, 0($8)
	sltu $3, $4, $8
	swl $2, 2($10)
	bne $3, $0, .Lf4_save_prim
	addiu $8, $8, 24
.Lf4_next:
	addiu $25, $25, 16
	bne $25, $19, .Lf4_loop
	nop
.Lf4_save_prim:
	sw $8, 104($9)
/* Pass 3: clipped Gouraud-shaded untextured triangles (G3). */
.Lg3_pass:
	lhu $3, 8($18)
	lw $14, 36($18)
	beq $3, $0, .Lg4_pass
	lui $8, 0x1f80
	lw $7, 104($8)
	sll $2, $3, 0x1
	addu $2, $2, $3
	sll $2, $2, 0x3
	addu $16, $14, $2
.Lg3_loop:
	lw $3, 112($8)
	lw $2, 0($14)
	lw $15, 4($14)
	sll $12, $2, 0x4
	andi $12, $12, 0xff0
	addu $12, $12, $3
	sra $11, $2, 0x4
	andi $11, $11, 0xff0
	addu $11, $11, $3
	sra $10, $2, 0xc
	andi $10, $10, 0xff0
	addu $10, $10, $3
	lw $5, 4($12)
	lw $6, 4($11)
	lw $9, 4($10)
	sw $12, 232($8)
	sw $11, 236($8)
	sw $10, 240($8)
	swl $5, 173($8)
	sb $5, 183($8)
	swl $6, 189($8)
	sb $6, 199($8)
	swl $9, 205($8)
	sb $9, 215($8)
	and $2, $5, $6
	and $2, $2, $9
	andi $2, $2, 0x1f
	bne $2, $0, .Lg3_next
	nop
	lw $2, 8($12)
	lw $3, 8($11)
	lw $4, 8($10)
	mtc2 $2, $12
	mtc2 $4, $13
	mtc2 $3, $14
	or $13, $5, $6
	or $13, $13, $9
	c2 GTE_NCLIP
	sw $2, 176($8)
	sw $3, 192($8)
	sw $4, 208($8)
	lw $3, 152($8)
	andi $2, $15, 0x1
	slt $1, $5, $6
	bne $1, $2, .Lg3_z_v01
	addu $4, $5, $0
	addu $4, $6, $0
.Lg3_z_v01:
	slt $1, $4, $9
	bne $1, $2, .Lg3_z_done
	sra $4, $4, 0x10
	sra $4, $9, 0x10
.Lg3_z_done:
	sllv $4, $4, $3
	bgez $4, .Lg3_z_nonneg
	nop
	addu $4, $0, $0
.Lg3_z_nonneg:
	srl $4, $4, 0xd
	lw $2, 100($8)
	slti $9, $4, 4096
	bne $9, $0, .Lg3_ot_clamped
	sll $4, $4, 0x2
	addiu $4, $0, 16380
.Lg3_ot_clamped:
	addu $9, $2, $4
	sll $2, $15, 0x1
	andi $2, $2, 0x3c
	addu $9, $9, $2
	addiu $9, $9, -32
	mfc2 $3, $24
	andi $5, $13, 0x20
	addiu $4, $5, -32
	or $2, $3, $5
	beq $2, $0, .Lg3_next
	nop
	lb $2, 920($8)
	addiu $3, $3, -1
	bgez $2, .Lg3_cull_check
	nop
	subu $3, $0, $3
.Lg3_cull_check:
	and $3, $3, $4
	bltz $3, .Lg3_next
	nop
	lw $2, 0($12)
	lw $3, 0($11)
	lw $4, 0($10)
	sw $2, 168($8)
	sw $3, 184($8)
	bne $5, $0, .Lg3_next
	sw $4, 200($8)
	lb $2, 921($8)
	nop
	and $2, $15, $2
	bgez $2, .Lg3_emit
	nop
	lw $3, 116($8)
	lw $4, 8($14)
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
	sh $6, 12($7)
	sh $5, 20($7)
	sh $2, 28($7)
	lw $2, 176($8)
	lw $3, 192($8)
	lw $4, 208($8)
	sw $2, 8($7)
	sw $3, 16($7)
	sw $4, 24($7)
	lw $2, 932($8)
	lh $3, 940($8)
	lh $4, 942($8)
	sw $2, 4($7)
	sh $3, 14($7)
	sh $4, 22($7)
	addiu $20, $0, 7
	sb $20, 3($7)
	sll $2, $7, 0x8
	lwl $3, 2($9)
	swl $2, 2($9)
	swl $3, 2($7)
	addiu $7, $7, 32
.Lg3_emit:
	lw $6, 108($8)
	lwl $5, 2($9)
	lw $2, 12($14)
	lw $3, 16($14)
	lw $4, 20($14)
	sw $2, 4($7)
	sw $3, 12($7)
	sw $4, 20($7)
	lw $2, 176($8)
	lw $3, 192($8)
	lw $4, 208($8)
	sw $2, 8($7)
	sw $3, 16($7)
	sw $4, 24($7)
	lui $2, 0x600
	srl $5, $5, 0x8
	or $5, $5, $2
	sll $2, $7, 0x8
	sw $5, 0($7)
	sltu $3, $6, $7
	swl $2, 2($9)
	bne $3, $0, .Lg3_save_prim
	addiu $7, $7, 28
.Lg3_next:
	addiu $14, $14, 24
	bne $14, $16, .Lg3_loop
	nop
.Lg3_save_prim:
	sw $7, 104($8)
/* Pass 4: clipped Gouraud-shaded untextured quads (G4). */
.Lg4_pass:
	lhu $3, 10($18)
	lw $24, 40($18)
	beq $3, $0, .Lft3_pass
	lui $9, 0x1f80
	lw $8, 104($9)
	sll $2, $3, 0x3
	subu $2, $2, $3
	sll $2, $2, 0x2
	addu $19, $24, $2
.Lg4_loop:
	lw $3, 112($9)
	lw $2, 0($24)
	lw $16, 4($24)
	sll $15, $2, 0x4
	andi $15, $15, 0xff0
	addu $15, $15, $3
	sra $14, $2, 0x4
	andi $14, $14, 0xff0
	addu $14, $14, $3
	sra $13, $2, 0xc
	andi $13, $13, 0xff0
	addu $13, $13, $3
	sra $12, $2, 0x14
	andi $12, $12, 0xff0
	addu $12, $12, $3
	lw $4, 4($15)
	lw $6, 4($14)
	lw $7, 4($13)
	lw $11, 4($12)
	sw $15, 232($9)
	sw $14, 328($9)
	sw $13, 424($9)
	sw $12, 520($9)
	swl $4, 173($9)
	sb $4, 183($9)
	swl $6, 189($9)
	sb $6, 199($9)
	swl $7, 205($9)
	sb $7, 215($9)
	swl $11, 221($9)
	sb $11, 231($9)
	and $3, $4, $6
	and $2, $7, $11
	and $2, $3, $2
	andi $2, $2, 0x1f
	bne $2, $0, .Lg4_next
	nop
	or $3, $4, $6
	or $2, $7, $11
	or $17, $3, $2
	lw $2, 8($15)
	lw $3, 8($14)
	lw $5, 8($13)
	lw $10, 8($12)
	mtc2 $3, $12
	mtc2 $5, $13
	mtc2 $2, $14
	sw $2, 176($9)
	sw $3, 192($9)
	c2 GTE_NCLIP
	lw $3, 152($9)
	andi $2, $16, 0x1
	slt $1, $4, $6
	bne $1, $2, .Lg4_z_v01
	addu $4, $4, $0
	addu $4, $6, $0
.Lg4_z_v01:
	slt $1, $4, $7
	bne $1, $2, .Lg4_z_v02
	nop
	addu $4, $7, $0
.Lg4_z_v02:
	mfc2 $7, $24
	mtc2 $10, $15
	subu $7, $0, $7
	sw $5, 208($9)
	sw $10, 224($9)
	c2 GTE_NCLIP
	slt $1, $4, $11
	bne $1, $2, .Lg4_z_done
	sra $4, $4, 0x10
	sra $4, $11, 0x10
.Lg4_z_done:
	sllv $4, $4, $3
	bgez $4, .Lg4_z_nonneg
	nop
	addu $4, $0, $0
.Lg4_z_nonneg:
	srl $4, $4, 0xd
	lw $2, 100($9)
	slti $11, $4, 4096
	bne $11, $0, .Lg4_ot_clamped
	sll $4, $4, 0x2
	addiu $4, $0, 16380
.Lg4_ot_clamped:
	addu $11, $2, $4
	sll $2, $16, 0x1
	andi $2, $2, 0x3c
	addu $11, $11, $2
	addiu $11, $11, -32
	mfc2 $3, $24
	andi $6, $17, 0x20
	addiu $10, $6, -32
	or $2, $7, $3
	or $2, $2, $6
	beq $2, $0, .Lg4_next
	nop
	lb $2, 920($9)
	addiu $5, $7, -1
	addiu $4, $3, -1
	bgez $2, .Lg4_cull_check
	and $3, $5, $4
	nor $3, $5, $4
.Lg4_cull_check:
	and $3, $3, $10
	bltz $3, .Lg4_next
	nop
	lw $2, 0($15)
	lw $3, 0($14)
	lw $4, 0($13)
	lw $5, 0($12)
	sw $2, 168($9)
	sw $3, 184($9)
	sw $4, 200($9)
	bne $6, $0, .Lg4_next
	sw $5, 216($9)
	lb $2, 921($9)
	nop
	and $2, $16, $2
	bgez $2, .Lg4_emit
	nop
	lw $3, 116($9)
	lw $4, 8($24)
	srl $2, $16, 0x4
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
	sh $7, 12($8)
	sh $6, 20($8)
	sh $5, 36($8)
	sh $2, 28($8)
	lw $2, 176($9)
	lw $3, 192($9)
	lw $5, 208($9)
	lw $10, 224($9)
	sw $2, 8($8)
	sw $3, 16($8)
	sw $5, 32($8)
	sw $10, 24($8)
	lw $2, 936($9)
	lh $3, 940($9)
	lh $4, 942($9)
	sw $2, 4($8)
	sh $3, 14($8)
	sh $4, 22($8)
	addiu $20, $0, 9
	sb $20, 3($8)
	sll $2, $8, 0x8
	lwl $3, 2($11)
	swl $2, 2($11)
	swl $3, 2($8)
	addiu $8, $8, 40
.Lg4_emit:
	lw $7, 108($9)
	lwl $6, 2($11)
	lw $2, 12($24)
	lw $3, 16($24)
	lw $4, 20($24)
	lw $5, 24($24)
	sw $2, 4($8)
	sw $3, 12($8)
	sw $4, 28($8)
	sw $5, 20($8)
	lw $2, 176($9)
	lw $3, 192($9)
	lw $5, 208($9)
	lw $10, 224($9)
	sw $2, 8($8)
	sw $3, 16($8)
	sw $5, 32($8)
	sw $10, 24($8)
	lui $2, 0x800
	srl $6, $6, 0x8
	or $6, $6, $2
	sll $2, $8, 0x8
	sw $6, 0($8)
	sltu $3, $7, $8
	swl $2, 2($11)
	bne $3, $0, .Lg4_save_prim
	addiu $8, $8, 36
.Lg4_next:
	addiu $24, $24, 28
	bne $24, $19, .Lg4_loop
	nop
.Lg4_save_prim:
	sw $8, 104($9)
/* Pass 5: clipped flat-shaded textured triangles (FT3) with 6-level affine subdivision. */
.Lft3_pass:
	lhu $3, 12($18)
	lw $16, 44($18)
	beq $3, $0, .Lft4_pass
	lui $15, 0x1f80
	addiu $2, $0, 1152
	sh $2, 916($15)
	lw $8, 104($15)
	sll $2, $3, 0x3
	subu $2, $2, $3
	sll $2, $2, 0x2
	addu $2, $16, $2
	sw $2, 948($15)
.Lft3_loop:
	lw $3, 112($15)
	lw $2, 0($16)
	lw $14, 4($16)
	sll $12, $2, 0x4
	andi $12, $12, 0xff0
	addu $12, $12, $3
	sra $11, $2, 0x4
	andi $11, $11, 0xff0
	addu $11, $11, $3
	sra $9, $2, 0xc
	andi $9, $9, 0xff0
	addu $9, $9, $3
	lw $5, 4($12)
	lw $6, 4($11)
	lw $7, 4($9)
	sw $12, 232($15)
	sw $11, 236($15)
	sw $9, 240($15)
	swl $5, 173($15)
	sb $5, 183($15)
	swl $6, 189($15)
	sb $6, 199($15)
	swl $7, 205($15)
	sb $7, 215($15)
	and $2, $5, $6
	and $2, $2, $7
	andi $2, $2, 0x1f
	bne $2, $0, .Lft3_next
	nop
	lw $2, 8($12)
	lw $3, 8($11)
	lw $4, 8($9)
	mtc2 $2, $12
	mtc2 $4, $13
	mtc2 $3, $14
	or $13, $5, $6
	or $13, $13, $7
	c2 GTE_NCLIP
	sw $2, 176($15)
	sw $3, 192($15)
	sw $4, 208($15)
	lw $3, 152($15)
	andi $2, $14, 0x1
	slt $1, $5, $6
	bne $1, $2, .Lft3_z_v01
	addu $4, $5, $0
	addu $4, $6, $0
.Lft3_z_v01:
	slt $1, $4, $7
	bne $1, $2, .Lft3_z_done
	sra $4, $4, 0x10
	sra $4, $7, 0x10
.Lft3_z_done:
	sllv $4, $4, $3
	bgez $4, .Lft3_z_nonneg
	nop
	addu $4, $0, $0
.Lft3_z_nonneg:
	srl $4, $4, 0xd
	lw $2, 100($15)
	slti $10, $4, 4096
	bne $10, $0, .Lft3_ot_clamped
	sll $4, $4, 0x2
	addiu $4, $0, 16380
.Lft3_ot_clamped:
	addu $10, $2, $4
	sll $2, $14, 0x1
	andi $2, $2, 0x3c
	addu $10, $10, $2
	addiu $10, $10, -32
	mfc2 $7, $24
	andi $5, $13, 0x20
	addiu $4, $5, -32
	or $2, $7, $5
	beq $2, $0, .Lft3_next
	nop
	lb $2, 920($15)
	addiu $3, $7, -1
	bgez $2, .Lft3_cull_check
	nop
	subu $3, $0, $3
.Lft3_cull_check:
	and $3, $3, $4
	bltz $3, .Lft3_next
	nop
	lw $2, 0($12)
	lw $3, 0($11)
	lw $4, 0($9)
	sw $2, 168($15)
	sw $3, 184($15)
	bgez $7, .Lft3_area_nonneg
	sw $4, 200($15)
	subu $7, $0, $7
.Lft3_area_nonneg:
	bne $5, $0, .Lft3_subdiv_enter
	nop
	lb $2, 921($15)
	nop
	and $2, $14, $2
	bgez $2, .Lft3_subdiv_check
	slti $2, $7, 1153
	lw $3, 116($15)
	lw $4, 8($16)
	srl $2, $14, 0x4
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
	sh $6, 12($8)
	sh $5, 20($8)
	sh $2, 28($8)
	lw $2, 176($15)
	lw $3, 192($15)
	lw $4, 208($15)
	sw $2, 8($8)
	sw $3, 16($8)
	sw $4, 24($8)
	lw $2, 932($15)
	lh $3, 940($15)
	lh $4, 942($15)
	sw $2, 4($8)
	sh $3, 14($8)
	sh $4, 22($8)
	addiu $20, $0, 7
	sb $20, 3($8)
	sll $2, $8, 0x8
	lwl $3, 2($10)
	swl $2, 2($10)
	swl $3, 2($8)
	addiu $8, $8, 32
	slti $2, $7, 1153
.Lft3_subdiv_check:
	bne $2, $0, .Lft3_emit
	nop
.Lft3_subdiv_enter:
	sw $8, 104($15)
	sw $10, 156($15)
	lw $2, 12($16)
	nop
	sw $2, 160($15)
	lw $6, 16($16)
	lw $9, 20($16)
	lw $7, 24($16)
	sh $6, 174($15)
	sh $9, 190($15)
	sh $7, 206($15)
	lw $4, 924($15)
	lw $3, 928($15)
	sra $2, $14, 0xe
	and $2, $2, $3
	addu $6, $6, $2
	addu $6, $6, $4
	sw $9, 164($15)
	swl $6, 165($15)
	swc2 $12, 176($15)
	swc2 $13, 208($15)
	swc2 $14, 192($15)
	lui $6, 0x1f80
	ori $6, $6, 0xa8
	lui $12, 0x1f80
	lw $7, 104($12)
	addu $10, $12, $0
	ori $10, $10, 0xe8
	addu $5, $12, $0
	ori $5, $5, 0xe8
	addu $8, $12, $0
	ori $8, $8, 0xf4
	addu $3, $12, $0
	ori $3, $3, 0xb7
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
	sw $7, 904($12)
	sw $7, 908($12)
	sll $7, $7, 0x8
	swl $7, 914($12)
	addiu $20, $0, 7
	sb $20, 915($12)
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
	lhu $8, 98($12)
	lhu $2, 94($12)
	lhu $3, 96($12)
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
	lw $5, 104($12)
	lw $25, 160($12)
	lwl $14, 165($12)
	lw $13, 164($12)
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
	sw $5, 908($12)
	addiu $5, $5, 32
.Lft3_subdiv_seam_next:
	addiu $11, $11, -4
	addiu $9, $9, -1
	bgez $9, .Lft3_subdiv_seam_loop
	sw $5, 104($12)
	lw $3, 104($12)
	lw $2, 108($12)
	lw $4, 904($12)
	sltu $2, $2, $3
	beq $2, $0, .Lft3_subdiv_child_init
	addiu $6, $0, 3
	j .Lft3_subdiv_done
	sw $4, 104($12)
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
	j .Lft3_subdiv_child_clip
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
.Lft3_subdiv_child_clip:
	lbu $5, 15($11)
	lbu $3, 15($9)
	lbu $4, 15($7)
	and $2, $5, $3
	and $2, $2, $4
	andi $2, $2, 0x1f
	bne $2, $0, .Lft3_subdiv_child_dec
	or $2, $5, $3
	or $2, $2, $4
	andi $2, $2, 0x20
	bne $2, $0, .Lft3_subdiv_child_recurse
	addiu $2, $12, 808
	lw $4, 104($12)
	lwc2 $12, 8($11)
	lwc2 $13, 8($9)
	lwc2 $14, 8($7)
	swc2 $12, 8($4)
	swc2 $13, 16($4)
	c2 GTE_NCLIP
	lw $13, 160($12)
	addiu $2, $4, 32
	lui $3, 0x7900
	subu $2, $2, $3
	sw $2, 0($4)
	lhu $8, 916($12)
	lwl $5, 165($12)
	lwr $5, 6($11)
	mfc2 $2, $24
	lw $3, 164($12)
	bgez $2, .Lft3_subdiv_child_abs_area
	swc2 $14, 24($4)
	subu $2, $0, $2
.Lft3_subdiv_child_abs_area:
	sltu $2, $8, $2
	sw $13, 4($4)
	bne $2, $0, .Lft3_subdiv_child_recurse
	addiu $2, $12, 808
	lwr $3, 6($9)
	sw $5, 12($4)
	lwr $2, 6($7)
	sw $3, 20($4)
	sw $2, 28($4)
	sw $4, 908($12)
	addiu $4, $4, 32
	sw $4, 104($12)
	j .Lft3_subdiv_child_next
	addiu $6, $6, -1
.Lft3_subdiv_child_recurse:
	bne $10, $2, .Lft3_subdiv_push_child
	nop
.Lft3_subdiv_child_dec:
	addiu $6, $6, -1
.Lft3_subdiv_child_next:
	bgez $6, .Lft3_subdiv_child_loop
	addiu $2, $0, 3
	addiu $2, $12, 232
	beq $10, $2, .Lft3_subdiv_finish
	nop
	lbu $6, -68($10)
	j .Lft3_subdiv_child_dec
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
	lw $8, 104($15)
	lw $11, 108($15)
	nop
	sltu $2, $8, $11
	bne $2, $0, .Lft3_next
	nop
	j .Lft4_pass
	sw $8, 104($15)
.Lft3_emit:
	lw $11, 108($15)
	lwl $5, 2($10)
	lw $2, 12($16)
	nop
	sw $2, 4($8)
	lw $6, 16($16)
	lw $9, 20($16)
	lw $7, 24($16)
	lw $4, 924($15)
	lw $3, 928($15)
	sra $2, $14, 0xe
	and $2, $2, $3
	addu $6, $6, $2
	addu $6, $6, $4
	sw $6, 12($8)
	sw $9, 20($8)
	sw $7, 28($8)
	lw $2, 176($15)
	lw $3, 192($15)
	lw $4, 208($15)
	sw $2, 8($8)
	sw $3, 16($8)
	sw $4, 24($8)
	lui $2, 0x700
	srl $5, $5, 0x8
	or $5, $5, $2
	sll $2, $8, 0x8
	sw $5, 0($8)
	sltu $3, $11, $8
	swl $2, 2($10)
	bne $3, $0, .Lft3_save_prim
	addiu $8, $8, 32
.Lft3_next:
	lw $2, 948($15)
	addiu $16, $16, 28
	bne $16, $2, .Lft3_loop
	nop
.Lft3_save_prim:
	sw $8, 104($15)
/* Pass 6: clipped flat-shaded textured quads (FT4) with 6-level affine subdivision. */
.Lft4_pass:
	lhu $3, 14($18)
	lw $25, 48($18)
	beq $3, $0, .Lgt3_pass
	lui $24, 0x1f80
	addiu $2, $0, 2048
	sh $2, 916($24)
	lw $8, 104($24)
	sll $2, $3, 0x3
	subu $2, $2, $3
	sll $2, $2, 0x2
	addu $2, $25, $2
	sw $2, 948($24)
.Lft4_loop:
	lw $3, 112($24)
	lw $2, 0($25)
	lw $16, 4($25)
	sll $15, $2, 0x4
	andi $15, $15, 0xff0
	addu $15, $15, $3
	sra $14, $2, 0x4
	andi $14, $14, 0xff0
	addu $14, $14, $3
	sra $13, $2, 0xc
	andi $13, $13, 0xff0
	addu $13, $13, $3
	sra $12, $2, 0x14
	andi $12, $12, 0xff0
	addu $12, $12, $3
	lw $4, 4($15)
	lw $5, 4($14)
	lw $9, 4($13)
	lw $10, 4($12)
	sw $15, 232($24)
	sw $14, 328($24)
	sw $13, 424($24)
	sw $12, 520($24)
	swl $4, 173($24)
	sb $4, 183($24)
	swl $5, 189($24)
	sb $5, 199($24)
	swl $9, 205($24)
	sb $9, 215($24)
	swl $10, 221($24)
	sb $10, 231($24)
	and $3, $4, $5
	and $2, $9, $10
	and $2, $3, $2
	andi $2, $2, 0x1f
	bne $2, $0, .Lft4_next
	nop
	or $3, $4, $5
	or $2, $9, $10
	or $11, $3, $2
	lw $2, 8($15)
	lw $3, 8($14)
	lw $6, 8($13)
	lw $7, 8($12)
	mtc2 $3, $12
	mtc2 $6, $13
	mtc2 $2, $14
	sw $2, 176($24)
	sw $3, 192($24)
	c2 GTE_NCLIP
	lw $3, 152($24)
	andi $2, $16, 0x1
	slt $1, $4, $5
	bne $1, $2, .Lft4_z_v01
	addu $4, $4, $0
	addu $4, $5, $0
.Lft4_z_v01:
	slt $1, $4, $9
	bne $1, $2, .Lft4_z_v02
	nop
	addu $4, $9, $0
.Lft4_z_v02:
	mfc2 $9, $24
	mtc2 $7, $15
	subu $9, $0, $9
	sw $6, 208($24)
	sw $7, 224($24)
	c2 GTE_NCLIP
	slt $1, $4, $10
	bne $1, $2, .Lft4_z_done
	sra $4, $4, 0x10
	sra $4, $10, 0x10
.Lft4_z_done:
	sllv $4, $4, $3
	bgez $4, .Lft4_z_nonneg
	nop
	addu $4, $0, $0
.Lft4_z_nonneg:
	srl $4, $4, 0xd
	lw $2, 100($24)
	slti $10, $4, 4096
	bne $10, $0, .Lft4_ot_clamped
	sll $4, $4, 0x2
	addiu $4, $0, 16380
.Lft4_ot_clamped:
	addu $10, $2, $4
	sll $2, $16, 0x1
	andi $2, $2, 0x3c
	addu $10, $10, $2
	addiu $10, $10, -32
	mfc2 $6, $24
	andi $7, $11, 0x20
	addiu $11, $7, -32
	or $2, $9, $6
	or $2, $2, $7
	beq $2, $0, .Lft4_next
	nop
	lb $2, 920($24)
	addiu $5, $9, -1
	addiu $4, $6, -1
	bgez $2, .Lft4_cull_check
	and $3, $5, $4
	nor $3, $5, $4
.Lft4_cull_check:
	and $3, $3, $11
	bltz $3, .Lft4_next
	nop
	addu $9, $9, $6
	bgez $9, .Lft4_area_nonneg
	nop
	subu $9, $0, $9
.Lft4_area_nonneg:
	lw $2, 0($15)
	lw $3, 0($14)
	lw $4, 0($13)
	lw $5, 0($12)
	sw $2, 168($24)
	sw $3, 184($24)
	sw $4, 200($24)
	bne $7, $0, .Lft4_subdiv_enter
	sw $5, 216($24)
	lb $2, 921($24)
	nop
	and $2, $16, $2
	bgez $2, .Lft4_subdiv_check
	slti $2, $9, 2049
	lw $3, 116($24)
	lw $4, 8($25)
	srl $2, $16, 0x4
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
	sh $7, 12($8)
	sh $6, 20($8)
	sh $5, 36($8)
	sh $2, 28($8)
	lw $2, 176($24)
	lw $3, 192($24)
	lw $6, 208($24)
	lw $7, 224($24)
	sw $2, 8($8)
	sw $3, 16($8)
	sw $6, 32($8)
	sw $7, 24($8)
	lw $2, 936($24)
	lh $3, 940($24)
	lh $4, 942($24)
	sw $2, 4($8)
	sh $3, 14($8)
	sh $4, 22($8)
	addiu $20, $0, 9
	sb $20, 3($8)
	sll $2, $8, 0x8
	lwl $3, 2($10)
	swl $2, 2($10)
	swl $3, 2($8)
	addiu $8, $8, 40
	slti $2, $9, 2049
.Lft4_subdiv_check:
	bne $2, $0, .Lft4_emit
	nop
.Lft4_subdiv_enter:
	sw $8, 104($24)
	sw $10, 156($24)
	lw $2, 12($25)
	nop
	sw $2, 160($24)
	lw $6, 16($25)
	lw $9, 20($25)
	lw $7, 24($25)
	lw $4, 924($24)
	lw $3, 928($24)
	sra $2, $16, 0xe
	and $2, $2, $3
	addu $6, $6, $2
	addu $6, $6, $4
	sw $9, 164($24)
	swl $6, 165($24)
	srl $2, $7, 0x10
	sh $6, 174($24)
	sh $9, 190($24)
	sh $7, 206($24)
	sh $2, 222($24)
	lui $6, 0x1f80
	ori $6, $6, 0xa8
	lui $14, 0x1f80
	lw $7, 104($14)
	addu $13, $14, $0
	ori $13, $13, 0xe8
	addu $5, $14, $0
	ori $5, $5, 0xe8
	addu $8, $14, $0
	ori $8, $8, 0xf8
	addu $3, $14, $0
	ori $3, $3, 0xb7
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
	sw $7, 904($14)
	sw $7, 908($14)
	sll $7, $7, 0x8
	swl $7, 914($14)
	addiu $20, $0, 9
	sb $20, 915($14)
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
	lhu $8, 98($14)
	lhu $2, 94($14)
	lhu $3, 96($14)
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
	lw $5, 104($14)
	lw $15, 160($14)
	lwl $12, 165($14)
	lw $11, 164($14)
	lui $16, 0x7900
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
	subu $3, $3, $16
	sw $2, 28($5)
	sw $3, 0($5)
	mfc2 $2, $24
	swc2 $14, 24($5)
	beq $2, $0, .Lft4_subdiv_seam_next
	sw $15, 4($5)
	sw $5, 908($14)
	addiu $5, $5, 32
.Lft4_subdiv_seam_next:
	addiu $10, $10, -4
	addiu $9, $9, -1
	sw $5, 104($14)
	bgez $9, .Lft4_subdiv_seam_loop
	addiu $3, $9, -1
	lw $3, 104($14)
	lw $2, 108($14)
	lw $4, 904($14)
	sltu $2, $2, $3
	beq $2, $0, .Lft4_subdiv_child_init
	addiu $7, $0, 3
	j .Lft4_subdiv_done
	sw $4, 104($14)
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
	bne $2, $0, .Lft4_subdiv_child_dec
	or $2, $6, $5
	or $2, $2, $3
	or $2, $2, $4
	andi $2, $2, 0x20
	bne $2, $0, .Lft4_subdiv_child_recurse
	addiu $2, $14, 808
	lw $6, 104($14)
	lwc2 $12, 8($10)
	lwc2 $13, 8($9)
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
	sw $9, 4($13)
	sw $10, 8($13)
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
	lw $8, 104($24)
	lw $11, 108($24)
	nop
	sltu $2, $8, $11
	bne $2, $0, .Lft4_next
	nop
	j .Lgt3_pass
	sw $8, 104($24)
.Lft4_emit:
	lw $11, 108($24)
	lwl $5, 2($10)
	lw $2, 12($25)
	nop
	sw $2, 4($8)
	lw $6, 16($25)
	lw $9, 20($25)
	lw $7, 24($25)
	lw $4, 924($24)
	lw $3, 928($24)
	sra $2, $16, 0xe
	and $2, $2, $3
	addu $6, $6, $2
	addu $6, $6, $4
	sw $6, 12($8)
	sw $9, 20($8)
	sw $7, 36($8)
	swl $7, 29($8)
	lw $2, 176($24)
	lw $3, 192($24)
	lw $6, 208($24)
	lw $7, 224($24)
	sw $2, 8($8)
	sw $3, 16($8)
	sw $6, 32($8)
	sw $7, 24($8)
	lui $2, 0x900
	srl $5, $5, 0x8
	or $5, $5, $2
	sll $2, $8, 0x8
	sw $5, 0($8)
	sltu $3, $11, $8
	swl $2, 2($10)
	bne $3, $0, .Lft4_save_prim
	addiu $8, $8, 40
.Lft4_next:
	lw $2, 948($24)
	addiu $25, $25, 28
	bne $25, $2, .Lft4_loop
	nop
.Lft4_save_prim:
	sw $8, 104($24)
/* Pass 7: clipped Gouraud-shaded textured triangles (GT3) with 6-level affine subdivision. */
.Lgt3_pass:
	lhu $3, 16($18)
	lw $24, 52($18)
	beq $3, $0, .Lgt4_pass
	lui $15, 0x1f80
	addiu $2, $0, 1152
	sh $2, 916($15)
	lw $7, 104($15)
	sll $2, $3, 0x3
	addu $2, $2, $3
	sll $2, $2, 0x2
	addu $2, $24, $2
	sw $2, 948($15)
.Lgt3_loop:
	lw $3, 112($15)
	lw $2, 0($24)
	lw $14, 4($24)
	sll $12, $2, 0x4
	andi $12, $12, 0xff0
	addu $12, $12, $3
	sra $11, $2, 0x4
	andi $11, $11, 0xff0
	addu $11, $11, $3
	sra $9, $2, 0xc
	andi $9, $9, 0xff0
	addu $9, $9, $3
	lw $5, 4($12)
	lw $6, 4($11)
	lw $8, 4($9)
	sw $12, 232($15)
	sw $11, 236($15)
	sw $9, 240($15)
	swl $5, 173($15)
	sb $5, 183($15)
	swl $6, 189($15)
	sb $6, 199($15)
	swl $8, 205($15)
	sb $8, 215($15)
	and $2, $5, $6
	and $2, $2, $8
	andi $2, $2, 0x1f
	bne $2, $0, .Lgt3_next
	nop
	lw $2, 8($12)
	lw $3, 8($11)
	lw $4, 8($9)
	mtc2 $2, $12
	mtc2 $4, $13
	mtc2 $3, $14
	or $13, $5, $6
	or $13, $13, $8
	c2 GTE_NCLIP
	sw $2, 176($15)
	sw $3, 192($15)
	sw $4, 208($15)
	lw $3, 152($15)
	andi $2, $14, 0x1
	slt $1, $5, $6
	bne $1, $2, .Lgt3_z_v01
	addu $4, $5, $0
	addu $4, $6, $0
.Lgt3_z_v01:
	slt $1, $4, $8
	bne $1, $2, .Lgt3_z_done
	sra $4, $4, 0x10
	sra $4, $8, 0x10
.Lgt3_z_done:
	sllv $4, $4, $3
	bgez $4, .Lgt3_z_nonneg
	nop
	addu $4, $0, $0
.Lgt3_z_nonneg:
	srl $4, $4, 0xd
	lw $2, 100($15)
	slti $10, $4, 4096
	bne $10, $0, .Lgt3_ot_clamped
	sll $4, $4, 0x2
	addiu $4, $0, 16380
.Lgt3_ot_clamped:
	addu $10, $2, $4
	sll $2, $14, 0x1
	andi $2, $2, 0x3c
	addu $10, $10, $2
	addiu $10, $10, -32
	mfc2 $8, $24
	andi $5, $13, 0x20
	addiu $4, $5, -32
	or $2, $8, $5
	beq $2, $0, .Lgt3_next
	nop
	lb $2, 920($15)
	addiu $3, $8, -1
	bgez $2, .Lgt3_cull_check
	nop
	subu $3, $0, $3
.Lgt3_cull_check:
	and $3, $3, $4
	bltz $3, .Lgt3_next
	nop
	lw $2, 0($12)
	lw $3, 0($11)
	lw $4, 0($9)
	sw $2, 168($15)
	sw $3, 184($15)
	bgez $8, .Lgt3_area_nonneg
	sw $4, 200($15)
	subu $8, $0, $8
.Lgt3_area_nonneg:
	bne $5, $0, .Lgt3_subdiv_enter
	nop
	lb $2, 921($15)
	nop
	and $2, $14, $2
	bgez $2, .Lgt3_subdiv_check
	slti $2, $8, 1153
	lw $3, 116($15)
	lw $4, 8($24)
	srl $2, $14, 0x4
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
	sh $6, 12($7)
	sh $5, 20($7)
	sh $2, 28($7)
	lw $2, 176($15)
	lw $3, 192($15)
	lw $4, 208($15)
	sw $2, 8($7)
	sw $3, 16($7)
	sw $4, 24($7)
	lw $2, 932($15)
	lh $3, 940($15)
	lh $4, 942($15)
	sw $2, 4($7)
	sh $3, 14($7)
	sh $4, 22($7)
	addiu $20, $0, 7
	sb $20, 3($7)
	sll $2, $7, 0x8
	lwl $3, 2($10)
	swl $2, 2($10)
	swl $3, 2($7)
	addiu $7, $7, 32
	slti $2, $8, 1153
.Lgt3_subdiv_check:
	bne $2, $0, .Lgt3_emit
	nop
.Lgt3_subdiv_enter:
	sw $7, 104($15)
	sw $10, 156($15)
	lw $4, 12($24)
	nop
	sw $4, 160($15)
	lw $6, 24($24)
	lw $9, 28($24)
	lw $8, 32($24)
	sh $6, 174($15)
	sh $9, 190($15)
	sh $8, 206($15)
	lw $4, 924($15)
	lw $3, 928($15)
	sra $2, $14, 0xe
	and $2, $2, $3
	addu $6, $6, $2
	addu $6, $6, $4
	sw $9, 164($15)
	swl $6, 165($15)
	swc2 $12, 176($15)
	swc2 $13, 208($15)
	swc2 $14, 192($15)
	lui $6, 0x1f80
	ori $6, $6, 0xa8
	lui $13, 0x1f80
	lw $7, 104($13)
	addu $10, $13, $0
	ori $10, $10, 0xe8
	addu $5, $13, $0
	ori $5, $5, 0xe8
	addu $8, $13, $0
	ori $8, $8, 0xf4
	addu $3, $13, $0
	ori $3, $3, 0xb7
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
	sw $7, 904($13)
	sw $7, 908($13)
	sll $7, $7, 0x8
	swl $7, 914($13)
	addiu $20, $0, 9
	sb $20, 915($13)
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
	lhu $8, 98($13)
	lhu $2, 94($13)
	lhu $3, 96($13)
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
	lw $5, 104($13)
	lbu $25, 163($13)
	lwl $14, 165($13)
	lw $12, 164($13)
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
	lwr $14, 6($6)
	lwr $12, 6($8)
	sw $14, 12($5)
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
	sb $25, 7($5)
	sw $5, 908($13)
	addiu $5, $5, 40
.Lgt3_subdiv_seam_next:
	addiu $11, $11, -4
	addiu $9, $9, -1
	bgez $9, .Lgt3_subdiv_seam_loop
	sw $5, 104($13)
	lw $3, 104($13)
	lw $2, 108($13)
	lw $4, 904($13)
	sltu $2, $2, $3
	beq $2, $0, .Lgt3_subdiv_child_init
	addiu $7, $0, 3
	j .Lgt3_subdiv_done
	sw $4, 104($13)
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
	j .Lgt3_subdiv_child_clip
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
.Lgt3_subdiv_child_clip:
	lbu $5, 15($11)
	lbu $3, 15($9)
	lbu $4, 15($8)
	and $2, $5, $3
	and $2, $2, $4
	andi $2, $2, 0x1f
	bne $2, $0, .Lgt3_subdiv_child_dec
	or $2, $5, $3
	or $2, $2, $4
	andi $2, $2, 0x20
	bne $2, $0, .Lgt3_subdiv_child_recurse
	addiu $2, $13, 808
	lw $4, 104($13)
	lwc2 $12, 8($11)
	lwc2 $13, 8($9)
	lwc2 $14, 8($8)
	swc2 $12, 8($4)
	swc2 $13, 20($4)
	c2 GTE_NCLIP
	addiu $6, $4, 40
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
	subu $6, $6, $3
	subu $2, $0, $2
.Lgt3_subdiv_child_abs_area:
	sltu $2, $12, $2
	sw $6, 0($4)
	bne $2, $0, .Lgt3_subdiv_child_recurse
	addiu $2, $13, 808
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
	j .Lgt3_subdiv_child_next
	addiu $7, $7, -1
.Lgt3_subdiv_child_recurse:
	bne $10, $2, .Lgt3_subdiv_push_child
	sll $2, $7, 0x6
.Lgt3_subdiv_child_dec:
	addiu $7, $7, -1
.Lgt3_subdiv_child_next:
	bgez $7, .Lgt3_subdiv_child_loop
	addiu $2, $0, 3
	addiu $2, $13, 232
	beq $10, $2, .Lgt3_subdiv_finish
	nop
	lbu $7, -65($10)
	addiu $10, $10, -96
	j .Lgt3_subdiv_child_dec
	srl $7, $7, 0x6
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
	lw $7, 104($15)
	lw $11, 108($15)
	nop
	sltu $2, $7, $11
	bne $2, $0, .Lgt3_next
	nop
	j .Lgt4_pass
	sw $7, 104($15)
.Lgt3_emit:
	lw $11, 108($15)
	lwl $5, 2($10)
	lw $4, 12($24)
	lw $2, 16($24)
	lw $3, 20($24)
	sw $4, 4($7)
	sw $2, 16($7)
	sw $3, 28($7)
	lw $6, 24($24)
	lw $9, 28($24)
	lw $8, 32($24)
	lw $4, 924($15)
	lw $3, 928($15)
	sra $2, $14, 0xe
	and $2, $2, $3
	addu $6, $6, $2
	addu $6, $6, $4
	sw $6, 12($7)
	sw $9, 24($7)
	sw $8, 36($7)
	lw $2, 176($15)
	lw $3, 192($15)
	lw $4, 208($15)
	sw $2, 8($7)
	sw $3, 20($7)
	sw $4, 32($7)
	lui $2, 0x900
	srl $5, $5, 0x8
	or $5, $5, $2
	sll $2, $7, 0x8
	sw $5, 0($7)
	sltu $3, $11, $7
	swl $2, 2($10)
	bne $3, $0, .Lgt3_save_prim
	addiu $7, $7, 40
.Lgt3_next:
	lw $2, 948($15)
	addiu $24, $24, 36
	bne $24, $2, .Lgt3_loop
	nop
.Lgt3_save_prim:
	sw $7, 104($15)
/* Pass 8: clipped Gouraud-shaded textured quads (GT4) with 6-level affine subdivision. */
.Lgt4_pass:
	lhu $4, 18($18)
	lw $25, 56($18)
	beq $4, $0, .Lreturn
	lui $24, 0x1f80
	addiu $2, $0, 2048
	sh $2, 916($24)
	lw $8, 104($24)
	sll $2, $4, 0x2
	addu $2, $2, $4
	sll $2, $2, 0x3
	addu $2, $25, $2
	sw $2, 948($24)
.Lgt4_loop:
	lw $3, 112($24)
	lw $2, 0($25)
	lw $16, 4($25)
	sll $15, $2, 0x4
	andi $15, $15, 0xff0
	addu $15, $15, $3
	sra $14, $2, 0x4
	andi $14, $14, 0xff0
	addu $14, $14, $3
	sra $13, $2, 0xc
	andi $13, $13, 0xff0
	addu $13, $13, $3
	sra $12, $2, 0x14
	andi $12, $12, 0xff0
	addu $12, $12, $3
	lw $4, 4($15)
	lw $5, 4($14)
	lw $9, 4($13)
	lw $10, 4($12)
	sw $15, 232($24)
	sw $14, 328($24)
	sw $13, 424($24)
	sw $12, 520($24)
	swl $4, 173($24)
	sb $4, 183($24)
	swl $5, 189($24)
	sb $5, 199($24)
	swl $9, 205($24)
	sb $9, 215($24)
	swl $10, 221($24)
	sb $10, 231($24)
	and $3, $4, $5
	and $2, $9, $10
	and $2, $3, $2
	andi $2, $2, 0x1f
	bne $2, $0, .Lgt4_next
	nop
	or $3, $4, $5
	or $2, $9, $10
	or $11, $3, $2
	lw $2, 8($15)
	lw $3, 8($14)
	lw $6, 8($13)
	lw $7, 8($12)
	mtc2 $3, $12
	mtc2 $6, $13
	mtc2 $2, $14
	sw $2, 176($24)
	sw $3, 192($24)
	c2 GTE_NCLIP
	lw $3, 152($24)
	andi $2, $16, 0x1
	slt $1, $4, $5
	bne $1, $2, .Lgt4_z_v01
	addu $4, $4, $0
	addu $4, $5, $0
.Lgt4_z_v01:
	slt $1, $4, $9
	bne $1, $2, .Lgt4_z_v02
	nop
	addu $4, $9, $0
.Lgt4_z_v02:
	mfc2 $9, $24
	mtc2 $7, $15
	subu $9, $0, $9
	sw $6, 208($24)
	sw $7, 224($24)
	c2 GTE_NCLIP
	slt $1, $4, $10
	bne $1, $2, .Lgt4_z_done
	sra $4, $4, 0x10
	sra $4, $10, 0x10
.Lgt4_z_done:
	sllv $4, $4, $3
	bgez $4, .Lgt4_z_nonneg
	nop
	addu $4, $0, $0
.Lgt4_z_nonneg:
	srl $4, $4, 0xd
	lw $2, 100($24)
	slti $10, $4, 4096
	bne $10, $0, .Lgt4_ot_clamped
	sll $4, $4, 0x2
	addiu $4, $0, 16380
.Lgt4_ot_clamped:
	addu $10, $2, $4
	sll $2, $16, 0x1
	andi $2, $2, 0x3c
	addu $10, $10, $2
	addiu $10, $10, -32
	mfc2 $6, $24
	andi $7, $11, 0x20
	addiu $11, $7, -32
	or $2, $9, $6
	or $2, $2, $7
	beq $2, $0, .Lgt4_next
	nop
	lb $2, 920($24)
	addiu $5, $9, -1
	addiu $4, $6, -1
	bgez $2, .Lgt4_cull_check
	and $3, $5, $4
	nor $3, $5, $4
.Lgt4_cull_check:
	and $3, $3, $11
	bltz $3, .Lgt4_next
	nop
	addu $9, $9, $6
	bgez $9, .Lgt4_area_nonneg
	nop
	subu $9, $0, $9
.Lgt4_area_nonneg:
	lw $2, 0($15)
	lw $3, 0($14)
	lw $4, 0($13)
	lw $5, 0($12)
	sw $2, 168($24)
	sw $3, 184($24)
	sw $4, 200($24)
	bne $7, $0, .Lgt4_subdiv_enter
	sw $5, 216($24)
	lb $2, 921($24)
	nop
	and $2, $16, $2
	bgez $2, .Lgt4_subdiv_check
	slti $2, $9, 2049
	lw $3, 116($24)
	lw $4, 8($25)
	srl $2, $16, 0x4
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
	sh $7, 12($8)
	sh $6, 20($8)
	sh $5, 36($8)
	sh $2, 28($8)
	lw $2, 176($24)
	lw $3, 192($24)
	lw $6, 208($24)
	lw $7, 224($24)
	sw $2, 8($8)
	sw $3, 16($8)
	sw $6, 32($8)
	sw $7, 24($8)
	lw $2, 936($24)
	lh $3, 940($24)
	lh $4, 942($24)
	sw $2, 4($8)
	sh $3, 14($8)
	sh $4, 22($8)
	addiu $20, $0, 9
	sb $20, 3($8)
	sll $2, $8, 0x8
	lwl $3, 2($10)
	swl $2, 2($10)
	swl $3, 2($8)
	addiu $8, $8, 40
	slti $2, $9, 2049
.Lgt4_subdiv_check:
	bne $2, $0, .Lgt4_emit
	nop
.Lgt4_subdiv_enter:
	sw $8, 104($24)
	sw $10, 156($24)
	lw $6, 12($25)
	nop
	sw $6, 160($24)
	lw $6, 28($25)
	lw $9, 32($25)
	lw $7, 36($25)
	lw $4, 924($24)
	lw $3, 928($24)
	sra $2, $16, 0xe
	and $2, $2, $3
	addu $6, $6, $2
	addu $6, $6, $4
	sw $9, 164($24)
	swl $6, 165($24)
	srl $2, $7, 0x10
	sh $6, 174($24)
	sh $9, 190($24)
	sh $7, 206($24)
	sh $2, 222($24)
	lui $6, 0x1f80
	ori $6, $6, 0xa8
	lui $14, 0x1f80
	lw $7, 104($14)
	addu $13, $14, $0
	ori $13, $13, 0xe8
	addu $5, $14, $0
	ori $5, $5, 0xe8
	addu $8, $14, $0
	ori $8, $8, 0xf8
	addu $3, $14, $0
	ori $3, $3, 0xb7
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
	sw $7, 904($14)
	sw $7, 908($14)
	sll $7, $7, 0x8
	swl $7, 914($14)
	addiu $20, $0, 12
	sb $20, 915($14)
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
	lhu $8, 98($14)
	lhu $2, 94($14)
	lhu $3, 96($14)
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
	lw $5, 104($14)
	lbu $15, 163($14)
	lwl $12, 165($14)
	lw $11, 164($14)
	lui $16, 0x7700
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
	subu $3, $3, $16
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
	sw $5, 908($14)
	addiu $5, $5, 40
.Lgt4_subdiv_seam_next:
	addiu $10, $10, -4
	addiu $9, $9, -1
	sw $5, 104($14)
	bgez $9, .Lgt4_subdiv_seam_loop
	addiu $3, $9, -1
	lw $3, 104($14)
	lw $2, 108($14)
	lw $4, 904($14)
	sltu $2, $2, $3
	beq $2, $0, .Lgt4_subdiv_child_init
	addiu $7, $0, 3
	j .Lgt4_subdiv_done
	sw $4, 104($14)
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
	bne $2, $0, .Lgt4_subdiv_child_dec
	or $2, $6, $5
	or $2, $2, $3
	or $2, $2, $4
	andi $2, $2, 0x20
	bne $2, $0, .Lgt4_subdiv_child_recurse
	addiu $2, $14, 808
	lw $6, 104($14)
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
	lwl $2, 165($14)
	lw $3, 164($14)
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
	lhu $3, 916($14)
	subu $2, $5, $2
	bgez $2, .Lgt4_subdiv_child_abs_area
	swc2 $12, 32($6)
	subu $2, $0, $2
.Lgt4_subdiv_child_abs_area:
	sltu $2, $3, $2
	swc2 $14, 44($6)
	bne $2, $0, .Lgt4_subdiv_child_recurse
	addiu $2, $14, 808
	lbu $3, 163($14)
	addiu $2, $6, 52
	lui $4, 0x7400
	subu $2, $2, $4
	sw $2, 0($6)
	sb $3, 7($6)
	sw $6, 908($14)
	addiu $6, $6, 52
	sw $6, 104($14)
	j .Lgt4_subdiv_child_next
	addiu $7, $7, -1
.Lgt4_subdiv_child_recurse:
	beq $13, $2, .Lgt4_subdiv_child_dec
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
.Lgt4_subdiv_child_dec:
	addiu $7, $7, -1
.Lgt4_subdiv_child_next:
	bgez $7, .Lgt4_subdiv_child_loop
	addiu $2, $7, -1
	addiu $2, $14, 232
	beq $13, $2, .Lgt4_subdiv_finish
	nop
	lbu $7, -65($13)
	addiu $13, $13, -96
	j .Lgt4_subdiv_child_dec
	srl $7, $7, 0x6
.Lgt4_subdiv_finish:
	lw $6, 104($14)
	lw $2, 108($14)
	lw $3, 904($14)
	sltu $2, $2, $6
	beq $2, $0, .Lgt4_subdiv_splice
	nop
	j .Lgt4_subdiv_done
	sw $3, 104($14)
.Lgt4_subdiv_splice:
	lw $4, 156($14)
	beq $6, $3, .Lgt4_subdiv_done
	sll $5, $3, 0x8
	lw $3, 908($14)
	lwl $2, 2($4)
	swl $5, 2($4)
	swl $2, 2($3)
.Lgt4_subdiv_done:
	lw $8, 104($24)
	lw $11, 108($24)
	nop
	sltu $2, $8, $11
	bne $2, $0, .Lgt4_next
	nop
	j .Lreturn
	sw $8, 104($24)
.Lgt4_emit:
	lw $11, 108($24)
	lwl $5, 2($10)
	lw $6, 12($25)
	lw $2, 16($25)
	lw $3, 20($25)
	lw $4, 24($25)
	sw $6, 4($8)
	sw $2, 16($8)
	sw $3, 40($8)
	sw $4, 28($8)
	lw $6, 28($25)
	lw $9, 32($25)
	lw $7, 36($25)
	lw $4, 924($24)
	lw $3, 928($24)
	sra $2, $16, 0xe
	and $2, $2, $3
	addu $6, $6, $2
	addu $6, $6, $4
	sw $6, 12($8)
	sw $9, 24($8)
	sw $7, 48($8)
	swl $7, 37($8)
	lw $2, 176($24)
	lw $3, 192($24)
	lw $6, 208($24)
	lw $7, 224($24)
	sw $2, 8($8)
	sw $3, 20($8)
	sw $6, 44($8)
	sw $7, 32($8)
	lui $2, 0xc00
	srl $5, $5, 0x8
	or $5, $5, $2
	sll $2, $8, 0x8
	sw $5, 0($8)
	sltu $3, $11, $8
	swl $2, 2($10)
	bne $3, $0, .Lgt4_save_prim
	addiu $8, $8, 52
.Lgt4_next:
	lw $2, 948($24)
	addiu $25, $25, 40
	bne $25, $2, .Lgt4_loop
	nop
.Lgt4_save_prim:
	sw $8, 104($24)
.Lreturn:
	lw $31, 5180($29)
	lw $20, 5176($29)
	lw $19, 5172($29)
	lw $18, 5168($29)
	lw $17, 5164($29)
	lw $16, 5160($29)
	jr $31
	addiu $29, $29, 5184
.set at
.set reorder
	.end	render_visible_model_part
