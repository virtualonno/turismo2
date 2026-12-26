/* Hand-written COP2/GTE Scratchpad (0x1f800000) unclipped packed model renderer.
 * Renders eight primitive passes in order: F3, F4, G3, G4 (with optional
 * reflection/specular FT3/FT4 overlay) and FT3, FT4, GT3, GT4 (with optional
 * reflection overlay and 6-level affine midpoint subdivision in Scratchpad
 * 0x1f8000e8..0x1f800328). */

	.text
	.align	2
	.equ	SP_BASE_HI, 0x1f80

/* GTE COP2 command encodings (c2 <imm25>). */
	.equ	GTE_RTPS,	0x180001	/* cmd=0x01 sf=1 lm=0: single-vertex perspective */
	.equ	GTE_RTPT,	0x280030	/* cmd=0x30 sf=1 lm=0: triple-vertex perspective */
	.equ	GTE_NCLIP,	0x1400006	/* cmd=0x06 sf=0 lm=0: 2D normal-clip cross product */

/* GNU as 2.9.1 requires numeric operands for most registers. Bind the
 * ABI names and the two independent COP2 banks once at assembly time. */
	.macro	render_with_registers zero=$0,v0=$2,v1=$3,a0=$4,a1=$5,a2=$6,a3=$7,t0=$8,t1=$9,t2=$10,t3=$11,t4=$12,t5=$13,t6=$14,t7=$15,s0=$16,s1=$17,s2=$18,s3=$19,s4=$20,s5=$21,s6=$22,t8=$24,ra=$31,GTE_VXY0=$0,GTE_VZ0=$1,GTE_VXY1=$2,GTE_VZ1=$3,GTE_VXY2=$4,GTE_VZ2=$5,GTE_SXY0=$12,GTE_SXY1=$13,GTE_SXY2=$14,GTE_SZ1=$17,GTE_SZ2=$18,GTE_SZ3=$19,GTE_RGB0=$20,GTE_RGB1=$21,GTE_RGB2=$22,GTE_MAC0=$24,GTE_RT11_RT12=$0,GTE_RT13_RT21=$1,GTE_RT22_RT23=$2,GTE_RT31_RT32=$3,GTE_RT33=$4,GTE_TRX=$5,GTE_TRY=$6,GTE_TRZ=$7,GTE_FLAG=$31

/* render_packed_model_gte(const void *model)
 *   In:        $a0 = packed model header (u16 counts at +4..+18 for F3, F4,
 *                        G3, G4, FT3, FT4, GT3, GT4; vertex table ptr at +20;
 *                        primitive streams at +28..+56); Scratchpad camera/OT/
 *                        prim state loaded by caller
 *   Out:       updates Scratchpad SP_PRIM_OUT (104) and links primitives into OT
 *   Clobbers:  $at, $v0-$v1, $a0-$a3, $t0-$t9; COP2 RT/TR loaded from Scratchpad 120..148,
 *              COP2 data V0-V2/SXY/SZ/MAC and ctrl FLAG clobbered
 *   Preserves: $s0-$s7, $gp, $sp, $fp, $ra */
	.globl	render_packed_model_gte
	.ent	render_packed_model_gte
render_packed_model_gte:
.set noreorder
.set noat
	addiu $sp, $sp, -1080
	sw \s2, 1056($sp)
	addu \s2, \a0, \zero
	sw \s0, 1048($sp)
	lui \s0, SP_BASE_HI
	sw \ra, 1076($sp)
	sw \s6, 1072($sp)
	sw \s5, 1068($sp)
	sw \s4, 1064($sp)
	sw \s3, 1060($sp)
	sw \s1, 1052($sp)
	lw \v0, 20(\s2)
	addiu \a2, $sp, 16
	jal transform_packed_model_vectors_to_xy
	sw \v0, 112(\s0)
	lw \v1, 120(\s0)
	lw \v0, 124(\s0)
	ctc2 \v1, \GTE_TRX
	lw \v1, 128(\s0)
	ctc2 \v0, \GTE_TRY
	ctc2 \v1, \GTE_TRZ
	lw \v0, 132(\s0)
	lw \v1, 136(\s0)
	ctc2 \v0, \GTE_RT11_RT12
	lw \v0, 140(\s0)
	ctc2 \v1, \GTE_RT13_RT21
	lw \v1, 144(\s0)
	ctc2 \v0, \GTE_RT22_RT23
	lw \v0, 148(\s0)
	ctc2 \v1, \GTE_RT31_RT32
	ctc2 \v0, \GTE_RT33
	lhu \v0, 4(\s2)
	lw \t2, 28(\s2)
	beq \v0, \zero, .Lf4_pass
	addu \t4, \s0, \zero
	sll \v0, \v0, 0x4
	addu \t5, \t2, \v0
	lw \t1, 104(\t4)
.Lf3_loop:
	lw \a0, 112(\t4)
	lw \v1, 0(\t2)
	lw \t3, 4(\t2)
	sll \v0, \v1, 0x3
	andi \v0, \v0, 0x7f8
	addu \v0, \v0, \a0
	lw \a3, 0(\v0)
	lw \t0, 4(\v0)
	sra \v0, \v1, 0x5
	andi \v0, \v0, 0x7f8
	addu \v0, \v0, \a0
	lw \a1, 0(\v0)
	lw \a2, 4(\v0)
	sra \v0, \v1, 0xd
	andi \v0, \v0, 0x7f8
	addu \v0, \v0, \a0
	lw \v1, 0(\v0)
	lw \v0, 4(\v0)
	mtc2 \a3, \GTE_VXY0
	mtc2 \t0, \GTE_VZ0
	mtc2 \a1, \GTE_VXY2
	mtc2 \a2, \GTE_VZ2
	mtc2 \v1, \GTE_VXY1
	mtc2 \v0, \GTE_VZ1
	c2 GTE_RTPT
	cfc2 \v0, \GTE_FLAG
	mfc2 \a1, \GTE_SZ1
	mfc2 \a2, \GTE_SZ2
	mfc2 \a3, \GTE_SZ3
	c2 GTE_NCLIP
	mfc2 \v1, \GTE_MAC0
	lb \a0, 920(\t4)
	bltz \v0, .Lf3_next
	nop
	bgez \a0, .Lf3_cull_check
	nop
	subu \v1, \zero, \v1
.Lf3_cull_check:
	blez \v1, .Lf3_next
	nop
	lw \v1, 152(\t4)
	andi \v0, \t3, 0x1
	lw \a0, 100(\t4)
	slt $at, \a1, \a2
	bne $at, \v0, .Lf3_z_v01
	nop
	addu \a1, \a2, \zero
.Lf3_z_v01:
	slt $at, \a1, \a3
	bne $at, \v0, .Lf3_z_done
	sra \a1, \a1, 0x0
	sra \a1, \a3, 0x0
.Lf3_z_done:
	sllv \a1, \a1, \v1
	srl \a1, \a1, 0xd
	slti \a3, \a1, 4096
	bne \a3, \zero, .Lf3_ot_clamped
	sll \a1, \a1, 0x2
	addiu \a1, \zero, 16380
.Lf3_ot_clamped:
	addu \a3, \a0, \a1
	sll \v0, \t3, 0x1
	andi \v0, \v0, 0x3c
	addu \a3, \a3, \v0
	addiu \a3, \a3, -32
	lb \v0, 921(\t4)
	nop
	and \v0, \t3, \v0
	bgez \v0, .Lf3_emit
	nop
	lw \v1, 116(\t4)
	lw \a0, 8(\t2)
	srl \v0, \t3, 0x4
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
	sh \a2, 12(\t1)
	sh \a1, 20(\t1)
	sh \v0, 28(\t1)
	swc2 \GTE_SXY0, 8(\t1)
	swc2 \GTE_SXY2, 16(\t1)
	swc2 \GTE_SXY1, 24(\t1)
	lw \v0, 932(\t4)
	lh \v1, 940(\t4)
	lh \a0, 942(\t4)
	sw \v0, 4(\t1)
	sh \v1, 14(\t1)
	sh \a0, 22(\t1)
	addiu \t8, \zero, 7
	sb \t8, 3(\t1)
	sll \v0, \t1, 0x8
	lwl \v1, 2(\a3)
	swl \v0, 2(\a3)
	swl \v1, 2(\t1)
	addiu \t1, \t1, 32
.Lf3_emit:
	lw \v0, 12(\t2)
	lw \v1, 108(\t4)
	lwl \a0, 2(\a3)
	sw \v0, 4(\t1)
	sll \v0, \t1, 0x8
	swl \v0, 2(\a3)
	swc2 \GTE_SXY0, 8(\t1)
	swc2 \GTE_SXY1, 16(\t1)
	swc2 \GTE_SXY2, 12(\t1)
	addiu \v0, \zero, 4
	sb \v0, 3(\t1)
	sltu \v0, \v1, \t1
	swl \a0, 2(\t1)
	bne \v0, \zero, .Lf3_save_prim
	addiu \t1, \t1, 20
.Lf3_next:
	addiu \t2, \t2, 16
	bne \t2, \t5, .Lf3_loop
	nop
.Lf3_save_prim:
	sw \t1, 104(\t4)
/* Pass 2: flat-shaded untextured quads (F4). */
.Lf4_pass:
	lhu \v0, 6(\s2)
	lw \t3, 32(\s2)
	beq \v0, \zero, .Lg3_pass
	lui \t4, SP_BASE_HI
	sll \v0, \v0, 0x4
	addu \t7, \t3, \v0
	lw \t2, 104(\t4)
.Lf4_loop:
	lw \a1, 112(\t4)
	lw \a0, 0(\t3)
	lw \t5, 4(\t3)
	sll \v0, \a0, 0x3
	andi \v0, \v0, 0x7f8
	addu \v0, \v0, \a1
	lw \t0, 0(\v0)
	lw \t1, 4(\v0)
	sra \v0, \a0, 0x5
	andi \v0, \v0, 0x7f8
	addu \v0, \v0, \a1
	lw \a2, 0(\v0)
	lw \a3, 4(\v0)
	sra \v0, \a0, 0xd
	andi \v0, \v0, 0x7f8
	addu \v0, \v0, \a1
	lw \v1, 0(\v0)
	lw \v0, 4(\v0)
	mtc2 \t0, \GTE_VXY2
	mtc2 \t1, \GTE_VZ2
	mtc2 \a2, \GTE_VXY0
	mtc2 \a3, \GTE_VZ0
	mtc2 \v1, \GTE_VXY1
	mtc2 \v0, \GTE_VZ1
	c2 GTE_RTPT
	sra \v0, \a0, 0x15
	andi \v0, \v0, 0x7f8
	addu \v0, \v0, \a1
	lw \v1, 0(\v0)
	lw \v0, 4(\v0)
	cfc2 \a0, \GTE_FLAG
	swc2 \GTE_SXY0, 192(\t4)
	mfc2 \a1, \GTE_SZ1
	mfc2 \t0, \GTE_SZ2
	mfc2 \t1, \GTE_SZ3
	c2 GTE_NCLIP
	mtc2 \v1, \GTE_VXY0
	mtc2 \v0, \GTE_VZ0
	mfc2 \v1, \GTE_MAC0
	c2 GTE_RTPS
	cfc2 \v0, \GTE_FLAG
	mfc2 \t6, \GTE_SZ3
	c2 GTE_NCLIP
	mfc2 \a2, \GTE_MAC0
	or \v0, \a0, \v0
	bltz \v0, .Lf4_next
	nop
	subu \v1, \zero, \v1
	addiu \a3, \v1, -1
	or \v0, \v1, \a2
	lb \a0, 920(\t4)
	beq \v0, \zero, .Lf4_next
	addiu \v1, \a2, -1
	bgez \a0, .Lf4_cull_check
	and \v0, \a3, \v1
	nor \v0, \a3, \v1
.Lf4_cull_check:
	bltz \v0, .Lf4_next
	nop
	andi \v0, \t5, 0x1
	slt $at, \a1, \t0
	bne $at, \v0, .Lf4_z_v01
	nop
	addu \a1, \t0, \zero
.Lf4_z_v01:
	slt $at, \a1, \t1
	bne $at, \v0, .Lf4_z_v02
	nop
	addu \a1, \t1, \zero
.Lf4_z_v02:
	slt $at, \a1, \t6
	bne $at, \v0, .Lf4_z_done
	sra \a1, \a1, 0x0
	sra \a1, \t6, 0x0
.Lf4_z_done:
	lw \v0, 152(\t4)
	lw \v1, 100(\t4)
	sllv \a1, \a1, \v0
	srl \a1, \a1, 0xd
	slti \t0, \a1, 4096
	bne \t0, \zero, .Lf4_ot_clamped
	sll \a1, \a1, 0x2
	addiu \a1, \zero, 16380
.Lf4_ot_clamped:
	addu \t0, \v1, \a1
	sll \v0, \t5, 0x1
	andi \v0, \v0, 0x3c
	addu \t0, \t0, \v0
	addiu \t0, \t0, -32
	lb \v0, 921(\t4)
	nop
	and \v0, \t5, \v0
	bgez \v0, .Lf4_emit
	nop
	lw \v1, 116(\t4)
	lw \a0, 8(\t3)
	srl \v0, \t5, 0x4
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
	sh \a3, 12(\t2)
	sh \a2, 20(\t2)
	sh \a1, 36(\t2)
	sh \v0, 28(\t2)
	lw \v1, 192(\t4)
	swc2 \GTE_SXY1, 8(\t2)
	sw \v1, 16(\t2)
	swc2 \GTE_SXY2, 24(\t2)
	swc2 \GTE_SXY0, 32(\t2)
	lw \v0, 936(\t4)
	lh \v1, 940(\t4)
	lh \a0, 942(\t4)
	sw \v0, 4(\t2)
	sh \v1, 14(\t2)
	sh \a0, 22(\t2)
	addiu \t8, \zero, 9
	sb \t8, 3(\t2)
	sll \v0, \t2, 0x8
	lwl \v1, 2(\t0)
	swl \v0, 2(\t0)
	swl \v1, 2(\t2)
	addiu \t2, \t2, 40
.Lf4_emit:
	lw \v0, 12(\t3)
	lw \a0, 108(\t4)
	sw \v0, 4(\t2)
	lw \v1, 192(\t4)
	lwl \v0, 2(\t0)
	swc2 \GTE_SXY1, 8(\t2)
	sw \v1, 12(\t2)
	swc2 \GTE_SXY2, 16(\t2)
	swc2 \GTE_SXY0, 20(\t2)
	lui \v1, 0x500
	srl \v0, \v0, 0x8
	or \v0, \v0, \v1
	sw \v0, 0(\t2)
	sll \v0, \t2, 0x8
	swl \v0, 2(\t0)
	sltu \v0, \a0, \t2
	bne \v0, \zero, .Lf4_save_prim
	addiu \t2, \t2, 24
.Lf4_next:
	addiu \t3, \t3, 16
	bne \t3, \t7, .Lf4_loop
	nop
.Lf4_save_prim:
	sw \t2, 104(\t4)
/* Pass 3: Gouraud-shaded untextured triangles (G3). */
.Lg3_pass:
	lhu \v1, 8(\s2)
	lw \t2, 36(\s2)
	beq \v1, \zero, .Lg4_pass
	lui \t4, SP_BASE_HI
	sll \v0, \v1, 0x1
	addu \v0, \v0, \v1
	sll \v0, \v0, 0x3
	addu \t5, \t2, \v0
	lw \t1, 104(\t4)
.Lg3_loop:
	lw \a0, 112(\t4)
	lw \v1, 0(\t2)
	lw \t3, 4(\t2)
	sll \v0, \v1, 0x3
	andi \v0, \v0, 0x7f8
	addu \v0, \v0, \a0
	lw \a3, 0(\v0)
	lw \t0, 4(\v0)
	sra \v0, \v1, 0x5
	andi \v0, \v0, 0x7f8
	addu \v0, \v0, \a0
	lw \a1, 0(\v0)
	lw \a2, 4(\v0)
	sra \v0, \v1, 0xd
	andi \v0, \v0, 0x7f8
	addu \v0, \v0, \a0
	lw \v1, 0(\v0)
	lw \v0, 4(\v0)
	mtc2 \a3, \GTE_VXY0
	mtc2 \t0, \GTE_VZ0
	mtc2 \a1, \GTE_VXY2
	mtc2 \a2, \GTE_VZ2
	mtc2 \v1, \GTE_VXY1
	mtc2 \v0, \GTE_VZ1
	c2 GTE_RTPT
	cfc2 \v0, \GTE_FLAG
	mfc2 \a1, \GTE_SZ1
	mfc2 \a2, \GTE_SZ2
	mfc2 \a3, \GTE_SZ3
	c2 GTE_NCLIP
	mfc2 \v1, \GTE_MAC0
	lb \a0, 920(\t4)
	bltz \v0, .Lg3_next
	nop
	bgez \a0, .Lg3_cull_check
	nop
	subu \v1, \zero, \v1
.Lg3_cull_check:
	blez \v1, .Lg3_next
	nop
	lw \v1, 152(\t4)
	andi \v0, \t3, 0x1
	lw \a0, 100(\t4)
	slt $at, \a1, \a2
	bne $at, \v0, .Lg3_z_v01
	nop
	addu \a1, \a2, \zero
.Lg3_z_v01:
	slt $at, \a1, \a3
	bne $at, \v0, .Lg3_z_done
	sra \a1, \a1, 0x0
	sra \a1, \a3, 0x0
.Lg3_z_done:
	sllv \a1, \a1, \v1
	srl \a1, \a1, 0xd
	slti \a3, \a1, 4096
	bne \a3, \zero, .Lg3_ot_clamped
	sll \a1, \a1, 0x2
	addiu \a1, \zero, 16380
.Lg3_ot_clamped:
	addu \a3, \a0, \a1
	sll \v0, \t3, 0x1
	andi \v0, \v0, 0x3c
	addu \a3, \a3, \v0
	addiu \a3, \a3, -32
	lb \v0, 921(\t4)
	nop
	and \v0, \t3, \v0
	bgez \v0, .Lg3_emit
	nop
	lw \v1, 116(\t4)
	lw \a0, 8(\t2)
	srl \v0, \t3, 0x4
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
	sh \a2, 12(\t1)
	sh \a1, 20(\t1)
	sh \v0, 28(\t1)
	swc2 \GTE_SXY0, 8(\t1)
	swc2 \GTE_SXY2, 16(\t1)
	swc2 \GTE_SXY1, 24(\t1)
	lw \v0, 932(\t4)
	lh \v1, 940(\t4)
	lh \a0, 942(\t4)
	sw \v0, 4(\t1)
	sh \v1, 14(\t1)
	sh \a0, 22(\t1)
	addiu \t8, \zero, 7
	sb \t8, 3(\t1)
	sll \v0, \t1, 0x8
	lwl \v1, 2(\a3)
	swl \v0, 2(\a3)
	swl \v1, 2(\t1)
	addiu \t1, \t1, 32
.Lg3_emit:
	lw \v0, 12(\t2)
	lw \v1, 16(\t2)
	lw \a0, 20(\t2)
	lw \a1, 108(\t4)
	lwl \a2, 2(\a3)
	sw \v0, 4(\t1)
	sw \v1, 12(\t1)
	sw \a0, 20(\t1)
	sll \v0, \t1, 0x8
	swl \v0, 2(\a3)
	swc2 \GTE_SXY0, 8(\t1)
	swc2 \GTE_SXY1, 24(\t1)
	swc2 \GTE_SXY2, 16(\t1)
	addiu \v0, \zero, 6
	sb \v0, 3(\t1)
	sltu \v0, \a1, \t1
	swl \a2, 2(\t1)
	bne \v0, \zero, .Lg3_save_prim
	addiu \t1, \t1, 28
.Lg3_next:
	addiu \t2, \t2, 24
	bne \t2, \t5, .Lg3_loop
	nop
.Lg3_save_prim:
	sw \t1, 104(\t4)
/* Pass 4: Gouraud-shaded untextured quads (G4). */
.Lg4_pass:
	lhu \v1, 10(\s2)
	lw \t3, 40(\s2)
	beq \v1, \zero, .Lft3_pass
	lui \t4, SP_BASE_HI
	sll \v0, \v1, 0x3
	subu \v0, \v0, \v1
	sll \v0, \v0, 0x2
	addu \t7, \t3, \v0
	lw \t2, 104(\t4)
.Lg4_loop:
	lw \a1, 112(\t4)
	lw \a0, 0(\t3)
	lw \t5, 4(\t3)
	sll \v0, \a0, 0x3
	andi \v0, \v0, 0x7f8
	addu \v0, \v0, \a1
	lw \t0, 0(\v0)
	lw \t1, 4(\v0)
	sra \v0, \a0, 0x5
	andi \v0, \v0, 0x7f8
	addu \v0, \v0, \a1
	lw \a2, 0(\v0)
	lw \a3, 4(\v0)
	sra \v0, \a0, 0xd
	andi \v0, \v0, 0x7f8
	addu \v0, \v0, \a1
	lw \v1, 0(\v0)
	lw \v0, 4(\v0)
	mtc2 \t0, \GTE_VXY2
	mtc2 \t1, \GTE_VZ2
	mtc2 \a2, \GTE_VXY0
	mtc2 \a3, \GTE_VZ0
	mtc2 \v1, \GTE_VXY1
	mtc2 \v0, \GTE_VZ1
	c2 GTE_RTPT
	sra \v0, \a0, 0x15
	andi \v0, \v0, 0x7f8
	addu \v0, \v0, \a1
	lw \v1, 0(\v0)
	lw \v0, 4(\v0)
	cfc2 \a0, \GTE_FLAG
	swc2 \GTE_SXY0, 192(\t4)
	mfc2 \a1, \GTE_SZ1
	mfc2 \t0, \GTE_SZ2
	mfc2 \t1, \GTE_SZ3
	c2 GTE_NCLIP
	mtc2 \v1, \GTE_VXY0
	mtc2 \v0, \GTE_VZ0
	mfc2 \v1, \GTE_MAC0
	c2 GTE_RTPS
	cfc2 \v0, \GTE_FLAG
	mfc2 \t6, \GTE_SZ3
	c2 GTE_NCLIP
	mfc2 \a2, \GTE_MAC0
	or \v0, \a0, \v0
	bltz \v0, .Lg4_next
	nop
	subu \v1, \zero, \v1
	addiu \a3, \v1, -1
	or \v0, \v1, \a2
	lb \a0, 920(\t4)
	beq \v0, \zero, .Lg4_next
	addiu \v1, \a2, -1
	bgez \a0, .Lg4_cull_check
	and \v0, \a3, \v1
	nor \v0, \a3, \v1
.Lg4_cull_check:
	bltz \v0, .Lg4_next
	nop
	andi \v0, \t5, 0x1
	slt $at, \a1, \t0
	bne $at, \v0, .Lg4_z_v01
	nop
	addu \a1, \t0, \zero
.Lg4_z_v01:
	slt $at, \a1, \t1
	bne $at, \v0, .Lg4_z_v02
	nop
	addu \a1, \t1, \zero
.Lg4_z_v02:
	slt $at, \a1, \t6
	bne $at, \v0, .Lg4_z_done
	sra \a1, \a1, 0x0
	sra \a1, \t6, 0x0
.Lg4_z_done:
	lw \v0, 152(\t4)
	lw \v1, 100(\t4)
	sllv \a1, \a1, \v0
	srl \a1, \a1, 0xd
	slti \t0, \a1, 4096
	bne \t0, \zero, .Lg4_ot_clamped
	sll \a1, \a1, 0x2
	addiu \a1, \zero, 16380
.Lg4_ot_clamped:
	addu \t0, \v1, \a1
	sll \v0, \t5, 0x1
	andi \v0, \v0, 0x3c
	addu \t0, \t0, \v0
	addiu \t0, \t0, -32
	lb \v0, 921(\t4)
	nop
	and \v0, \t5, \v0
	bgez \v0, .Lg4_emit
	nop
	lw \v1, 116(\t4)
	lw \a0, 8(\t3)
	srl \v0, \t5, 0x4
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
	sh \a3, 12(\t2)
	sh \a2, 20(\t2)
	sh \a1, 36(\t2)
	sh \v0, 28(\t2)
	lw \v1, 192(\t4)
	swc2 \GTE_SXY1, 8(\t2)
	sw \v1, 16(\t2)
	swc2 \GTE_SXY2, 24(\t2)
	swc2 \GTE_SXY0, 32(\t2)
	lw \v0, 936(\t4)
	lh \v1, 940(\t4)
	lh \a0, 942(\t4)
	sw \v0, 4(\t2)
	sh \v1, 14(\t2)
	sh \a0, 22(\t2)
	addiu \t8, \zero, 9
	sb \t8, 3(\t2)
	sll \v0, \t2, 0x8
	lwl \v1, 2(\t0)
	swl \v0, 2(\t0)
	swl \v1, 2(\t2)
	addiu \t2, \t2, 40
.Lg4_emit:
	lw \v0, 12(\t3)
	lw \v1, 16(\t3)
	lw \a0, 20(\t3)
	lw \a1, 24(\t3)
	lw \a2, 108(\t4)
	sw \v0, 4(\t2)
	sw \v1, 12(\t2)
	sw \a0, 28(\t2)
	sw \a1, 20(\t2)
	lw \v1, 192(\t4)
	lwl \v0, 2(\t0)
	swc2 \GTE_SXY1, 8(\t2)
	sw \v1, 16(\t2)
	swc2 \GTE_SXY2, 24(\t2)
	swc2 \GTE_SXY0, 32(\t2)
	lui \v1, 0x800
	srl \v0, \v0, 0x8
	or \v0, \v0, \v1
	sw \v0, 0(\t2)
	sll \v0, \t2, 0x8
	swl \v0, 2(\t0)
	sltu \v0, \a2, \t2
	bne \v0, \zero, .Lg4_save_prim
	addiu \t2, \t2, 36
.Lg4_next:
	addiu \t3, \t3, 28
	bne \t3, \t7, .Lg4_loop
	nop
.Lg4_save_prim:
	sw \t2, 104(\t4)
/* Pass 5: flat-shaded textured triangles (FT3) with 6-level affine subdivision. */
.Lft3_pass:
	lhu \v1, 12(\s2)
	lw \s0, 44(\s2)
	beq \v1, \zero, .Lft4_pass
	lui \t6, SP_BASE_HI
	addiu \v0, \zero, 1152
	sh \v0, 916(\t6)
	sll \v0, \v1, 0x3
	subu \v0, \v0, \v1
	sll \v0, \v0, 0x2
	addu \s1, \s0, \v0
	lw \t1, 104(\t6)
.Lft3_loop:
	lw \a0, 112(\t6)
	lw \v1, 0(\s0)
	lw \t4, 4(\s0)
	sll \v0, \v1, 0x3
	andi \v0, \v0, 0x7f8
	addu \v0, \v0, \a0
	lw \a3, 0(\v0)
	lw \t0, 4(\v0)
	sra \v0, \v1, 0x5
	andi \v0, \v0, 0x7f8
	addu \v0, \v0, \a0
	lw \a1, 0(\v0)
	lw \a2, 4(\v0)
	sra \v0, \v1, 0xd
	andi \v0, \v0, 0x7f8
	addu \v0, \v0, \a0
	lw \v1, 0(\v0)
	lw \v0, 4(\v0)
	mtc2 \a3, \GTE_VXY0
	mtc2 \t0, \GTE_VZ0
	mtc2 \a1, \GTE_VXY2
	mtc2 \a2, \GTE_VZ2
	mtc2 \v1, \GTE_VXY1
	mtc2 \v0, \GTE_VZ1
	c2 GTE_RTPT
	cfc2 \v0, \GTE_FLAG
	mfc2 \a1, \GTE_SZ1
	mfc2 \a2, \GTE_SZ2
	mfc2 \a3, \GTE_SZ3
	c2 GTE_NCLIP
	mfc2 \t3, \GTE_MAC0
	lb \v1, 920(\t6)
	bltz \v0, .Lft3_next
	nop
	bgez \v1, .Lft3_cull_check
	nop
	subu \t3, \zero, \t3
.Lft3_cull_check:
	blez \t3, .Lft3_next
	nop
	lw \v1, 152(\t6)
	andi \v0, \t4, 0x1
	lw \a0, 100(\t6)
	slt $at, \a1, \a2
	bne $at, \v0, .Lft3_z_v01
	nop
	addu \a1, \a2, \zero
.Lft3_z_v01:
	slt $at, \a1, \a3
	bne $at, \v0, .Lft3_z_done
	sra \a1, \a1, 0x0
	sra \a1, \a3, 0x0
.Lft3_z_done:
	sllv \a1, \a1, \v1
	srl \a1, \a1, 0xd
	slti \a3, \a1, 4096
	bne \a3, \zero, .Lft3_ot_clamped
	sll \a1, \a1, 0x2
	addiu \a1, \zero, 16380
.Lft3_ot_clamped:
	addu \a3, \a0, \a1
	sll \v0, \t4, 0x1
	andi \v0, \v0, 0x3c
	addu \a3, \a3, \v0
	addiu \a3, \a3, -32
	lb \v0, 921(\t6)
	nop
	and \v0, \t4, \v0
	bgez \v0, .Lft3_subdiv_check
	nop
	lw \v1, 116(\t6)
	lw \a0, 8(\s0)
	srl \v0, \t4, 0x4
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
	sh \a2, 12(\t1)
	sh \a1, 20(\t1)
	sh \v0, 28(\t1)
	swc2 \GTE_SXY0, 8(\t1)
	swc2 \GTE_SXY2, 16(\t1)
	swc2 \GTE_SXY1, 24(\t1)
	lw \v0, 932(\t6)
	lh \v1, 940(\t6)
	lh \a0, 942(\t6)
	sw \v0, 4(\t1)
	sh \v1, 14(\t1)
	sh \a0, 22(\t1)
	addiu \t8, \zero, 7
	sb \t8, 3(\t1)
	sll \v0, \t1, 0x8
	lwl \v1, 2(\a3)
	swl \v0, 2(\a3)
	swl \v1, 2(\t1)
	addiu \t1, \t1, 32
.Lft3_subdiv_check:
	lw \t0, 12(\s0)
	lw \a1, 16(\s0)
	lw \a2, 20(\s0)
	lw \t2, 24(\s0)
	lw \a0, 924(\t6)
	lw \v1, 928(\t6)
	sra \v0, \t4, 0xe
	and \v0, \v0, \v1
	addu \a1, \a1, \v0
	addu \a1, \a1, \a0
	slti \v0, \t3, 1153
	bne \v0, \zero, .Lft3_emit
	nop
	sw \t1, 104(\t6)
	sw \a3, 156(\t6)
	sw \a2, 164(\t6)
	swl \a1, 165(\t6)
	sw \t0, 160(\t6)
	swc2 \GTE_VXY0, 168(\t6)
	swc2 \GTE_VZ0, 172(\t6)
	swc2 \GTE_VXY2, 184(\t6)
	swc2 \GTE_VZ2, 188(\t6)
	swc2 \GTE_VXY1, 200(\t6)
	swc2 \GTE_VZ1, 204(\t6)
	sh \a1, 174(\t6)
	sh \a2, 190(\t6)
	sh \t2, 206(\t6)
	swc2 \GTE_SXY0, 176(\t6)
	swc2 \GTE_SXY2, 192(\t6)
	swc2 \GTE_SXY1, 208(\t6)
	lui \v1, SP_BASE_HI
	ori \v1, \v1, 0xa8
	lui \t2, SP_BASE_HI
	addu \t4, \t2, \zero
	lw \v0, 104(\t4)
	ori \t2, \t2, 0xe8
	sw \v1, 0(\t2)
	lui \v1, SP_BASE_HI
	ori \v1, \v1, 0xb8
	sw \v1, 4(\t2)
	lui \v1, SP_BASE_HI
	ori \v1, \v1, 0xc8
	sw \v1, 8(\t2)
	sw \v0, 904(\t4)
	sw \v0, 908(\t4)
	sll \v0, \v0, 0x8
	swl \v0, 914(\t4)
	addiu \t8, \zero, 7
	sb \t8, 915(\t4)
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
	addiu \v1, \t2, 24
.Lft3_subdiv_proj_loop:
	cfc2 \v0, \GTE_FLAG
	lwc2 \GTE_VXY0, 8(\v1)
	lwc2 \GTE_VZ0, 12(\v1)
	swc2 \GTE_SXY2, 0(\v1)
	c2 GTE_RTPS
	addiu \t1, \t1, 16
	bne \t1, \t3, .Lft3_subdiv_proj_loop
	addiu \v1, \v1, 16
	lw \a2, 104(\t4)
	lw \t7, 160(\t4)
	lwl \t3, 165(\t4)
	lw \t1, 164(\t4)
	lui \t5, 0x7900
	addiu \a3, \zero, 2
	addiu \t0, \t2, 8
.Lft3_subdiv_seam_loop:
	bne \a3, \zero, .Lft3_subdiv_seam_wrap
	addiu \v0, \a3, -1
	addiu \v0, \zero, 2
.Lft3_subdiv_seam_wrap:
	sll \v1, \v0, 0x4
	addiu \v1, \v1, 16
	addu \v1, \t2, \v1
	sll \v0, \v0, 0x2
	addu \v0, \t2, \v0
	lw \a0, 0(\t0)
	lw \v0, 0(\v0)
	addiu \a1, \a2, 32
	lwc2 \GTE_SXY0, 8(\a0)
	lwc2 \GTE_SXY1, 8(\v1)
	lwc2 \GTE_SXY2, 8(\v0)
	swc2 \GTE_SXY0, 8(\a2)
	swc2 \GTE_SXY1, 16(\a2)
	c2 GTE_NCLIP
	lwr \t3, 6(\a0)
	lwr \t1, 6(\v1)
	sw \t3, 12(\a2)
	lwr \v0, 6(\v0)
	sw \t1, 20(\a2)
	subu \a1, \a1, \t5
	sw \v0, 28(\a2)
	sw \a1, 0(\a2)
	mfc2 \v0, \GTE_MAC0
	swc2 \GTE_SXY2, 24(\a2)
	beq \v0, \zero, .Lft3_subdiv_seam_next
	sw \t7, 4(\a2)
	sw \a2, 908(\t4)
	addiu \a2, \a2, 32
.Lft3_subdiv_seam_next:
	addiu \t0, \t0, -4
	addiu \a3, \a3, -1
	bgez \a3, .Lft3_subdiv_seam_loop
	sw \a2, 104(\t4)
	lw \v1, 104(\t4)
	lw \v0, 108(\t4)
	lw \a0, 904(\t4)
	sltu \v0, \v0, \v1
	beq \v0, \zero, .Lft3_subdiv_child_init
	addiu \a2, \zero, 3
	j .Lft3_subdiv_done
	sw \a0, 104(\t4)
.Lft3_subdiv_child_init:
	addiu \v0, \zero, 3
.Lft3_subdiv_child_loop:
	bne \a2, \v0, .Lft3_subdiv_child_corner
	sll \v0, \a2, 0x2
	addiu \t3, \t2, 16
	addiu \t1, \t2, 32
	j .Lft3_subdiv_child_area
	addiu \t0, \t2, 48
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
	addu \t0, \v0, \zero
.Lft3_subdiv_child_area:
	lw \a0, 104(\t4)
	lwc2 \GTE_SXY0, 8(\t3)
	lwc2 \GTE_SXY1, 8(\t1)
	lwc2 \GTE_SXY2, 8(\t0)
	swc2 \GTE_SXY0, 8(\a0)
	swc2 \GTE_SXY1, 16(\a0)
	c2 GTE_NCLIP
	lw \t5, 160(\t4)
	addiu \v0, \a0, 32
	lui \v1, 0x7900
	subu \v0, \v0, \v1
	sw \v0, 0(\a0)
	lhu \a3, 916(\t4)
	lwl \a1, 165(\t4)
	lwr \a1, 6(\t3)
	mfc2 \v0, \GTE_MAC0
	lw \v1, 164(\t4)
	bgez \v0, .Lft3_subdiv_child_abs_area
	swc2 \GTE_SXY2, 24(\a0)
	subu \v0, \zero, \v0
.Lft3_subdiv_child_abs_area:
	sltu \v0, \a3, \v0
	sw \t5, 4(\a0)
	beq \v0, \zero, .Lft3_subdiv_child_emit
	addiu \v0, \t4, 808
	beq \t2, \v0, .Lft3_subdiv_child_next
	nop
	sb \a2, 28(\t2)
	addiu \t2, \t2, 96
	sw \t3, 0(\t2)
	sw \t1, 4(\t2)
	j .Lft3_subdiv_push
	sw \t0, 8(\t2)
.Lft3_subdiv_child_emit:
	lwr \v1, 6(\t1)
	sw \a1, 12(\a0)
	lwr \v0, 6(\t0)
	sw \v1, 20(\a0)
	sw \v0, 28(\a0)
	sw \a0, 908(\t4)
	addiu \a0, \a0, 32
	sw \a0, 104(\t4)
.Lft3_subdiv_child_next:
	addiu \a2, \a2, -1
	bgez \a2, .Lft3_subdiv_child_loop
	addiu \v0, \zero, 3
	addiu \v0, \t4, 232
	beq \t2, \v0, .Lft3_subdiv_finish
	nop
	lbu \a2, -68(\t2)
	j .Lft3_subdiv_child_next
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
	lw \t1, 104(\t6)
	lw \a0, 108(\t6)
	nop
	sltu \v0, \t1, \a0
	bne \v0, \zero, .Lft3_next
	nop
	j .Lft4_pass
	sw \t1, 104(\t6)
.Lft3_emit:
	lw \a0, 108(\t6)
	lwl \v1, 2(\a3)
	sw \t0, 4(\t1)
	sw \a1, 12(\t1)
	sw \a2, 20(\t1)
	sw \t2, 28(\t1)
	sll \v0, \t1, 0x8
	swl \v0, 2(\a3)
	swc2 \GTE_SXY0, 8(\t1)
	swc2 \GTE_SXY1, 24(\t1)
	swc2 \GTE_SXY2, 16(\t1)
	addiu \v0, \zero, 7
	sb \v0, 3(\t1)
	sltu \v0, \a0, \t1
	swl \v1, 2(\t1)
	bne \v0, \zero, .Lft3_save_prim
	addiu \t1, \t1, 32
.Lft3_next:
	addiu \s0, \s0, 28
	bne \s0, \s1, .Lft3_loop
	nop
.Lft3_save_prim:
	sw \t1, 104(\t6)
/* Pass 6: flat-shaded textured quads (FT4) with 6-level affine subdivision. */
.Lft4_pass:
	lhu \v1, 14(\s2)
	lw \s1, 48(\s2)
	beq \v1, \zero, .Lgt3_pass
	lui \t7, SP_BASE_HI
	sll \v0, \v1, 0x3
	subu \v0, \v0, \v1
	sll \v0, \v0, 0x2
	addu \v1, \s1, \v0
	addiu \v0, \zero, 2048
	sh \v0, 916(\t7)
	lw \t2, 104(\t7)
	sw \v1, 948(\t7)
.Lft4_loop:
	lw \a1, 112(\t7)
	lw \a0, 0(\s1)
	lw \t5, 4(\s1)
	sll \v0, \a0, 0x3
	andi \v0, \v0, 0x7f8
	addu \v0, \v0, \a1
	lw \t0, 0(\v0)
	lw \t1, 4(\v0)
	sra \v0, \a0, 0x5
	andi \v0, \v0, 0x7f8
	addu \v0, \v0, \a1
	lw \a2, 0(\v0)
	lw \a3, 4(\v0)
	sra \v0, \a0, 0xd
	andi \v0, \v0, 0x7f8
	addu \v0, \v0, \a1
	lw \v1, 0(\v0)
	lw \v0, 4(\v0)
	mtc2 \t0, \GTE_VXY2
	mtc2 \t1, \GTE_VZ2
	mtc2 \a2, \GTE_VXY0
	mtc2 \a3, \GTE_VZ0
	mtc2 \v1, \GTE_VXY1
	mtc2 \v0, \GTE_VZ1
	c2 GTE_RTPT
	sw \a2, 184(\t7)
	sw \a3, 188(\t7)
	sra \v0, \a0, 0x15
	andi \v0, \v0, 0x7f8
	addu \v0, \v0, \a1
	lw \v1, 0(\v0)
	lw \v0, 4(\v0)
	cfc2 \a0, \GTE_FLAG
	swc2 \GTE_SXY0, 192(\t7)
	mfc2 \a1, \GTE_SZ1
	mfc2 \t0, \GTE_SZ2
	mfc2 \t1, \GTE_SZ3
	c2 GTE_NCLIP
	mtc2 \v1, \GTE_VXY0
	mtc2 \v0, \GTE_VZ0
	mfc2 \v1, \GTE_MAC0
	c2 GTE_RTPS
	cfc2 \v0, \GTE_FLAG
	mfc2 \t4, \GTE_SZ3
	c2 GTE_NCLIP
	mfc2 \a2, \GTE_MAC0
	or \v0, \a0, \v0
	bltz \v0, .Lft4_next
	nop
	subu \v1, \zero, \v1
	addiu \a3, \v1, -1
	addu \t3, \v1, \a2
	or \v0, \v1, \a2
	lb \a0, 920(\t7)
	beq \v0, \zero, .Lft4_next
	addiu \v1, \a2, -1
	bgez \a0, .Lft4_cull_check
	and \v0, \a3, \v1
	nor \v0, \a3, \v1
.Lft4_cull_check:
	bltz \v0, .Lft4_next
	nop
	andi \v0, \t5, 0x1
	slt $at, \a1, \t0
	bne $at, \v0, .Lft4_z_v01
	nop
	addu \a1, \t0, \zero
.Lft4_z_v01:
	slt $at, \a1, \t1
	bne $at, \v0, .Lft4_z_v02
	nop
	addu \a1, \t1, \zero
.Lft4_z_v02:
	slt $at, \a1, \t4
	bne $at, \v0, .Lft4_z_done
	sra \a1, \a1, 0x0
	sra \a1, \t4, 0x0
.Lft4_z_done:
	lw \v0, 152(\t7)
	lw \v1, 100(\t7)
	sllv \a1, \a1, \v0
	srl \a1, \a1, 0xd
	slti \t0, \a1, 4096
	bne \t0, \zero, .Lft4_ot_clamped
	sll \a1, \a1, 0x2
	addiu \a1, \zero, 16380
.Lft4_ot_clamped:
	addu \t0, \v1, \a1
	sll \v0, \t5, 0x1
	andi \v0, \v0, 0x3c
	addu \t0, \t0, \v0
	addiu \t0, \t0, -32
	lb \v0, 921(\t7)
	nop
	and \v0, \t5, \v0
	bgez \v0, .Lft4_subdiv_check
	nop
	lw \v1, 116(\t7)
	lw \a0, 8(\s1)
	srl \v0, \t5, 0x4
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
	sh \a3, 12(\t2)
	sh \a2, 20(\t2)
	sh \a1, 36(\t2)
	sh \v0, 28(\t2)
	lw \v1, 192(\t7)
	swc2 \GTE_SXY1, 8(\t2)
	sw \v1, 16(\t2)
	swc2 \GTE_SXY2, 24(\t2)
	swc2 \GTE_SXY0, 32(\t2)
	lw \v0, 936(\t7)
	lh \v1, 940(\t7)
	lh \a0, 942(\t7)
	sw \v0, 4(\t2)
	sh \v1, 14(\t2)
	sh \a0, 22(\t2)
	addiu \t8, \zero, 9
	sb \t8, 3(\t2)
	sll \v0, \t2, 0x8
	lwl \v1, 2(\t0)
	swl \v0, 2(\t0)
	swl \v1, 2(\t2)
	addiu \t2, \t2, 40
.Lft4_subdiv_check:
	lw \t1, 12(\s1)
	lw \a1, 16(\s1)
	lw \a3, 20(\s1)
	lw \a2, 24(\s1)
	lw \a0, 924(\t7)
	lw \v1, 928(\t7)
	sra \v0, \t5, 0xe
	and \v0, \v0, \v1
	addu \a1, \a1, \v0
	addu \a1, \a1, \a0
	bgez \t3, .Lft4_subdiv_test
	slti \v0, \t3, 2049
	subu \t3, \zero, \t3
	slti \v0, \t3, 2049
.Lft4_subdiv_test:
	bne \v0, \zero, .Lft4_emit
	nop
	sw \t2, 104(\t7)
	sw \t0, 156(\t7)
	sw \t1, 160(\t7)
	swc2 \GTE_VXY2, 168(\t7)
	swc2 \GTE_VZ2, 172(\t7)
	swc2 \GTE_VXY1, 200(\t7)
	swc2 \GTE_VZ1, 204(\t7)
	swc2 \GTE_VXY0, 216(\t7)
	swc2 \GTE_VZ0, 220(\t7)
	swc2 \GTE_SXY1, 176(\t7)
	swc2 \GTE_SXY0, 208(\t7)
	swc2 \GTE_SXY2, 224(\t7)
	sw \a3, 164(\t7)
	swl \a1, 165(\t7)
	srl \v0, \a2, 0x10
	sh \a1, 174(\t7)
	sh \a3, 190(\t7)
	sh \a2, 206(\t7)
	sh \v0, 222(\t7)
	lui \v1, SP_BASE_HI
	ori \v1, \v1, 0xa8
	lui \t5, SP_BASE_HI
	addu \t6, \t5, \zero
	lw \v0, 104(\t6)
	ori \t5, \t5, 0xe8
	sw \v1, 0(\t5)
	lui \v1, SP_BASE_HI
	ori \v1, \v1, 0xb8
	sw \v1, 4(\t5)
	lui \v1, SP_BASE_HI
	ori \v1, \v1, 0xc8
	sw \v1, 8(\t5)
	lui \v1, SP_BASE_HI
	ori \v1, \v1, 0xd8
	sw \v1, 12(\t5)
	sw \v0, 904(\t6)
	sw \v0, 908(\t6)
	sll \v0, \v0, 0x8
	swl \v0, 914(\t6)
	addiu \t8, \zero, 9
	sb \t8, 915(\t6)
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
	addiu \s0, \t4, 80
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
	addiu \v1, \t5, 24
.Lft4_subdiv_proj_loop:
	cfc2 \v0, \GTE_FLAG
	lwc2 \GTE_VXY0, 8(\v1)
	lwc2 \GTE_VZ0, 12(\v1)
	swc2 \GTE_SXY2, 0(\v1)
	c2 GTE_RTPS
	addiu \t4, \t4, 16
	bne \t4, \s0, .Lft4_subdiv_proj_loop
	addiu \v1, \v1, 16
	lw \a2, 104(\t6)
	lw \t2, 160(\t6)
	lwl \t1, 165(\t6)
	lw \a3, 164(\t6)
	lui \t3, 0x7900
	lui \v0, 0xf800
	addu \t2, \t2, \v0
	addiu \a0, \zero, 3
	addiu \t0, \a0, -1
.Lft4_subdiv_seam_loop:
	andi \v0, \t0, 0x3
	sll \a0, \a0, 0x2
	addu \a0, \t5, \a0
	sll \v1, \v0, 0x4
	addiu \v1, \v1, 32
	addu \v1, \t5, \v1
	sll \v0, \v0, 0x2
	addu \v0, \t5, \v0
	lw \a0, 0(\a0)
	lw \v0, 0(\v0)
	addiu \a1, \a2, 32
	lwc2 \GTE_SXY0, 8(\a0)
	lwc2 \GTE_SXY1, 8(\v1)
	lwc2 \GTE_SXY2, 8(\v0)
	swc2 \GTE_SXY0, 8(\a2)
	swc2 \GTE_SXY1, 16(\a2)
	c2 GTE_NCLIP
	lwr \t1, 6(\a0)
	lwr \a3, 6(\v1)
	sw \t1, 12(\a2)
	lwr \v0, 6(\v0)
	sw \a3, 20(\a2)
	subu \a1, \a1, \t3
	sw \v0, 28(\a2)
	sw \a1, 0(\a2)
	mfc2 \v0, \GTE_MAC0
	swc2 \GTE_SXY2, 24(\a2)
	sw \t2, 4(\a2)
	beq \v0, \zero, .Lft4_subdiv_seam_next
	addu \a0, \t0, \zero
	sw \a2, 908(\t6)
	addiu \a2, \a2, 32
	addu \a0, \t0, \zero
.Lft4_subdiv_seam_next:
	sw \a2, 104(\t6)
	bgez \a0, .Lft4_subdiv_seam_loop
	addiu \t0, \a0, -1
	lw \v1, 104(\t6)
	lw \v0, 108(\t6)
	lw \a0, 904(\t6)
	sltu \v0, \v0, \v1
	beq \v0, \zero, .Lft4_subdiv_child_init
	addiu \a3, \zero, 3
	j .Lft4_subdiv_done
	sw \a0, 104(\t6)
.Lft4_subdiv_push_even:
	sw \t2, 0(\t5)
	sw \t1, 4(\t5)
	sw \t3, 8(\t5)
	j .Lft4_subdiv_push
	sw \t0, 12(\t5)
.Lft4_subdiv_child_init:
	addiu \v0, \a3, -1
.Lft4_subdiv_child_loop:
	andi \a0, \v0, 0x3
	sll \v0, \a3, 0x2
	addu \v0, \t5, \v0
	lw \t2, 0(\v0)
	sll \v0, \a3, 0x4
	addiu \v0, \v0, 32
	addu \t1, \t5, \v0
	addiu \t3, \t5, 16
	sll \v0, \a0, 0x4
	addiu \v0, \v0, 32
	addu \t0, \t5, \v0
	lw \a2, 104(\t6)
	lwc2 \GTE_SXY0, 8(\t1)
	lwc2 \GTE_SXY1, 8(\t2)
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
	lwr \v0, 6(\t2)
	lwr \v1, 6(\t1)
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
	sw \t2, 4(\t5)
	sw \t1, 8(\t5)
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
	lw \t2, 104(\t7)
	lw \a0, 108(\t7)
	nop
	sltu \v0, \t2, \a0
	bne \v0, \zero, .Lft4_next
	nop
	j .Lgt3_pass
	sw \t2, 104(\t7)
.Lft4_emit:
	lw \a0, 108(\t7)
	sw \a1, 12(\t2)
	sw \a3, 20(\t2)
	sw \a2, 36(\t2)
	swl \a2, 29(\t2)
	sw \t1, 4(\t2)
	lw \v1, 192(\t7)
	lwl \v0, 2(\t0)
	swc2 \GTE_SXY1, 8(\t2)
	sw \v1, 16(\t2)
	swc2 \GTE_SXY2, 24(\t2)
	swc2 \GTE_SXY0, 32(\t2)
	lui \v1, 0x900
	srl \v0, \v0, 0x8
	or \v0, \v0, \v1
	sw \v0, 0(\t2)
	sll \v0, \t2, 0x8
	swl \v0, 2(\t0)
	sltu \v0, \a0, \t2
	bne \v0, \zero, .Lft4_save_prim
	addiu \t2, \t2, 40
.Lft4_next:
	lw \v1, 948(\t7)
	addiu \s1, \s1, 28
	bne \s1, \v1, .Lft4_loop
	nop
.Lft4_save_prim:
	sw \t2, 104(\t7)
/* Pass 7: Gouraud-shaded textured triangles (GT3) with 6-level affine subdivision. */
.Lgt3_pass:
	lhu \v1, 16(\s2)
	lw \s0, 52(\s2)
	beq \v1, \zero, .Lgt4_pass
	lui \t6, SP_BASE_HI
	addiu \v0, \zero, 1152
	sh \v0, 916(\t6)
	sll \v0, \v1, 0x3
	addu \v0, \v0, \v1
	sll \v0, \v0, 0x2
	addu \s3, \s0, \v0
	lw \t1, 104(\t6)
.Lgt3_loop:
	lw \a0, 112(\t6)
	lw \v1, 0(\s0)
	lw \t7, 4(\s0)
	sll \v0, \v1, 0x3
	andi \v0, \v0, 0x7f8
	addu \v0, \v0, \a0
	lw \a3, 0(\v0)
	lw \t0, 4(\v0)
	sra \v0, \v1, 0x5
	andi \v0, \v0, 0x7f8
	addu \v0, \v0, \a0
	lw \a1, 0(\v0)
	lw \a2, 4(\v0)
	sra \v0, \v1, 0xd
	andi \v0, \v0, 0x7f8
	addu \v0, \v0, \a0
	lw \v1, 0(\v0)
	lw \v0, 4(\v0)
	mtc2 \a3, \GTE_VXY0
	mtc2 \t0, \GTE_VZ0
	mtc2 \a1, \GTE_VXY2
	mtc2 \a2, \GTE_VZ2
	mtc2 \v1, \GTE_VXY1
	mtc2 \v0, \GTE_VZ1
	c2 GTE_RTPT
	cfc2 \v0, \GTE_FLAG
	mfc2 \a1, \GTE_SZ1
	mfc2 \a2, \GTE_SZ2
	mfc2 \a3, \GTE_SZ3
	c2 GTE_NCLIP
	mfc2 \t4, \GTE_MAC0
	lb \v1, 920(\t6)
	bltz \v0, .Lgt3_next
	nop
	bgez \v1, .Lgt3_cull_check
	nop
	subu \t4, \zero, \t4
.Lgt3_cull_check:
	blez \t4, .Lgt3_next
	nop
	lw \v1, 152(\t6)
	andi \v0, \t7, 0x1
	lw \a0, 100(\t6)
	slt $at, \a1, \a2
	bne $at, \v0, .Lgt3_z_v01
	nop
	addu \a1, \a2, \zero
.Lgt3_z_v01:
	slt $at, \a1, \a3
	bne $at, \v0, .Lgt3_z_done
	sra \a1, \a1, 0x0
	sra \a1, \a3, 0x0
.Lgt3_z_done:
	sllv \a1, \a1, \v1
	srl \a1, \a1, 0xd
	slti \a3, \a1, 4096
	bne \a3, \zero, .Lgt3_ot_clamped
	sll \a1, \a1, 0x2
	addiu \a1, \zero, 16380
.Lgt3_ot_clamped:
	addu \a3, \a0, \a1
	sll \v0, \t7, 0x1
	andi \v0, \v0, 0x3c
	addu \a3, \a3, \v0
	addiu \a3, \a3, -32
	lb \v0, 921(\t6)
	nop
	and \v0, \t7, \v0
	bgez \v0, .Lgt3_subdiv_check
	nop
	lw \v1, 116(\t6)
	lw \a0, 8(\s0)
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
	sh \a2, 12(\t1)
	sh \a1, 20(\t1)
	sh \v0, 28(\t1)
	swc2 \GTE_SXY0, 8(\t1)
	swc2 \GTE_SXY2, 16(\t1)
	swc2 \GTE_SXY1, 24(\t1)
	lw \v0, 932(\t6)
	lh \v1, 940(\t6)
	lh \a0, 942(\t6)
	sw \v0, 4(\t1)
	sh \v1, 14(\t1)
	sh \a0, 22(\t1)
	addiu \t8, \zero, 7
	sb \t8, 3(\t1)
	sll \v0, \t1, 0x8
	lwl \v1, 2(\a3)
	swl \v0, 2(\a3)
	swl \v1, 2(\t1)
	addiu \t1, \t1, 32
.Lgt3_subdiv_check:
	lw \a2, 12(\s0)
	lw \t2, 16(\s0)
	lw \t3, 20(\s0)
	lw \a1, 24(\s0)
	lw \t0, 28(\s0)
	lw \t5, 32(\s0)
	lw \a0, 924(\t6)
	lw \v1, 928(\t6)
	sra \v0, \t7, 0xe
	and \v0, \v0, \v1
	addu \a1, \a1, \v0
	addu \a1, \a1, \a0
	slti \v0, \t4, 1153
	bne \v0, \zero, .Lgt3_emit
	nop
	sw \t1, 104(\t6)
	sw \a3, 156(\t6)
	sw \t0, 164(\t6)
	swl \a1, 165(\t6)
	sw \a2, 160(\t6)
	sw \a2, 180(\t6)
	sw \t2, 196(\t6)
	sw \t3, 212(\t6)
	swc2 \GTE_VXY0, 168(\t6)
	swc2 \GTE_VZ0, 172(\t6)
	swc2 \GTE_VXY2, 184(\t6)
	swc2 \GTE_VZ2, 188(\t6)
	swc2 \GTE_VXY1, 200(\t6)
	swc2 \GTE_VZ1, 204(\t6)
	sh \a1, 174(\t6)
	sh \t0, 190(\t6)
	sh \t5, 206(\t6)
	swc2 \GTE_SXY0, 176(\t6)
	swc2 \GTE_SXY2, 192(\t6)
	swc2 \GTE_SXY1, 208(\t6)
	lui \v1, SP_BASE_HI
	ori \v1, \v1, 0xa8
	lui \t2, SP_BASE_HI
	addu \t5, \t2, \zero
	lw \v0, 104(\t5)
	ori \t2, \t2, 0xe8
	sw \v1, 0(\t2)
	lui \v1, SP_BASE_HI
	ori \v1, \v1, 0xb8
	sw \v1, 4(\t2)
	lui \v1, SP_BASE_HI
	ori \v1, \v1, 0xc8
	sw \v1, 8(\t2)
	sw \v0, 904(\t5)
	sw \v0, 908(\t5)
	sll \v0, \v0, 0x8
	swl \v0, 914(\t5)
	addiu \t8, \zero, 9
	sb \t8, 915(\t5)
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
	addiu \v1, \t2, 24
.Lgt3_subdiv_proj_loop:
	cfc2 \v0, \GTE_FLAG
	lwc2 \GTE_VXY0, 8(\v1)
	lwc2 \GTE_VZ0, 12(\v1)
	swc2 \GTE_SXY2, 0(\v1)
	c2 GTE_RTPS
	addiu \t1, \t1, 16
	bne \t1, \t3, .Lgt3_subdiv_proj_loop
	addiu \v1, \v1, 16
	lw \a1, 104(\t5)
	lbu \s1, 163(\t5)
	lwl \t4, 165(\t5)
	lw \t3, 164(\t5)
	lui \t7, 0x7700
	addiu \a2, \zero, 2
	addiu \t1, \t2, 8
.Lgt3_subdiv_seam_loop:
	bne \a2, \zero, .Lgt3_subdiv_seam_wrap
	addiu \v1, \a2, -1
	addiu \v1, \zero, 2
.Lgt3_subdiv_seam_wrap:
	sll \v0, \v1, 0x4
	addiu \v0, \v0, 16
	addu \t0, \t2, \v0
	sll \v0, \v1, 0x2
	addu \v0, \t2, \v0
	lw \a0, 0(\t1)
	lw \a3, 0(\v0)
	addiu \v1, \a1, 40
	lwc2 \GTE_SXY0, 8(\a0)
	lwc2 \GTE_SXY1, 8(\t0)
	lwc2 \GTE_SXY2, 8(\a3)
	swc2 \GTE_SXY0, 8(\a1)
	swc2 \GTE_SXY1, 20(\a1)
	c2 GTE_NCLIP
	lwr \t4, 6(\a0)
	lwr \t3, 6(\t0)
	sw \t4, 12(\a1)
	lwr \v0, 6(\a3)
	sw \t3, 24(\a1)
	subu \v1, \v1, \t7
	sw \v0, 36(\a1)
	sw \v1, 0(\a1)
	mfc2 \v0, \GTE_MAC0
	lw \a0, 12(\a0)
	beq \v0, \zero, .Lgt3_subdiv_seam_next
	swc2 \GTE_SXY2, 32(\a1)
	lw \v1, 12(\t0)
	sw \a0, 4(\a1)
	lw \v0, 12(\a3)
	sw \v1, 16(\a1)
	sw \v0, 28(\a1)
	sb \s1, 7(\a1)
	sw \a1, 908(\t5)
	addiu \a1, \a1, 40
.Lgt3_subdiv_seam_next:
	addiu \t1, \t1, -4
	addiu \a2, \a2, -1
	bgez \a2, .Lgt3_subdiv_seam_loop
	sw \a1, 104(\t5)
	lw \v1, 104(\t5)
	lw \v0, 108(\t5)
	lw \a0, 904(\t5)
	sltu \v0, \v0, \v1
	beq \v0, \zero, .Lgt3_subdiv_child_init
	addiu \a2, \zero, 3
	j .Lgt3_subdiv_done
	sw \a0, 104(\t5)
.Lgt3_subdiv_child_init:
	addiu \v0, \zero, 3
.Lgt3_subdiv_child_loop:
	bne \a2, \v0, .Lgt3_subdiv_child_corner
	sll \v0, \a2, 0x2
	addiu \t3, \t2, 16
	addiu \t1, \t2, 32
	j .Lgt3_subdiv_child_area
	addiu \t0, \t2, 48
.Lgt3_subdiv_child_corner:
	addu \v0, \t2, \v0
	lw \t3, 0(\v0)
	sll \v0, \a2, 0x4
	addiu \v0, \v0, 16
	addu \t1, \t2, \v0
	beq \a2, \zero, .Lgt3_subdiv_child_wrap
	addiu \v1, \t2, 16
	addiu \v0, \a2, -1
	sll \v0, \v0, 0x4
	j .Lgt3_subdiv_child_v2
	addu \v0, \v1, \v0
.Lgt3_subdiv_child_wrap:
	addiu \v0, \t2, 48
.Lgt3_subdiv_child_v2:
	addu \t0, \v0, \zero
.Lgt3_subdiv_child_area:
	lw \a0, 104(\t5)
	lwc2 \GTE_SXY0, 8(\t3)
	lwc2 \GTE_SXY1, 8(\t1)
	lwc2 \GTE_SXY2, 8(\t0)
	swc2 \GTE_SXY0, 8(\a0)
	swc2 \GTE_SXY1, 20(\a0)
	c2 GTE_NCLIP
	addiu \a3, \a0, 40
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
	subu \a3, \a3, \v1
	subu \v0, \zero, \v0
.Lgt3_subdiv_child_abs_area:
	sltu \v0, \t4, \v0
	sw \a3, 0(\a0)
	beq \v0, \zero, .Lgt3_subdiv_child_emit
	addiu \v0, \t5, 808
	beq \t2, \v0, .Lgt3_subdiv_child_next
	sll \v0, \a2, 0x6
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
.Lgt3_subdiv_child_emit:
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
.Lgt3_subdiv_child_next:
	addiu \a2, \a2, -1
	bgez \a2, .Lgt3_subdiv_child_loop
	addiu \v0, \zero, 3
	addiu \v0, \t5, 232
	beq \t2, \v0, .Lgt3_subdiv_finish
	nop
	lbu \a2, -65(\t2)
	addiu \t2, \t2, -96
	j .Lgt3_subdiv_child_next
	srl \a2, \a2, 0x6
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
	lw \t1, 104(\t6)
	lw \a0, 108(\t6)
	nop
	sltu \v0, \t1, \a0
	bne \v0, \zero, .Lgt3_next
	nop
	j .Lgt4_pass
	sw \t1, 104(\t6)
.Lgt3_emit:
	lw \a0, 108(\t6)
	lwl \v1, 2(\a3)
	sw \a2, 4(\t1)
	sw \t2, 16(\t1)
	sw \t3, 28(\t1)
	sw \a1, 12(\t1)
	sw \t0, 24(\t1)
	sw \t5, 36(\t1)
	sll \v0, \t1, 0x8
	swl \v0, 2(\a3)
	swc2 \GTE_SXY0, 8(\t1)
	swc2 \GTE_SXY1, 32(\t1)
	swc2 \GTE_SXY2, 20(\t1)
	addiu \v0, \zero, 9
	sb \v0, 3(\t1)
	sltu \v0, \a0, \t1
	swl \v1, 2(\t1)
	bne \v0, \zero, .Lgt3_save_prim
	addiu \t1, \t1, 40
.Lgt3_next:
	addiu \s0, \s0, 36
	bne \s0, \s3, .Lgt3_loop
	nop
.Lgt3_save_prim:
	sw \t1, 104(\t6)
/* Pass 8: Gouraud-shaded textured quads (GT4) with 6-level affine subdivision. */
.Lgt4_pass:
	lhu \a0, 18(\s2)
	lw \s5, 56(\s2)
	beq \a0, \zero, .Lreturn
	lui \s4, SP_BASE_HI
	sll \v0, \a0, 0x2
	addu \v0, \v0, \a0
	sll \v0, \v0, 0x3
	addu \v1, \s5, \v0
	addiu \v0, \zero, 2048
	sh \v0, 916(\s4)
	lw \t2, 104(\s4)
	sw \v1, 948(\s4)
.Lgt4_loop:
	lw \a1, 112(\s4)
	lw \a0, 0(\s5)
	lw \t7, 4(\s5)
	sll \v0, \a0, 0x3
	andi \v0, \v0, 0x7f8
	addu \v0, \v0, \a1
	lw \t0, 0(\v0)
	lw \t1, 4(\v0)
	sra \v0, \a0, 0x5
	andi \v0, \v0, 0x7f8
	addu \v0, \v0, \a1
	lw \a2, 0(\v0)
	lw \a3, 4(\v0)
	sra \v0, \a0, 0xd
	andi \v0, \v0, 0x7f8
	addu \v0, \v0, \a1
	lw \v1, 0(\v0)
	lw \v0, 4(\v0)
	mtc2 \t0, \GTE_VXY2
	mtc2 \t1, \GTE_VZ2
	mtc2 \a2, \GTE_VXY0
	mtc2 \a3, \GTE_VZ0
	mtc2 \v1, \GTE_VXY1
	mtc2 \v0, \GTE_VZ1
	c2 GTE_RTPT
	sw \a2, 184(\s4)
	sw \a3, 188(\s4)
	sra \v0, \a0, 0x15
	andi \v0, \v0, 0x7f8
	addu \v0, \v0, \a1
	lw \v1, 0(\v0)
	lw \v0, 4(\v0)
	cfc2 \a0, \GTE_FLAG
	swc2 \GTE_SXY0, 192(\s4)
	mfc2 \a1, \GTE_SZ1
	mfc2 \t0, \GTE_SZ2
	mfc2 \t1, \GTE_SZ3
	c2 GTE_NCLIP
	mtc2 \v1, \GTE_VXY0
	mtc2 \v0, \GTE_VZ0
	mfc2 \v1, \GTE_MAC0
	c2 GTE_RTPS
	cfc2 \v0, \GTE_FLAG
	mfc2 \t3, \GTE_SZ3
	c2 GTE_NCLIP
	mfc2 \a2, \GTE_MAC0
	or \v0, \a0, \v0
	bltz \v0, .Lgt4_next
	nop
	subu \v1, \zero, \v1
	addiu \a3, \v1, -1
	addu \t6, \v1, \a2
	or \v0, \v1, \a2
	lb \a0, 920(\s4)
	beq \v0, \zero, .Lgt4_next
	addiu \v1, \a2, -1
	bgez \a0, .Lgt4_cull_check
	and \v0, \a3, \v1
	nor \v0, \a3, \v1
.Lgt4_cull_check:
	bltz \v0, .Lgt4_next
	nop
	andi \v0, \t7, 0x1
	slt $at, \a1, \t0
	bne $at, \v0, .Lgt4_z_v01
	nop
	addu \a1, \t0, \zero
.Lgt4_z_v01:
	slt $at, \a1, \t1
	bne $at, \v0, .Lgt4_z_v02
	nop
	addu \a1, \t1, \zero
.Lgt4_z_v02:
	slt $at, \a1, \t3
	bne $at, \v0, .Lgt4_z_done
	sra \a1, \a1, 0x0
	sra \a1, \t3, 0x0
.Lgt4_z_done:
	lw \v0, 152(\s4)
	lw \v1, 100(\s4)
	sllv \a1, \a1, \v0
	srl \a1, \a1, 0xd
	slti \t0, \a1, 4096
	bne \t0, \zero, .Lgt4_ot_clamped
	sll \a1, \a1, 0x2
	addiu \a1, \zero, 16380
.Lgt4_ot_clamped:
	addu \t0, \v1, \a1
	sll \v0, \t7, 0x1
	andi \v0, \v0, 0x3c
	addu \t0, \t0, \v0
	addiu \t0, \t0, -32
	lb \v0, 921(\s4)
	nop
	and \v0, \t7, \v0
	bgez \v0, .Lgt4_subdiv_check
	nop
	lw \v1, 116(\s4)
	lw \a0, 8(\s5)
	srl \v0, \t7, 0x4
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
	sh \a3, 12(\t2)
	sh \a2, 20(\t2)
	sh \a1, 36(\t2)
	sh \v0, 28(\t2)
	lw \v1, 192(\s4)
	swc2 \GTE_SXY1, 8(\t2)
	sw \v1, 16(\t2)
	swc2 \GTE_SXY2, 24(\t2)
	swc2 \GTE_SXY0, 32(\t2)
	lw \v0, 936(\s4)
	lh \v1, 940(\s4)
	lh \a0, 942(\s4)
	sw \v0, 4(\t2)
	sh \v1, 14(\t2)
	sh \a0, 22(\t2)
	addiu \t8, \zero, 9
	sb \t8, 3(\t2)
	sll \v0, \t2, 0x8
	lwl \v1, 2(\t0)
	swl \v0, 2(\t0)
	swl \v1, 2(\t2)
	addiu \t2, \t2, 40
.Lgt4_subdiv_check:
	lw \t1, 12(\s5)
	lw \t3, 16(\s5)
	lw \t4, 20(\s5)
	lw \t5, 24(\s5)
	lw \a1, 28(\s5)
	lw \a3, 32(\s5)
	lw \a2, 36(\s5)
	lw \a0, 924(\s4)
	lw \v1, 928(\s4)
	sra \v0, \t7, 0xe
	and \v0, \v0, \v1
	addu \a1, \a1, \v0
	addu \a1, \a1, \a0
	bgez \t6, .Lgt4_subdiv_test
	slti \v0, \t6, 2049
	subu \t6, \zero, \t6
	slti \v0, \t6, 2049
.Lgt4_subdiv_test:
	bne \v0, \zero, .Lgt4_emit
	nop
	sw \t2, 104(\s4)
	sw \t0, 156(\s4)
	sw \t1, 160(\s4)
	sw \t1, 180(\s4)
	sw \t3, 196(\s4)
	sw \t4, 212(\s4)
	sw \t5, 228(\s4)
	swc2 \GTE_VXY2, 168(\s4)
	swc2 \GTE_VZ2, 172(\s4)
	swc2 \GTE_VXY1, 200(\s4)
	swc2 \GTE_VZ1, 204(\s4)
	swc2 \GTE_VXY0, 216(\s4)
	swc2 \GTE_VZ0, 220(\s4)
	swc2 \GTE_SXY1, 176(\s4)
	swc2 \GTE_SXY0, 208(\s4)
	swc2 \GTE_SXY2, 224(\s4)
	sw \a3, 164(\s4)
	swl \a1, 165(\s4)
	srl \v0, \a2, 0x10
	sh \a1, 174(\s4)
	sh \a3, 190(\s4)
	sh \a2, 206(\s4)
	sh \v0, 222(\s4)
	sw \t1, 180(\s4)
	swc2 \GTE_RGB0, 196(\s4)
	swc2 \GTE_RGB1, 212(\s4)
	swc2 \GTE_RGB2, 228(\s4)
	lui \v1, SP_BASE_HI
	ori \v1, \v1, 0xa8
	lui \s2, SP_BASE_HI
	addu \s3, \s2, \zero
	lw \v0, 104(\s3)
	ori \s2, \s2, 0xe8
	sw \v1, 0(\s2)
	lui \v1, SP_BASE_HI
	ori \v1, \v1, 0xb8
	sw \v1, 4(\s2)
	lui \v1, SP_BASE_HI
	ori \v1, \v1, 0xc8
	sw \v1, 8(\s2)
	lui \v1, SP_BASE_HI
	ori \v1, \v1, 0xd8
	sw \v1, 12(\s2)
	sw \v0, 904(\s3)
	sw \v0, 908(\s3)
	sll \v0, \v0, 0x8
	swl \v0, 914(\s3)
	addiu \t8, \zero, 12
	sb \t8, 915(\s3)
.Lgt4_subdiv_push:
	addiu \s1, \s2, 16
	lw \t0, 0(\s2)
	lw \t1, 4(\s2)
	lw \t2, 8(\s2)
	lw \t3, 12(\s2)
	lh \a2, 0(\t0)
	lh \v1, 0(\t1)
	lh \a1, 0(\t2)
	addu \a3, \a2, \v1
	sra \v0, \a3, 0x1
	sh \v0, 16(\s1)
	lh \a0, 0(\t3)
	addu \v0, \v1, \a1
	sra \v0, \v0, 0x1
	sh \v0, 32(\s1)
	addu \v1, \a1, \a0
	sra \v0, \v1, 0x1
	sh \v0, 48(\s1)
	addu \v0, \a0, \a2
	sra \v0, \v0, 0x1
	sh \v0, 64(\s1)
	addu \v0, \a3, \v1
	sra \v0, \v0, 0x2
	sh \v0, 16(\s2)
	lh \a2, 2(\t0)
	lh \v1, 2(\t1)
	lh \a1, 2(\t2)
	addu \a3, \a2, \v1
	sra \v0, \a3, 0x1
	sh \v0, 18(\s1)
	lh \a0, 2(\t3)
	addu \v0, \v1, \a1
	sra \v0, \v0, 0x1
	sh \v0, 34(\s1)
	addu \v1, \a1, \a0
	sra \v0, \v1, 0x1
	sh \v0, 50(\s1)
	addu \v0, \a0, \a2
	sra \v0, \v0, 0x1
	sh \v0, 66(\s1)
	addu \v0, \a3, \v1
	sra \v0, \v0, 0x2
	sh \v0, 2(\s1)
	lh \a2, 4(\t0)
	lh \v1, 4(\t1)
	lh \a1, 4(\t2)
	addu \a3, \a2, \v1
	sra \v0, \a3, 0x1
	sh \v0, 20(\s1)
	lh \a0, 4(\t3)
	addu \v0, \v1, \a1
	sra \v0, \v0, 0x1
	sh \v0, 36(\s1)
	addu \v1, \a1, \a0
	sra \v0, \v1, 0x1
	sh \v0, 52(\s1)
	addu \v0, \a0, \a2
	sra \v0, \v0, 0x1
	sh \v0, 68(\s1)
	addu \v0, \a3, \v1
	sra \v0, \v0, 0x2
	sh \v0, 4(\s1)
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
	sw \a1, 28(\s1)
	lw \a0, 12(\t3)
	lui $at, 0xfe
	ori $at, $at, 0xfefe
	and \v1, \v1, $at
	addu \v0, \v0, \v1
	sra \v0, \v0, 0x1
	sw \v0, 44(\s1)
	lui $at, 0xfe
	ori $at, $at, 0xfefe
	and \a0, \a0, $at
	addu \v1, \v1, \a0
	sra \v1, \v1, 0x1
	sw \v1, 60(\s1)
	lui $at, 0xfe
	ori $at, $at, 0xfefe
	and \a1, \a1, $at
	addu \v0, \a0, \a2
	sra \v0, \v0, 0x1
	sw \v0, 76(\s1)
	lui $at, 0xfe
	ori $at, $at, 0xfefe
	and \v1, \v1, $at
	addu \v0, \a1, \v1
	sra \v0, \v0, 0x1
	sw \v0, 12(\s1)
	lwc2 \GTE_VXY0, 0(\s1)
	lwc2 \GTE_VZ0, 4(\s1)
	addiu \s6, \s1, 80
	c2 GTE_RTPS
	lbu \a2, 6(\t0)
	lbu \v1, 6(\t1)
	lbu \a1, 6(\t2)
	addu \a3, \a2, \v1
	sra \v0, \a3, 0x1
	sb \v0, 22(\s1)
	lbu \a0, 6(\t3)
	addu \v0, \v1, \a1
	sra \v0, \v0, 0x1
	sb \v0, 38(\s1)
	addu \v1, \a1, \a0
	sra \v0, \v1, 0x1
	sb \v0, 54(\s1)
	addu \v0, \a0, \a2
	sra \v0, \v0, 0x1
	sb \v0, 70(\s1)
	addu \v0, \a3, \v1
	sra \v0, \v0, 0x2
	sb \v0, 6(\s1)
	lbu \a2, 7(\t0)
	lbu \v1, 7(\t1)
	lbu \a1, 7(\t2)
	addu \a3, \a2, \v1
	sra \v0, \a3, 0x1
	sb \v0, 23(\s1)
	lbu \a0, 7(\t3)
	addu \v0, \v1, \a1
	sra \v0, \v0, 0x1
	sb \v0, 39(\s1)
	addu \v1, \a1, \a0
	sra \v0, \v1, 0x1
	sb \v0, 55(\s1)
	addu \v0, \a0, \a2
	sra \v0, \v0, 0x1
	sb \v0, 71(\s1)
	addu \v0, \a3, \v1
	sra \v0, \v0, 0x2
	sb \v0, 7(\s1)
	addiu \s0, \s2, 24
.Lgt4_subdiv_proj_loop:
	jal gpu_dma_sync			/* retail quirk: stray call instead of cfc2 \v0, \ra */
	nop
	lwc2 \GTE_VXY0, 8(\s0)
	lwc2 \GTE_VZ0, 12(\s0)
	swc2 \GTE_SXY2, 0(\s0)
	c2 GTE_RTPS
	addiu \s1, \s1, 16
	bne \s1, \s6, .Lgt4_subdiv_proj_loop
	addiu \s0, \s0, 16
	lw \a1, 104(\s3)
	lbu \t3, 163(\s3)
	lwl \t1, 165(\s3)
	lw \t0, 164(\s3)
	lui \t4, 0x7700
	addiu \t3, \t3, -8
	addiu \a0, \zero, 3
	addiu \t2, \a0, -1
.Lgt4_subdiv_seam_loop:
	andi \v1, \t2, 0x3
	sll \a0, \a0, 0x2
	addu \a0, \s2, \a0
	sll \v0, \v1, 0x4
	addiu \v0, \v0, 32
	addu \a3, \s2, \v0
	sll \v1, \v1, 0x2
	addu \v1, \s2, \v1
	lw \a0, 0(\a0)
	lw \a2, 0(\v1)
	addiu \v1, \a1, 40
	lwc2 \GTE_SXY0, 8(\a0)
	lwc2 \GTE_SXY1, 8(\a3)
	lwc2 \GTE_SXY2, 8(\a2)
	swc2 \GTE_SXY0, 8(\a1)
	swc2 \GTE_SXY1, 20(\a1)
	c2 GTE_NCLIP
	lwr \t1, 6(\a0)
	lwr \t0, 6(\a3)
	sw \t1, 12(\a1)
	lwr \v0, 6(\a2)
	sw \t0, 24(\a1)
	subu \v1, \v1, \t4
	sw \v0, 36(\a1)
	sw \v1, 0(\a1)
	mfc2 \v0, \GTE_MAC0
	lw \a0, 12(\a0)
	beq \v0, \zero, .Lgt4_subdiv_seam_next
	swc2 \GTE_SXY2, 32(\a1)
	lw \v1, 12(\a3)
	sw \a0, 4(\a1)
	lw \v0, 12(\a2)
	sw \v1, 16(\a1)
	sw \v0, 28(\a1)
	sb \t3, 7(\a1)
	sw \a1, 908(\s3)
	addiu \a1, \a1, 40
.Lgt4_subdiv_seam_next:
	addu \a0, \t2, \zero
	sw \a1, 104(\s3)
	bgez \a0, .Lgt4_subdiv_seam_loop
	addiu \t2, \a0, -1
	lw \v1, 104(\s3)
	lw \v0, 108(\s3)
	lw \a0, 904(\s3)
	sltu \v0, \v0, \v1
	beq \v0, \zero, .Lgt4_subdiv_child_init
	addiu \a3, \zero, 3
	j .Lgt4_subdiv_done
	sw \a0, 104(\s3)
.Lgt4_subdiv_push_even:
	sw \t2, 0(\s2)
	sw \t1, 4(\s2)
	sw \t3, 8(\s2)
	j .Lgt4_subdiv_push
	sw \t0, 12(\s2)
.Lgt4_subdiv_child_init:
	addiu \v0, \a3, -1
.Lgt4_subdiv_child_loop:
	andi \a0, \v0, 0x3
	sll \v0, \a3, 0x2
	addu \v0, \s2, \v0
	lw \t2, 0(\v0)
	sll \v0, \a3, 0x4
	addiu \v0, \v0, 32
	addu \t1, \s2, \v0
	addiu \t3, \s2, 16
	sll \v0, \a0, 0x4
	addiu \v0, \v0, 32
	addu \t0, \s2, \v0
	lw \a2, 104(\s3)
	lwc2 \GTE_SXY0, 8(\t1)
	lwc2 \GTE_SXY1, 8(\t2)
	lwc2 \GTE_SXY2, 8(\t3)
	swc2 \GTE_SXY0, 20(\a2)
	swc2 \GTE_SXY1, 8(\a2)
	c2 GTE_NCLIP
	lw \v0, 12(\t2)
	lw \v1, 12(\t1)
	sw \v0, 4(\a2)
	lw \a0, 12(\t3)
	sw \v1, 16(\a2)
	lw \v0, 12(\t0)
	sw \a0, 28(\a2)
	sw \v0, 40(\a2)
	mfc2 \a1, \GTE_MAC0
	lwc2 \GTE_SXY0, 8(\t0)
	lwl \v0, 165(\s3)
	lw \v1, 164(\s3)
	c2 GTE_NCLIP
	lwr \v0, 6(\t2)
	lwr \v1, 6(\t1)
	sw \v0, 12(\a2)
	lwr \a0, 6(\t3)
	sw \v1, 24(\a2)
	lwr \v0, 6(\t0)
	sw \a0, 48(\a2)
	sw \v0, 36(\a2)
	mfc2 \v0, \GTE_MAC0
	lhu \v1, 916(\s3)
	subu \v0, \a1, \v0
	bgez \v0, .Lgt4_subdiv_child_abs_area
	swc2 \GTE_SXY0, 32(\a2)
	subu \v0, \zero, \v0
.Lgt4_subdiv_child_abs_area:
	sltu \v0, \v1, \v0
	swc2 \GTE_SXY2, 44(\a2)
	bne \v0, \zero, .Lgt4_subdiv_child_recurse
	addiu \v0, \s3, 808
	lbu \v1, 163(\s3)
	addiu \v0, \a2, 52
	lui \a0, 0x7400
	subu \v0, \v0, \a0
	sw \v0, 0(\a2)
	sb \v1, 7(\a2)
	sw \a2, 908(\s3)
	addiu \a2, \a2, 52
	sw \a2, 104(\s3)
	j .Lgt4_subdiv_child_next
	addiu \a3, \a3, -1
.Lgt4_subdiv_child_recurse:
	beq \s2, \v0, .Lgt4_subdiv_child_dec
	sll \v0, \a3, 0x6
	lbu \a0, 31(\s2)
	nop
	andi \v1, \a0, 0x3f
	or \a0, \v1, \v0
	sb \a0, 31(\s2)
	beq \a0, \zero, .Lgt4_subdiv_push_even
	addiu \s2, \s2, 96
	sw \t0, 0(\s2)
	sw \t2, 4(\s2)
	sw \t1, 8(\s2)
	j .Lgt4_subdiv_push
	sw \t3, 12(\s2)
.Lgt4_subdiv_child_dec:
	addiu \a3, \a3, -1
.Lgt4_subdiv_child_next:
	bgez \a3, .Lgt4_subdiv_child_loop
	addiu \v0, \a3, -1
	addiu \v0, \s3, 232
	beq \s2, \v0, .Lgt4_subdiv_finish
	nop
	lbu \a3, -65(\s2)
	addiu \s2, \s2, -96
	j .Lgt4_subdiv_child_dec
	srl \a3, \a3, 0x6
.Lgt4_subdiv_finish:
	lw \a2, 104(\s3)
	lw \v0, 108(\s3)
	lw \v1, 904(\s3)
	sltu \v0, \v0, \a2
	beq \v0, \zero, .Lgt4_subdiv_splice
	nop
	j .Lgt4_subdiv_done
	sw \v1, 104(\s3)
.Lgt4_subdiv_splice:
	lw \a0, 156(\s3)
	beq \a2, \v1, .Lgt4_subdiv_done
	sll \a1, \v1, 0x8
	lw \v1, 908(\s3)
	lwl \v0, 2(\a0)
	swl \a1, 2(\a0)
	swl \v0, 2(\v1)
.Lgt4_subdiv_done:
	lw \t2, 104(\s4)
	lw \a0, 108(\s4)
	nop
	sltu \v0, \t2, \a0
	bne \v0, \zero, .Lgt4_next
	nop
	j .Lreturn
	sw \t2, 104(\s4)
.Lgt4_emit:
	lw \a0, 108(\s4)
	sw \a1, 12(\t2)
	sw \a3, 24(\t2)
	sw \a2, 48(\t2)
	swl \a2, 37(\t2)
	sw \t1, 4(\t2)
	sw \t3, 16(\t2)
	sw \t4, 40(\t2)
	sw \t5, 28(\t2)
	lw \v1, 192(\s4)
	lwl \v0, 2(\t0)
	swc2 \GTE_SXY1, 8(\t2)
	sw \v1, 20(\t2)
	swc2 \GTE_SXY2, 32(\t2)
	swc2 \GTE_SXY0, 44(\t2)
	lui \v1, 0xc00
	srl \v0, \v0, 0x8
	or \v0, \v0, \v1
	sw \v0, 0(\t2)
	sll \v0, \t2, 0x8
	swl \v0, 2(\t0)
	sltu \v0, \a0, \t2
	bne \v0, \zero, .Lgt4_save_prim
	addiu \t2, \t2, 52
.Lgt4_next:
	lw \v1, 948(\s4)
	addiu \s5, \s5, 40
	bne \s5, \v1, .Lgt4_loop
	nop
.Lgt4_save_prim:
	sw \t2, 104(\s4)
.Lreturn:
	lw \ra, 1076($sp)
	lw \s6, 1072($sp)
	lw \s5, 1068($sp)
	lw \s4, 1064($sp)
	lw \s3, 1060($sp)
	lw \s2, 1056($sp)
	lw \s1, 1052($sp)
	lw \s0, 1048($sp)
	jr \ra
	addiu $sp, $sp, 1080
.set at
.set reorder
	.end	render_packed_model_gte
	.endm

	render_with_registers
