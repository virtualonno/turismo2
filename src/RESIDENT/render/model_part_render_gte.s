/* Hand-written COP2/GTE Scratchpad (0x1f800000) clipped LOD car/wheel/preview
 * model part renderer. Projects all model vertices into a 5 KiB stack cache
 * with 6-bit frustum clip masks, projects environment-map normals via
 * transform_packed_model_vectors_to_xy, resets GTE RT/TR to identity/zero, and
 * renders eight primitive passes (F3, F4, G3, G4, FT3, FT4, GT3, GT4) with
 * per-primitive frustum culling, optional reflection overlay, and 6-level
 * clipped affine midpoint subdivision in Scratchpad 0x1f8000e8..0x1f800328. */

	.text
	.align	2
	.equ	SP_BASE_HI, 0x1f80

/* GTE COP2 command encodings (c2 <imm25>). */
	.equ	GTE_RTPS,		0x180001	/* cmd=0x01 sf=1 lm=0: single-vertex perspective */
	.equ	GTE_NCLIP,		0x1400006	/* cmd=0x06 sf=0 lm=0: 2D normal-clip cross product */
	.equ	GTE_MVMVA_LLM_IR_SF1,	0x4be012	/* cmd=0x12 sf=1 mx=LLM v=IR cv=NONE: frustum planes 1-2 */
	.equ	GTE_MVMVA_LCM_V1_SF1,	0x4ce012	/* cmd=0x12 sf=1 mx=LCM v=V1 cv=NONE: frustum planes 3-4 */

/* GNU as 2.9.1 requires numeric operands for most registers. Bind the
 * ABI names and the two independent COP2 banks once at assembly time. */
	.macro	render_with_registers zero=$0,v0=$2,v1=$3,a0=$4,a1=$5,a2=$6,a3=$7,t0=$8,t1=$9,t2=$10,t3=$11,t4=$12,t5=$13,t6=$14,t7=$15,s0=$16,s1=$17,s2=$18,s3=$19,s4=$20,t8=$24,t9=$25,ra=$31,GTE_VXY0=$0,GTE_VZ0=$1,GTE_VXY1=$2,GTE_VZ1=$3,GTE_IR1=$9,GTE_IR2=$10,GTE_IR3=$11,GTE_SXY0=$12,GTE_SXY1=$13,GTE_SXY2=$14,GTE_SXYP=$15,GTE_MAC0=$24,GTE_RT11_RT12=$0,GTE_RT13_RT21=$1,GTE_RT22_RT23=$2,GTE_RT31_RT32=$3,GTE_RT33=$4,GTE_TRX=$5,GTE_TRY=$6,GTE_TRZ=$7,GTE_FLAG=$31

/* render_visible_model_part(const void *model)
 *   In:        $a0 = packed model header (u16 vert_count @ +0, counts at
 *                        +4..+18 for F3, F4, G3, G4, FT3, FT4, GT3, GT4;
 *                        vertex table ptr @ +20; primitive streams @ +28..+56);
 *                        Scratchpad camera/frustum/OT/prim state and COP2
 *                        RT/TR/LLM/LCM loaded by caller
 *   Out:       updates Scratchpad SP_PRIM_OUT (104) and links primitives into OT
 *   Clobbers:  $at, $v0-$v1, $a0-$a3, $t0-$t9; COP2 RT set to Q12 identity (4096), TR zeroed,
 *              COP2 data V0-V1/IR/SXY/SZ/MAC and ctrl FLAG clobbered
 *   Preserves: $s0-$s7, $gp, $sp, $fp, $ra */
	.globl	render_visible_model_part
	.ent	render_visible_model_part
render_visible_model_part:
.set noreorder
.set noat
	addiu $sp, $sp, -5184
	sw \s2, 5168($sp)
	addu \s2, \a0, \zero
	sw \ra, 5180($sp)
	sw \s4, 5176($sp)
	sw \s3, 5172($sp)
	sw \s1, 5164($sp)
	sw \s0, 5160($sp)
	lhu \v0, 0(\s2)
	nop
	beq \v0, \zero, .Lreturn
	lui \t6, SP_BASE_HI
	addiu \t0, $sp, 16
	lw \t3, 20(\s2)
	lhu \t8, 98(\t6)
	addiu \v0, $sp, 32
	sw \v0, 112(\t6)
	lhu \v0, 0(\s2)
	sra \t8, \t8, 0x1
	sll \v0, \v0, 0x3
	addu \v0, \t3, \v0
	addiu \s1, \v0, 8
	lwc2 \GTE_VXY0, 0(\t3)
	lwc2 \GTE_VZ0, 4(\t3)
	lw \t6, 12(\t3)
	c2 GTE_RTPS
.Lvert_loop:
	bgez \t1, .Lvert_vx_nonneg
	sh \t1, 0(\t0)
	subu \t1, \zero, \t1
.Lvert_vx_nonneg:
	bgez \v1, .Lvert_plane1_in
	addu \v0, \t1, \zero
	ori \a2, \a2, 0x2
.Lvert_plane1_in:
	bgez \t2, .Lvert_vy_nonneg
	sh \t2, 2(\t0)
	subu \t2, \zero, \t2
.Lvert_vy_nonneg:
	bgez \t5, .Lvert_plane2_in
	or \v0, \v0, \t2
	ori \a2, \a2, 0x4
.Lvert_plane2_in:
	bgez \a3, .Lvert_vz_nonneg
	sh \a3, 6(\t0)
	subu \a3, \zero, \a3
.Lvert_vz_nonneg:
	bgez \a0, .Lvert_plane3_in
	or \v0, \v0, \a3
	ori \a2, \a2, 0x8
.Lvert_plane3_in:
	bgez \t4, .Lvert_plane4_in
	sw \v0, 12(\t0)
	ori \a2, \a2, 0x10
.Lvert_plane4_in:
	bgez \s0, .Lvert_flag_ok
	sw \t7, 8(\t0)
	ori \a2, \a2, 0x20
.Lvert_flag_ok:
	mfc2 \t1, \GTE_IR1
	mfc2 \t2, \GTE_IR2
	mfc2 \a3, \GTE_IR3
	cfc2 \s0, \GTE_FLAG
	mfc2 \t7, \GTE_SXY2
	c2 GTE_MVMVA_LLM_IR_SF1
	andi \v0, \t1, 0xffff
	lw \a0, 8(\t3)
	sll \v1, \t2, 0x10
	or \v0, \v0, \v1
	mtc2 \v0, \GTE_VXY1
	mtc2 \a3, \GTE_VZ1
	mfc2 \v1, \GTE_IR1
	mfc2 \t5, \GTE_IR2
	c2 GTE_MVMVA_LCM_V1_SF1
	sh \a2, 4(\t0)
	mtc2 \a0, \GTE_VXY0
	mtc2 \t6, \GTE_VZ0
	addiu \t3, \t3, 8
	addiu \t0, \t0, 16
	lw \t6, 12(\t3)
	mfc2 \a0, \GTE_IR1
	mfc2 \t4, \GTE_IR2
	c2 GTE_RTPS
	bne \t3, \s1, .Lvert_loop
	slt \a2, \a3, \t8
	addu \a0, \s2, \zero
	jal transform_packed_model_vectors_to_xy
	addiu \a2, $sp, 4128
	ctc2 \zero, \GTE_TRX
	ctc2 \zero, \GTE_TRY
	ctc2 \zero, \GTE_TRZ
	addiu $at, \zero, 4096
	ctc2 $at, \GTE_RT11_RT12
	ctc2 \zero, \GTE_RT13_RT21
	ctc2 $at, \GTE_RT22_RT23
	ctc2 \zero, \GTE_RT31_RT32
	ctc2 $at, \GTE_RT33
	lhu \v0, 4(\s2)
	lw \t7, 28(\s2)
	beq \v0, \zero, .Lf4_pass
	lui \t0, SP_BASE_HI
	lw \a3, 104(\t0)
	sll \v0, \v0, 0x4
	addu \s0, \t7, \v0
.Lf3_loop:
	lw \v1, 112(\t0)
	lw \v0, 0(\t7)
	lw \t8, 4(\t7)
	sll \t5, \v0, 0x4
	andi \t5, \t5, 0xff0
	addu \t5, \t5, \v1
	sra \t4, \v0, 0x4
	andi \t4, \t4, 0xff0
	addu \t4, \t4, \v1
	sra \t3, \v0, 0xc
	andi \t3, \t3, 0xff0
	addu \t3, \t3, \v1
	lw \a0, 4(\t5)
	lw \t1, 4(\t4)
	lw \t2, 4(\t3)
	sw \t5, 232(\t0)
	sw \t4, 236(\t0)
	sw \t3, 240(\t0)
	swl \a0, 173(\t0)
	sb \a0, 183(\t0)
	swl \t1, 189(\t0)
	sb \t1, 199(\t0)
	swl \t2, 205(\t0)
	sb \t2, 215(\t0)
	and \v0, \a0, \t1
	and \v0, \v0, \t2
	andi \v0, \v0, 0x1f
	bne \v0, \zero, .Lf3_next
	nop
	lw \v0, 8(\t5)
	lw \a1, 8(\t4)
	lw \a2, 8(\t3)
	mtc2 \v0, \GTE_SXY0
	mtc2 \a2, \GTE_SXY1
	mtc2 \a1, \GTE_SXY2
	or \t6, \a0, \t1
	or \t6, \t6, \t2
	c2 GTE_NCLIP
	sw \v0, 176(\t0)
	sw \a1, 192(\t0)
	sw \a2, 208(\t0)
	lw \v1, 152(\t0)
	andi \v0, \t8, 0x1
	slt $at, \a0, \t1
	bne $at, \v0, .Lf3_z_v01
	addu \a0, \a0, \zero
	addu \a0, \t1, \zero
.Lf3_z_v01:
	slt $at, \a0, \t2
	bne $at, \v0, .Lf3_z_done
	sra \a0, \a0, 0x10
	sra \a0, \t2, 0x10
.Lf3_z_done:
	sllv \a0, \a0, \v1
	bgez \a0, .Lf3_z_nonneg
	nop
	addu \a0, \zero, \zero
.Lf3_z_nonneg:
	srl \a0, \a0, 0xd
	lw \v0, 100(\t0)
	slti \t1, \a0, 4096
	bne \t1, \zero, .Lf3_ot_clamped
	sll \a0, \a0, 0x2
	addiu \a0, \zero, 16380
.Lf3_ot_clamped:
	addu \t1, \v0, \a0
	sll \v0, \t8, 0x1
	andi \v0, \v0, 0x3c
	addu \t1, \t1, \v0
	addiu \t1, \t1, -32
	mfc2 \v1, \GTE_MAC0
	andi \a1, \t6, 0x20
	addiu \a0, \a1, -32
	or \v0, \v1, \a1
	beq \v0, \zero, .Lf3_next
	nop
	lb \v0, 920(\t0)
	addiu \v1, \v1, -1
	bgez \v0, .Lf3_cull_check
	nop
	subu \v1, \zero, \v1
.Lf3_cull_check:
	and \v1, \v1, \a0
	bltz \v1, .Lf3_next
	nop
	lw \v0, 0(\t5)
	lw \v1, 0(\t4)
	lw \a0, 0(\t3)
	sw \v0, 168(\t0)
	sw \v1, 184(\t0)
	bne \a1, \zero, .Lf3_next
	sw \a0, 200(\t0)
	lb \v0, 921(\t0)
	nop
	and \v0, \t8, \v0
	bgez \v0, .Lf3_emit
	nop
	lw \v1, 116(\t0)
	lw \a0, 8(\t7)
	srl \v0, \t8, 0x4
	andi \v0, \v0, 0x3fe
	addu \v0, \v0, \v1
	lh \a2, 0(\v0)
	srl \v0, \a0, 0x0
	andi \v0, \v0, 0x3fe
	addu \v0, \v0, \v1
	lh \a1, 0(\v0)
	srl \v0, \a0, 0x9
	andi \v0, \v0, 0x3fe
	addu \v0, \v0, \v1
	lh \v0, 0(\v0)
	sh \a2, 12(\a3)
	sh \a1, 20(\a3)
	sh \v0, 28(\a3)
	lw \v0, 176(\t0)
	lw \a1, 192(\t0)
	lw \a2, 208(\t0)
	sw \v0, 8(\a3)
	sw \a1, 16(\a3)
	sw \a2, 24(\a3)
	lw \v0, 932(\t0)
	lh \v1, 940(\t0)
	lh \a0, 942(\t0)
	sw \v0, 4(\a3)
	sh \v1, 14(\a3)
	sh \a0, 22(\a3)
	addiu \s4, \zero, 7
	sb \s4, 3(\a3)
	sll \v0, \a3, 0x8
	lwl \v1, 2(\t1)
	swl \v0, 2(\t1)
	swl \v1, 2(\a3)
	addiu \a3, \a3, 32
.Lf3_emit:
	lw \a0, 108(\t0)
	lwl \v1, 2(\t1)
	lw \v0, 12(\t7)
	nop
	sw \v0, 4(\a3)
	lw \v0, 176(\t0)
	lw \a1, 192(\t0)
	lw \a2, 208(\t0)
	sw \v0, 8(\a3)
	sw \a1, 12(\a3)
	sw \a2, 16(\a3)
	lui \v0, 0x400
	srl \v1, \v1, 0x8
	or \v1, \v1, \v0
	sll \v0, \a3, 0x8
	sw \v1, 0(\a3)
	sltu \v1, \a0, \a3
	swl \v0, 2(\t1)
	bne \v1, \zero, .Lf3_save_prim
	addiu \a3, \a3, 20
.Lf3_next:
	addiu \t7, \t7, 16
	bne \t7, \s0, .Lf3_loop
	nop
.Lf3_save_prim:
	sw \a3, 104(\t0)
/* Pass 2: clipped flat-shaded untextured quads (F4). */
.Lf4_pass:
	lhu \v0, 6(\s2)
	lw \t9, 32(\s2)
	beq \v0, \zero, .Lg3_pass
	lui \t1, SP_BASE_HI
	lw \t0, 104(\t1)
	sll \v0, \v0, 0x4
	addu \s3, \t9, \v0
.Lf4_loop:
	lw \v1, 112(\t1)
	lw \v0, 0(\t9)
	lw \s0, 4(\t9)
	sll \t7, \v0, 0x4
	andi \t7, \t7, 0xff0
	addu \t7, \t7, \v1
	sra \t6, \v0, 0x4
	andi \t6, \t6, 0xff0
	addu \t6, \t6, \v1
	sra \t5, \v0, 0xc
	andi \t5, \t5, 0xff0
	addu \t5, \t5, \v1
	sra \t4, \v0, 0x14
	andi \t4, \t4, 0xff0
	addu \t4, \t4, \v1
	lw \a0, 4(\t7)
	lw \t2, 4(\t6)
	lw \t3, 4(\t5)
	lw \t8, 4(\t4)
	sw \t7, 232(\t1)
	sw \t6, 328(\t1)
	sw \t5, 424(\t1)
	sw \t4, 520(\t1)
	swl \a0, 173(\t1)
	sb \a0, 183(\t1)
	swl \t2, 189(\t1)
	sb \t2, 199(\t1)
	swl \t3, 205(\t1)
	sb \t3, 215(\t1)
	swl \t8, 221(\t1)
	sb \t8, 231(\t1)
	and \v1, \a0, \t2
	and \v0, \t3, \t8
	and \v0, \v1, \v0
	andi \v0, \v0, 0x1f
	bne \v0, \zero, .Lf4_next
	nop
	or \v1, \a0, \t2
	or \v0, \t3, \t8
	or \s1, \v1, \v0
	lw \v0, 8(\t7)
	lw \a1, 8(\t6)
	lw \a2, 8(\t5)
	lw \a3, 8(\t4)
	mtc2 \a1, \GTE_SXY0
	mtc2 \a2, \GTE_SXY1
	mtc2 \v0, \GTE_SXY2
	sw \v0, 176(\t1)
	sw \a1, 192(\t1)
	c2 GTE_NCLIP
	lw \v1, 152(\t1)
	andi \v0, \s0, 0x1
	slt $at, \a0, \t2
	bne $at, \v0, .Lf4_z_v01
	addu \a0, \a0, \zero
	addu \a0, \t2, \zero
.Lf4_z_v01:
	slt $at, \a0, \t3
	bne $at, \v0, .Lf4_z_v02
	nop
	addu \a0, \t3, \zero
.Lf4_z_v02:
	mfc2 \a1, \GTE_MAC0
	mtc2 \a3, \GTE_SXYP
	subu \a1, \zero, \a1
	sw \a2, 208(\t1)
	sw \a3, 224(\t1)
	c2 GTE_NCLIP
	slt $at, \a0, \t8
	bne $at, \v0, .Lf4_z_done
	sra \a0, \a0, 0x10
	sra \a0, \t8, 0x10
.Lf4_z_done:
	sllv \a0, \a0, \v1
	bgez \a0, .Lf4_z_nonneg
	nop
	addu \a0, \zero, \zero
.Lf4_z_nonneg:
	srl \a0, \a0, 0xd
	lw \v0, 100(\t1)
	slti \t2, \a0, 4096
	bne \t2, \zero, .Lf4_ot_clamped
	sll \a0, \a0, 0x2
	addiu \a0, \zero, 16380
.Lf4_ot_clamped:
	addu \t2, \v0, \a0
	sll \v0, \s0, 0x1
	andi \v0, \v0, 0x3c
	addu \t2, \t2, \v0
	addiu \t2, \t2, -32
	mfc2 \v1, \GTE_MAC0
	andi \a2, \s1, 0x20
	addiu \a3, \a2, -32
	or \v0, \a1, \v1
	or \v0, \v0, \a2
	beq \v0, \zero, .Lf4_next
	nop
	lb \v0, 920(\t1)
	addiu \a1, \a1, -1
	addiu \a0, \v1, -1
	bgez \v0, .Lf4_cull_check
	and \v1, \a1, \a0
	nor \v1, \a1, \a0
.Lf4_cull_check:
	and \v1, \v1, \a3
	bltz \v1, .Lf4_next
	nop
	lw \v0, 0(\t7)
	lw \v1, 0(\t6)
	lw \a0, 0(\t5)
	lw \a1, 0(\t4)
	sw \v0, 168(\t1)
	sw \v1, 184(\t1)
	sw \a0, 200(\t1)
	bne \a2, \zero, .Lf4_next
	sw \a1, 216(\t1)
	lb \v0, 921(\t1)
	nop
	and \v0, \s0, \v0
	bgez \v0, .Lf4_emit
	nop
	lw \v1, 116(\t1)
	lw \a0, 8(\t9)
	srl \v0, \s0, 0x4
	andi \v0, \v0, 0x3fe
	addu \v0, \v0, \v1
	lh \a3, 0(\v0)
	srl \v0, \a0, 0x0
	andi \v0, \v0, 0x3fe
	addu \v0, \v0, \v1
	lh \a2, 0(\v0)
	srl \v0, \a0, 0x9
	andi \v0, \v0, 0x3fe
	addu \v0, \v0, \v1
	lh \a1, 0(\v0)
	srl \v0, \a0, 0x12
	andi \v0, \v0, 0x3fe
	addu \v0, \v0, \v1
	lh \v0, 0(\v0)
	sh \a3, 12(\t0)
	sh \a2, 20(\t0)
	sh \a1, 36(\t0)
	sh \v0, 28(\t0)
	lw \v0, 176(\t1)
	lw \a1, 192(\t1)
	lw \a2, 208(\t1)
	lw \a3, 224(\t1)
	sw \v0, 8(\t0)
	sw \a1, 16(\t0)
	sw \a2, 32(\t0)
	sw \a3, 24(\t0)
	lw \v0, 936(\t1)
	lh \v1, 940(\t1)
	lh \a0, 942(\t1)
	sw \v0, 4(\t0)
	sh \v1, 14(\t0)
	sh \a0, 22(\t0)
	addiu \s4, \zero, 9
	sb \s4, 3(\t0)
	sll \v0, \t0, 0x8
	lwl \v1, 2(\t2)
	swl \v0, 2(\t2)
	swl \v1, 2(\t0)
	addiu \t0, \t0, 40
.Lf4_emit:
	lw \a0, 108(\t1)
	lwl \v1, 2(\t2)
	lw \v0, 12(\t9)
	nop
	sw \v0, 4(\t0)
	lw \v0, 176(\t1)
	lw \a1, 192(\t1)
	lw \a2, 208(\t1)
	lw \a3, 224(\t1)
	sw \v0, 8(\t0)
	sw \a1, 12(\t0)
	sw \a2, 20(\t0)
	sw \a3, 16(\t0)
	lui \v0, 0x500
	srl \v1, \v1, 0x8
	or \v1, \v1, \v0
	sll \v0, \t0, 0x8
	sw \v1, 0(\t0)
	sltu \v1, \a0, \t0
	swl \v0, 2(\t2)
	bne \v1, \zero, .Lf4_save_prim
	addiu \t0, \t0, 24
.Lf4_next:
	addiu \t9, \t9, 16
	bne \t9, \s3, .Lf4_loop
	nop
.Lf4_save_prim:
	sw \t0, 104(\t1)
/* Pass 3: clipped Gouraud-shaded untextured triangles (G3). */
.Lg3_pass:
	lhu \v1, 8(\s2)
	lw \t6, 36(\s2)
	beq \v1, \zero, .Lg4_pass
	lui \t0, SP_BASE_HI
	lw \a3, 104(\t0)
	sll \v0, \v1, 0x1
	addu \v0, \v0, \v1
	sll \v0, \v0, 0x3
	addu \s0, \t6, \v0
.Lg3_loop:
	lw \v1, 112(\t0)
	lw \v0, 0(\t6)
	lw \t7, 4(\t6)
	sll \t4, \v0, 0x4
	andi \t4, \t4, 0xff0
	addu \t4, \t4, \v1
	sra \t3, \v0, 0x4
	andi \t3, \t3, 0xff0
	addu \t3, \t3, \v1
	sra \t2, \v0, 0xc
	andi \t2, \t2, 0xff0
	addu \t2, \t2, \v1
	lw \a1, 4(\t4)
	lw \a2, 4(\t3)
	lw \t1, 4(\t2)
	sw \t4, 232(\t0)
	sw \t3, 236(\t0)
	sw \t2, 240(\t0)
	swl \a1, 173(\t0)
	sb \a1, 183(\t0)
	swl \a2, 189(\t0)
	sb \a2, 199(\t0)
	swl \t1, 205(\t0)
	sb \t1, 215(\t0)
	and \v0, \a1, \a2
	and \v0, \v0, \t1
	andi \v0, \v0, 0x1f
	bne \v0, \zero, .Lg3_next
	nop
	lw \v0, 8(\t4)
	lw \v1, 8(\t3)
	lw \a0, 8(\t2)
	mtc2 \v0, \GTE_SXY0
	mtc2 \a0, \GTE_SXY1
	mtc2 \v1, \GTE_SXY2
	or \t5, \a1, \a2
	or \t5, \t5, \t1
	c2 GTE_NCLIP
	sw \v0, 176(\t0)
	sw \v1, 192(\t0)
	sw \a0, 208(\t0)
	lw \v1, 152(\t0)
	andi \v0, \t7, 0x1
	slt $at, \a1, \a2
	bne $at, \v0, .Lg3_z_v01
	addu \a0, \a1, \zero
	addu \a0, \a2, \zero
.Lg3_z_v01:
	slt $at, \a0, \t1
	bne $at, \v0, .Lg3_z_done
	sra \a0, \a0, 0x10
	sra \a0, \t1, 0x10
.Lg3_z_done:
	sllv \a0, \a0, \v1
	bgez \a0, .Lg3_z_nonneg
	nop
	addu \a0, \zero, \zero
.Lg3_z_nonneg:
	srl \a0, \a0, 0xd
	lw \v0, 100(\t0)
	slti \t1, \a0, 4096
	bne \t1, \zero, .Lg3_ot_clamped
	sll \a0, \a0, 0x2
	addiu \a0, \zero, 16380
.Lg3_ot_clamped:
	addu \t1, \v0, \a0
	sll \v0, \t7, 0x1
	andi \v0, \v0, 0x3c
	addu \t1, \t1, \v0
	addiu \t1, \t1, -32
	mfc2 \v1, \GTE_MAC0
	andi \a1, \t5, 0x20
	addiu \a0, \a1, -32
	or \v0, \v1, \a1
	beq \v0, \zero, .Lg3_next
	nop
	lb \v0, 920(\t0)
	addiu \v1, \v1, -1
	bgez \v0, .Lg3_cull_check
	nop
	subu \v1, \zero, \v1
.Lg3_cull_check:
	and \v1, \v1, \a0
	bltz \v1, .Lg3_next
	nop
	lw \v0, 0(\t4)
	lw \v1, 0(\t3)
	lw \a0, 0(\t2)
	sw \v0, 168(\t0)
	sw \v1, 184(\t0)
	bne \a1, \zero, .Lg3_next
	sw \a0, 200(\t0)
	lb \v0, 921(\t0)
	nop
	and \v0, \t7, \v0
	bgez \v0, .Lg3_emit
	nop
	lw \v1, 116(\t0)
	lw \a0, 8(\t6)
	srl \v0, \t7, 0x4
	andi \v0, \v0, 0x3fe
	addu \v0, \v0, \v1
	lh \a2, 0(\v0)
	srl \v0, \a0, 0x0
	andi \v0, \v0, 0x3fe
	addu \v0, \v0, \v1
	lh \a1, 0(\v0)
	srl \v0, \a0, 0x9
	andi \v0, \v0, 0x3fe
	addu \v0, \v0, \v1
	lh \v0, 0(\v0)
	sh \a2, 12(\a3)
	sh \a1, 20(\a3)
	sh \v0, 28(\a3)
	lw \v0, 176(\t0)
	lw \v1, 192(\t0)
	lw \a0, 208(\t0)
	sw \v0, 8(\a3)
	sw \v1, 16(\a3)
	sw \a0, 24(\a3)
	lw \v0, 932(\t0)
	lh \v1, 940(\t0)
	lh \a0, 942(\t0)
	sw \v0, 4(\a3)
	sh \v1, 14(\a3)
	sh \a0, 22(\a3)
	addiu \s4, \zero, 7
	sb \s4, 3(\a3)
	sll \v0, \a3, 0x8
	lwl \v1, 2(\t1)
	swl \v0, 2(\t1)
	swl \v1, 2(\a3)
	addiu \a3, \a3, 32
.Lg3_emit:
	lw \a2, 108(\t0)
	lwl \a1, 2(\t1)
	lw \v0, 12(\t6)
	lw \v1, 16(\t6)
	lw \a0, 20(\t6)
	sw \v0, 4(\a3)
	sw \v1, 12(\a3)
	sw \a0, 20(\a3)
	lw \v0, 176(\t0)
	lw \v1, 192(\t0)
	lw \a0, 208(\t0)
	sw \v0, 8(\a3)
	sw \v1, 16(\a3)
	sw \a0, 24(\a3)
	lui \v0, 0x600
	srl \a1, \a1, 0x8
	or \a1, \a1, \v0
	sll \v0, \a3, 0x8
	sw \a1, 0(\a3)
	sltu \v1, \a2, \a3
	swl \v0, 2(\t1)
	bne \v1, \zero, .Lg3_save_prim
	addiu \a3, \a3, 28
.Lg3_next:
	addiu \t6, \t6, 24
	bne \t6, \s0, .Lg3_loop
	nop
.Lg3_save_prim:
	sw \a3, 104(\t0)
/* Pass 4: clipped Gouraud-shaded untextured quads (G4). */
.Lg4_pass:
	lhu \v1, 10(\s2)
	lw \t8, 40(\s2)
	beq \v1, \zero, .Lft3_pass
	lui \t1, SP_BASE_HI
	lw \t0, 104(\t1)
	sll \v0, \v1, 0x3
	subu \v0, \v0, \v1
	sll \v0, \v0, 0x2
	addu \s3, \t8, \v0
.Lg4_loop:
	lw \v1, 112(\t1)
	lw \v0, 0(\t8)
	lw \s0, 4(\t8)
	sll \t7, \v0, 0x4
	andi \t7, \t7, 0xff0
	addu \t7, \t7, \v1
	sra \t6, \v0, 0x4
	andi \t6, \t6, 0xff0
	addu \t6, \t6, \v1
	sra \t5, \v0, 0xc
	andi \t5, \t5, 0xff0
	addu \t5, \t5, \v1
	sra \t4, \v0, 0x14
	andi \t4, \t4, 0xff0
	addu \t4, \t4, \v1
	lw \a0, 4(\t7)
	lw \a2, 4(\t6)
	lw \a3, 4(\t5)
	lw \t3, 4(\t4)
	sw \t7, 232(\t1)
	sw \t6, 328(\t1)
	sw \t5, 424(\t1)
	sw \t4, 520(\t1)
	swl \a0, 173(\t1)
	sb \a0, 183(\t1)
	swl \a2, 189(\t1)
	sb \a2, 199(\t1)
	swl \a3, 205(\t1)
	sb \a3, 215(\t1)
	swl \t3, 221(\t1)
	sb \t3, 231(\t1)
	and \v1, \a0, \a2
	and \v0, \a3, \t3
	and \v0, \v1, \v0
	andi \v0, \v0, 0x1f
	bne \v0, \zero, .Lg4_next
	nop
	or \v1, \a0, \a2
	or \v0, \a3, \t3
	or \s1, \v1, \v0
	lw \v0, 8(\t7)
	lw \v1, 8(\t6)
	lw \a1, 8(\t5)
	lw \t2, 8(\t4)
	mtc2 \v1, \GTE_SXY0
	mtc2 \a1, \GTE_SXY1
	mtc2 \v0, \GTE_SXY2
	sw \v0, 176(\t1)
	sw \v1, 192(\t1)
	c2 GTE_NCLIP
	lw \v1, 152(\t1)
	andi \v0, \s0, 0x1
	slt $at, \a0, \a2
	bne $at, \v0, .Lg4_z_v01
	addu \a0, \a0, \zero
	addu \a0, \a2, \zero
.Lg4_z_v01:
	slt $at, \a0, \a3
	bne $at, \v0, .Lg4_z_v02
	nop
	addu \a0, \a3, \zero
.Lg4_z_v02:
	mfc2 \a3, \GTE_MAC0
	mtc2 \t2, \GTE_SXYP
	subu \a3, \zero, \a3
	sw \a1, 208(\t1)
	sw \t2, 224(\t1)
	c2 GTE_NCLIP
	slt $at, \a0, \t3
	bne $at, \v0, .Lg4_z_done
	sra \a0, \a0, 0x10
	sra \a0, \t3, 0x10
.Lg4_z_done:
	sllv \a0, \a0, \v1
	bgez \a0, .Lg4_z_nonneg
	nop
	addu \a0, \zero, \zero
.Lg4_z_nonneg:
	srl \a0, \a0, 0xd
	lw \v0, 100(\t1)
	slti \t3, \a0, 4096
	bne \t3, \zero, .Lg4_ot_clamped
	sll \a0, \a0, 0x2
	addiu \a0, \zero, 16380
.Lg4_ot_clamped:
	addu \t3, \v0, \a0
	sll \v0, \s0, 0x1
	andi \v0, \v0, 0x3c
	addu \t3, \t3, \v0
	addiu \t3, \t3, -32
	mfc2 \v1, \GTE_MAC0
	andi \a2, \s1, 0x20
	addiu \t2, \a2, -32
	or \v0, \a3, \v1
	or \v0, \v0, \a2
	beq \v0, \zero, .Lg4_next
	nop
	lb \v0, 920(\t1)
	addiu \a1, \a3, -1
	addiu \a0, \v1, -1
	bgez \v0, .Lg4_cull_check
	and \v1, \a1, \a0
	nor \v1, \a1, \a0
.Lg4_cull_check:
	and \v1, \v1, \t2
	bltz \v1, .Lg4_next
	nop
	lw \v0, 0(\t7)
	lw \v1, 0(\t6)
	lw \a0, 0(\t5)
	lw \a1, 0(\t4)
	sw \v0, 168(\t1)
	sw \v1, 184(\t1)
	sw \a0, 200(\t1)
	bne \a2, \zero, .Lg4_next
	sw \a1, 216(\t1)
	lb \v0, 921(\t1)
	nop
	and \v0, \s0, \v0
	bgez \v0, .Lg4_emit
	nop
	lw \v1, 116(\t1)
	lw \a0, 8(\t8)
	srl \v0, \s0, 0x4
	andi \v0, \v0, 0x3fe
	addu \v0, \v0, \v1
	lh \a3, 0(\v0)
	srl \v0, \a0, 0x0
	andi \v0, \v0, 0x3fe
	addu \v0, \v0, \v1
	lh \a2, 0(\v0)
	srl \v0, \a0, 0x9
	andi \v0, \v0, 0x3fe
	addu \v0, \v0, \v1
	lh \a1, 0(\v0)
	srl \v0, \a0, 0x12
	andi \v0, \v0, 0x3fe
	addu \v0, \v0, \v1
	lh \v0, 0(\v0)
	sh \a3, 12(\t0)
	sh \a2, 20(\t0)
	sh \a1, 36(\t0)
	sh \v0, 28(\t0)
	lw \v0, 176(\t1)
	lw \v1, 192(\t1)
	lw \a1, 208(\t1)
	lw \t2, 224(\t1)
	sw \v0, 8(\t0)
	sw \v1, 16(\t0)
	sw \a1, 32(\t0)
	sw \t2, 24(\t0)
	lw \v0, 936(\t1)
	lh \v1, 940(\t1)
	lh \a0, 942(\t1)
	sw \v0, 4(\t0)
	sh \v1, 14(\t0)
	sh \a0, 22(\t0)
	addiu \s4, \zero, 9
	sb \s4, 3(\t0)
	sll \v0, \t0, 0x8
	lwl \v1, 2(\t3)
	swl \v0, 2(\t3)
	swl \v1, 2(\t0)
	addiu \t0, \t0, 40
.Lg4_emit:
	lw \a3, 108(\t1)
	lwl \a2, 2(\t3)
	lw \v0, 12(\t8)
	lw \v1, 16(\t8)
	lw \a0, 20(\t8)
	lw \a1, 24(\t8)
	sw \v0, 4(\t0)
	sw \v1, 12(\t0)
	sw \a0, 28(\t0)
	sw \a1, 20(\t0)
	lw \v0, 176(\t1)
	lw \v1, 192(\t1)
	lw \a1, 208(\t1)
	lw \t2, 224(\t1)
	sw \v0, 8(\t0)
	sw \v1, 16(\t0)
	sw \a1, 32(\t0)
	sw \t2, 24(\t0)
	lui \v0, 0x800
	srl \a2, \a2, 0x8
	or \a2, \a2, \v0
	sll \v0, \t0, 0x8
	sw \a2, 0(\t0)
	sltu \v1, \a3, \t0
	swl \v0, 2(\t3)
	bne \v1, \zero, .Lg4_save_prim
	addiu \t0, \t0, 36
.Lg4_next:
	addiu \t8, \t8, 28
	bne \t8, \s3, .Lg4_loop
	nop
.Lg4_save_prim:
	sw \t0, 104(\t1)
/* Pass 5: clipped flat-shaded textured triangles (FT3) with 6-level affine subdivision. */
.Lft3_pass:
	lhu \v1, 12(\s2)
	lw \s0, 44(\s2)
	beq \v1, \zero, .Lft4_pass
	lui \t7, SP_BASE_HI
	addiu \v0, \zero, 1152
	sh \v0, 916(\t7)
	lw \t0, 104(\t7)
	sll \v0, \v1, 0x3
	subu \v0, \v0, \v1
	sll \v0, \v0, 0x2
	addu \v0, \s0, \v0
	sw \v0, 948(\t7)
.Lft3_loop:
	lw \v1, 112(\t7)
	lw \v0, 0(\s0)
	lw \t6, 4(\s0)
	sll \t4, \v0, 0x4
	andi \t4, \t4, 0xff0
	addu \t4, \t4, \v1
	sra \t3, \v0, 0x4
	andi \t3, \t3, 0xff0
	addu \t3, \t3, \v1
	sra \t1, \v0, 0xc
	andi \t1, \t1, 0xff0
	addu \t1, \t1, \v1
	lw \a1, 4(\t4)
	lw \a2, 4(\t3)
	lw \a3, 4(\t1)
	sw \t4, 232(\t7)
	sw \t3, 236(\t7)
	sw \t1, 240(\t7)
	swl \a1, 173(\t7)
	sb \a1, 183(\t7)
	swl \a2, 189(\t7)
	sb \a2, 199(\t7)
	swl \a3, 205(\t7)
	sb \a3, 215(\t7)
	and \v0, \a1, \a2
	and \v0, \v0, \a3
	andi \v0, \v0, 0x1f
	bne \v0, \zero, .Lft3_next
	nop
	lw \v0, 8(\t4)
	lw \v1, 8(\t3)
	lw \a0, 8(\t1)
	mtc2 \v0, \GTE_SXY0
	mtc2 \a0, \GTE_SXY1
	mtc2 \v1, \GTE_SXY2
	or \t5, \a1, \a2
	or \t5, \t5, \a3
	c2 GTE_NCLIP
	sw \v0, 176(\t7)
	sw \v1, 192(\t7)
	sw \a0, 208(\t7)
	lw \v1, 152(\t7)
	andi \v0, \t6, 0x1
	slt $at, \a1, \a2
	bne $at, \v0, .Lft3_z_v01
	addu \a0, \a1, \zero
	addu \a0, \a2, \zero
.Lft3_z_v01:
	slt $at, \a0, \a3
	bne $at, \v0, .Lft3_z_done
	sra \a0, \a0, 0x10
	sra \a0, \a3, 0x10
.Lft3_z_done:
	sllv \a0, \a0, \v1
	bgez \a0, .Lft3_z_nonneg
	nop
	addu \a0, \zero, \zero
.Lft3_z_nonneg:
	srl \a0, \a0, 0xd
	lw \v0, 100(\t7)
	slti \t2, \a0, 4096
	bne \t2, \zero, .Lft3_ot_clamped
	sll \a0, \a0, 0x2
	addiu \a0, \zero, 16380
.Lft3_ot_clamped:
	addu \t2, \v0, \a0
	sll \v0, \t6, 0x1
	andi \v0, \v0, 0x3c
	addu \t2, \t2, \v0
	addiu \t2, \t2, -32
	mfc2 \a3, \GTE_MAC0
	andi \a1, \t5, 0x20
	addiu \a0, \a1, -32
	or \v0, \a3, \a1
	beq \v0, \zero, .Lft3_next
	nop
	lb \v0, 920(\t7)
	addiu \v1, \a3, -1
	bgez \v0, .Lft3_cull_check
	nop
	subu \v1, \zero, \v1
.Lft3_cull_check:
	and \v1, \v1, \a0
	bltz \v1, .Lft3_next
	nop
	lw \v0, 0(\t4)
	lw \v1, 0(\t3)
	lw \a0, 0(\t1)
	sw \v0, 168(\t7)
	sw \v1, 184(\t7)
	bgez \a3, .Lft3_area_nonneg
	sw \a0, 200(\t7)
	subu \a3, \zero, \a3
.Lft3_area_nonneg:
	bne \a1, \zero, .Lft3_subdiv_enter
	nop
	lb \v0, 921(\t7)
	nop
	and \v0, \t6, \v0
	bgez \v0, .Lft3_subdiv_check
	slti \v0, \a3, 1153
	lw \v1, 116(\t7)
	lw \a0, 8(\s0)
	srl \v0, \t6, 0x4
	andi \v0, \v0, 0x3fe
	addu \v0, \v0, \v1
	lh \a2, 0(\v0)
	srl \v0, \a0, 0x0
	andi \v0, \v0, 0x3fe
	addu \v0, \v0, \v1
	lh \a1, 0(\v0)
	srl \v0, \a0, 0x9
	andi \v0, \v0, 0x3fe
	addu \v0, \v0, \v1
	lh \v0, 0(\v0)
	sh \a2, 12(\t0)
	sh \a1, 20(\t0)
	sh \v0, 28(\t0)
	lw \v0, 176(\t7)
	lw \v1, 192(\t7)
	lw \a0, 208(\t7)
	sw \v0, 8(\t0)
	sw \v1, 16(\t0)
	sw \a0, 24(\t0)
	lw \v0, 932(\t7)
	lh \v1, 940(\t7)
	lh \a0, 942(\t7)
	sw \v0, 4(\t0)
	sh \v1, 14(\t0)
	sh \a0, 22(\t0)
	addiu \s4, \zero, 7
	sb \s4, 3(\t0)
	sll \v0, \t0, 0x8
	lwl \v1, 2(\t2)
	swl \v0, 2(\t2)
	swl \v1, 2(\t0)
	addiu \t0, \t0, 32
	slti \v0, \a3, 1153
.Lft3_subdiv_check:
	bne \v0, \zero, .Lft3_emit
	nop
.Lft3_subdiv_enter:
	sw \t0, 104(\t7)
	sw \t2, 156(\t7)
	lw \v0, 12(\s0)
	nop
	sw \v0, 160(\t7)
	lw \a2, 16(\s0)
	lw \t1, 20(\s0)
	lw \a3, 24(\s0)
	sh \a2, 174(\t7)
	sh \t1, 190(\t7)
	sh \a3, 206(\t7)
	lw \a0, 924(\t7)
	lw \v1, 928(\t7)
	sra \v0, \t6, 0xe
	and \v0, \v0, \v1
	addu \a2, \a2, \v0
	addu \a2, \a2, \a0
	sw \t1, 164(\t7)
	swl \a2, 165(\t7)
	swc2 \GTE_SXY0, 176(\t7)
	swc2 \GTE_SXY1, 208(\t7)
	swc2 \GTE_SXY2, 192(\t7)
	lui \a2, SP_BASE_HI
	ori \a2, \a2, 0xa8
	lui \t4, SP_BASE_HI
	lw \a3, 104(\t4)
	addu \t2, \t4, \zero
	ori \t2, \t2, 0xe8
	addu \a1, \t4, \zero
	ori \a1, \a1, 0xe8
	addu \t0, \t4, \zero
	ori \t0, \t0, 0xf4
	addu \v1, \t4, \zero
	ori \v1, \v1, 0xb7
.Lft3_subdiv_reproj_loop:
	lbu \a0, 0(\v1)
	sw \a2, 0(\a1)
	andi \v0, \a0, 0x20
	beq \v0, \zero, .Lft3_subdiv_reproj_next
	addiu \a1, \a1, 4
	lwc2 \GTE_VXY0, 0(\a2)
	lwc2 \GTE_VZ0, -11(\v1)
	nop
	c2 GTE_RTPS
	cfc2 \v0, \GTE_FLAG
	swc2 \GTE_SXY2, -7(\v1)
	bltz \v0, .Lft3_subdiv_reproj_next
	andi \a0, \a0, 0x1f
	sb \a0, 0(\v1)
.Lft3_subdiv_reproj_next:
	addiu \v1, \v1, 16
	bne \a1, \t0, .Lft3_subdiv_reproj_loop
	addiu \a2, \a2, 16
	sw \a3, 904(\t4)
	sw \a3, 908(\t4)
	sll \a3, \a3, 0x8
	swl \a3, 914(\t4)
	addiu \s4, \zero, 7
	sb \s4, 915(\t4)
.Lft3_subdiv_push:
	addiu \t1, \t2, 16
	lw \a2, 0(\t2)
	lw \a3, 4(\t2)
	lw \t0, 8(\t2)
	lh \a1, 0(\a2)
	lh \v1, 0(\a3)
	lh \a0, 0(\t0)
	addu \v0, \a1, \v1
	sra \v0, \v0, 0x1
	sh \v0, 16(\t2)
	addu \v0, \v1, \a0
	sra \v0, \v0, 0x1
	sh \v0, 16(\t1)
	addu \v0, \a0, \a1
	sra \v0, \v0, 0x1
	sh \v0, 32(\t1)
	lh \a1, 2(\a2)
	lh \v1, 2(\a3)
	lh \a0, 2(\t0)
	addu \v0, \a1, \v1
	sra \v0, \v0, 0x1
	sh \v0, 2(\t1)
	addu \v0, \v1, \a0
	sra \v0, \v0, 0x1
	sh \v0, 18(\t1)
	addu \v0, \a0, \a1
	sra \v0, \v0, 0x1
	sh \v0, 34(\t1)
	lh \a1, 4(\a2)
	lh \v1, 4(\a3)
	lh \a0, 4(\t0)
	addu \v0, \a1, \v1
	sra \v0, \v0, 0x1
	sh \v0, 4(\t1)
	addu \v0, \v1, \a0
	sra \v0, \v0, 0x1
	sh \v0, 20(\t1)
	addu \v0, \a0, \a1
	sra \v0, \v0, 0x1
	sh \v0, 36(\t1)
	lwc2 \GTE_VXY0, 0(\t1)
	lwc2 \GTE_VZ0, 4(\t1)
	addiu \t3, \t1, 48
	c2 GTE_RTPS
	lbu \a1, 6(\a2)
	lbu \v1, 6(\a3)
	lbu \a0, 6(\t0)
	addu \v0, \a1, \v1
	sra \v0, \v0, 0x1
	sb \v0, 6(\t1)
	addu \v0, \v1, \a0
	sra \v0, \v0, 0x1
	sb \v0, 22(\t1)
	addu \v0, \a0, \a1
	sra \v0, \v0, 0x1
	sb \v0, 38(\t1)
	lbu \a1, 7(\a2)
	lbu \v1, 7(\a3)
	lbu \a0, 7(\t0)
	addu \v0, \a1, \v1
	sra \v0, \v0, 0x1
	sb \v0, 7(\t1)
	addu \v0, \v1, \a0
	sra \v0, \v0, 0x1
	sb \v0, 23(\t1)
	addu \v0, \a0, \a1
	sra \v0, \v0, 0x1
	sb \v0, 39(\t1)
	lhu \t0, 98(\t4)
	lhu \v0, 94(\t4)
	lhu \v1, 96(\t4)
	addiu \a3, \v0, -1
	addiu \v1, \v1, -1
.Lft3_subdiv_proj_loop:
	cfc2 \a2, \GTE_FLAG
	lwc2 \GTE_VXY0, 16(\t1)
	lwc2 \GTE_VZ0, 20(\t1)
	swc2 \GTE_SXY2, 8(\t1)
	mfc2 \v0, \GTE_IR3
	c2 GTE_RTPS
	slt \a0, \v0, \t0
	lh \v0, 8(\t1)
	lh \a1, 10(\t1)
	bgez \v0, .Lft3_subdiv_x_nonneg
	nop
	ori \a0, \a0, 0x2
.Lft3_subdiv_x_nonneg:
	slt \v0, \a3, \v0
	sll \v0, \v0, 0x2
	bgez \a1, .Lft3_subdiv_y_nonneg
	or \a0, \a0, \v0
	ori \a0, \a0, 0x8
.Lft3_subdiv_y_nonneg:
	slt \v0, \v1, \a1
	sll \v0, \v0, 0x4
	bgez \a2, .Lft3_subdiv_flag_ok
	or \a0, \a0, \v0
	ori \a0, \a0, 0x20
.Lft3_subdiv_flag_ok:
	addiu \t1, \t1, 16
	bne \t1, \t3, .Lft3_subdiv_proj_loop
	sb \a0, -1(\t1)
	lw \a1, 104(\t4)
	lw \t9, 160(\t4)
	lwl \t6, 165(\t4)
	lw \t5, 164(\t4)
	lui \t8, 0x7900
	addiu \t1, \zero, 2
	addiu \t3, \t2, 8
.Lft3_subdiv_seam_loop:
	bne \t1, \zero, .Lft3_subdiv_seam_wrap
	addiu \v1, \t1, -1
	addiu \v1, \zero, 2
.Lft3_subdiv_seam_wrap:
	sll \v0, \v1, 0x4
	addiu \v0, \v0, 16
	addu \t0, \t2, \v0
	sll \v0, \v1, 0x2
	addu \v0, \t2, \v0
	lw \a2, 0(\t3)
	lw \a3, 0(\v0)
	lbu \v1, 15(\t0)
	lbu \v0, 15(\a2)
	lbu \a0, 15(\a3)
	or \v0, \v0, \v1
	or \v0, \v0, \a0
	andi \v0, \v0, 0x20
	bne \v0, \zero, .Lft3_subdiv_seam_next
	addiu \v1, \a1, 32
	lwc2 \GTE_SXY0, 8(\a2)
	lwc2 \GTE_SXY1, 8(\t0)
	lwc2 \GTE_SXY2, 8(\a3)
	swc2 \GTE_SXY0, 8(\a1)
	swc2 \GTE_SXY1, 16(\a1)
	c2 GTE_NCLIP
	lwr \t6, 6(\a2)
	lwr \t5, 6(\t0)
	sw \t6, 12(\a1)
	lwr \v0, 6(\a3)
	sw \t5, 20(\a1)
	subu \v1, \v1, \t8
	sw \v0, 28(\a1)
	sw \v1, 0(\a1)
	mfc2 \v0, \GTE_MAC0
	swc2 \GTE_SXY2, 24(\a1)
	beq \v0, \zero, .Lft3_subdiv_seam_next
	sw \t9, 4(\a1)
	sw \a1, 908(\t4)
	addiu \a1, \a1, 32
.Lft3_subdiv_seam_next:
	addiu \t3, \t3, -4
	addiu \t1, \t1, -1
	bgez \t1, .Lft3_subdiv_seam_loop
	sw \a1, 104(\t4)
	lw \v1, 104(\t4)
	lw \v0, 108(\t4)
	lw \a0, 904(\t4)
	sltu \v0, \v0, \v1
	beq \v0, \zero, .Lft3_subdiv_child_init
	addiu \a2, \zero, 3
	j .Lft3_subdiv_done
	sw \a0, 104(\t4)
.Lft3_subdiv_push_child:
	sb \a2, 28(\t2)
	addiu \t2, \t2, 96
	sw \t3, 0(\t2)
	sw \t1, 4(\t2)
	j .Lft3_subdiv_push
	sw \a3, 8(\t2)
.Lft3_subdiv_child_init:
	addiu \v0, \zero, 3
.Lft3_subdiv_child_loop:
	bne \a2, \v0, .Lft3_subdiv_child_corner
	sll \v0, \a2, 0x2
	addiu \t3, \t2, 16
	addiu \t1, \t2, 32
	j .Lft3_subdiv_child_clip
	addiu \a3, \t2, 48
.Lft3_subdiv_child_corner:
	addu \v0, \t2, \v0
	lw \t3, 0(\v0)
	sll \v0, \a2, 0x4
	addiu \v0, \v0, 16
	addu \t1, \t2, \v0
	beq \a2, \zero, .Lft3_subdiv_child_wrap
	addiu \v1, \t2, 16
	addiu \v0, \a2, -1
	sll \v0, \v0, 0x4
	j .Lft3_subdiv_child_v2
	addu \v0, \v1, \v0
.Lft3_subdiv_child_wrap:
	addiu \v0, \t2, 48
.Lft3_subdiv_child_v2:
	addu \a3, \v0, \zero
.Lft3_subdiv_child_clip:
	lbu \a1, 15(\t3)
	lbu \v1, 15(\t1)
	lbu \a0, 15(\a3)
	and \v0, \a1, \v1
	and \v0, \v0, \a0
	andi \v0, \v0, 0x1f
	bne \v0, \zero, .Lft3_subdiv_child_dec
	or \v0, \a1, \v1
	or \v0, \v0, \a0
	andi \v0, \v0, 0x20
	bne \v0, \zero, .Lft3_subdiv_child_recurse
	addiu \v0, \t4, 808
	lw \a0, 104(\t4)
	lwc2 \GTE_SXY0, 8(\t3)
	lwc2 \GTE_SXY1, 8(\t1)
	lwc2 \GTE_SXY2, 8(\a3)
	swc2 \GTE_SXY0, 8(\a0)
	swc2 \GTE_SXY1, 16(\a0)
	c2 GTE_NCLIP
	lw \t5, 160(\t4)
	addiu \v0, \a0, 32
	lui \v1, 0x7900
	subu \v0, \v0, \v1
	sw \v0, 0(\a0)
	lhu \t0, 916(\t4)
	lwl \a1, 165(\t4)
	lwr \a1, 6(\t3)
	mfc2 \v0, \GTE_MAC0
	lw \v1, 164(\t4)
	bgez \v0, .Lft3_subdiv_child_abs_area
	swc2 \GTE_SXY2, 24(\a0)
	subu \v0, \zero, \v0
.Lft3_subdiv_child_abs_area:
	sltu \v0, \t0, \v0
	sw \t5, 4(\a0)
	bne \v0, \zero, .Lft3_subdiv_child_recurse
	addiu \v0, \t4, 808
	lwr \v1, 6(\t1)
	sw \a1, 12(\a0)
	lwr \v0, 6(\a3)
	sw \v1, 20(\a0)
	sw \v0, 28(\a0)
	sw \a0, 908(\t4)
	addiu \a0, \a0, 32
	sw \a0, 104(\t4)
	j .Lft3_subdiv_child_next
	addiu \a2, \a2, -1
.Lft3_subdiv_child_recurse:
	bne \t2, \v0, .Lft3_subdiv_push_child
	nop
.Lft3_subdiv_child_dec:
	addiu \a2, \a2, -1
.Lft3_subdiv_child_next:
	bgez \a2, .Lft3_subdiv_child_loop
	addiu \v0, \zero, 3
	addiu \v0, \t4, 232
	beq \t2, \v0, .Lft3_subdiv_finish
	nop
	lbu \a2, -68(\t2)
	j .Lft3_subdiv_child_dec
	addiu \t2, \t2, -96
.Lft3_subdiv_finish:
	lw \a2, 104(\t4)
	lw \v0, 108(\t4)
	lw \v1, 904(\t4)
	sltu \v0, \v0, \a2
	beq \v0, \zero, .Lft3_subdiv_splice
	nop
	j .Lft3_subdiv_done
	sw \v1, 104(\t4)
.Lft3_subdiv_splice:
	lw \a0, 156(\t4)
	beq \a2, \v1, .Lft3_subdiv_done
	sll \a1, \v1, 0x8
	lw \v1, 908(\t4)
	lwl \v0, 2(\a0)
	swl \a1, 2(\a0)
	swl \v0, 2(\v1)
.Lft3_subdiv_done:
	lw \t0, 104(\t7)
	lw \t3, 108(\t7)
	nop
	sltu \v0, \t0, \t3
	bne \v0, \zero, .Lft3_next
	nop
	j .Lft4_pass
	sw \t0, 104(\t7)
.Lft3_emit:
	lw \t3, 108(\t7)
	lwl \a1, 2(\t2)
	lw \v0, 12(\s0)
	nop
	sw \v0, 4(\t0)
	lw \a2, 16(\s0)
	lw \t1, 20(\s0)
	lw \a3, 24(\s0)
	lw \a0, 924(\t7)
	lw \v1, 928(\t7)
	sra \v0, \t6, 0xe
	and \v0, \v0, \v1
	addu \a2, \a2, \v0
	addu \a2, \a2, \a0
	sw \a2, 12(\t0)
	sw \t1, 20(\t0)
	sw \a3, 28(\t0)
	lw \v0, 176(\t7)
	lw \v1, 192(\t7)
	lw \a0, 208(\t7)
	sw \v0, 8(\t0)
	sw \v1, 16(\t0)
	sw \a0, 24(\t0)
	lui \v0, 0x700
	srl \a1, \a1, 0x8
	or \a1, \a1, \v0
	sll \v0, \t0, 0x8
	sw \a1, 0(\t0)
	sltu \v1, \t3, \t0
	swl \v0, 2(\t2)
	bne \v1, \zero, .Lft3_save_prim
	addiu \t0, \t0, 32
.Lft3_next:
	lw \v0, 948(\t7)
	addiu \s0, \s0, 28
	bne \s0, \v0, .Lft3_loop
	nop
.Lft3_save_prim:
	sw \t0, 104(\t7)
/* Pass 6: clipped flat-shaded textured quads (FT4) with 6-level affine subdivision. */
.Lft4_pass:
	lhu \v1, 14(\s2)
	lw \t9, 48(\s2)
	beq \v1, \zero, .Lgt3_pass
	lui \t8, SP_BASE_HI
	addiu \v0, \zero, 2048
	sh \v0, 916(\t8)
	lw \t0, 104(\t8)
	sll \v0, \v1, 0x3
	subu \v0, \v0, \v1
	sll \v0, \v0, 0x2
	addu \v0, \t9, \v0
	sw \v0, 948(\t8)
.Lft4_loop:
	lw \v1, 112(\t8)
	lw \v0, 0(\t9)
	lw \s0, 4(\t9)
	sll \t7, \v0, 0x4
	andi \t7, \t7, 0xff0
	addu \t7, \t7, \v1
	sra \t6, \v0, 0x4
	andi \t6, \t6, 0xff0
	addu \t6, \t6, \v1
	sra \t5, \v0, 0xc
	andi \t5, \t5, 0xff0
	addu \t5, \t5, \v1
	sra \t4, \v0, 0x14
	andi \t4, \t4, 0xff0
	addu \t4, \t4, \v1
	lw \a0, 4(\t7)
	lw \a1, 4(\t6)
	lw \t1, 4(\t5)
	lw \t2, 4(\t4)
	sw \t7, 232(\t8)
	sw \t6, 328(\t8)
	sw \t5, 424(\t8)
	sw \t4, 520(\t8)
	swl \a0, 173(\t8)
	sb \a0, 183(\t8)
	swl \a1, 189(\t8)
	sb \a1, 199(\t8)
	swl \t1, 205(\t8)
	sb \t1, 215(\t8)
	swl \t2, 221(\t8)
	sb \t2, 231(\t8)
	and \v1, \a0, \a1
	and \v0, \t1, \t2
	and \v0, \v1, \v0
	andi \v0, \v0, 0x1f
	bne \v0, \zero, .Lft4_next
	nop
	or \v1, \a0, \a1
	or \v0, \t1, \t2
	or \t3, \v1, \v0
	lw \v0, 8(\t7)
	lw \v1, 8(\t6)
	lw \a2, 8(\t5)
	lw \a3, 8(\t4)
	mtc2 \v1, \GTE_SXY0
	mtc2 \a2, \GTE_SXY1
	mtc2 \v0, \GTE_SXY2
	sw \v0, 176(\t8)
	sw \v1, 192(\t8)
	c2 GTE_NCLIP
	lw \v1, 152(\t8)
	andi \v0, \s0, 0x1
	slt $at, \a0, \a1
	bne $at, \v0, .Lft4_z_v01
	addu \a0, \a0, \zero
	addu \a0, \a1, \zero
.Lft4_z_v01:
	slt $at, \a0, \t1
	bne $at, \v0, .Lft4_z_v02
	nop
	addu \a0, \t1, \zero
.Lft4_z_v02:
	mfc2 \t1, \GTE_MAC0
	mtc2 \a3, \GTE_SXYP
	subu \t1, \zero, \t1
	sw \a2, 208(\t8)
	sw \a3, 224(\t8)
	c2 GTE_NCLIP
	slt $at, \a0, \t2
	bne $at, \v0, .Lft4_z_done
	sra \a0, \a0, 0x10
	sra \a0, \t2, 0x10
.Lft4_z_done:
	sllv \a0, \a0, \v1
	bgez \a0, .Lft4_z_nonneg
	nop
	addu \a0, \zero, \zero
.Lft4_z_nonneg:
	srl \a0, \a0, 0xd
	lw \v0, 100(\t8)
	slti \t2, \a0, 4096
	bne \t2, \zero, .Lft4_ot_clamped
	sll \a0, \a0, 0x2
	addiu \a0, \zero, 16380
.Lft4_ot_clamped:
	addu \t2, \v0, \a0
	sll \v0, \s0, 0x1
	andi \v0, \v0, 0x3c
	addu \t2, \t2, \v0
	addiu \t2, \t2, -32
	mfc2 \a2, \GTE_MAC0
	andi \a3, \t3, 0x20
	addiu \t3, \a3, -32
	or \v0, \t1, \a2
	or \v0, \v0, \a3
	beq \v0, \zero, .Lft4_next
	nop
	lb \v0, 920(\t8)
	addiu \a1, \t1, -1
	addiu \a0, \a2, -1
	bgez \v0, .Lft4_cull_check
	and \v1, \a1, \a0
	nor \v1, \a1, \a0
.Lft4_cull_check:
	and \v1, \v1, \t3
	bltz \v1, .Lft4_next
	nop
	addu \t1, \t1, \a2
	bgez \t1, .Lft4_area_nonneg
	nop
	subu \t1, \zero, \t1
.Lft4_area_nonneg:
	lw \v0, 0(\t7)
	lw \v1, 0(\t6)
	lw \a0, 0(\t5)
	lw \a1, 0(\t4)
	sw \v0, 168(\t8)
	sw \v1, 184(\t8)
	sw \a0, 200(\t8)
	bne \a3, \zero, .Lft4_subdiv_enter
	sw \a1, 216(\t8)
	lb \v0, 921(\t8)
	nop
	and \v0, \s0, \v0
	bgez \v0, .Lft4_subdiv_check
	slti \v0, \t1, 2049
	lw \v1, 116(\t8)
	lw \a0, 8(\t9)
	srl \v0, \s0, 0x4
	andi \v0, \v0, 0x3fe
	addu \v0, \v0, \v1
	lh \a3, 0(\v0)
	srl \v0, \a0, 0x0
	andi \v0, \v0, 0x3fe
	addu \v0, \v0, \v1
	lh \a2, 0(\v0)
	srl \v0, \a0, 0x9
	andi \v0, \v0, 0x3fe
	addu \v0, \v0, \v1
	lh \a1, 0(\v0)
	srl \v0, \a0, 0x12
	andi \v0, \v0, 0x3fe
	addu \v0, \v0, \v1
	lh \v0, 0(\v0)
	sh \a3, 12(\t0)
	sh \a2, 20(\t0)
	sh \a1, 36(\t0)
	sh \v0, 28(\t0)
	lw \v0, 176(\t8)
	lw \v1, 192(\t8)
	lw \a2, 208(\t8)
	lw \a3, 224(\t8)
	sw \v0, 8(\t0)
	sw \v1, 16(\t0)
	sw \a2, 32(\t0)
	sw \a3, 24(\t0)
	lw \v0, 936(\t8)
	lh \v1, 940(\t8)
	lh \a0, 942(\t8)
	sw \v0, 4(\t0)
	sh \v1, 14(\t0)
	sh \a0, 22(\t0)
	addiu \s4, \zero, 9
	sb \s4, 3(\t0)
	sll \v0, \t0, 0x8
	lwl \v1, 2(\t2)
	swl \v0, 2(\t2)
	swl \v1, 2(\t0)
	addiu \t0, \t0, 40
	slti \v0, \t1, 2049
.Lft4_subdiv_check:
	bne \v0, \zero, .Lft4_emit
	nop
.Lft4_subdiv_enter:
	sw \t0, 104(\t8)
	sw \t2, 156(\t8)
	lw \v0, 12(\t9)
	nop
	sw \v0, 160(\t8)
	lw \a2, 16(\t9)
	lw \t1, 20(\t9)
	lw \a3, 24(\t9)
	lw \a0, 924(\t8)
	lw \v1, 928(\t8)
	sra \v0, \s0, 0xe
	and \v0, \v0, \v1
	addu \a2, \a2, \v0
	addu \a2, \a2, \a0
	sw \t1, 164(\t8)
	swl \a2, 165(\t8)
	srl \v0, \a3, 0x10
	sh \a2, 174(\t8)
	sh \t1, 190(\t8)
	sh \a3, 206(\t8)
	sh \v0, 222(\t8)
	lui \a2, SP_BASE_HI
	ori \a2, \a2, 0xa8
	lui \t6, SP_BASE_HI
	lw \a3, 104(\t6)
	addu \t5, \t6, \zero
	ori \t5, \t5, 0xe8
	addu \a1, \t6, \zero
	ori \a1, \a1, 0xe8
	addu \t0, \t6, \zero
	ori \t0, \t0, 0xf8
	addu \v1, \t6, \zero
	ori \v1, \v1, 0xb7
.Lft4_subdiv_reproj_loop:
	lbu \a0, 0(\v1)
	sw \a2, 0(\a1)
	andi \v0, \a0, 0x20
	beq \v0, \zero, .Lft4_subdiv_reproj_next
	addiu \a1, \a1, 4
	lwc2 \GTE_VXY0, 0(\a2)
	lwc2 \GTE_VZ0, -11(\v1)
	nop
	c2 GTE_RTPS
	cfc2 \v0, \GTE_FLAG
	swc2 \GTE_SXY2, -7(\v1)
	bltz \v0, .Lft4_subdiv_reproj_next
	andi \a0, \a0, 0x1f
	sb \a0, 0(\v1)
.Lft4_subdiv_reproj_next:
	addiu \v1, \v1, 16
	bne \a1, \t0, .Lft4_subdiv_reproj_loop
	addiu \a2, \a2, 16
	sw \a3, 904(\t6)
	sw \a3, 908(\t6)
	sll \a3, \a3, 0x8
	swl \a3, 914(\t6)
	addiu \s4, \zero, 9
	sb \s4, 915(\t6)
.Lft4_subdiv_push:
	addiu \t4, \t5, 16
	lw \t0, 0(\t5)
	lw \t1, 4(\t5)
	lw \t2, 8(\t5)
	lw \t3, 12(\t5)
	lh \a2, 0(\t0)
	lh \v1, 0(\t1)
	lh \a1, 0(\t2)
	addu \a3, \a2, \v1
	sra \v0, \a3, 0x1
	sh \v0, 16(\t4)
	lh \a0, 0(\t3)
	addu \v0, \v1, \a1
	sra \v0, \v0, 0x1
	sh \v0, 32(\t4)
	addu \v1, \a1, \a0
	sra \v0, \v1, 0x1
	sh \v0, 48(\t4)
	addu \v0, \a0, \a2
	sra \v0, \v0, 0x1
	sh \v0, 64(\t4)
	addu \v0, \a3, \v1
	sra \v0, \v0, 0x2
	sh \v0, 16(\t5)
	lh \a2, 2(\t0)
	lh \v1, 2(\t1)
	lh \a1, 2(\t2)
	addu \a3, \a2, \v1
	sra \v0, \a3, 0x1
	sh \v0, 18(\t4)
	lh \a0, 2(\t3)
	addu \v0, \v1, \a1
	sra \v0, \v0, 0x1
	sh \v0, 34(\t4)
	addu \v1, \a1, \a0
	sra \v0, \v1, 0x1
	sh \v0, 50(\t4)
	addu \v0, \a0, \a2
	sra \v0, \v0, 0x1
	sh \v0, 66(\t4)
	addu \v0, \a3, \v1
	sra \v0, \v0, 0x2
	sh \v0, 2(\t4)
	lh \a2, 4(\t0)
	lh \v1, 4(\t1)
	lh \a1, 4(\t2)
	addu \a3, \a2, \v1
	sra \v0, \a3, 0x1
	sh \v0, 20(\t4)
	lh \a0, 4(\t3)
	addu \v0, \v1, \a1
	sra \v0, \v0, 0x1
	sh \v0, 36(\t4)
	addu \v1, \a1, \a0
	sra \v0, \v1, 0x1
	sh \v0, 52(\t4)
	addu \v0, \a0, \a2
	sra \v0, \v0, 0x1
	sh \v0, 68(\t4)
	addu \v0, \a3, \v1
	sra \v0, \v0, 0x2
	sh \v0, 4(\t4)
	lwc2 \GTE_VXY0, 0(\t4)
	lwc2 \GTE_VZ0, 4(\t4)
	addiu \t7, \t4, 80
	c2 GTE_RTPS
	lbu \a2, 6(\t0)
	lbu \v1, 6(\t1)
	lbu \a1, 6(\t2)
	addu \a3, \a2, \v1
	sra \v0, \a3, 0x1
	sb \v0, 22(\t4)
	lbu \a0, 6(\t3)
	addu \v0, \v1, \a1
	sra \v0, \v0, 0x1
	sb \v0, 38(\t4)
	addu \v1, \a1, \a0
	sra \v0, \v1, 0x1
	sb \v0, 54(\t4)
	addu \v0, \a0, \a2
	sra \v0, \v0, 0x1
	sb \v0, 70(\t4)
	addu \v0, \a3, \v1
	sra \v0, \v0, 0x2
	sb \v0, 6(\t4)
	lbu \a2, 7(\t0)
	lbu \v1, 7(\t1)
	lbu \a1, 7(\t2)
	addu \a3, \a2, \v1
	sra \v0, \a3, 0x1
	sb \v0, 23(\t4)
	lbu \a0, 7(\t3)
	addu \v0, \v1, \a1
	sra \v0, \v0, 0x1
	sb \v0, 39(\t4)
	addu \v1, \a1, \a0
	sra \v0, \v1, 0x1
	sb \v0, 55(\t4)
	addu \v0, \a0, \a2
	sra \v0, \v0, 0x1
	sb \v0, 71(\t4)
	addu \v0, \a3, \v1
	sra \v0, \v0, 0x2
	sb \v0, 7(\t4)
	lhu \t0, 98(\t6)
	lhu \v0, 94(\t6)
	lhu \v1, 96(\t6)
	addiu \a3, \v0, -1
	addiu \v1, \v1, -1
.Lft4_subdiv_proj_loop:
	cfc2 \a2, \GTE_FLAG
	lwc2 \GTE_VXY0, 16(\t4)
	lwc2 \GTE_VZ0, 20(\t4)
	swc2 \GTE_SXY2, 8(\t4)
	mfc2 \v0, \GTE_IR3
	c2 GTE_RTPS
	slt \a0, \v0, \t0
	lh \v0, 8(\t4)
	lh \a1, 10(\t4)
	bgez \v0, .Lft4_subdiv_x_nonneg
	nop
	ori \a0, \a0, 0x2
.Lft4_subdiv_x_nonneg:
	slt \v0, \a3, \v0
	sll \v0, \v0, 0x2
	bgez \a1, .Lft4_subdiv_y_nonneg
	or \a0, \a0, \v0
	ori \a0, \a0, 0x8
.Lft4_subdiv_y_nonneg:
	slt \v0, \v1, \a1
	sll \v0, \v0, 0x4
	bgez \a2, .Lft4_subdiv_flag_ok
	or \a0, \a0, \v0
	ori \a0, \a0, 0x20
.Lft4_subdiv_flag_ok:
	addiu \t4, \t4, 16
	bne \t4, \t7, .Lft4_subdiv_proj_loop
	sb \a0, -1(\t4)
	lw \a1, 104(\t6)
	lw \t7, 160(\t6)
	lwl \t4, 165(\t6)
	lw \t3, 164(\t6)
	lui \s0, 0x7900
	lui \v0, 0xf800
	addu \t7, \t7, \v0
	addiu \t1, \zero, 3
	addiu \t2, \t5, 12
	addiu \v1, \t1, -1
.Lft4_subdiv_seam_loop:
	andi \v1, \v1, 0x3
	sll \v0, \v1, 0x4
	addiu \v0, \v0, 32
	addu \t0, \t5, \v0
	sll \v1, \v1, 0x2
	addu \v1, \t5, \v1
	lw \a2, 0(\t2)
	lw \a3, 0(\v1)
	lbu \v1, 15(\t0)
	lbu \v0, 15(\a2)
	lbu \a0, 15(\a3)
	or \v0, \v0, \v1
	or \v0, \v0, \a0
	andi \v0, \v0, 0x20
	bne \v0, \zero, .Lft4_subdiv_seam_next
	addiu \v1, \a1, 32
	lwc2 \GTE_SXY0, 8(\a2)
	lwc2 \GTE_SXY1, 8(\t0)
	lwc2 \GTE_SXY2, 8(\a3)
	swc2 \GTE_SXY0, 8(\a1)
	swc2 \GTE_SXY1, 16(\a1)
	c2 GTE_NCLIP
	lwr \t4, 6(\a2)
	lwr \t3, 6(\t0)
	sw \t4, 12(\a1)
	lwr \v0, 6(\a3)
	sw \t3, 20(\a1)
	subu \v1, \v1, \s0
	sw \v0, 28(\a1)
	sw \v1, 0(\a1)
	mfc2 \v0, \GTE_MAC0
	swc2 \GTE_SXY2, 24(\a1)
	beq \v0, \zero, .Lft4_subdiv_seam_next
	sw \t7, 4(\a1)
	sw \a1, 908(\t6)
	addiu \a1, \a1, 32
.Lft4_subdiv_seam_next:
	addiu \t2, \t2, -4
	addiu \t1, \t1, -1
	sw \a1, 104(\t6)
	bgez \t1, .Lft4_subdiv_seam_loop
	addiu \v1, \t1, -1
	lw \v1, 104(\t6)
	lw \v0, 108(\t6)
	lw \a0, 904(\t6)
	sltu \v0, \v0, \v1
	beq \v0, \zero, .Lft4_subdiv_child_init
	addiu \a3, \zero, 3
	j .Lft4_subdiv_done
	sw \a0, 104(\t6)
.Lft4_subdiv_push_even:
	sw \t1, 0(\t5)
	sw \t2, 4(\t5)
	sw \t3, 8(\t5)
	j .Lft4_subdiv_push
	sw \t0, 12(\t5)
.Lft4_subdiv_child_init:
	addiu \v0, \a3, -1
.Lft4_subdiv_child_loop:
	andi \a0, \v0, 0x3
	sll \v1, \a3, 0x2
	addu \v1, \t5, \v1
	sll \v0, \a3, 0x4
	addiu \v0, \v0, 32
	addu \t2, \t5, \v0
	addiu \t3, \t5, 16
	sll \v0, \a0, 0x4
	addiu \v0, \v0, 32
	addu \t0, \t5, \v0
	lw \t1, 0(\v1)
	lbu \a1, 15(\t2)
	lbu \v1, 15(\t3)
	lbu \a2, 15(\t1)
	lbu \a0, 15(\t0)
	and \v0, \a2, \a1
	and \v0, \v0, \v1
	and \v0, \v0, \a0
	andi \v0, \v0, 0x1f
	bne \v0, \zero, .Lft4_subdiv_child_dec
	or \v0, \a2, \a1
	or \v0, \v0, \v1
	or \v0, \v0, \a0
	andi \v0, \v0, 0x20
	bne \v0, \zero, .Lft4_subdiv_child_recurse
	addiu \v0, \t6, 808
	lw \a2, 104(\t6)
	lwc2 \GTE_SXY0, 8(\t2)
	lwc2 \GTE_SXY1, 8(\t1)
	lwc2 \GTE_SXY2, 8(\t3)
	swc2 \GTE_SXY0, 16(\a2)
	swc2 \GTE_SXY1, 8(\a2)
	c2 GTE_NCLIP
	lw \v1, 160(\t6)
	addiu \v0, \a2, 40
	lui \a0, 0x7700
	subu \v0, \v0, \a0
	sw \v0, 0(\a2)
	sw \v1, 4(\a2)
	lhu \t4, 916(\t6)
	mfc2 \a1, \GTE_MAC0
	lwc2 \GTE_SXY0, 8(\t0)
	lwl \v0, 165(\t6)
	lw \v1, 164(\t6)
	c2 GTE_NCLIP
	lwr \v0, 6(\t1)
	lwr \v1, 6(\t2)
	sw \v0, 12(\a2)
	lwr \a0, 6(\t3)
	sw \v1, 20(\a2)
	lwr \v0, 6(\t0)
	sw \a0, 36(\a2)
	sw \v0, 28(\a2)
	mfc2 \v0, \GTE_MAC0
	swc2 \GTE_SXY0, 24(\a2)
	subu \v0, \a1, \v0
	bgez \v0, .Lft4_subdiv_child_abs_area
	swc2 \GTE_SXY2, 32(\a2)
	subu \v0, \zero, \v0
.Lft4_subdiv_child_abs_area:
	sltu \v0, \t4, \v0
	bne \v0, \zero, .Lft4_subdiv_child_recurse
	addiu \v0, \t6, 808
	sw \a2, 908(\t6)
	addiu \a2, \a2, 40
	sw \a2, 104(\t6)
	j .Lft4_subdiv_child_next
	addiu \a3, \a3, -1
.Lft4_subdiv_child_recurse:
	beq \t5, \v0, .Lft4_subdiv_child_dec
	andi \a0, \a3, 0x1
	sb \a3, 28(\t5)
	beq \a0, \zero, .Lft4_subdiv_push_even
	addiu \t5, \t5, 96
	sw \t0, 0(\t5)
	sw \t1, 4(\t5)
	sw \t2, 8(\t5)
	j .Lft4_subdiv_push
	sw \t3, 12(\t5)
.Lft4_subdiv_child_dec:
	addiu \a3, \a3, -1
.Lft4_subdiv_child_next:
	bgez \a3, .Lft4_subdiv_child_loop
	addiu \v0, \a3, -1
	addiu \v0, \t6, 232
	beq \t5, \v0, .Lft4_subdiv_finish
	nop
	lbu \a3, -68(\t5)
	j .Lft4_subdiv_child_dec
	addiu \t5, \t5, -96
.Lft4_subdiv_finish:
	lw \a2, 104(\t6)
	lw \v0, 108(\t6)
	lw \v1, 904(\t6)
	sltu \v0, \v0, \a2
	beq \v0, \zero, .Lft4_subdiv_splice
	nop
	j .Lft4_subdiv_done
	sw \v1, 104(\t6)
.Lft4_subdiv_splice:
	lw \a0, 156(\t6)
	beq \a2, \v1, .Lft4_subdiv_done
	sll \a1, \v1, 0x8
	lw \v1, 908(\t6)
	lwl \v0, 2(\a0)
	swl \a1, 2(\a0)
	swl \v0, 2(\v1)
.Lft4_subdiv_done:
	lw \t0, 104(\t8)
	lw \t3, 108(\t8)
	nop
	sltu \v0, \t0, \t3
	bne \v0, \zero, .Lft4_next
	nop
	j .Lgt3_pass
	sw \t0, 104(\t8)
.Lft4_emit:
	lw \t3, 108(\t8)
	lwl \a1, 2(\t2)
	lw \v0, 12(\t9)
	nop
	sw \v0, 4(\t0)
	lw \a2, 16(\t9)
	lw \t1, 20(\t9)
	lw \a3, 24(\t9)
	lw \a0, 924(\t8)
	lw \v1, 928(\t8)
	sra \v0, \s0, 0xe
	and \v0, \v0, \v1
	addu \a2, \a2, \v0
	addu \a2, \a2, \a0
	sw \a2, 12(\t0)
	sw \t1, 20(\t0)
	sw \a3, 36(\t0)
	swl \a3, 29(\t0)
	lw \v0, 176(\t8)
	lw \v1, 192(\t8)
	lw \a2, 208(\t8)
	lw \a3, 224(\t8)
	sw \v0, 8(\t0)
	sw \v1, 16(\t0)
	sw \a2, 32(\t0)
	sw \a3, 24(\t0)
	lui \v0, 0x900
	srl \a1, \a1, 0x8
	or \a1, \a1, \v0
	sll \v0, \t0, 0x8
	sw \a1, 0(\t0)
	sltu \v1, \t3, \t0
	swl \v0, 2(\t2)
	bne \v1, \zero, .Lft4_save_prim
	addiu \t0, \t0, 40
.Lft4_next:
	lw \v0, 948(\t8)
	addiu \t9, \t9, 28
	bne \t9, \v0, .Lft4_loop
	nop
.Lft4_save_prim:
	sw \t0, 104(\t8)
/* Pass 7: clipped Gouraud-shaded textured triangles (GT3) with 6-level affine subdivision. */
.Lgt3_pass:
	lhu \v1, 16(\s2)
	lw \t8, 52(\s2)
	beq \v1, \zero, .Lgt4_pass
	lui \t7, SP_BASE_HI
	addiu \v0, \zero, 1152
	sh \v0, 916(\t7)
	lw \a3, 104(\t7)
	sll \v0, \v1, 0x3
	addu \v0, \v0, \v1
	sll \v0, \v0, 0x2
	addu \v0, \t8, \v0
	sw \v0, 948(\t7)
.Lgt3_loop:
	lw \v1, 112(\t7)
	lw \v0, 0(\t8)
	lw \t6, 4(\t8)
	sll \t4, \v0, 0x4
	andi \t4, \t4, 0xff0
	addu \t4, \t4, \v1
	sra \t3, \v0, 0x4
	andi \t3, \t3, 0xff0
	addu \t3, \t3, \v1
	sra \t1, \v0, 0xc
	andi \t1, \t1, 0xff0
	addu \t1, \t1, \v1
	lw \a1, 4(\t4)
	lw \a2, 4(\t3)
	lw \t0, 4(\t1)
	sw \t4, 232(\t7)
	sw \t3, 236(\t7)
	sw \t1, 240(\t7)
	swl \a1, 173(\t7)
	sb \a1, 183(\t7)
	swl \a2, 189(\t7)
	sb \a2, 199(\t7)
	swl \t0, 205(\t7)
	sb \t0, 215(\t7)
	and \v0, \a1, \a2
	and \v0, \v0, \t0
	andi \v0, \v0, 0x1f
	bne \v0, \zero, .Lgt3_next
	nop
	lw \v0, 8(\t4)
	lw \v1, 8(\t3)
	lw \a0, 8(\t1)
	mtc2 \v0, \GTE_SXY0
	mtc2 \a0, \GTE_SXY1
	mtc2 \v1, \GTE_SXY2
	or \t5, \a1, \a2
	or \t5, \t5, \t0
	c2 GTE_NCLIP
	sw \v0, 176(\t7)
	sw \v1, 192(\t7)
	sw \a0, 208(\t7)
	lw \v1, 152(\t7)
	andi \v0, \t6, 0x1
	slt $at, \a1, \a2
	bne $at, \v0, .Lgt3_z_v01
	addu \a0, \a1, \zero
	addu \a0, \a2, \zero
.Lgt3_z_v01:
	slt $at, \a0, \t0
	bne $at, \v0, .Lgt3_z_done
	sra \a0, \a0, 0x10
	sra \a0, \t0, 0x10
.Lgt3_z_done:
	sllv \a0, \a0, \v1
	bgez \a0, .Lgt3_z_nonneg
	nop
	addu \a0, \zero, \zero
.Lgt3_z_nonneg:
	srl \a0, \a0, 0xd
	lw \v0, 100(\t7)
	slti \t2, \a0, 4096
	bne \t2, \zero, .Lgt3_ot_clamped
	sll \a0, \a0, 0x2
	addiu \a0, \zero, 16380
.Lgt3_ot_clamped:
	addu \t2, \v0, \a0
	sll \v0, \t6, 0x1
	andi \v0, \v0, 0x3c
	addu \t2, \t2, \v0
	addiu \t2, \t2, -32
	mfc2 \t0, \GTE_MAC0
	andi \a1, \t5, 0x20
	addiu \a0, \a1, -32
	or \v0, \t0, \a1
	beq \v0, \zero, .Lgt3_next
	nop
	lb \v0, 920(\t7)
	addiu \v1, \t0, -1
	bgez \v0, .Lgt3_cull_check
	nop
	subu \v1, \zero, \v1
.Lgt3_cull_check:
	and \v1, \v1, \a0
	bltz \v1, .Lgt3_next
	nop
	lw \v0, 0(\t4)
	lw \v1, 0(\t3)
	lw \a0, 0(\t1)
	sw \v0, 168(\t7)
	sw \v1, 184(\t7)
	bgez \t0, .Lgt3_area_nonneg
	sw \a0, 200(\t7)
	subu \t0, \zero, \t0
.Lgt3_area_nonneg:
	bne \a1, \zero, .Lgt3_subdiv_enter
	nop
	lb \v0, 921(\t7)
	nop
	and \v0, \t6, \v0
	bgez \v0, .Lgt3_subdiv_check
	slti \v0, \t0, 1153
	lw \v1, 116(\t7)
	lw \a0, 8(\t8)
	srl \v0, \t6, 0x4
	andi \v0, \v0, 0x3fe
	addu \v0, \v0, \v1
	lh \a2, 0(\v0)
	srl \v0, \a0, 0x0
	andi \v0, \v0, 0x3fe
	addu \v0, \v0, \v1
	lh \a1, 0(\v0)
	srl \v0, \a0, 0x9
	andi \v0, \v0, 0x3fe
	addu \v0, \v0, \v1
	lh \v0, 0(\v0)
	sh \a2, 12(\a3)
	sh \a1, 20(\a3)
	sh \v0, 28(\a3)
	lw \v0, 176(\t7)
	lw \v1, 192(\t7)
	lw \a0, 208(\t7)
	sw \v0, 8(\a3)
	sw \v1, 16(\a3)
	sw \a0, 24(\a3)
	lw \v0, 932(\t7)
	lh \v1, 940(\t7)
	lh \a0, 942(\t7)
	sw \v0, 4(\a3)
	sh \v1, 14(\a3)
	sh \a0, 22(\a3)
	addiu \s4, \zero, 7
	sb \s4, 3(\a3)
	sll \v0, \a3, 0x8
	lwl \v1, 2(\t2)
	swl \v0, 2(\t2)
	swl \v1, 2(\a3)
	addiu \a3, \a3, 32
	slti \v0, \t0, 1153
.Lgt3_subdiv_check:
	bne \v0, \zero, .Lgt3_emit
	nop
.Lgt3_subdiv_enter:
	sw \a3, 104(\t7)
	sw \t2, 156(\t7)
	lw \a0, 12(\t8)
	nop
	sw \a0, 160(\t7)
	lw \a2, 24(\t8)
	lw \t1, 28(\t8)
	lw \t0, 32(\t8)
	sh \a2, 174(\t7)
	sh \t1, 190(\t7)
	sh \t0, 206(\t7)
	lw \a0, 924(\t7)
	lw \v1, 928(\t7)
	sra \v0, \t6, 0xe
	and \v0, \v0, \v1
	addu \a2, \a2, \v0
	addu \a2, \a2, \a0
	sw \t1, 164(\t7)
	swl \a2, 165(\t7)
	swc2 \GTE_SXY0, 176(\t7)
	swc2 \GTE_SXY1, 208(\t7)
	swc2 \GTE_SXY2, 192(\t7)
	lui \a2, SP_BASE_HI
	ori \a2, \a2, 0xa8
	lui \t5, SP_BASE_HI
	lw \a3, 104(\t5)
	addu \t2, \t5, \zero
	ori \t2, \t2, 0xe8
	addu \a1, \t5, \zero
	ori \a1, \a1, 0xe8
	addu \t0, \t5, \zero
	ori \t0, \t0, 0xf4
	addu \v1, \t5, \zero
	ori \v1, \v1, 0xb7
.Lgt3_subdiv_reproj_loop:
	lbu \a0, 0(\v1)
	sw \a2, 0(\a1)
	andi \v0, \a0, 0x20
	beq \v0, \zero, .Lgt3_subdiv_reproj_next
	addiu \a1, \a1, 4
	lwc2 \GTE_VXY0, 0(\a2)
	lwc2 \GTE_VZ0, -11(\v1)
	nop
	c2 GTE_RTPS
	cfc2 \v0, \GTE_FLAG
	swc2 \GTE_SXY2, -7(\v1)
	bltz \v0, .Lgt3_subdiv_reproj_next
	andi \a0, \a0, 0x1f
	sb \a0, 0(\v1)
.Lgt3_subdiv_reproj_next:
	addiu \v1, \v1, 16
	bne \a1, \t0, .Lgt3_subdiv_reproj_loop
	addiu \a2, \a2, 16
	sw \a3, 904(\t5)
	sw \a3, 908(\t5)
	sll \a3, \a3, 0x8
	swl \a3, 914(\t5)
	addiu \s4, \zero, 9
	sb \s4, 915(\t5)
.Lgt3_subdiv_push:
	addiu \t1, \t2, 16
	lw \a2, 0(\t2)
	lw \a3, 4(\t2)
	lw \t0, 8(\t2)
	lh \a1, 0(\a2)
	lh \v1, 0(\a3)
	lh \a0, 0(\t0)
	addu \v0, \a1, \v1
	sra \v0, \v0, 0x1
	sh \v0, 16(\t2)
	addu \v0, \v1, \a0
	sra \v0, \v0, 0x1
	sh \v0, 16(\t1)
	addu \v0, \a0, \a1
	sra \v0, \v0, 0x1
	sh \v0, 32(\t1)
	lh \a1, 2(\a2)
	lh \v1, 2(\a3)
	lh \a0, 2(\t0)
	addu \v0, \a1, \v1
	sra \v0, \v0, 0x1
	sh \v0, 2(\t1)
	addu \v0, \v1, \a0
	sra \v0, \v0, 0x1
	sh \v0, 18(\t1)
	addu \v0, \a0, \a1
	sra \v0, \v0, 0x1
	sh \v0, 34(\t1)
	lh \a1, 4(\a2)
	lh \v1, 4(\a3)
	lh \a0, 4(\t0)
	addu \v0, \a1, \v1
	sra \v0, \v0, 0x1
	sh \v0, 4(\t1)
	addu \v0, \v1, \a0
	sra \v0, \v0, 0x1
	sh \v0, 20(\t1)
	addu \v0, \a0, \a1
	sra \v0, \v0, 0x1
	sh \v0, 36(\t1)
	lw \a1, 12(\a2)
	lw \v1, 12(\a3)
	lui $at, 0xfe
	ori $at, $at, 0xfefe
	and \a1, \a1, $at
	lw \a0, 12(\t0)
	lui $at, 0xfe
	ori $at, $at, 0xfefe
	and \v1, \v1, $at
	addu \v0, \a1, \v1
	sra \v0, \v0, 0x1
	sw \v0, 12(\t1)
	lui $at, 0xfe
	ori $at, $at, 0xfefe
	and \a0, \a0, $at
	addu \v0, \v1, \a0
	sra \v0, \v0, 0x1
	sw \v0, 28(\t1)
	addu \v0, \a0, \a1
	sra \v0, \v0, 0x1
	sw \v0, 44(\t1)
	lwc2 \GTE_VXY0, 0(\t1)
	lwc2 \GTE_VZ0, 4(\t1)
	addiu \t3, \t1, 48
	c2 GTE_RTPS
	lbu \a1, 6(\a2)
	lbu \v1, 6(\a3)
	lbu \a0, 6(\t0)
	addu \v0, \a1, \v1
	sra \v0, \v0, 0x1
	sb \v0, 6(\t1)
	addu \v0, \v1, \a0
	sra \v0, \v0, 0x1
	sb \v0, 22(\t1)
	addu \v0, \a0, \a1
	sra \v0, \v0, 0x1
	sb \v0, 38(\t1)
	lbu \a1, 7(\a2)
	lbu \v1, 7(\a3)
	lbu \a0, 7(\t0)
	addu \v0, \a1, \v1
	sra \v0, \v0, 0x1
	sb \v0, 7(\t1)
	addu \v0, \v1, \a0
	sra \v0, \v0, 0x1
	sb \v0, 23(\t1)
	addu \v0, \a0, \a1
	sra \v0, \v0, 0x1
	sb \v0, 39(\t1)
	lhu \t0, 98(\t5)
	lhu \v0, 94(\t5)
	lhu \v1, 96(\t5)
	addiu \a3, \v0, -1
	addiu \v1, \v1, -1
.Lgt3_subdiv_proj_loop:
	cfc2 \a2, \GTE_FLAG
	lwc2 \GTE_VXY0, 16(\t1)
	lwc2 \GTE_VZ0, 20(\t1)
	swc2 \GTE_SXY2, 8(\t1)
	mfc2 \v0, \GTE_IR3
	c2 GTE_RTPS
	slt \a0, \v0, \t0
	lh \v0, 8(\t1)
	lh \a1, 10(\t1)
	bgez \v0, .Lgt3_subdiv_x_nonneg
	nop
	ori \a0, \a0, 0x2
.Lgt3_subdiv_x_nonneg:
	slt \v0, \a3, \v0
	sll \v0, \v0, 0x2
	bgez \a1, .Lgt3_subdiv_y_nonneg
	or \a0, \a0, \v0
	ori \a0, \a0, 0x8
.Lgt3_subdiv_y_nonneg:
	slt \v0, \v1, \a1
	sll \v0, \v0, 0x4
	bgez \a2, .Lgt3_subdiv_flag_ok
	or \a0, \a0, \v0
	ori \a0, \a0, 0x20
.Lgt3_subdiv_flag_ok:
	addiu \t1, \t1, 16
	bne \t1, \t3, .Lgt3_subdiv_proj_loop
	sb \a0, -1(\t1)
	lw \a1, 104(\t5)
	lbu \t9, 163(\t5)
	lwl \t6, 165(\t5)
	lw \t4, 164(\t5)
	lui \s0, 0x7700
	addiu \t1, \zero, 2
	addiu \t3, \t2, 8
.Lgt3_subdiv_seam_loop:
	bne \t1, \zero, .Lgt3_subdiv_seam_wrap
	addiu \v1, \t1, -1
	addiu \v1, \zero, 2
.Lgt3_subdiv_seam_wrap:
	sll \v0, \v1, 0x4
	addiu \v0, \v0, 16
	addu \t0, \t2, \v0
	sll \v0, \v1, 0x2
	addu \v0, \t2, \v0
	lw \a2, 0(\t3)
	lw \a3, 0(\v0)
	lbu \v1, 15(\t0)
	lbu \v0, 15(\a2)
	lbu \a0, 15(\a3)
	or \v0, \v0, \v1
	or \v0, \v0, \a0
	andi \v0, \v0, 0x20
	bne \v0, \zero, .Lgt3_subdiv_seam_next
	addiu \v1, \a1, 40
	lwc2 \GTE_SXY0, 8(\a2)
	lwc2 \GTE_SXY1, 8(\t0)
	lwc2 \GTE_SXY2, 8(\a3)
	swc2 \GTE_SXY0, 8(\a1)
	swc2 \GTE_SXY1, 20(\a1)
	c2 GTE_NCLIP
	lwr \t6, 6(\a2)
	lwr \t4, 6(\t0)
	sw \t6, 12(\a1)
	lwr \v0, 6(\a3)
	sw \t4, 24(\a1)
	subu \v1, \v1, \s0
	sw \v0, 36(\a1)
	sw \v1, 0(\a1)
	mfc2 \v0, \GTE_MAC0
	lw \a0, 12(\a2)
	beq \v0, \zero, .Lgt3_subdiv_seam_next
	swc2 \GTE_SXY2, 32(\a1)
	lw \v1, 12(\t0)
	sw \a0, 4(\a1)
	lw \v0, 12(\a3)
	sw \v1, 16(\a1)
	sw \v0, 28(\a1)
	sb \t9, 7(\a1)
	sw \a1, 908(\t5)
	addiu \a1, \a1, 40
.Lgt3_subdiv_seam_next:
	addiu \t3, \t3, -4
	addiu \t1, \t1, -1
	bgez \t1, .Lgt3_subdiv_seam_loop
	sw \a1, 104(\t5)
	lw \v1, 104(\t5)
	lw \v0, 108(\t5)
	lw \a0, 904(\t5)
	sltu \v0, \v0, \v1
	beq \v0, \zero, .Lgt3_subdiv_child_init
	addiu \a3, \zero, 3
	j .Lgt3_subdiv_done
	sw \a0, 104(\t5)
.Lgt3_subdiv_push_child:
	lbu \v1, 31(\t2)
	nop
	andi \v1, \v1, 0x3f
	or \v1, \v1, \v0
	sb \v1, 31(\t2)
	addiu \t2, \t2, 96
	sw \t3, 0(\t2)
	sw \t1, 4(\t2)
	j .Lgt3_subdiv_push
	sw \t0, 8(\t2)
.Lgt3_subdiv_child_init:
	addiu \v0, \zero, 3
.Lgt3_subdiv_child_loop:
	bne \a3, \v0, .Lgt3_subdiv_child_corner
	sll \v0, \a3, 0x2
	addiu \t3, \t2, 16
	addiu \t1, \t2, 32
	j .Lgt3_subdiv_child_clip
	addiu \t0, \t2, 48
.Lgt3_subdiv_child_corner:
	addu \v0, \t2, \v0
	lw \t3, 0(\v0)
	sll \v0, \a3, 0x4
	addiu \v0, \v0, 16
	addu \t1, \t2, \v0
	beq \a3, \zero, .Lgt3_subdiv_child_wrap
	addiu \v1, \t2, 16
	addiu \v0, \a3, -1
	sll \v0, \v0, 0x4
	j .Lgt3_subdiv_child_v2
	addu \v0, \v1, \v0
.Lgt3_subdiv_child_wrap:
	addiu \v0, \t2, 48
.Lgt3_subdiv_child_v2:
	addu \t0, \v0, \zero
.Lgt3_subdiv_child_clip:
	lbu \a1, 15(\t3)
	lbu \v1, 15(\t1)
	lbu \a0, 15(\t0)
	and \v0, \a1, \v1
	and \v0, \v0, \a0
	andi \v0, \v0, 0x1f
	bne \v0, \zero, .Lgt3_subdiv_child_dec
	or \v0, \a1, \v1
	or \v0, \v0, \a0
	andi \v0, \v0, 0x20
	bne \v0, \zero, .Lgt3_subdiv_child_recurse
	addiu \v0, \t5, 808
	lw \a0, 104(\t5)
	lwc2 \GTE_SXY0, 8(\t3)
	lwc2 \GTE_SXY1, 8(\t1)
	lwc2 \GTE_SXY2, 8(\t0)
	swc2 \GTE_SXY0, 8(\a0)
	swc2 \GTE_SXY1, 20(\a0)
	c2 GTE_NCLIP
	addiu \a2, \a0, 40
	lui \v1, 0x7700
	lhu \t4, 916(\t5)
	lwl \v0, 165(\t5)
	lwr \v0, 6(\t3)
	lw \a1, 164(\t5)
	lwr \a1, 6(\t1)
	sw \v0, 12(\a0)
	mfc2 \v0, \GTE_MAC0
	swc2 \GTE_SXY2, 32(\a0)
	bgez \v0, .Lgt3_subdiv_child_abs_area
	subu \a2, \a2, \v1
	subu \v0, \zero, \v0
.Lgt3_subdiv_child_abs_area:
	sltu \v0, \t4, \v0
	sw \a2, 0(\a0)
	bne \v0, \zero, .Lgt3_subdiv_child_recurse
	addiu \v0, \t5, 808
	lwr \v0, 6(\t0)
	sw \a1, 24(\a0)
	lw \v1, 12(\t3)
	sw \v0, 36(\a0)
	lw \v0, 12(\t1)
	sw \v1, 4(\a0)
	lw \v1, 12(\t0)
	sw \v0, 16(\a0)
	lbu \v0, 163(\t5)
	sw \v1, 28(\a0)
	sb \v0, 7(\a0)
	sw \a0, 908(\t5)
	addiu \a0, \a0, 40
	sw \a0, 104(\t5)
	j .Lgt3_subdiv_child_next
	addiu \a3, \a3, -1
.Lgt3_subdiv_child_recurse:
	bne \t2, \v0, .Lgt3_subdiv_push_child
	sll \v0, \a3, 0x6
.Lgt3_subdiv_child_dec:
	addiu \a3, \a3, -1
.Lgt3_subdiv_child_next:
	bgez \a3, .Lgt3_subdiv_child_loop
	addiu \v0, \zero, 3
	addiu \v0, \t5, 232
	beq \t2, \v0, .Lgt3_subdiv_finish
	nop
	lbu \a3, -65(\t2)
	addiu \t2, \t2, -96
	j .Lgt3_subdiv_child_dec
	srl \a3, \a3, 0x6
.Lgt3_subdiv_finish:
	lw \a2, 104(\t5)
	lw \v0, 108(\t5)
	lw \v1, 904(\t5)
	sltu \v0, \v0, \a2
	beq \v0, \zero, .Lgt3_subdiv_splice
	nop
	j .Lgt3_subdiv_done
	sw \v1, 104(\t5)
.Lgt3_subdiv_splice:
	lw \a0, 156(\t5)
	beq \a2, \v1, .Lgt3_subdiv_done
	sll \a1, \v1, 0x8
	lw \v1, 908(\t5)
	lwl \v0, 2(\a0)
	swl \a1, 2(\a0)
	swl \v0, 2(\v1)
.Lgt3_subdiv_done:
	lw \a3, 104(\t7)
	lw \t3, 108(\t7)
	nop
	sltu \v0, \a3, \t3
	bne \v0, \zero, .Lgt3_next
	nop
	j .Lgt4_pass
	sw \a3, 104(\t7)
.Lgt3_emit:
	lw \t3, 108(\t7)
	lwl \a1, 2(\t2)
	lw \a0, 12(\t8)
	lw \v0, 16(\t8)
	lw \v1, 20(\t8)
	sw \a0, 4(\a3)
	sw \v0, 16(\a3)
	sw \v1, 28(\a3)
	lw \a2, 24(\t8)
	lw \t1, 28(\t8)
	lw \t0, 32(\t8)
	lw \a0, 924(\t7)
	lw \v1, 928(\t7)
	sra \v0, \t6, 0xe
	and \v0, \v0, \v1
	addu \a2, \a2, \v0
	addu \a2, \a2, \a0
	sw \a2, 12(\a3)
	sw \t1, 24(\a3)
	sw \t0, 36(\a3)
	lw \v0, 176(\t7)
	lw \v1, 192(\t7)
	lw \a0, 208(\t7)
	sw \v0, 8(\a3)
	sw \v1, 20(\a3)
	sw \a0, 32(\a3)
	lui \v0, 0x900
	srl \a1, \a1, 0x8
	or \a1, \a1, \v0
	sll \v0, \a3, 0x8
	sw \a1, 0(\a3)
	sltu \v1, \t3, \a3
	swl \v0, 2(\t2)
	bne \v1, \zero, .Lgt3_save_prim
	addiu \a3, \a3, 40
.Lgt3_next:
	lw \v0, 948(\t7)
	addiu \t8, \t8, 36
	bne \t8, \v0, .Lgt3_loop
	nop
.Lgt3_save_prim:
	sw \a3, 104(\t7)
/* Pass 8: clipped Gouraud-shaded textured quads (GT4) with 6-level affine subdivision. */
.Lgt4_pass:
	lhu \a0, 18(\s2)
	lw \t9, 56(\s2)
	beq \a0, \zero, .Lreturn
	lui \t8, SP_BASE_HI
	addiu \v0, \zero, 2048
	sh \v0, 916(\t8)
	lw \t0, 104(\t8)
	sll \v0, \a0, 0x2
	addu \v0, \v0, \a0
	sll \v0, \v0, 0x3
	addu \v0, \t9, \v0
	sw \v0, 948(\t8)
.Lgt4_loop:
	lw \v1, 112(\t8)
	lw \v0, 0(\t9)
	lw \s0, 4(\t9)
	sll \t7, \v0, 0x4
	andi \t7, \t7, 0xff0
	addu \t7, \t7, \v1
	sra \t6, \v0, 0x4
	andi \t6, \t6, 0xff0
	addu \t6, \t6, \v1
	sra \t5, \v0, 0xc
	andi \t5, \t5, 0xff0
	addu \t5, \t5, \v1
	sra \t4, \v0, 0x14
	andi \t4, \t4, 0xff0
	addu \t4, \t4, \v1
	lw \a0, 4(\t7)
	lw \a1, 4(\t6)
	lw \t1, 4(\t5)
	lw \t2, 4(\t4)
	sw \t7, 232(\t8)
	sw \t6, 328(\t8)
	sw \t5, 424(\t8)
	sw \t4, 520(\t8)
	swl \a0, 173(\t8)
	sb \a0, 183(\t8)
	swl \a1, 189(\t8)
	sb \a1, 199(\t8)
	swl \t1, 205(\t8)
	sb \t1, 215(\t8)
	swl \t2, 221(\t8)
	sb \t2, 231(\t8)
	and \v1, \a0, \a1
	and \v0, \t1, \t2
	and \v0, \v1, \v0
	andi \v0, \v0, 0x1f
	bne \v0, \zero, .Lgt4_next
	nop
	or \v1, \a0, \a1
	or \v0, \t1, \t2
	or \t3, \v1, \v0
	lw \v0, 8(\t7)
	lw \v1, 8(\t6)
	lw \a2, 8(\t5)
	lw \a3, 8(\t4)
	mtc2 \v1, \GTE_SXY0
	mtc2 \a2, \GTE_SXY1
	mtc2 \v0, \GTE_SXY2
	sw \v0, 176(\t8)
	sw \v1, 192(\t8)
	c2 GTE_NCLIP
	lw \v1, 152(\t8)
	andi \v0, \s0, 0x1
	slt $at, \a0, \a1
	bne $at, \v0, .Lgt4_z_v01
	addu \a0, \a0, \zero
	addu \a0, \a1, \zero
.Lgt4_z_v01:
	slt $at, \a0, \t1
	bne $at, \v0, .Lgt4_z_v02
	nop
	addu \a0, \t1, \zero
.Lgt4_z_v02:
	mfc2 \t1, \GTE_MAC0
	mtc2 \a3, \GTE_SXYP
	subu \t1, \zero, \t1
	sw \a2, 208(\t8)
	sw \a3, 224(\t8)
	c2 GTE_NCLIP
	slt $at, \a0, \t2
	bne $at, \v0, .Lgt4_z_done
	sra \a0, \a0, 0x10
	sra \a0, \t2, 0x10
.Lgt4_z_done:
	sllv \a0, \a0, \v1
	bgez \a0, .Lgt4_z_nonneg
	nop
	addu \a0, \zero, \zero
.Lgt4_z_nonneg:
	srl \a0, \a0, 0xd
	lw \v0, 100(\t8)
	slti \t2, \a0, 4096
	bne \t2, \zero, .Lgt4_ot_clamped
	sll \a0, \a0, 0x2
	addiu \a0, \zero, 16380
.Lgt4_ot_clamped:
	addu \t2, \v0, \a0
	sll \v0, \s0, 0x1
	andi \v0, \v0, 0x3c
	addu \t2, \t2, \v0
	addiu \t2, \t2, -32
	mfc2 \a2, \GTE_MAC0
	andi \a3, \t3, 0x20
	addiu \t3, \a3, -32
	or \v0, \t1, \a2
	or \v0, \v0, \a3
	beq \v0, \zero, .Lgt4_next
	nop
	lb \v0, 920(\t8)
	addiu \a1, \t1, -1
	addiu \a0, \a2, -1
	bgez \v0, .Lgt4_cull_check
	and \v1, \a1, \a0
	nor \v1, \a1, \a0
.Lgt4_cull_check:
	and \v1, \v1, \t3
	bltz \v1, .Lgt4_next
	nop
	addu \t1, \t1, \a2
	bgez \t1, .Lgt4_area_nonneg
	nop
	subu \t1, \zero, \t1
.Lgt4_area_nonneg:
	lw \v0, 0(\t7)
	lw \v1, 0(\t6)
	lw \a0, 0(\t5)
	lw \a1, 0(\t4)
	sw \v0, 168(\t8)
	sw \v1, 184(\t8)
	sw \a0, 200(\t8)
	bne \a3, \zero, .Lgt4_subdiv_enter
	sw \a1, 216(\t8)
	lb \v0, 921(\t8)
	nop
	and \v0, \s0, \v0
	bgez \v0, .Lgt4_subdiv_check
	slti \v0, \t1, 2049
	lw \v1, 116(\t8)
	lw \a0, 8(\t9)
	srl \v0, \s0, 0x4
	andi \v0, \v0, 0x3fe
	addu \v0, \v0, \v1
	lh \a3, 0(\v0)
	srl \v0, \a0, 0x0
	andi \v0, \v0, 0x3fe
	addu \v0, \v0, \v1
	lh \a2, 0(\v0)
	srl \v0, \a0, 0x9
	andi \v0, \v0, 0x3fe
	addu \v0, \v0, \v1
	lh \a1, 0(\v0)
	srl \v0, \a0, 0x12
	andi \v0, \v0, 0x3fe
	addu \v0, \v0, \v1
	lh \v0, 0(\v0)
	sh \a3, 12(\t0)
	sh \a2, 20(\t0)
	sh \a1, 36(\t0)
	sh \v0, 28(\t0)
	lw \v0, 176(\t8)
	lw \v1, 192(\t8)
	lw \a2, 208(\t8)
	lw \a3, 224(\t8)
	sw \v0, 8(\t0)
	sw \v1, 16(\t0)
	sw \a2, 32(\t0)
	sw \a3, 24(\t0)
	lw \v0, 936(\t8)
	lh \v1, 940(\t8)
	lh \a0, 942(\t8)
	sw \v0, 4(\t0)
	sh \v1, 14(\t0)
	sh \a0, 22(\t0)
	addiu \s4, \zero, 9
	sb \s4, 3(\t0)
	sll \v0, \t0, 0x8
	lwl \v1, 2(\t2)
	swl \v0, 2(\t2)
	swl \v1, 2(\t0)
	addiu \t0, \t0, 40
	slti \v0, \t1, 2049
.Lgt4_subdiv_check:
	bne \v0, \zero, .Lgt4_emit
	nop
.Lgt4_subdiv_enter:
	sw \t0, 104(\t8)
	sw \t2, 156(\t8)
	lw \a2, 12(\t9)
	nop
	sw \a2, 160(\t8)
	lw \a2, 28(\t9)
	lw \t1, 32(\t9)
	lw \a3, 36(\t9)
	lw \a0, 924(\t8)
	lw \v1, 928(\t8)
	sra \v0, \s0, 0xe
	and \v0, \v0, \v1
	addu \a2, \a2, \v0
	addu \a2, \a2, \a0
	sw \t1, 164(\t8)
	swl \a2, 165(\t8)
	srl \v0, \a3, 0x10
	sh \a2, 174(\t8)
	sh \t1, 190(\t8)
	sh \a3, 206(\t8)
	sh \v0, 222(\t8)
	lui \a2, SP_BASE_HI
	ori \a2, \a2, 0xa8
	lui \t6, SP_BASE_HI
	lw \a3, 104(\t6)
	addu \t5, \t6, \zero
	ori \t5, \t5, 0xe8
	addu \a1, \t6, \zero
	ori \a1, \a1, 0xe8
	addu \t0, \t6, \zero
	ori \t0, \t0, 0xf8
	addu \v1, \t6, \zero
	ori \v1, \v1, 0xb7
.Lgt4_subdiv_reproj_loop:
	lbu \a0, 0(\v1)
	sw \a2, 0(\a1)
	andi \v0, \a0, 0x20
	beq \v0, \zero, .Lgt4_subdiv_reproj_next
	addiu \a1, \a1, 4
	lwc2 \GTE_VXY0, 0(\a2)
	lwc2 \GTE_VZ0, -11(\v1)
	nop
	c2 GTE_RTPS
	cfc2 \v0, \GTE_FLAG
	swc2 \GTE_SXY2, -7(\v1)
	bltz \v0, .Lgt4_subdiv_reproj_next
	andi \a0, \a0, 0x1f
	sb \a0, 0(\v1)
.Lgt4_subdiv_reproj_next:
	addiu \v1, \v1, 16
	bne \a1, \t0, .Lgt4_subdiv_reproj_loop
	addiu \a2, \a2, 16
	sw \a3, 904(\t6)
	sw \a3, 908(\t6)
	sll \a3, \a3, 0x8
	swl \a3, 914(\t6)
	addiu \s4, \zero, 12
	sb \s4, 915(\t6)
.Lgt4_subdiv_push:
	addiu \t4, \t5, 16
	lw \t0, 0(\t5)
	lw \t1, 4(\t5)
	lw \t2, 8(\t5)
	lw \t3, 12(\t5)
	lh \a2, 0(\t0)
	lh \v1, 0(\t1)
	lh \a1, 0(\t2)
	addu \a3, \a2, \v1
	sra \v0, \a3, 0x1
	sh \v0, 16(\t4)
	lh \a0, 0(\t3)
	addu \v0, \v1, \a1
	sra \v0, \v0, 0x1
	sh \v0, 32(\t4)
	addu \v1, \a1, \a0
	sra \v0, \v1, 0x1
	sh \v0, 48(\t4)
	addu \v0, \a0, \a2
	sra \v0, \v0, 0x1
	sh \v0, 64(\t4)
	addu \v0, \a3, \v1
	sra \v0, \v0, 0x2
	sh \v0, 16(\t5)
	lh \a2, 2(\t0)
	lh \v1, 2(\t1)
	lh \a1, 2(\t2)
	addu \a3, \a2, \v1
	sra \v0, \a3, 0x1
	sh \v0, 18(\t4)
	lh \a0, 2(\t3)
	addu \v0, \v1, \a1
	sra \v0, \v0, 0x1
	sh \v0, 34(\t4)
	addu \v1, \a1, \a0
	sra \v0, \v1, 0x1
	sh \v0, 50(\t4)
	addu \v0, \a0, \a2
	sra \v0, \v0, 0x1
	sh \v0, 66(\t4)
	addu \v0, \a3, \v1
	sra \v0, \v0, 0x2
	sh \v0, 2(\t4)
	lh \a2, 4(\t0)
	lh \v1, 4(\t1)
	lh \a1, 4(\t2)
	addu \a3, \a2, \v1
	sra \v0, \a3, 0x1
	sh \v0, 20(\t4)
	lh \a0, 4(\t3)
	addu \v0, \v1, \a1
	sra \v0, \v0, 0x1
	sh \v0, 36(\t4)
	addu \v1, \a1, \a0
	sra \v0, \v1, 0x1
	sh \v0, 52(\t4)
	addu \v0, \a0, \a2
	sra \v0, \v0, 0x1
	sh \v0, 68(\t4)
	addu \v0, \a3, \v1
	sra \v0, \v0, 0x2
	sh \v0, 4(\t4)
	lw \a2, 12(\t0)
	lw \v0, 12(\t1)
	lui $at, 0xfe
	ori $at, $at, 0xfefe
	and \a2, \a2, $at
	lw \v1, 12(\t2)
	lui $at, 0xfe
	ori $at, $at, 0xfefe
	and \v0, \v0, $at
	addu \a1, \a2, \v0
	sra \a1, \a1, 0x1
	sw \a1, 28(\t4)
	lw \a0, 12(\t3)
	lui $at, 0xfe
	ori $at, $at, 0xfefe
	and \v1, \v1, $at
	addu \v0, \v0, \v1
	sra \v0, \v0, 0x1
	sw \v0, 44(\t4)
	lui $at, 0xfe
	ori $at, $at, 0xfefe
	and \a0, \a0, $at
	addu \v1, \v1, \a0
	sra \v1, \v1, 0x1
	sw \v1, 60(\t4)
	lui $at, 0xfe
	ori $at, $at, 0xfefe
	and \a1, \a1, $at
	addu \v0, \a0, \a2
	sra \v0, \v0, 0x1
	sw \v0, 76(\t4)
	lui $at, 0xfe
	ori $at, $at, 0xfefe
	and \v1, \v1, $at
	addu \v0, \a1, \v1
	sra \v0, \v0, 0x1
	sw \v0, 12(\t4)
	lwc2 \GTE_VXY0, 0(\t4)
	lwc2 \GTE_VZ0, 4(\t4)
	addiu \t7, \t4, 80
	c2 GTE_RTPS
	lbu \a2, 6(\t0)
	lbu \v1, 6(\t1)
	lbu \a1, 6(\t2)
	addu \a3, \a2, \v1
	sra \v0, \a3, 0x1
	sb \v0, 22(\t4)
	lbu \a0, 6(\t3)
	addu \v0, \v1, \a1
	sra \v0, \v0, 0x1
	sb \v0, 38(\t4)
	addu \v1, \a1, \a0
	sra \v0, \v1, 0x1
	sb \v0, 54(\t4)
	addu \v0, \a0, \a2
	sra \v0, \v0, 0x1
	sb \v0, 70(\t4)
	addu \v0, \a3, \v1
	sra \v0, \v0, 0x2
	sb \v0, 6(\t4)
	lbu \a2, 7(\t0)
	lbu \v1, 7(\t1)
	lbu \a1, 7(\t2)
	addu \a3, \a2, \v1
	sra \v0, \a3, 0x1
	sb \v0, 23(\t4)
	lbu \a0, 7(\t3)
	addu \v0, \v1, \a1
	sra \v0, \v0, 0x1
	sb \v0, 39(\t4)
	addu \v1, \a1, \a0
	sra \v0, \v1, 0x1
	sb \v0, 55(\t4)
	addu \v0, \a0, \a2
	sra \v0, \v0, 0x1
	sb \v0, 71(\t4)
	addu \v0, \a3, \v1
	sra \v0, \v0, 0x2
	sb \v0, 7(\t4)
	lhu \t0, 98(\t6)
	lhu \v0, 94(\t6)
	lhu \v1, 96(\t6)
	addiu \a3, \v0, -1
	addiu \v1, \v1, -1
.Lgt4_subdiv_proj_loop:
	cfc2 \a2, \GTE_FLAG
	lwc2 \GTE_VXY0, 16(\t4)
	lwc2 \GTE_VZ0, 20(\t4)
	swc2 \GTE_SXY2, 8(\t4)
	mfc2 \v0, \GTE_IR3
	c2 GTE_RTPS
	slt \a0, \v0, \t0
	lh \v0, 8(\t4)
	lh \a1, 10(\t4)
	bgez \v0, .Lgt4_subdiv_x_nonneg
	nop
	ori \a0, \a0, 0x2
.Lgt4_subdiv_x_nonneg:
	slt \v0, \a3, \v0
	sll \v0, \v0, 0x2
	bgez \a1, .Lgt4_subdiv_y_nonneg
	or \a0, \a0, \v0
	ori \a0, \a0, 0x8
.Lgt4_subdiv_y_nonneg:
	slt \v0, \v1, \a1
	sll \v0, \v0, 0x4
	bgez \a2, .Lgt4_subdiv_flag_ok
	or \a0, \a0, \v0
	ori \a0, \a0, 0x20
.Lgt4_subdiv_flag_ok:
	addiu \t4, \t4, 16
	bne \t4, \t7, .Lgt4_subdiv_proj_loop
	sb \a0, -1(\t4)
	lw \a1, 104(\t6)
	lbu \t7, 163(\t6)
	lwl \t4, 165(\t6)
	lw \t3, 164(\t6)
	lui \s0, 0x7700
	addiu \t7, \t7, -8
	addiu \t1, \zero, 3
	addiu \t2, \t5, 12
	addiu \v1, \t1, -1
.Lgt4_subdiv_seam_loop:
	andi \v1, \v1, 0x3
	sll \v0, \v1, 0x4
	addiu \v0, \v0, 32
	addu \t0, \t5, \v0
	sll \v1, \v1, 0x2
	addu \v1, \t5, \v1
	lw \a2, 0(\t2)
	lw \a3, 0(\v1)
	lbu \v1, 15(\t0)
	lbu \v0, 15(\a2)
	lbu \a0, 15(\a3)
	or \v0, \v0, \v1
	or \v0, \v0, \a0
	andi \v0, \v0, 0x20
	bne \v0, \zero, .Lgt4_subdiv_seam_next
	addiu \v1, \a1, 40
	lwc2 \GTE_SXY0, 8(\a2)
	lwc2 \GTE_SXY1, 8(\t0)
	lwc2 \GTE_SXY2, 8(\a3)
	swc2 \GTE_SXY0, 8(\a1)
	swc2 \GTE_SXY1, 20(\a1)
	c2 GTE_NCLIP
	lwr \t4, 6(\a2)
	lwr \t3, 6(\t0)
	sw \t4, 12(\a1)
	lwr \v0, 6(\a3)
	sw \t3, 24(\a1)
	subu \v1, \v1, \s0
	sw \v0, 36(\a1)
	sw \v1, 0(\a1)
	mfc2 \v0, \GTE_MAC0
	lw \a0, 12(\a2)
	beq \v0, \zero, .Lgt4_subdiv_seam_next
	swc2 \GTE_SXY2, 32(\a1)
	lw \v1, 12(\t0)
	sw \a0, 4(\a1)
	lw \v0, 12(\a3)
	sw \v1, 16(\a1)
	sw \v0, 28(\a1)
	sb \t7, 7(\a1)
	sw \a1, 908(\t6)
	addiu \a1, \a1, 40
.Lgt4_subdiv_seam_next:
	addiu \t2, \t2, -4
	addiu \t1, \t1, -1
	sw \a1, 104(\t6)
	bgez \t1, .Lgt4_subdiv_seam_loop
	addiu \v1, \t1, -1
	lw \v1, 104(\t6)
	lw \v0, 108(\t6)
	lw \a0, 904(\t6)
	sltu \v0, \v0, \v1
	beq \v0, \zero, .Lgt4_subdiv_child_init
	addiu \a3, \zero, 3
	j .Lgt4_subdiv_done
	sw \a0, 104(\t6)
.Lgt4_subdiv_push_even:
	sw \t1, 0(\t5)
	sw \t2, 4(\t5)
	sw \t3, 8(\t5)
	j .Lgt4_subdiv_push
	sw \t0, 12(\t5)
.Lgt4_subdiv_child_init:
	addiu \v0, \a3, -1
.Lgt4_subdiv_child_loop:
	andi \a0, \v0, 0x3
	sll \v1, \a3, 0x2
	addu \v1, \t5, \v1
	sll \v0, \a3, 0x4
	addiu \v0, \v0, 32
	addu \t2, \t5, \v0
	addiu \t3, \t5, 16
	sll \v0, \a0, 0x4
	addiu \v0, \v0, 32
	addu \t0, \t5, \v0
	lw \t1, 0(\v1)
	lbu \a1, 15(\t2)
	lbu \v1, 15(\t3)
	lbu \a2, 15(\t1)
	lbu \a0, 15(\t0)
	and \v0, \a2, \a1
	and \v0, \v0, \v1
	and \v0, \v0, \a0
	andi \v0, \v0, 0x1f
	bne \v0, \zero, .Lgt4_subdiv_child_dec
	or \v0, \a2, \a1
	or \v0, \v0, \v1
	or \v0, \v0, \a0
	andi \v0, \v0, 0x20
	bne \v0, \zero, .Lgt4_subdiv_child_recurse
	addiu \v0, \t6, 808
	lw \a2, 104(\t6)
	lwc2 \GTE_SXY0, 8(\t2)
	lwc2 \GTE_SXY1, 8(\t1)
	lwc2 \GTE_SXY2, 8(\t3)
	swc2 \GTE_SXY0, 20(\a2)
	swc2 \GTE_SXY1, 8(\a2)
	c2 GTE_NCLIP
	lw \v0, 12(\t1)
	lw \v1, 12(\t2)
	sw \v0, 4(\a2)
	lw \a0, 12(\t3)
	sw \v1, 16(\a2)
	lw \v0, 12(\t0)
	sw \a0, 40(\a2)
	sw \v0, 28(\a2)
	mfc2 \a1, \GTE_MAC0
	lwc2 \GTE_SXY0, 8(\t0)
	lwl \v0, 165(\t6)
	lw \v1, 164(\t6)
	c2 GTE_NCLIP
	lwr \v0, 6(\t1)
	lwr \v1, 6(\t2)
	sw \v0, 12(\a2)
	lwr \a0, 6(\t3)
	sw \v1, 24(\a2)
	lwr \v0, 6(\t0)
	sw \a0, 48(\a2)
	sw \v0, 36(\a2)
	mfc2 \v0, \GTE_MAC0
	lhu \v1, 916(\t6)
	subu \v0, \a1, \v0
	bgez \v0, .Lgt4_subdiv_child_abs_area
	swc2 \GTE_SXY0, 32(\a2)
	subu \v0, \zero, \v0
.Lgt4_subdiv_child_abs_area:
	sltu \v0, \v1, \v0
	swc2 \GTE_SXY2, 44(\a2)
	bne \v0, \zero, .Lgt4_subdiv_child_recurse
	addiu \v0, \t6, 808
	lbu \v1, 163(\t6)
	addiu \v0, \a2, 52
	lui \a0, 0x7400
	subu \v0, \v0, \a0
	sw \v0, 0(\a2)
	sb \v1, 7(\a2)
	sw \a2, 908(\t6)
	addiu \a2, \a2, 52
	sw \a2, 104(\t6)
	j .Lgt4_subdiv_child_next
	addiu \a3, \a3, -1
.Lgt4_subdiv_child_recurse:
	beq \t5, \v0, .Lgt4_subdiv_child_dec
	sll \v0, \a3, 0x6
	lbu \a0, 31(\t5)
	nop
	andi \v1, \a0, 0x3f
	or \a0, \v1, \v0
	sb \a0, 31(\t5)
	beq \a0, \zero, .Lgt4_subdiv_push_even
	addiu \t5, \t5, 96
	sw \t0, 0(\t5)
	sw \t1, 4(\t5)
	sw \t2, 8(\t5)
	j .Lgt4_subdiv_push
	sw \t3, 12(\t5)
.Lgt4_subdiv_child_dec:
	addiu \a3, \a3, -1
.Lgt4_subdiv_child_next:
	bgez \a3, .Lgt4_subdiv_child_loop
	addiu \v0, \a3, -1
	addiu \v0, \t6, 232
	beq \t5, \v0, .Lgt4_subdiv_finish
	nop
	lbu \a3, -65(\t5)
	addiu \t5, \t5, -96
	j .Lgt4_subdiv_child_dec
	srl \a3, \a3, 0x6
.Lgt4_subdiv_finish:
	lw \a2, 104(\t6)
	lw \v0, 108(\t6)
	lw \v1, 904(\t6)
	sltu \v0, \v0, \a2
	beq \v0, \zero, .Lgt4_subdiv_splice
	nop
	j .Lgt4_subdiv_done
	sw \v1, 104(\t6)
.Lgt4_subdiv_splice:
	lw \a0, 156(\t6)
	beq \a2, \v1, .Lgt4_subdiv_done
	sll \a1, \v1, 0x8
	lw \v1, 908(\t6)
	lwl \v0, 2(\a0)
	swl \a1, 2(\a0)
	swl \v0, 2(\v1)
.Lgt4_subdiv_done:
	lw \t0, 104(\t8)
	lw \t3, 108(\t8)
	nop
	sltu \v0, \t0, \t3
	bne \v0, \zero, .Lgt4_next
	nop
	j .Lreturn
	sw \t0, 104(\t8)
.Lgt4_emit:
	lw \t3, 108(\t8)
	lwl \a1, 2(\t2)
	lw \a2, 12(\t9)
	lw \v0, 16(\t9)
	lw \v1, 20(\t9)
	lw \a0, 24(\t9)
	sw \a2, 4(\t0)
	sw \v0, 16(\t0)
	sw \v1, 40(\t0)
	sw \a0, 28(\t0)
	lw \a2, 28(\t9)
	lw \t1, 32(\t9)
	lw \a3, 36(\t9)
	lw \a0, 924(\t8)
	lw \v1, 928(\t8)
	sra \v0, \s0, 0xe
	and \v0, \v0, \v1
	addu \a2, \a2, \v0
	addu \a2, \a2, \a0
	sw \a2, 12(\t0)
	sw \t1, 24(\t0)
	sw \a3, 48(\t0)
	swl \a3, 37(\t0)
	lw \v0, 176(\t8)
	lw \v1, 192(\t8)
	lw \a2, 208(\t8)
	lw \a3, 224(\t8)
	sw \v0, 8(\t0)
	sw \v1, 20(\t0)
	sw \a2, 44(\t0)
	sw \a3, 32(\t0)
	lui \v0, 0xc00
	srl \a1, \a1, 0x8
	or \a1, \a1, \v0
	sll \v0, \t0, 0x8
	sw \a1, 0(\t0)
	sltu \v1, \t3, \t0
	swl \v0, 2(\t2)
	bne \v1, \zero, .Lgt4_save_prim
	addiu \t0, \t0, 52
.Lgt4_next:
	lw \v0, 948(\t8)
	addiu \t9, \t9, 40
	bne \t9, \v0, .Lgt4_loop
	nop
.Lgt4_save_prim:
	sw \t0, 104(\t8)
.Lreturn:
	lw \ra, 5180($sp)
	lw \s4, 5176($sp)
	lw \s3, 5172($sp)
	lw \s2, 5168($sp)
	lw \s1, 5164($sp)
	lw \s0, 5160($sp)
	jr \ra
	addiu $sp, $sp, 5184
.set at
.set reorder
	.end	render_visible_model_part
	.endm

	render_with_registers
