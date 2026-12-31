/* Hand-written COP2/GTE Scratchpad (0x1f800000) clipped trackside object
 * renderer. Projects all part vertices into a 16 KiB stack cache with 6-bit
 * frustum clip flags, resets GTE RT/TR to identity/zero, and renders eight
 * primitive passes (F3, F4, G3, G4, FT3, FT4, GT3, GT4) with 3D backface
 * culling for overflowed vertices, polygon clipping via clip_and_emit_polygon
 * / ClipAndSubmitGouraudPolygon, and 6-level clipped affine midpoint
 * subdivision with LZCS vertex rescaling in Scratchpad 0x1f8000e8..0x1f800387. */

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

/* Scratchpad offsets from 0x1f800000. The depth shifts occupy adjoining
 * halfwords. The temporary face data at +944 depends on the active pass. */
	.equ	SP_BASE_HI,             0x1f80
	.equ	SP_WIDTH,               94
	.equ	SP_HEIGHT,              96
	.equ	SP_NEAR_Z,              98
	.equ	SP_OT,                  100
	.equ	SP_PRIM_OUT,            104
	.equ	SP_PRIM_LIMIT,          108
	.equ	SP_VERT_CACHE,          112
	.equ	SP_OBJECT_SHIFT,        152
	.equ	SP_SECTOR_SHIFT,        154
	.equ	SP_CLIP_BUCKET,         156
	.equ	SP_CLIP_CODE,           160
	.equ	SP_CLIP_TEX,            164
	.equ	SP_CLIP_INPUT,          168
	.equ	SP_SUBDIV_STACK,        232
	.equ	SP_SUBDIV_FRAME_SIZE,   96
	.equ	SP_SUBDIV_LAST_FRAME,   SP_SUBDIV_STACK + 6 * SP_SUBDIV_FRAME_SIZE
	.equ	SP_SUBDIV_FIRST,        904
	.equ	SP_SUBDIV_LAST,         908
	.equ	SP_SUBDIV_TAG,          912
	.equ	SP_SUBDIV_MAX_AREA,     916
	.equ	SP_TRI_AREA,            920
	.equ	SP_QUAD_AREA,           924
	.equ	SP_MIP,                 928
	.equ	SP_RENDER_MODE,         932
	.equ	SP_SAVE_FACE,           936
	.equ	SP_SAVE_END,            940
	.equ	SP_NEXT_FACE,           944
	.equ	SP_PREFETCH_W0,         944
	.equ	SP_PREFETCH,            952

/* GNU as 2.9.1 requires numeric operands for most registers. Bind the
 * ABI names and the two independent COP2 banks once at assembly time. */
	.macro	render_with_registers zero=$0,v0=$2,v1=$3,a0=$4,a1=$5,a2=$6,a3=$7,t0=$8,t1=$9,t2=$10,t3=$11,t4=$12,t5=$13,t6=$14,t7=$15,s0=$16,s1=$17,s2=$18,s3=$19,s4=$20,s5=$21,s6=$22,t8=$24,t9=$25,ra=$31,GTE_VXY0=$0,GTE_VZ0=$1,GTE_VXY1=$2,GTE_VZ1=$3,GTE_RGBC=$6,GTE_IR0=$8,GTE_IR1=$9,GTE_IR2=$10,GTE_IR3=$11,GTE_SXY0=$12,GTE_SXY1=$13,GTE_SXY2=$14,GTE_SXYP=$15,GTE_RGB0=$20,GTE_RGB1=$21,GTE_RGB2=$22,GTE_MAC0=$24,GTE_MAC1=$25,GTE_MAC2=$26,GTE_MAC3=$27,GTE_LZCS=$30,GTE_LZCR=$31,GTE_RT11_RT12=$0,GTE_RT13_RT21=$1,GTE_RT22_RT23=$2,GTE_RT31_RT32=$3,GTE_RT33=$4,GTE_TRX=$5,GTE_TRY=$6,GTE_TRZ=$7,GTE_FLAG=$31

	.macro	plain_triangles index,gouraud,indices,flags,p0,p1,p2,z0,done
	lhu	\v1,48+2*\index(\s5)
	lw	\s1,4+4*\index(\s5)
	beq	\v1,\zero,\done
	lui	\s0,SP_BASE_HI
	lw	\t3,SP_PRIM_OUT(\s0)
	.if	\gouraud
	sll	\v0,\v1,2
	.else
	sll	\v0,\v1,1
	.endif
	addu	\v0,\v0,\v1
	sll	\v0,\v0,2
	addu	\s2,\s1,\v0
.Lloop_\index:
	lw	\v0,SP_VERT_CACHE(\s0)
	lw	\indices,0(\s1)
	lw	\flags,4(\s1)
	sll	\p0,\indices,4
	andi	\p0,\p0,0x3ff0
	addu	\p0,\p0,\v0
	sra	\p1,\indices,6
	andi	\p1,\p1,0x3ff0
	addu	\p1,\p1,\v0
	sra	\p2,\indices,16
	andi	\p2,\p2,0x3ff0
	addu	\p2,\p2,\v0
	lw	\z0,4(\p0)
	lw	\t1,4(\p1)
	lw	\t2,4(\p2)
	sw	\p0,SP_SUBDIV_STACK(\s0)
	sw	\p1,SP_SUBDIV_STACK+4(\s0)
	sw	\p2,SP_SUBDIV_STACK+8(\s0)
	swl	\z0,SP_CLIP_INPUT+5(\s0)
	sb	\z0,SP_CLIP_INPUT+15(\s0)
	swl	\t1,SP_CLIP_INPUT+21(\s0)
	sb	\t1,SP_CLIP_INPUT+31(\s0)
	swl	\t2,SP_CLIP_INPUT+37(\s0)
	sb	\t2,SP_CLIP_INPUT+47(\s0)
	and	\v0,\z0,\t1
	and	\v0,\v0,\t2
	andi	\v0,\v0,31
	bne	\v0,\zero,.Lnext_\index
	nop
	lw	\v1,8(\p0)
	lw	\a0,8(\p1)
	lw	\v0,8(\p2)
	mtc2	\v1,\GTE_SXY0
	mtc2	\v0,\GTE_SXY1
	mtc2	\a0,\GTE_SXY2
	or	\t6,\z0,\t1
	or	\t6,\t6,\t2
	c2	GTE_NCLIP
	lw	\t7,SP_OT(\s0)
	lw	\v0,SP_RENDER_MODE(\s0)
	addiu	\v0,\zero,1024
	and	\v0,\flags,\v0
	mfc2	\v1,\GTE_MAC0
	andi	\flags,\t6,0x20
	addiu	\a0,\flags,-32
	or	\v0,\v1,\flags
	beq	\v0,\zero,.Lnext_\index
	nop
	and	\v0,\v1,\indices
	and	\v0,\v0,\a0
	bltz	\v0,.Lnext_\index
	nop
	lw	\v0,SP_OBJECT_SHIFT(\s0)
	srl	\a0,\indices,30
	andi	\a0,\a0,1
	slt	$at,\z0,\t1
	bne	$at,\a0,.Lz_v01_\index
	addu	\v1,\z0,\zero
	addu	\v1,\t1,\zero
.Lz_v01_\index:
	slt	$at,\v1,\t2
	bne	$at,\a0,.Lz_done_\index
	sra	\v1,\v1,16
	sra	\v1,\t2,16
.Lz_done_\index:
	sllv	\v1,\v1,\v0
	sra	\v1,\v1,13
	subu	\a0,\zero,\a0
	bgez	\v1,.Lz_nonneg_\index
	andi	\a0,\a0,0x60
	addu	\v1,\zero,\zero
.Lz_nonneg_\index:
	addu	\v1,\v1,\a0
	slti	\t1,\v1,4096
	bne	\t1,\zero,.Lot_clamped_\index
	sll	\v1,\v1,2
	addiu	\v1,\zero,16380
.Lot_clamped_\index:
	addu	\t1,\t7,\v1
	addiu	\v0,\zero,0
	.if	\gouraud
	lw	\a1,8(\s1)
	lw	\v1,12(\s1)
	lw	\a0,16(\s1)
	mtc2	\v0,\GTE_IR0
	mtc2	\a1,\GTE_RGBC
	mtc2	\a1,\GTE_RGB0
	mtc2	\v1,\GTE_RGB1
	mtc2	\a0,\GTE_RGB2
	.else
	lw	\v1,8(\s1)
	mtc2	\v0,\GTE_IR0
	mtc2	\v1,\GTE_RGBC
	.endif
	nop
	nop
	.if	\gouraud
	c2	GTE_DPCT
	mfc2	\a1,\GTE_RGB2
	.else
	c2	GTE_DPCS
	.endif
	lw	\v0,0(\p0)
	lw	\v1,0(\p1)
	lw	\a0,0(\p2)
	sw	\v0,SP_CLIP_INPUT(\s0)
	sw	\v1,SP_CLIP_INPUT+16(\s0)
	sw	\a0,SP_CLIP_INPUT+32(\s0)
	beq	\flags,\zero,.Lclip_check_\index
	andi	\v0,\t6,0x3f
	bgez	\indices,.Lclip_check_\index
	nop
	lh	\v1,SP_CLIP_INPUT+16(\s0)
	lh	\a3,SP_CLIP_INPUT+18(\s0)
	ctc2	\v1,\GTE_RT11_RT12
	lh	\t0,SP_CLIP_INPUT+20(\s0)
	ctc2	\a3,\GTE_RT22_RT23
	lh	\v0,SP_CLIP_INPUT+32(\s0)
	ctc2	\t0,\GTE_RT33
	lh	\v1,SP_CLIP_INPUT+34(\s0)
	mtc2	\v0,\GTE_IR1
	lh	\v0,SP_CLIP_INPUT+36(\s0)
	mtc2	\v1,\GTE_IR2
	mtc2	\v0,\GTE_IR3
	lh	\v0,SP_CLIP_INPUT(\s0)
	lh	\a1,SP_CLIP_INPUT+2(\s0)
	c2	GTE_OP
	lh	\a2,SP_CLIP_INPUT+4(\s0)
	mfc2	\v1,\GTE_MAC1
	mfc2	\a3,\GTE_MAC2
	mult	\v0,\v1
	mflo	\a0
	mfhi	\v1
	mfc2	\t0,\GTE_MAC3
	addiu	\v0,\zero,4096
	mult	\a1,\a3
	ctc2	\v0,\GTE_RT11_RT12
	ctc2	\v0,\GTE_RT22_RT23
	ctc2	\v0,\GTE_RT33
	mflo	\v0
	mfhi	\a1
	addu	\a0,\a0,\v0
	sltu	\v0,\a0,\v0
	mult	\a2,\t0
	addu	\v1,\v1,\a1
	addu	\v1,\v1,\v0
	mflo	\v0
	mfhi	\a1
	addu	\a0,\a0,\v0
	sltu	\v0,\a0,\v0
	addu	\v1,\v1,\a1
	addu	\v1,\v1,\v0
	bgez	\v1,.Lnext_\index
	andi	\v0,\t6,0x3f
.Lclip_check_\index:
	beq	\v0,\zero,.Lemit_\index
	nop
	sw	\t3,SP_PRIM_OUT(\s0)
	sw	\t1,SP_CLIP_BUCKET(\s0)
	.if	\gouraud
	swc2	\GTE_RGB0,SP_CLIP_CODE(\s0)
	swc2	\GTE_RGB0,SP_CLIP_INPUT+12(\s0)
	swc2	\GTE_RGB1,SP_CLIP_INPUT+28(\s0)
	swc2	\GTE_RGB2,SP_CLIP_INPUT+44(\s0)
	.else
	swc2	\GTE_RGB2,SP_CLIP_CODE(\s0)
	.endif
	lw	\p0,SP_SUBDIV_STACK(\s0)
	lw	\p1,SP_SUBDIV_STACK+4(\s0)
	lw	\p2,SP_SUBDIV_STACK+8(\s0)
	lh	\v0,12(\p0)
	lh	\v1,12(\p1)
	sh	\v0,SP_CLIP_INPUT+6(\s0)
	lh	\v0,12(\p2)
	sh	\v1,SP_CLIP_INPUT+22(\s0)
	sh	\v0,SP_CLIP_INPUT+38(\s0)
	swc2	\GTE_SXY0,SP_CLIP_INPUT+8(\s0)
	swc2	\GTE_SXY1,SP_CLIP_INPUT+40(\s0)
	swc2	\GTE_SXY2,SP_CLIP_INPUT+24(\s0)
	addu	\a0,\s0,\zero
	.if	\gouraud
	jal	ClipAndSubmitGouraudPolygon
	.else
	jal	clip_and_emit_polygon
	.endif
	addiu	\a1,\zero,3
	lw	\t3,SP_PRIM_OUT(\s0)
	lw	\v1,SP_PRIM_LIMIT(\s0)
	nop
	sltu	\v0,\t3,\v1
	bne	\v0,\zero,.Lnext_\index
	nop
	j	\done
	sw	\t3,SP_PRIM_OUT(\s0)
.Lemit_\index:
	lw	\v1,SP_PRIM_LIMIT(\s0)
	lwl	\v0,2(\t1)
	.if	\gouraud
	swc2	\GTE_RGB0,4(\t3)
	swc2	\GTE_RGB1,12(\t3)
	swc2	\GTE_RGB2,20(\t3)
	.else
	swc2	\GTE_RGB2,4(\t3)
	.endif
	sltu	\a1,\v1,\t3
	swc2	\GTE_SXY0,8(\t3)
	.if	\gouraud
	swc2	\GTE_SXY1,24(\t3)
	swc2	\GTE_SXY2,16(\t3)
	lui	\v1,0x600
	.else
	swc2	\GTE_SXY1,16(\t3)
	swc2	\GTE_SXY2,12(\t3)
	lui	\v1,0x400
	.endif
	sll	\a0,\t3,8
	srl	\v0,\v0,8
	or	\v0,\v0,\v1
	sw	\v0,0(\t3)
	.if	\gouraud
	addiu	\t3,\t3,28
	.else
	addiu	\t3,\t3,20
	.endif
	bne	\a1,\zero,.Lsave_prim_\index
	swl	\a0,2(\t1)
.Lnext_\index:
	.if	\gouraud
	addiu	\s1,\s1,20
	.else
	addiu	\s1,\s1,12
	.endif
	bne	\s1,\s2,.Lloop_\index
	nop
.Lsave_prim_\index:
	sw	\t3,SP_PRIM_OUT(\s0)
	.endm

	.macro	plain_quads index,gouraud,face,out,p0,w1,p3,select_z,z2,z3,rgb,xy0,flags,xy2,mask,limit,link,done
	lhu	\v1,48+2*\index(\s5)
	lw	\face,4+4*\index(\s5)
	beq	\v1,\zero,\done
	lui	\s0,SP_BASE_HI
	lw	\out,SP_PRIM_OUT(\s0)
	lw	\a1,0(\face)
	sll	\v0,\v1,1
	addu	\v0,\v0,\v1
	.if	\gouraud
	sll	\v0,\v0,3
	.else
	sll	\v0,\v0,2
	.endif
	addu	\v0,\face,\v0
	sw	\a1,SP_PREFETCH_W0(\s0)
	sw	\v0,SP_SAVE_END(\s0)
.Lloop_\index:
	lw	\a0,SP_VERT_CACHE(\s0)
	lw	\s1,SP_PREFETCH_W0(\s0)
	.if	\gouraud
	lw	\a1,24(\s2)
	.else
	lw	\a1,12(\s3)
	.endif
	sll	\p0,\s1,4
	andi	\p0,\p0,0x3ff0
	addu	\p0,\p0,\a0
	sw	\p0,SP_SUBDIV_STACK(\s0)
	sra	\t4,\s1,6
	lw	\w1,4(\face)
	sw	\a1,SP_PREFETCH_W0(\s0)
	andi	\t4,\t4,0x3ff0
	addu	\t4,\t4,\a0
	sw	\t4,SP_SUBDIV_STACK+4(\s0)
	sra	\t5,\s1,16
	lw	\v1,4(\p0)
	andi	\t5,\t5,0x3ff0
	addu	\t5,\t5,\a0
	sw	\t5,SP_SUBDIV_STACK+8(\s0)
	sll	\p3,\w1,4
	andi	\p3,\p3,0x3ff0
	lw	\v0,4(\t4)
	swl	\v1,SP_CLIP_INPUT+5(\s0)
	sb	\v1,SP_CLIP_INPUT+15(\s0)
	addu	\p3,\p3,\a0
	sw	\p3,SP_SUBDIV_STACK+12(\s0)
	srl	\select_z,\s1,30
	lw	\z2,4(\t5)
	swl	\v0,SP_CLIP_INPUT+21(\s0)
	sb	\v0,SP_CLIP_INPUT+31(\s0)
	and	\a0,\v1,\v0
	or	\a1,\v1,\v0
	andi	\select_z,\select_z,1
	lw	\z3,4(\p3)
	swl	\z2,SP_CLIP_INPUT+37(\s0)
	sb	\z2,SP_CLIP_INPUT+47(\s0)
	slt	$at,\v1,\v0
	bne	$at,\select_z,.Lz_v01_\index
	addu	\a2,\v1,\zero
	addu	\a2,\v0,\zero
.Lz_v01_\index:
	lw	\rgb,8(\face)
	swl	\z3,SP_CLIP_INPUT+53(\s0)
	sb	\z3,SP_CLIP_INPUT+63(\s0)
	and	\v0,\z2,\z3
	or	\v1,\z2,\z3
	lw	\xy0,8(\p0)
	mtc2	\rgb,\GTE_RGBC
	and	\v0,\a0,\v0
	andi	\v0,\v0,31
	bne	\v0,\zero,.Lnext_\index
	or	\flags,\a1,\v1
	lw	\xy2,8(\t4)
	mtc2	\xy0,\GTE_SXY2
	addiu	\v0,\zero,1024
	slt	$at,\a2,\z2
	bne	$at,\select_z,.Lz_v02_\index
	and	\v0,\w1,\v0
	addu	\a2,\z2,\zero
.Lz_v02_\index:
	slt	$at,\a2,\z3
	lw	\v1,SP_OBJECT_SHIFT(\s0)
	lw	\v0,SP_RENDER_MODE(\s0)
	lw	\a1,8(\t5)
	mtc2	\xy2,\GTE_SXY0
	sw	\xy2,SP_CLIP_INPUT+24(\s0)
	bne	$at,\select_z,.Lz_done_\index
	sra	\a2,\a2,16
	sra	\a2,\z3,16
.Lz_done_\index:
	sllv	\a2,\a2,\v1
	sra	\a2,\a2,13
	subu	\select_z,\zero,\select_z
	bgez	\a2,.Lz_nonneg_\index
	andi	\select_z,\select_z,0x60
	addu	\a2,\zero,\zero
.Lz_nonneg_\index:
	addu	\a2,\a2,\select_z
	lw	\a0,8(\p3)
	mtc2	\a1,\GTE_SXY1
	slti	\z3,\a2,4096
	bne	\z3,\zero,.Lot_clamped_\index
	sll	\a2,\a2,2
	addiu	\a2,\zero,16380
.Lot_clamped_\index:
	c2	GTE_NCLIP
	lw	\v0,SP_OT(\s0)
	lw	\w1,0(\p0)
	addu	\z3,\v0,\a2
	addiu	\v1,\zero,0
	mfc2	\v0,\GTE_MAC0
	mtc2	\a0,\GTE_SXYP
	subu	\v0,\zero,\v0
	addiu	\t1,\v0,-1
	c2	GTE_NCLIP
	.if	\gouraud
	lw	\t0,12(\s2)
	.else
	lw	\t2,0(\t4)
	.endif
	mtc2	\v1,\GTE_IR0
	sw	\xy0,SP_CLIP_INPUT+8(\s0)
	sw	\a1,SP_CLIP_INPUT+40(\s0)
	sw	\a0,SP_CLIP_INPUT+56(\s0)
	mfc2	\v1,\GTE_MAC0
	.if	\gouraud
	lw	\a2,16(\s2)
	.else
	lw	\t0,0(\t5)
	.endif
	c2	GTE_DPCS
	or	\v0,\v0,\v1
	andi	\a0,\flags,0x20
	or	\v0,\v0,\a0
	addiu	\mask,\a0,-32
	.if	\gouraud
	lw	\a1,20(\s2)
	.else
	lw	\a2,0(\t6)
	.endif
	beq	\v0,\zero,.Lnext_\index
	addiu	\v1,\v1,-1
	mfc2	\rgb,\GTE_RGB2
	.if	\gouraud
	mtc2	\t0,\GTE_RGB0
	mtc2	\a2,\GTE_RGB1
	lw	\a2,0(\t4)
	mtc2	\a1,\GTE_RGB2
	.endif
	and	\v0,\t1,\v1
	and	\v0,\v0,\s1
	.if	\gouraud
	c2	GTE_DPCT
	.endif
	and	\v0,\v0,\mask
	.if	\gouraud
	lw	\v1,0(\t5)
	.endif
	bltz	\v0,.Lnext_\index
	nop
	.if	\gouraud
	lw	\v0,0(\t3)
	.endif
	sw	\w1,SP_CLIP_INPUT(\s0)
	.if	\gouraud
	sw	\a2,SP_CLIP_INPUT+16(\s0)
	sw	\v1,SP_CLIP_INPUT+32(\s0)
	sw	\v0,SP_CLIP_INPUT+48(\s0)
	.else
	sw	\t2,SP_CLIP_INPUT+16(\s0)
	sw	\t0,SP_CLIP_INPUT+32(\s0)
	sw	\a2,SP_CLIP_INPUT+48(\s0)
	.endif
	beq	\a0,\zero,.Lclip_check_\index
	andi	\v0,\flags,0x3f
	bgez	\s1,.Lclip_check_\index
	nop
	lh	\v0,SP_CLIP_INPUT+16(\s0)
	lh	\v1,SP_CLIP_INPUT+18(\s0)
	ctc2	\v0,\GTE_RT11_RT12
	lh	\v0,SP_CLIP_INPUT+20(\s0)
	ctc2	\v1,\GTE_RT22_RT23
	lh	\v1,SP_CLIP_INPUT+48(\s0)
	ctc2	\v0,\GTE_RT33
	lh	\a0,SP_CLIP_INPUT+50(\s0)
	mtc2	\v1,\GTE_IR1
	lh	\v0,SP_CLIP_INPUT+52(\s0)
	mtc2	\a0,\GTE_IR2
	mtc2	\v0,\GTE_IR3
	lwc2	\GTE_VXY0,SP_CLIP_INPUT(\s0)
	lwc2	\GTE_VZ0,SP_CLIP_INPUT+4(\s0)
	c2	GTE_OP
	lwc2	\GTE_VXY1,SP_CLIP_INPUT+32(\s0)
	lwc2	\GTE_VZ1,SP_CLIP_INPUT+36(\s0)
	mfc2	\v0,\GTE_MAC1
	mfc2	\v1,\GTE_MAC2
	mfc2	\a0,\GTE_MAC3
	sra	\a2,\v0,24
	andi	\a2,\a2,0xffff
	sra	\a1,\v1,24
	sll	\a1,\a1,16
	or	\a2,\a2,\a1
	ctc2	\a2,\GTE_RT11_RT12
	sra	\a2,\a0,24
	andi	\a2,\a2,0xffff
	sra	\a1,\v0,12
	andi	\a1,\a1,0xfff
	sll	\a1,\a1,16
	or	\a2,\a2,\a1
	ctc2	\a2,\GTE_RT13_RT21
	sra	\a2,\v1,12
	andi	\a2,\a2,0xfff
	sra	\a1,\a0,12
	andi	\a1,\a1,0xfff
	sll	\a1,\a1,16
	or	\a2,\a2,\a1
	ctc2	\a2,\GTE_RT22_RT23
	andi	\a2,\v0,0xfff
	andi	\a1,\v1,0xfff
	sll	\a1,\a1,16
	or	\a2,\a2,\a1
	ctc2	\a2,\GTE_RT31_RT32
	andi	\a2,\a0,0xfff
	ctc2	\a2,\GTE_RT33
	c2	GTE_MVMVA_RT_V0_SF0
	mfc2	\a0,\GTE_MAC3
	mfc2	\v0,\GTE_MAC2
	mfc2	\a1,\GTE_MAC1
	c2	GTE_MVMVA_RT_V1_SF0
	sra	\a0,\a0,12
	addu	\v0,\v0,\a0
	sra	\v0,\v0,12
	addu	\v1,\a1,\v0
	mfc2	\a0,\GTE_MAC3
	mfc2	\v0,\GTE_MAC2
	mfc2	\a1,\GTE_MAC1
	sra	\a0,\a0,12
	addu	\v0,\v0,\a0
	sra	\v0,\v0,12
	addu	\v0,\a1,\v0
	subu	\v0,\zero,\v0
	addiu	$at,\zero,4096
	ctc2	$at,\GTE_RT11_RT12
	ctc2	\zero,\GTE_RT13_RT21
	ctc2	$at,\GTE_RT22_RT23
	ctc2	\zero,\GTE_RT31_RT32
	ctc2	$at,\GTE_RT33
	or	\v1,\v1,\v0
	bgez	\v1,.Lnext_\index
	andi	\v0,\flags,0x3f
.Lclip_check_\index:
	beq	\v0,\zero,.Lemit_\index
	nop
	sw	\out,SP_PRIM_OUT(\s0)
	sw	\z3,SP_CLIP_BUCKET(\s0)
	.if	\gouraud
	sw	\t7,SP_CLIP_CODE(\s0)
	sw	\t7,SP_CLIP_INPUT+12(\s0)
	swc2	\GTE_RGB0,SP_CLIP_INPUT+28(\s0)
	swc2	\GTE_RGB1,SP_CLIP_INPUT+44(\s0)
	swc2	\GTE_RGB2,SP_CLIP_INPUT+60(\s0)
	.else
	swc2	\GTE_RGB2,SP_CLIP_CODE(\s0)
	.endif
	lw	\p0,SP_SUBDIV_STACK(\s0)
	lw	\t4,SP_SUBDIV_STACK+4(\s0)
	lw	\t5,SP_SUBDIV_STACK+8(\s0)
	lw	\p3,SP_SUBDIV_STACK+12(\s0)
	lh	\v0,12(\p0)
	lh	\v1,12(\t4)
	sh	\v0,SP_CLIP_INPUT+6(\s0)
	lh	\a0,12(\t5)
	sh	\v1,SP_CLIP_INPUT+22(\s0)
	lh	\v0,12(\p3)
	sh	\a0,SP_CLIP_INPUT+38(\s0)
	sh	\v0,SP_CLIP_INPUT+54(\s0)
	addu	\a0,\s0,\zero
	.if	\gouraud
	jal	ClipAndSubmitGouraudPolygon
	.else
	jal	clip_and_emit_polygon
	.endif
	addiu	\a1,\zero,4
	lw	\out,SP_PRIM_OUT(\s0)
	lw	\limit,SP_PRIM_LIMIT(\s0)
	nop
	sltu	\v0,\out,\limit
	bne	\v0,\zero,.Lnext_\index
	nop
	j	\done
	sw	\out,SP_PRIM_OUT(\s0)
.Lemit_\index:
	lw	\limit,SP_PRIM_LIMIT(\s0)
	lwl	\link,2(\z3)
	.if	\gouraud
	sw	\t7,4(\t6)
	.else
	swc2	\GTE_RGB2,4(\t7)
	.endif
	sltu	\a0,\limit,\out
	.if	\gouraud
	swc2	\GTE_RGB0,12(\t6)
	swc2	\GTE_RGB1,28(\t6)
	swc2	\GTE_RGB2,20(\t6)
	lui	\v0,0x800
	swc2	\GTE_SXY0,32(\t6)
	.else
	lui	\v1,0x500
	swc2	\GTE_SXY0,20(\t7)
	.endif
	swc2	\GTE_SXY1,8(\out)
	srl	\link,\link,8
	.if	\gouraud
	sw	\s3,16(\t6)
	.else
	sw	\s4,12(\t7)
	.endif
	or	\link,\link,\limit
	.if	\gouraud
	swc2	\GTE_SXY2,24(\t6)
	.else
	swc2	\GTE_SXY2,16(\t7)
	.endif
	sll	\limit,\out,8
	sw	\link,0(\out)
	.if	\gouraud
	addiu	\t6,\t6,36
	.else
	addiu	\t7,\t7,24
	.endif
	bne	\a0,\zero,.Lsave_prim_\index
	swl	\limit,2(\z3)
.Lnext_\index:
	lw	\v0,SP_SAVE_END(\s0)
	.if	\gouraud
	addiu	\s2,\s2,24
	.else
	addiu	\s3,\s3,12
	.endif
	bne	\face,\v0,.Lloop_\index
	nop
.Lsave_prim_\index:
	sw	\out,SP_PRIM_OUT(\s0)
	.endm

	.macro	textured_triangles index,gouraud,face,base,out,end_face,indices,area,p0,z0,z2,overflow,bucket,tex0,tex1,tex2,split_base,page,child,limit,uv,link,tail,done
	lhu	\v1,48+2*\index(\s5)
	lw	\face,4+4*\index(\s5)
	beq	\v1,\zero,\done
	lui	\base,SP_BASE_HI
	addiu	\v0,\zero,1152
	sh	\v0,SP_SUBDIV_MAX_AREA(\base)
	lw	\out,SP_PRIM_OUT(\base)
	.if	\gouraud
	sll	\v0,\v1,5
	.else
	sll	\v0,\v1,1
	addu	\v0,\v0,\v1
	sll	\v0,\v0,3
	.endif
	addu	\end_face,\face,\v0
.Lloop_\index:
	lw	\v0,SP_VERT_CACHE(\base)
	lw	\indices,0(\face)
	lw	\area,4(\face)
	sll	\p0,\indices,4
	andi	\p0,\p0,0x3ff0
	addu	\p0,\p0,\v0
	sra	\a2,\indices,6
	andi	\a2,\a2,0x3ff0
	addu	\a2,\a2,\v0
	sra	\a1,\indices,16
	andi	\a1,\a1,0x3ff0
	addu	\a1,\a1,\v0
	lw	\z0,4(\p0)
	lw	\t1,4(\a2)
	lw	\z2,4(\a1)
	sw	\p0,SP_SUBDIV_STACK(\base)
	sw	\a2,SP_SUBDIV_STACK+4(\base)
	sw	\a1,SP_SUBDIV_STACK+8(\base)
	swl	\z0,SP_CLIP_INPUT+5(\base)
	sb	\z0,SP_CLIP_INPUT+15(\base)
	swl	\t1,SP_CLIP_INPUT+21(\base)
	sb	\t1,SP_CLIP_INPUT+31(\base)
	swl	\z2,SP_CLIP_INPUT+37(\base)
	sb	\z2,SP_CLIP_INPUT+47(\base)
	and	\v0,\z0,\t1
	and	\v0,\v0,\z2
	andi	\v0,\v0,31
	bne	\v0,\zero,.Lnext_\index
	nop
	lw	\v1,8(\p0)
	lw	\a0,8(\a2)
	lw	\v0,8(\a1)
	mtc2	\v1,\GTE_SXY0
	mtc2	\v0,\GTE_SXY1
	mtc2	\a0,\GTE_SXY2
	or	\v1,\z0,\t1
	or	\v1,\v1,\z2
	c2	GTE_NCLIP
	lw	\s1,SP_OT(\base)
	lw	\v0,SP_RENDER_MODE(\base)
	addiu	\v0,\zero,1024
	and	\v0,\area,\v0
	mfc2	\area,\GTE_MAC0
	andi	\overflow,\v1,0x20
	addiu	\v1,\overflow,-32
	or	\v0,\area,\overflow
	beq	\v0,\zero,.Lnext_\index
	nop
	and	\v0,\area,\indices
	and	\v0,\v0,\v1
	bltz	\v0,.Lnext_\index
	nop
	lw	\v0,SP_OBJECT_SHIFT(\base)
	srl	\a0,\indices,30
	andi	\a0,\a0,1
	slt	$at,\z0,\t1
	bne	$at,\a0,.Lz_v01_\index
	addu	\v1,\z0,\zero
	addu	\v1,\t1,\zero
.Lz_v01_\index:
	slt	$at,\v1,\z2
	bne	$at,\a0,.Lz_done_\index
	sra	\v1,\v1,16
	sra	\v1,\z2,16
.Lz_done_\index:
	sllv	\v1,\v1,\v0
	sra	\v1,\v1,13
	subu	\a0,\zero,\a0
	bgez	\v1,.Lz_nonneg_\index
	andi	\a0,\a0,0x60
	addu	\v1,\zero,\zero
.Lz_nonneg_\index:
	addu	\v1,\v1,\a0
	slti	\bucket,\v1,4096
	bne	\bucket,\zero,.Lot_clamped_\index
	sll	\v1,\v1,2
	addiu	\v1,\zero,16380
.Lot_clamped_\index:
	addu	\bucket,\s1,\v1
	addiu	\v0,\zero,0
	.if	\gouraud
	lw	\t1,8(\t6)
	lw	\a0,24(\t6)
	lw	\v1,28(\t6)
	mtc2	\v0,\GTE_IR0
	mtc2	\t1,\GTE_RGBC
	mtc2	\t1,\GTE_RGB0
	mtc2	\a0,\GTE_RGB1
	mtc2	\v1,\GTE_RGB2
	.else
	lw	\v1,8(\t7)
	mtc2	\v0,\GTE_IR0
	mtc2	\v1,\GTE_RGBC
	.endif
	nop
	nop
	.if	\gouraud
	c2	GTE_DPCT
	mfc2	\t1,\GTE_RGB2
	.else
	c2	GTE_DPCS
	.endif
	lw	\tex0,12(\face)
	lw	\tex1,16(\face)
	lw	\tex2,20(\face)
	lw	\v0,0(\p0)
	lw	\v1,0(\a2)
	lw	\a0,0(\a1)
	sw	\v0,SP_CLIP_INPUT(\base)
	sw	\v1,SP_CLIP_INPUT+16(\base)
	beq	\overflow,\zero,.Larea_check_\index
	sw	\a0,SP_CLIP_INPUT+32(\base)
	bgez	\indices,.Lrescale_verts_\index
	nop
	lh	\v1,SP_CLIP_INPUT+16(\base)
	lh	\a3,SP_CLIP_INPUT+18(\base)
	ctc2	\v1,\GTE_RT11_RT12
	lh	\t0,SP_CLIP_INPUT+20(\base)
	ctc2	\a3,\GTE_RT22_RT23
	lh	\v0,SP_CLIP_INPUT+32(\base)
	ctc2	\t0,\GTE_RT33
	lh	\v1,SP_CLIP_INPUT+34(\base)
	mtc2	\v0,\GTE_IR1
	lh	\v0,SP_CLIP_INPUT+36(\base)
	mtc2	\v1,\GTE_IR2
	mtc2	\v0,\GTE_IR3
	lh	\v0,SP_CLIP_INPUT(\base)
	lh	\a1,SP_CLIP_INPUT+2(\base)
	c2	GTE_OP
	lh	\a2,SP_CLIP_INPUT+4(\base)
	mfc2	\v1,\GTE_MAC1
	mfc2	\a3,\GTE_MAC2
	mult	\v0,\v1
	mflo	\a0
	mfhi	\v1
	mfc2	\t0,\GTE_MAC3
	addiu	\v0,\zero,4096
	mult	\a1,\a3
	ctc2	\v0,\GTE_RT11_RT12
	ctc2	\v0,\GTE_RT22_RT23
	ctc2	\v0,\GTE_RT33
	mflo	\v0
	mfhi	\a1
	addu	\a0,\a0,\v0
	sltu	\v0,\a0,\v0
	mult	\a2,\t0
	addu	\v1,\v1,\a1
	addu	\v1,\v1,\v0
	mflo	\v0
	mfhi	\a1
	addu	\a0,\a0,\v0
	sltu	\v0,\a0,\v0
	addu	\v1,\v1,\a1
	addu	\v1,\v1,\v0
	bgez	\v1,.Lnext_\index
	nop
.Lrescale_verts_\index:
	lw	\p0,SP_SUBDIV_STACK(\base)
	lw	\a2,SP_SUBDIV_STACK+4(\base)
	lw	\a1,SP_SUBDIV_STACK+8(\base)
	lh	\v0,12(\p0)
	lh	\v1,12(\a2)
	lh	\a0,12(\a1)
	or	\a1,\v0,\v1
	or	\a1,\a1,\a0
	mtc2	\a1,\GTE_LZCS
	nop
	nop
	mfc2	\a1,\GTE_LZCR
	nop
	addiu	\a1,\a1,-17
	blez	\a1,.Lsubdiv_enter_\index
	nop
	lh	\v0,SP_CLIP_INPUT(\base)
	lh	\v1,SP_CLIP_INPUT+2(\base)
	lh	\a0,SP_CLIP_INPUT+4(\base)
	sllv	\v0,\v0,\a1
	sllv	\v1,\v1,\a1
	sllv	\a0,\a0,\a1
	sh	\v0,SP_CLIP_INPUT(\base)
	sh	\v1,SP_CLIP_INPUT+2(\base)
	sh	\a0,SP_CLIP_INPUT+4(\base)
	lh	\v0,SP_CLIP_INPUT+16(\base)
	lh	\v1,SP_CLIP_INPUT+18(\base)
	lh	\a0,SP_CLIP_INPUT+20(\base)
	sllv	\v0,\v0,\a1
	sllv	\v1,\v1,\a1
	sllv	\a0,\a0,\a1
	sh	\v0,SP_CLIP_INPUT+16(\base)
	sh	\v1,SP_CLIP_INPUT+18(\base)
	sh	\a0,SP_CLIP_INPUT+20(\base)
	lh	\v0,SP_CLIP_INPUT+32(\base)
	lh	\v1,SP_CLIP_INPUT+34(\base)
	lh	\a0,SP_CLIP_INPUT+36(\base)
	sllv	\v0,\v0,\a1
	sllv	\v1,\v1,\a1
	sllv	\a0,\a0,\a1
	sh	\v0,SP_CLIP_INPUT+32(\base)
	sh	\v1,SP_CLIP_INPUT+34(\base)
	j	.Lsubdiv_enter_\index
	sh	\a0,SP_CLIP_INPUT+36(\base)
.Lsubdiv_push_child_\index:
	.if	\gouraud
	lbu	\v1,31(\t2)
	nop
	andi	\v1,\v1,0x3f
	or	\v1,\v1,\v0
	sb	\v1,31(\t2)
	.else
	sb	\a2,28(\t2)
	.endif
	addiu	\t2,\t2,96
	sw	\t3,0(\t2)
	sw	\t1,4(\t2)
	j	.Lsubdiv_push_\index
	sw	\p0,8(\t2)
.Larea_check_\index:
	bgez	\area,.Lsubdiv_check_\index
	slti	\v0,\area,1153
	subu	\area,\zero,\area
	slti	\v0,\area,1153
.Lsubdiv_check_\index:
	bne	\v0,\zero,.Lemit_\index
	nop
.Lsubdiv_enter_\index:
	sw	\out,SP_PRIM_OUT(\base)
	sw	\face,SP_SAVE_FACE(\base)
	sw	\bucket,SP_CLIP_BUCKET(\base)
	.if	\gouraud
	sw	\t1,SP_CLIP_CODE(\t5)
	.else
	swc2	\GTE_RGB2,SP_CLIP_CODE(\t4)
	.endif
	sw	\tex1,SP_CLIP_TEX(\base)
	swl	\tex0,SP_CLIP_TEX+1(\base)
	.if	\gouraud
	mfc2	\a0,\GTE_RGB0
	sll	\t1,\t1,8
	swl	\t1,SP_CLIP_INPUT+14(\t5)
	mfc2	\v1,\GTE_RGB1
	sll	\a0,\a0,8
	swl	\a0,SP_CLIP_INPUT+30(\t5)
	sll	\v1,\v1,8
	swl	\v1,SP_CLIP_INPUT+46(\t5)
	.endif
	sh	\tex0,SP_CLIP_INPUT+6(\base)
	sh	\tex1,SP_CLIP_INPUT+22(\base)
	sh	\tex2,SP_CLIP_INPUT+38(\base)
	swc2	\GTE_SXY0,SP_CLIP_INPUT+8(\base)
	swc2	\GTE_SXY1,SP_CLIP_INPUT+40(\base)
	swc2	\GTE_SXY2,SP_CLIP_INPUT+24(\base)
	lui	\a2,SP_BASE_HI
	ori	\a2,\a2,SP_CLIP_INPUT
	lui	\split_base,SP_BASE_HI
	lw	\a3,SP_PRIM_OUT(\split_base)
	addu	\t2,\split_base,\zero
	ori	\t2,\t2,SP_SUBDIV_STACK
	addu	\a1,\split_base,\zero
	ori	\a1,\a1,SP_SUBDIV_STACK
	addu	\t0,\split_base,\zero
	ori	\t0,\t0,SP_SUBDIV_STACK+12
	addu	\v1,\split_base,\zero
	ori	\v1,\v1,SP_CLIP_INPUT+15
.Lsubdiv_reproj_loop_\index:
	lbu	\a0,0(\v1)
	sw	\a2,0(\a1)
	andi	\v0,\a0,0x20
	beq	\v0,\zero,.Lsubdiv_reproj_next_\index
	addiu	\a1,\a1,4
	lwc2	\GTE_VXY0,0(\a2)
	lwc2	\GTE_VZ0,-11(\v1)
	nop
	c2	GTE_RTPS
	cfc2	\v0,\GTE_FLAG
	swc2	\GTE_SXY2,-7(\v1)
	bltz	\v0,.Lsubdiv_reproj_next_\index
	andi	\a0,\a0,31
	sb	\a0,0(\v1)
.Lsubdiv_reproj_next_\index:
	addiu	\v1,\v1,16
	bne	\a1,\t0,.Lsubdiv_reproj_loop_\index
	addiu	\a2,\a2,16
	sw	\a3,SP_SUBDIV_FIRST(\split_base)
	sw	\a3,SP_SUBDIV_LAST(\split_base)
	sll	\a3,\a3,8
	swl	\a3,SP_SUBDIV_TAG+2(\split_base)
	.if	\gouraud
	addiu	\s6,\zero,9
	.else
	addiu	\s6,\zero,7
	.endif
	sb	\s6,SP_SUBDIV_TAG+3(\split_base)
.Lsubdiv_push_\index:
	addiu	\t1,\t2,16
	lw	\a2,0(\t2)
	lw	\a3,4(\t2)
	lw	\t0,8(\t2)
	lh	\a1,0(\a2)
	lh	\v1,0(\a3)
	lh	\a0,0(\t0)
	addu	\v0,\a1,\v1
	sra	\v0,\v0,1
	sh	\v0,16(\t2)
	addu	\v0,\v1,\a0
	sra	\v0,\v0,1
	sh	\v0,16(\t1)
	addu	\v0,\a0,\a1
	sra	\v0,\v0,1
	sh	\v0,32(\t1)
	lh	\a1,2(\a2)
	lh	\v1,2(\a3)
	lh	\a0,2(\t0)
	addu	\v0,\a1,\v1
	sra	\v0,\v0,1
	sh	\v0,2(\t1)
	addu	\v0,\v1,\a0
	sra	\v0,\v0,1
	sh	\v0,18(\t1)
	addu	\v0,\a0,\a1
	sra	\v0,\v0,1
	sh	\v0,34(\t1)
	lh	\a1,4(\a2)
	lh	\v1,4(\a3)
	lh	\a0,4(\t0)
	addu	\v0,\a1,\v1
	sra	\v0,\v0,1
	sh	\v0,4(\t1)
	addu	\v0,\v1,\a0
	sra	\v0,\v0,1
	sh	\v0,20(\t1)
	addu	\v0,\a0,\a1
	sra	\v0,\v0,1
	sh	\v0,36(\t1)
	.if	\gouraud
	lw	\a1,12(\a2)
	lw	\v1,12(\a3)
	lui	$at,0xfe
	ori	$at,$at,0xfefe
	and	\a1,\a1,$at
	lw	\a0,12(\t0)
	lui	$at,0xfe
	ori	$at,$at,0xfefe
	and	\v1,\v1,$at
	addu	\v0,\a1,\v1
	sra	\v0,\v0,1
	sw	\v0,12(\t1)
	lui	$at,0xfe
	ori	$at,$at,0xfefe
	and	\a0,\a0,$at
	addu	\v0,\v1,\a0
	sra	\v0,\v0,1
	sw	\v0,28(\t1)
	addu	\v0,\a0,\a1
	sra	\v0,\v0,1
	sw	\v0,44(\t1)
	.endif
	lwc2	\GTE_VXY0,0(\t1)
	lwc2	\GTE_VZ0,4(\t1)
	addiu	\t3,\t1,48
	c2	GTE_RTPS
	lbu	\a1,6(\a2)
	lbu	\v1,6(\a3)
	lbu	\a0,6(\t0)
	addu	\v0,\a1,\v1
	sra	\v0,\v0,1
	sb	\v0,6(\t1)
	addu	\v0,\v1,\a0
	sra	\v0,\v0,1
	sb	\v0,22(\t1)
	addu	\v0,\a0,\a1
	sra	\v0,\v0,1
	sb	\v0,38(\t1)
	lbu	\a1,7(\a2)
	lbu	\v1,7(\a3)
	lbu	\a0,7(\t0)
	addu	\v0,\a1,\v1
	sra	\v0,\v0,1
	sb	\v0,7(\t1)
	addu	\v0,\v1,\a0
	sra	\v0,\v0,1
	sb	\v0,23(\t1)
	addu	\v0,\a0,\a1
	sra	\v0,\v0,1
	sb	\v0,39(\t1)
	lhu	\t0,SP_NEAR_Z(\split_base)
	lhu	\v0,SP_WIDTH(\split_base)
	lhu	\v1,SP_HEIGHT(\split_base)
	addiu	\a3,\v0,-1
	addiu	\v1,\v1,-1
.Lsubdiv_proj_loop_\index:
	cfc2	\a2,\GTE_FLAG
	lwc2	\GTE_VXY0,16(\t1)
	lwc2	\GTE_VZ0,20(\t1)
	swc2	\GTE_SXY2,8(\t1)
	mfc2	\v0,\GTE_IR3
	c2	GTE_RTPS
	slt	\a0,\v0,\t0
	lh	\v0,8(\t1)
	lh	\a1,10(\t1)
	bgez	\v0,.Lsubdiv_x_nonneg_\index
	nop
	ori	\a0,\a0,2
.Lsubdiv_x_nonneg_\index:
	slt	\v0,\a3,\v0
	sll	\v0,\v0,2
	bgez	\a1,.Lsubdiv_y_nonneg_\index
	or	\a0,\a0,\v0
	ori	\a0,\a0,8
.Lsubdiv_y_nonneg_\index:
	slt	\v0,\v1,\a1
	sll	\v0,\v0,4
	bgez	\a2,.Lsubdiv_flag_ok_\index
	or	\a0,\a0,\v0
	ori	\a0,\a0,0x20
.Lsubdiv_flag_ok_\index:
	addiu	\t1,\t1,16
	bne	\t1,\t3,.Lsubdiv_proj_loop_\index
	sb	\a0,-1(\t1)
	lw	\a1,SP_PRIM_OUT(\split_base)
	.if	\gouraud
	lbu	\s1,SP_CLIP_CODE+3(\t6)
	.else
	lw	\s1,SP_CLIP_CODE(\t5)
	.endif
	lwl	\t7,SP_CLIP_TEX+1(\split_base)
	lw	\page,SP_CLIP_TEX(\split_base)
	.if	\gouraud
	lui	\s0,0x7700
	.else
	lui	\s0,0x7900
	.endif
	addiu	\t1,\zero,2
	addiu	\t3,\t2,8
.Lsubdiv_seam_loop_\index:
	bne	\t1,\zero,.Lsubdiv_seam_wrap_\index
	addiu	\v1,\t1,-1
	addiu	\v1,\zero,2
.Lsubdiv_seam_wrap_\index:
	sll	\v0,\v1,4
	addiu	\v0,\v0,16
	addu	\t0,\t2,\v0
	sll	\v0,\v1,2
	addu	\v0,\t2,\v0
	lw	\a2,0(\t3)
	lw	\a3,0(\v0)
	lbu	\v1,15(\t0)
	lbu	\v0,15(\a2)
	lbu	\a0,15(\a3)
	or	\v0,\v0,\v1
	or	\v0,\v0,\a0
	andi	\v0,\v0,0x20
	bne	\v0,\zero,.Lsubdiv_seam_next_\index
	.if	\gouraud
	addiu	\v1,\a1,40
	.else
	addiu	\v1,\a1,32
	.endif
	lwc2	\GTE_SXY0,8(\a2)
	lwc2	\GTE_SXY1,8(\t0)
	lwc2	\GTE_SXY2,8(\a3)
	swc2	\GTE_SXY0,8(\a1)
	.if	\gouraud
	swc2	\GTE_SXY1,20(\a1)
	.else
	swc2	\GTE_SXY1,16(\a1)
	.endif
	c2	GTE_NCLIP
	lwr	\t7,6(\a2)
	lwr	\page,6(\t0)
	sw	\t7,12(\a1)
	lwr	\v0,6(\a3)
	.if	\gouraud
	sw	\t4,24(\a1)
	.else
	sw	\t6,20(\a1)
	.endif
	subu	\v1,\v1,\s0
	.if	\gouraud
	sw	\v0,36(\a1)
	.else
	sw	\v0,28(\a1)
	.endif
	sw	\v1,0(\a1)
	mfc2	\v0,\GTE_MAC0
	.if	\gouraud
	lw	\a0,12(\a2)
	.else
	swc2	\GTE_SXY2,24(\a1)
	.endif
	beq	\v0,\zero,.Lsubdiv_seam_next_\index
	.if	\gouraud
	swc2	\GTE_SXY2,32(\a1)
	lw	\v1,12(\t0)
	sw	\a0,4(\a1)
	lw	\v0,12(\a3)
	sw	\v1,16(\a1)
	sw	\v0,28(\a1)
	sb	\s1,7(\a1)
	.else
	sw	\s1,4(\a1)
	.endif
	sw	\a1,SP_SUBDIV_LAST(\split_base)
	.if	\gouraud
	addiu	\a1,\a1,40
	.else
	addiu	\a1,\a1,32
	.endif
.Lsubdiv_seam_next_\index:
	addiu	\t3,\t3,-4
	addiu	\t1,\t1,-1
	bgez	\t1,.Lsubdiv_seam_loop_\index
	sw	\a1,SP_PRIM_OUT(\split_base)
	lw	\v1,SP_PRIM_OUT(\split_base)
	lw	\v0,SP_PRIM_LIMIT(\split_base)
	lw	\a0,SP_SUBDIV_FIRST(\split_base)
	sltu	\v0,\v0,\v1
	beq	\v0,\zero,.Lsubdiv_child_init_\index
	addiu	\child,\zero,3
	j	.Lsubdiv_done_\index
	sw	\a0,SP_PRIM_OUT(\split_base)
.Lsubdiv_child_init_\index:
	addiu	\v0,\zero,3
.Lsubdiv_child_loop_\index:
	bne	\child,\v0,.Lsubdiv_child_corner_\index
	sll	\v0,\child,2
	addiu	\t3,\t2,16
	addiu	\t1,\t2,32
	j	.Lsubdiv_child_area_\index
	addiu	\p0,\t2,48
.Lsubdiv_child_corner_\index:
	addu	\v0,\t2,\v0
	lw	\t3,0(\v0)
	sll	\v0,\child,4
	addiu	\v0,\v0,16
	addu	\t1,\t2,\v0
	beq	\child,\zero,.Lsubdiv_child_wrap_\index
	addiu	\v1,\t2,16
	addiu	\v0,\child,-1
	sll	\v0,\v0,4
	j	.Lsubdiv_child_v2_\index
	addu	\v0,\v1,\v0
.Lsubdiv_child_wrap_\index:
	addiu	\v0,\t2,48
.Lsubdiv_child_v2_\index:
	addu	\p0,\v0,\zero
.Lsubdiv_child_area_\index:
	lbu	\a1,15(\t3)
	lbu	\v1,15(\t1)
	lbu	\a0,15(\p0)
	and	\v0,\a1,\v1
	and	\v0,\v0,\a0
	andi	\v0,\v0,31
	bne	\v0,\zero,.Lsubdiv_child_next_\index
	or	\v0,\a1,\v1
	or	\v0,\v0,\a0
	andi	\v0,\v0,0x20
	bne	\v0,\zero,.Lsubdiv_child_recurse_\index
	addiu	\v0,\split_base,SP_SUBDIV_LAST_FRAME
	lw	\a0,SP_PRIM_OUT(\split_base)
	lwc2	\GTE_SXY0,8(\t3)
	lwc2	\GTE_SXY1,8(\t1)
	lwc2	\GTE_SXY2,8(\p0)
	swc2	\GTE_SXY0,8(\a0)
	.if	\gouraud
	swc2	\GTE_SXY1,20(\a0)
	.else
	swc2	\GTE_SXY1,16(\a0)
	.endif
	c2	GTE_NCLIP
	.if	\gouraud
	addiu	\a2,\a0,40
	lui	\v1,0x7700
	.else
	lw	\t6,SP_CLIP_CODE(\t5)
	addiu	\v0,\a0,32
	lui	\v1,0x7900
	subu	\v0,\v0,\v1
	sw	\v0,0(\a0)
	.endif
	lhu	\limit,SP_SUBDIV_MAX_AREA(\split_base)
	lwl	\uv,SP_CLIP_TEX+1(\split_base)
	lwr	\uv,6(\t3)
	.if	\gouraud
	lw	\a1,SP_CLIP_TEX(\t6)
	lwr	\a1,6(\t1)
	sw	\v0,12(\a0)
	.endif
	mfc2	\v0,\GTE_MAC0
	.if	\gouraud
	swc2	\GTE_SXY2,32(\a0)
	.else
	lw	\v1,SP_CLIP_TEX(\t5)
	.endif
	bgez	\v0,.Lsubdiv_child_abs_area_\index
	.if	\gouraud
	subu	\a2,\a2,\v1
	.else
	swc2	\GTE_SXY2,24(\a0)
	.endif
	subu	\v0,\zero,\v0
.Lsubdiv_child_abs_area_\index:
	sltu	\v0,\limit,\v0
	.if	\gouraud
	sw	\a2,0(\a0)
	.else
	sw	\t6,4(\a0)
	.endif
	bne	\v0,\zero,.Lsubdiv_child_recurse_\index
	addiu	\v0,\split_base,SP_SUBDIV_LAST_FRAME
	.if	\gouraud
	lwr	\v0,6(\t0)
	sw	\a1,24(\a0)
	lw	\v1,12(\t3)
	sw	\v0,36(\a0)
	lw	\v0,12(\t1)
	sw	\v1,4(\a0)
	lw	\v1,12(\t0)
	sw	\v0,16(\a0)
	lbu	\v0,SP_CLIP_CODE+3(\t6)
	.else
	lwr	\v1,6(\t1)
	sw	\a1,12(\a0)
	lwr	\v0,6(\a3)
	sw	\v1,20(\a0)
	.endif
	sw	\link,28(\a0)
	.if	\gouraud
	sb	\v0,7(\a0)
	.endif
	sw	\a0,SP_SUBDIV_LAST(\split_base)
	.if	\gouraud
	addiu	\a0,\a0,40
	.else
	addiu	\a0,\a0,32
	.endif
	sw	\a0,SP_PRIM_OUT(\split_base)
	j	.Lsubdiv_child_test_\index
	addiu	\child,\child,-1
.Lsubdiv_child_recurse_\index:
	bne	\t2,\v0,.Lsubdiv_push_child_\index
	.if	\gouraud
	sll	\v0,\a3,6
	.else
	nop
	.endif
.Lsubdiv_child_next_\index:
	addiu	\child,\child,-1
.Lsubdiv_child_test_\index:
	bgez	\child,.Lsubdiv_child_loop_\index
	addiu	\v0,\zero,3
	addiu	\v0,\split_base,SP_SUBDIV_STACK
	beq	\t2,\v0,.Lsubdiv_finish_\index
	nop
	.if	\gouraud
	lbu	\a3,-65(\t2)
	addiu	\t2,\t2,-96
	.else
	lbu	\a2,-68(\t2)
	.endif
	j	.Lsubdiv_child_next_\index
	.if	\gouraud
	srl	\a3,\a3,6
	.else
	addiu	\t2,\t2,-96
	.endif
.Lsubdiv_finish_\index:
	lw	\a2,SP_PRIM_OUT(\split_base)
	lw	\v0,SP_PRIM_LIMIT(\split_base)
	lw	\v1,SP_SUBDIV_FIRST(\split_base)
	sltu	\v0,\v0,\a2
	beq	\v0,\zero,.Lsubdiv_splice_\index
	nop
	j	.Lsubdiv_done_\index
	sw	\v1,SP_PRIM_OUT(\split_base)
.Lsubdiv_splice_\index:
	lw	\a0,SP_CLIP_BUCKET(\split_base)
	beq	\a2,\v1,.Lsubdiv_done_\index
	sll	\a1,\v1,8
	lw	\v1,SP_SUBDIV_LAST(\split_base)
	lwl	\v0,2(\a0)
	swl	\a1,2(\a0)
	swl	\v0,2(\v1)
.Lsubdiv_done_\index:
	lw	\out,SP_PRIM_OUT(\base)
	lw	\tail,SP_PRIM_LIMIT(\base)
	lw	\face,SP_SAVE_FACE(\base)
	sltu	\v0,\out,\tail
	bne	\v0,\zero,.Lnext_\index
	nop
	j	\done
	sw	\out,SP_PRIM_OUT(\base)
.Lemit_\index:
	lw	\tail,SP_PRIM_LIMIT(\base)
	lwl	\link,2(\bucket)
	.if	\gouraud
	swc2	\GTE_RGB0,4(\t2)
	swc2	\GTE_RGB1,16(\t2)
	swc2	\GTE_RGB2,28(\t2)
	.else
	swc2	\GTE_RGB2,4(\t3)
	.endif
	sw	\tex0,12(\out)
	.if	\gouraud
	sw	\s2,24(\t2)
	sw	\s3,36(\t2)
	.else
	sw	\s1,20(\t3)
	sw	\s2,28(\t3)
	.endif
	sltu	\a1,\tail,\out
	swc2	\GTE_SXY0,8(\out)
	.if	\gouraud
	swc2	\GTE_SXY1,32(\t2)
	swc2	\GTE_SXY2,20(\t2)
	lui	\v0,0x900
	.else
	swc2	\GTE_SXY1,24(\t3)
	swc2	\GTE_SXY2,16(\t3)
	lui	\v1,0x700
	.endif
	sll	\a0,\out,8
	srl	\link,\link,8
	or	\link,\link,\tail
	sw	\link,0(\out)
	.if	\gouraud
	addiu	\t2,\t2,40
	.else
	addiu	\t3,\t3,32
	.endif
	bne	\a1,\zero,.Lsave_prim_\index
	swl	\a0,2(\bucket)
.Lnext_\index:
	.if	\gouraud
	addiu	\t6,\t6,32
	.else
	addiu	\t7,\t7,24
	.endif
	bne	\face,\end_face,.Lloop_\index
	nop
.Lsave_prim_\index:
	sw	\out,SP_PRIM_OUT(\base)
	.endm

	.macro	textured_quads index,gouraud,count,face,out,prefetch,indices,p0,w1,p3,select_z,z2,z3,rgb,xy0,bucket,vertex,area0,sign0,area1,overflow,mask,sign1,area,tex1,done
	lhu	\count,48+2*\index(\s5)
	lw	\face,4+4*\index(\s5)
	beq	\count,\zero,\done
	lui	\t6,SP_BASE_HI
	addiu	\v0,\zero,2048
	sh	\v0,SP_SUBDIV_MAX_AREA(\t6)
	lw	\out,SP_PRIM_OUT(\t6)
	lw	\prefetch,0(\face)
	.if	\gouraud
	sll	\v0,\a0,3
	.else
	sll	\v0,\v1,1
	.endif
	addu	\v0,\v0,\count
	.if	\gouraud
	sll	\v0,\v0,2
	.else
	sll	\v0,\v0,3
	.endif
	addu	\v0,\face,\v0
	sw	\prefetch,SP_PREFETCH_W0(\t6)
	sw	\v0,SP_SAVE_END(\t6)
.Lloop_\index:
	lw	\a0,SP_VERT_CACHE(\t6)
	lw	\indices,SP_PREFETCH_W0(\t6)
	.if	\gouraud
	lw	\v1,36(\s0)
	.else
	lw	\a1,24(\s1)
	.endif
	sll	\p0,\indices,4
	andi	\p0,\p0,0x3ff0
	addu	\p0,\p0,\a0
	sw	\p0,SP_SUBDIV_STACK(\t6)
	sra	\t4,\indices,6
	lw	\w1,4(\face)
	sw	\prefetch,SP_PREFETCH_W0(\t6)
	andi	\t4,\t4,0x3ff0
	addu	\t4,\t4,\a0
	sw	\t4,SP_SUBDIV_STACK+4(\t6)
	sra	\t5,\indices,16
	lw	\v1,4(\p0)
	andi	\t5,\t5,0x3ff0
	addu	\t5,\t5,\a0
	sw	\t5,SP_SUBDIV_STACK+8(\t6)
	sll	\p3,\w1,4
	andi	\p3,\p3,0x3ff0
	lw	\v0,4(\t4)
	swl	\v1,SP_CLIP_INPUT+5(\t6)
	sb	\v1,SP_CLIP_INPUT+15(\t6)
	addu	\p3,\p3,\a0
	sw	\p3,SP_SUBDIV_STACK+12(\t6)
	srl	\select_z,\indices,30
	lw	\z2,4(\t5)
	swl	\v0,SP_CLIP_INPUT+21(\t6)
	sb	\v0,SP_CLIP_INPUT+31(\t6)
	and	\a0,\v1,\v0
	or	\a1,\v1,\v0
	andi	\select_z,\select_z,1
	lw	\z3,4(\p3)
	swl	\z2,SP_CLIP_INPUT+37(\t6)
	sb	\z2,SP_CLIP_INPUT+47(\t6)
	slt	$at,\v1,\v0
	bne	$at,\select_z,.Lz_v01_\index
	addu	\a2,\v1,\zero
	addu	\a2,\v0,\zero
.Lz_v01_\index:
	lw	\rgb,8(\face)
	swl	\z3,SP_CLIP_INPUT+53(\t6)
	sb	\z3,SP_CLIP_INPUT+63(\t6)
	and	\v0,\z2,\z3
	or	\v1,\z2,\z3
	lw	\xy0,8(\p0)
	mtc2	\rgb,\GTE_RGBC
	and	\v0,\a0,\v0
	andi	\v0,\v0,31
	bne	\v0,\zero,.Lnext_\index
	or	\rgb,\a1,\v1
	lw	\a1,8(\t4)
	mtc2	\xy0,\GTE_SXY2
	addiu	\v0,\zero,1024
	slt	$at,\a2,\z2
	bne	$at,\select_z,.Lz_v02_\index
	and	\v0,\w1,\v0
	addu	\a2,\z2,\zero
.Lz_v02_\index:
	slt	$at,\a2,\z3
	lw	\v1,SP_OBJECT_SHIFT(\t6)
	lw	\v0,SP_RENDER_MODE(\t6)
	lw	\a0,8(\t5)
	mtc2	\a1,\GTE_SXY0
	sw	\a1,SP_CLIP_INPUT+24(\t6)
	bne	$at,\select_z,.Lz_done_\index
	sra	\a2,\a2,16
	sra	\a2,\z3,16
.Lz_done_\index:
	sllv	\a2,\a2,\v1
	sra	\a2,\a2,13
	subu	\select_z,\zero,\select_z
	bgez	\a2,.Lz_nonneg_\index
	andi	\select_z,\select_z,0x60
	addu	\a2,\zero,\zero
.Lz_nonneg_\index:
	addu	\a2,\a2,\select_z
	lw	\v1,8(\p3)
	mtc2	\a0,\GTE_SXY1
	slti	\bucket,\a2,4096
	bne	\bucket,\zero,.Lot_clamped_\index
	sll	\a2,\a2,2
	addiu	\a2,\zero,16380
.Lot_clamped_\index:
	c2	GTE_NCLIP
	lw	\v0,SP_OT(\t6)
	lw	\vertex,0(\p0)
	addu	\bucket,\v0,\a2
	addiu	\v0,\zero,0
	mfc2	\area0,\GTE_MAC0
	mtc2	\v1,\GTE_SXYP
	subu	\area0,\zero,\area0
	addiu	\sign0,\area0,-1
	c2	GTE_NCLIP
	.if	\gouraud
	lw	\a1,24(\s0)
	.else
	lw	\t4,0(\t4)
	.endif
	mtc2	\v0,\GTE_IR0
	sw	\xy0,SP_CLIP_INPUT+8(\t6)
	sw	\a0,SP_CLIP_INPUT+40(\t6)
	sw	\v1,SP_CLIP_INPUT+56(\t6)
	mfc2	\area1,\GTE_MAC0
	.if	\gouraud
	lw	\a0,28(\s0)
	.else
	lw	\t2,0(\t5)
	.endif
	c2	GTE_DPCS
	or	\v0,\area0,\area1
	andi	\overflow,\rgb,0x20
	or	\v0,\v0,\overflow
	addiu	\mask,\overflow,-32
	.if	\gouraud
	lw	\v1,32(\s0)
	.else
	lw	\t1,0(\t7)
	.endif
	beq	\v0,\zero,.Lnext_\index
	addiu	\sign1,\area1,-1
	mfc2	\rgb,\GTE_RGB2
	.if	\gouraud
	mtc2	\a1,\GTE_RGB0
	mtc2	\a0,\GTE_RGB1
	lw	\a0,0(\t4)
	mtc2	\v1,\GTE_RGB2
	.endif
	and	\v0,\sign0,\sign1
	and	\v0,\v0,\indices
	.if	\gouraud
	c2	GTE_DPCT
	.endif
	and	\v0,\v0,\mask
	.if	\gouraud
	lw	\v1,0(\t5)
	.endif
	bltz	\v0,.Lnext_\index
	nop
	.if	\gouraud
	lw	\v0,0(\t3)
	.endif
	sw	\vertex,SP_CLIP_INPUT(\t6)
	.if	\gouraud
	sw	\a0,SP_CLIP_INPUT+16(\t6)
	sw	\v1,SP_CLIP_INPUT+32(\t6)
	.else
	sw	\t4,SP_CLIP_INPUT+16(\t6)
	sw	\t2,SP_CLIP_INPUT+32(\t6)
	.endif
	addu	\area,\area0,\area1
	bgez	\area,.Larea_nonneg_\index
	.if	\gouraud
	sw	\v0,SP_CLIP_INPUT+48(\t6)
	.else
	sw	\t1,SP_CLIP_INPUT+48(\t6)
	.endif
	subu	\area,\zero,\area
.Larea_nonneg_\index:
	lw	\t0,12(\face)
	lw	\tex1,16(\face)
	lw	\a3,20(\face)
	beq	\overflow,\zero,.Lsubdiv_check_\index
	slti	\v0,\area,2049
	bgez	\indices,.Lrescale_verts_\index
	nop
	lh	\v0,SP_CLIP_INPUT+16(\t6)
	lh	\v1,SP_CLIP_INPUT+18(\t6)
	ctc2	\v0,\GTE_RT11_RT12
	lh	\v0,SP_CLIP_INPUT+20(\t6)
	ctc2	\v1,\GTE_RT22_RT23
	lh	\v1,SP_CLIP_INPUT+48(\t6)
	ctc2	\v0,\GTE_RT33
	lh	\a0,SP_CLIP_INPUT+50(\t6)
	mtc2	\v1,\GTE_IR1
	lh	\v0,SP_CLIP_INPUT+52(\t6)
	mtc2	\a0,\GTE_IR2
	mtc2	\v0,\GTE_IR3
	lwc2	\GTE_VXY0,SP_CLIP_INPUT(\t6)
	lwc2	\GTE_VZ0,SP_CLIP_INPUT+4(\t6)
	c2	GTE_OP
	lwc2	\GTE_VXY1,SP_CLIP_INPUT+32(\t6)
	lwc2	\GTE_VZ1,SP_CLIP_INPUT+36(\t6)
	mfc2	\v0,\GTE_MAC1
	mfc2	\v1,\GTE_MAC2
	mfc2	\a0,\GTE_MAC3
	sra	\a2,\v0,24
	andi	\a2,\a2,0xffff
	sra	\a1,\v1,24
	sll	\a1,\a1,16
	or	\a2,\a2,\a1
	ctc2	\a2,\GTE_RT11_RT12
	sra	\a2,\a0,24
	andi	\a2,\a2,0xffff
	sra	\a1,\v0,12
	andi	\a1,\a1,0xfff
	sll	\a1,\a1,16
	or	\a2,\a2,\a1
	ctc2	\a2,\GTE_RT13_RT21
	sra	\a2,\v1,12
	andi	\a2,\a2,0xfff
	sra	\a1,\a0,12
	andi	\a1,\a1,0xfff
	sll	\a1,\a1,16
	or	\a2,\a2,\a1
	ctc2	\a2,\GTE_RT22_RT23
	andi	\a2,\v0,0xfff
	andi	\a1,\v1,0xfff
	sll	\a1,\a1,16
	or	\a2,\a2,\a1
	ctc2	\a2,\GTE_RT31_RT32
	andi	\a2,\a0,0xfff
	ctc2	\a2,\GTE_RT33
	c2	GTE_MVMVA_RT_V0_SF0
	mfc2	\a0,\GTE_MAC3
	mfc2	\v0,\GTE_MAC2
	mfc2	\a1,\GTE_MAC1
	c2	GTE_MVMVA_RT_V1_SF0
	sra	\a0,\a0,12
	addu	\v0,\v0,\a0
	sra	\v0,\v0,12
	addu	\v1,\a1,\v0
	mfc2	\a0,\GTE_MAC3
	mfc2	\v0,\GTE_MAC2
	mfc2	\a1,\GTE_MAC1
	sra	\a0,\a0,12
	addu	\v0,\v0,\a0
	sra	\v0,\v0,12
	addu	\v0,\a1,\v0
	subu	\v0,\zero,\v0
	addiu	$at,\zero,4096
	ctc2	$at,\GTE_RT11_RT12
	ctc2	\zero,\GTE_RT13_RT21
	ctc2	$at,\GTE_RT22_RT23
	ctc2	\zero,\GTE_RT31_RT32
	ctc2	$at,\GTE_RT33
	or	\v1,\v1,\v0
	bgez	\v1,.Lnext_\index
	nop
.Lrescale_verts_\index:
	lw	\p0,SP_SUBDIV_STACK(\t6)
	lw	\t4,SP_SUBDIV_STACK+4(\t6)
	lw	\t5,SP_SUBDIV_STACK+8(\t6)
	lw	\p3,SP_SUBDIV_STACK+12(\t6)
	lh	\a1,12(\p0)
	lh	\v1,12(\t4)
	lh	\a0,12(\t5)
	lh	\v0,12(\p3)
	or	\v1,\a1,\v1
	or	\v0,\a0,\v0
	or	\a1,\v1,\v0
	mtc2	\a1,\GTE_LZCS
	nop
	nop
	mfc2	\a1,\GTE_LZCR
	nop
	addiu	\a1,\a1,-17
	blez	\a1,.Lsubdiv_enter_\index
	nop
	lh	\v0,SP_CLIP_INPUT(\t6)
	lh	\v1,SP_CLIP_INPUT+2(\t6)
	lh	\a0,SP_CLIP_INPUT+4(\t6)
	sllv	\v0,\v0,\a1
	sllv	\v1,\v1,\a1
	sllv	\a0,\a0,\a1
	sh	\v0,SP_CLIP_INPUT(\t6)
	sh	\v1,SP_CLIP_INPUT+2(\t6)
	sh	\a0,SP_CLIP_INPUT+4(\t6)
	lh	\v0,SP_CLIP_INPUT+16(\t6)
	lh	\v1,SP_CLIP_INPUT+18(\t6)
	lh	\a0,SP_CLIP_INPUT+20(\t6)
	sllv	\v0,\v0,\a1
	sllv	\v1,\v1,\a1
	sllv	\a0,\a0,\a1
	sh	\v0,SP_CLIP_INPUT+16(\t6)
	sh	\v1,SP_CLIP_INPUT+18(\t6)
	sh	\a0,SP_CLIP_INPUT+20(\t6)
	lh	\v0,SP_CLIP_INPUT+32(\t6)
	lh	\v1,SP_CLIP_INPUT+34(\t6)
	lh	\a0,SP_CLIP_INPUT+36(\t6)
	sllv	\v0,\v0,\a1
	sllv	\v1,\v1,\a1
	sllv	\a0,\a0,\a1
	sh	\v0,SP_CLIP_INPUT+32(\t6)
	sh	\v1,SP_CLIP_INPUT+34(\t6)
	sh	\a0,SP_CLIP_INPUT+36(\t6)
	lh	\v0,SP_CLIP_INPUT+48(\t6)
	lh	\v1,SP_CLIP_INPUT+50(\t6)
	lh	\a0,SP_CLIP_INPUT+52(\t6)
	sllv	\v0,\v0,\a1
	sllv	\v1,\v1,\a1
	sllv	\a0,\a0,\a1
	sh	\v0,SP_CLIP_INPUT+48(\t6)
	sh	\v1,SP_CLIP_INPUT+50(\t6)
	j	.Lsubdiv_enter_\index
	sh	\a0,SP_CLIP_INPUT+52(\t6)
.Lsubdiv_push_even_\index:
	sw	\t1,0(\t5)
	sw	\t2,4(\t5)
	sw	\t3,8(\t5)
	j	.Lsubdiv_push_\index
	sw	\t0,12(\t5)
.Lsubdiv_check_\index:
	bne	\v0,\zero,.Lemit_\index
	nop
.Lsubdiv_enter_\index:
	sw	\out,SP_PRIM_OUT(\t6)
	sw	\face,SP_SAVE_FACE(\t6)
	sw	\bucket,SP_CLIP_BUCKET(\t6)
	.if	\gouraud
	sw	\t8,SP_CLIP_CODE(\t6)
	mfc2	\a1,\GTE_RGB0
	sll	\t8,\t8,8
	swl	\t8,SP_CLIP_INPUT+14(\t6)
	mfc2	\a0,\GTE_RGB1
	sll	\a1,\a1,8
	swl	\a1,SP_CLIP_INPUT+30(\t6)
	mfc2	\v1,\GTE_RGB2
	sll	\a0,\a0,8
	swl	\a0,SP_CLIP_INPUT+46(\t6)
	sll	\v1,\v1,8
	swl	\v1,SP_CLIP_INPUT+62(\t6)
	.else
	swc2	\GTE_RGB2,SP_CLIP_CODE(\t6)
	.endif
	sw	\tex1,SP_CLIP_TEX(\t6)
	swl	\t0,SP_CLIP_TEX+1(\t6)
	srl	\v0,\a3,16
	sh	\t0,SP_CLIP_INPUT+6(\t6)
	sh	\tex1,SP_CLIP_INPUT+22(\t6)
	sh	\a3,SP_CLIP_INPUT+38(\t6)
	sh	\v0,SP_CLIP_INPUT+54(\t6)
	lui	\a2,SP_BASE_HI
	ori	\a2,\a2,SP_CLIP_INPUT
	lui	\t7,SP_BASE_HI
	lw	\a3,SP_PRIM_OUT(\t7)
	addu	\t5,\t7,\zero
	ori	\t5,\t5,SP_SUBDIV_STACK
	addu	\a1,\t7,\zero
	ori	\a1,\a1,SP_SUBDIV_STACK
	addu	\t0,\t7,\zero
	ori	\t0,\t0,SP_SUBDIV_STACK+16
	addu	\v1,\t7,\zero
	ori	\v1,\v1,SP_CLIP_INPUT+15
.Lsubdiv_reproj_loop_\index:
	lbu	\a0,0(\v1)
	sw	\a2,0(\a1)
	andi	\v0,\a0,0x20
	beq	\v0,\zero,.Lsubdiv_reproj_next_\index
	addiu	\a1,\a1,4
	lwc2	\GTE_VXY0,0(\a2)
	lwc2	\GTE_VZ0,-11(\v1)
	nop
	c2	GTE_RTPS
	cfc2	\v0,\GTE_FLAG
	swc2	\GTE_SXY2,-7(\v1)
	bltz	\v0,.Lsubdiv_reproj_next_\index
	andi	\a0,\a0,31
	sb	\a0,0(\v1)
.Lsubdiv_reproj_next_\index:
	addiu	\v1,\v1,16
	bne	\a1,\t0,.Lsubdiv_reproj_loop_\index
	addiu	\a2,\a2,16
	sw	\a3,SP_SUBDIV_FIRST(\t7)
	sw	\a3,SP_SUBDIV_LAST(\t7)
	sll	\a3,\a3,8
	swl	\a3,SP_SUBDIV_TAG+2(\t7)
	.if	\gouraud
	addiu	\s6,\zero,12
	.else
	addiu	\s6,\zero,9
	.endif
	sb	\s6,SP_SUBDIV_TAG+3(\t7)
.Lsubdiv_push_\index:
	addiu	\t4,\t5,16
	lw	\t0,0(\t5)
	lw	\t1,4(\t5)
	lw	\t2,8(\t5)
	lw	\t3,12(\t5)
	lh	\a2,0(\t0)
	lh	\v1,0(\t1)
	lh	\a1,0(\t2)
	addu	\a3,\a2,\v1
	sra	\v0,\a3,1
	sh	\v0,16(\t4)
	lh	\a0,0(\t3)
	addu	\v0,\v1,\a1
	sra	\v0,\v0,1
	sh	\v0,32(\t4)
	addu	\v1,\a1,\a0
	sra	\v0,\v1,1
	sh	\v0,48(\t4)
	addu	\v0,\a0,\a2
	sra	\v0,\v0,1
	sh	\v0,64(\t4)
	addu	\v0,\a3,\v1
	sra	\v0,\v0,2
	sh	\v0,16(\t5)
	lh	\a2,2(\t0)
	lh	\v1,2(\t1)
	lh	\a1,2(\t2)
	addu	\a3,\a2,\v1
	sra	\v0,\a3,1
	sh	\v0,18(\t4)
	lh	\a0,2(\t3)
	addu	\v0,\v1,\a1
	sra	\v0,\v0,1
	sh	\v0,34(\t4)
	addu	\v1,\a1,\a0
	sra	\v0,\v1,1
	sh	\v0,50(\t4)
	addu	\v0,\a0,\a2
	sra	\v0,\v0,1
	sh	\v0,66(\t4)
	addu	\v0,\a3,\v1
	sra	\v0,\v0,2
	sh	\v0,2(\t4)
	lh	\a2,4(\t0)
	lh	\v1,4(\t1)
	lh	\a1,4(\t2)
	addu	\a3,\a2,\v1
	sra	\v0,\a3,1
	sh	\v0,20(\t4)
	lh	\a0,4(\t3)
	addu	\v0,\v1,\a1
	sra	\v0,\v0,1
	sh	\v0,36(\t4)
	addu	\v1,\a1,\a0
	sra	\v0,\v1,1
	sh	\v0,52(\t4)
	addu	\v0,\a0,\a2
	sra	\v0,\v0,1
	sh	\v0,68(\t4)
	addu	\v0,\a3,\v1
	sra	\v0,\v0,2
	sh	\v0,4(\t4)
	.if	\gouraud
	lw	\a2,12(\t0)
	lw	\v0,12(\t1)
	lui	$at,0xfe
	ori	$at,$at,0xfefe
	and	\a2,\a2,$at
	lw	\v1,12(\t2)
	lui	$at,0xfe
	ori	$at,$at,0xfefe
	and	\v0,\v0,$at
	addu	\a1,\a2,\v0
	sra	\a1,\a1,1
	sw	\a1,28(\t4)
	lw	\a0,12(\t3)
	lui	$at,0xfe
	ori	$at,$at,0xfefe
	and	\v1,\v1,$at
	addu	\v0,\v0,\v1
	sra	\v0,\v0,1
	sw	\v0,44(\t4)
	lui	$at,0xfe
	ori	$at,$at,0xfefe
	and	\a0,\a0,$at
	addu	\v1,\v1,\a0
	sra	\v1,\v1,1
	sw	\v1,60(\t4)
	lui	$at,0xfe
	ori	$at,$at,0xfefe
	and	\a1,\a1,$at
	addu	\v0,\a0,\a2
	sra	\v0,\v0,1
	sw	\v0,76(\t4)
	lui	$at,0xfe
	ori	$at,$at,0xfefe
	and	\v1,\v1,$at
	addu	\v0,\a1,\v1
	sra	\v0,\v0,1
	sw	\v0,12(\t4)
	.endif
	lwc2	\GTE_VXY0,0(\t4)
	lwc2	\GTE_VZ0,4(\t4)
	addiu	\s0,\t4,80
	c2	GTE_RTPS
	lbu	\a2,6(\t0)
	lbu	\v1,6(\t1)
	lbu	\a1,6(\t2)
	addu	\a3,\a2,\v1
	sra	\v0,\a3,1
	sb	\v0,22(\t4)
	lbu	\a0,6(\t3)
	addu	\v0,\v1,\a1
	sra	\v0,\v0,1
	sb	\v0,38(\t4)
	addu	\v1,\a1,\a0
	sra	\v0,\v1,1
	sb	\v0,54(\t4)
	addu	\v0,\a0,\a2
	sra	\v0,\v0,1
	sb	\v0,70(\t4)
	addu	\v0,\a3,\v1
	sra	\v0,\v0,2
	sb	\v0,6(\t4)
	lbu	\a2,7(\t0)
	lbu	\v1,7(\t1)
	lbu	\a1,7(\t2)
	addu	\a3,\a2,\v1
	sra	\v0,\a3,1
	sb	\v0,23(\t4)
	lbu	\a0,7(\t3)
	addu	\v0,\v1,\a1
	sra	\v0,\v0,1
	sb	\v0,39(\t4)
	addu	\v1,\a1,\a0
	sra	\v0,\v1,1
	sb	\v0,55(\t4)
	addu	\v0,\a0,\a2
	sra	\v0,\v0,1
	sb	\v0,71(\t4)
	addu	\v0,\a3,\v1
	sra	\v0,\v0,2
	sb	\v0,7(\t4)
	lhu	\t0,SP_NEAR_Z(\t7)
	lhu	\v0,SP_WIDTH(\t7)
	lhu	\v1,SP_HEIGHT(\t7)
	addiu	\a3,\v0,-1
	addiu	\v1,\v1,-1
.Lsubdiv_proj_loop_\index:
	cfc2	\a2,\GTE_FLAG
	lwc2	\GTE_VXY0,16(\t4)
	lwc2	\GTE_VZ0,20(\t4)
	swc2	\GTE_SXY2,8(\t4)
	mfc2	\v0,\GTE_IR3
	c2	GTE_RTPS
	slt	\a0,\v0,\t0
	lh	\v0,8(\t4)
	lh	\a1,10(\t4)
	bgez	\v0,.Lsubdiv_x_nonneg_\index
	nop
	ori	\a0,\a0,2
.Lsubdiv_x_nonneg_\index:
	slt	\v0,\a3,\v0
	sll	\v0,\v0,2
	bgez	\a1,.Lsubdiv_y_nonneg_\index
	or	\a0,\a0,\v0
	ori	\a0,\a0,8
.Lsubdiv_y_nonneg_\index:
	slt	\v0,\v1,\a1
	sll	\v0,\v0,4
	bgez	\a2,.Lsubdiv_flag_ok_\index
	or	\a0,\a0,\v0
	ori	\a0,\a0,0x20
.Lsubdiv_flag_ok_\index:
	addiu	\t4,\t4,16
	bne	\t4,\s0,.Lsubdiv_proj_loop_\index
	sb	\a0,-1(\t4)
	lw	\a1,SP_PRIM_OUT(\t7)
	.if	\gouraud
	lbu	\s0,SP_CLIP_CODE+3(\t7)
	.else
	lw	\s0,SP_CLIP_CODE(\t7)
	.endif
	lwl	\t4,SP_CLIP_TEX+1(\t7)
	lw	\t3,SP_CLIP_TEX(\t7)
	.if	\gouraud
	lui	\s1,0x7700
	addiu	\s0,\s0,-8
	.else
	lui	\s1,0x7900
	lui	\v0,0xf800
	addu	\s0,\s0,\v0
	.endif
	addiu	\t1,\zero,3
	addiu	\t2,\t5,12
	addiu	\v1,\t1,-1
.Lsubdiv_seam_loop_\index:
	andi	\v1,\v1,3
	sll	\v0,\v1,4
	addiu	\v0,\v0,32
	addu	\t0,\t5,\v0
	sll	\v1,\v1,2
	addu	\v1,\t5,\v1
	lw	\a2,0(\t2)
	lw	\a3,0(\v1)
	lbu	\v1,15(\t0)
	lbu	\v0,15(\a2)
	lbu	\a0,15(\a3)
	or	\v0,\v0,\v1
	or	\v0,\v0,\a0
	andi	\v0,\v0,0x20
	bne	\v0,\zero,.Lsubdiv_seam_next_\index
	.if	\gouraud
	addiu	\v1,\a1,40
	.else
	addiu	\v1,\a1,32
	.endif
	lwc2	\GTE_SXY0,8(\a2)
	lwc2	\GTE_SXY1,8(\t0)
	lwc2	\GTE_SXY2,8(\a3)
	swc2	\GTE_SXY0,8(\a1)
	.if	\gouraud
	swc2	\GTE_SXY1,20(\a1)
	.else
	swc2	\GTE_SXY1,16(\a1)
	.endif
	c2	GTE_NCLIP
	lwr	\t4,6(\a2)
	lwr	\t3,6(\t0)
	sw	\t4,12(\a1)
	lwr	\v0,6(\a3)
	.if	\gouraud
	sw	\t3,24(\a1)
	.else
	sw	\t3,20(\a1)
	.endif
	subu	\v1,\v1,\s1
	.if	\gouraud
	sw	\v0,36(\a1)
	.else
	sw	\v0,28(\a1)
	.endif
	sw	\v1,0(\a1)
	mfc2	\v0,\GTE_MAC0
	.if	\gouraud
	lw	\a0,12(\a2)
	.else
	swc2	\GTE_SXY2,24(\a1)
	.endif
	beq	\v0,\zero,.Lsubdiv_seam_next_\index
	.if	\gouraud
	swc2	\GTE_SXY2,32(\a1)
	lw	\v1,12(\t0)
	sw	\a0,4(\a1)
	lw	\v0,12(\a3)
	sw	\v1,16(\a1)
	sw	\v0,28(\a1)
	sb	\s0,7(\a1)
	.else
	sw	\s0,4(\a1)
	.endif
	sw	\a1,SP_SUBDIV_LAST(\t7)
	.if	\gouraud
	addiu	\a1,\a1,40
	.else
	addiu	\a1,\a1,32
	.endif
.Lsubdiv_seam_next_\index:
	addiu	\t2,\t2,-4
	addiu	\t1,\t1,-1
	sw	\a1,SP_PRIM_OUT(\t7)
	bgez	\t1,.Lsubdiv_seam_loop_\index
	addiu	\v1,\t1,-1
	lw	\v1,SP_PRIM_OUT(\t7)
	lw	\v0,SP_PRIM_LIMIT(\t7)
	lw	\a0,SP_SUBDIV_FIRST(\t7)
	sltu	\v0,\v0,\v1
	beq	\v0,\zero,.Lsubdiv_child_init_\index
	addiu	\a3,\zero,3
	j	.Lsubdiv_done_\index
	sw	\a0,SP_PRIM_OUT(\t7)
.Lsubdiv_child_init_\index:
	addiu	\v0,\a3,-1
.Lsubdiv_child_loop_\index:
	andi	\a0,\v0,3
	sll	\v1,\a3,2
	addu	\v1,\t5,\v1
	sll	\v0,\a3,4
	addiu	\v0,\v0,32
	addu	\t2,\t5,\v0
	addiu	\t3,\t5,16
	sll	\v0,\a0,4
	addiu	\v0,\v0,32
	addu	\t0,\t5,\v0
	lw	\t1,0(\v1)
	lbu	\a1,15(\t2)
	lbu	\v1,15(\t3)
	lbu	\a2,15(\t1)
	lbu	\a0,15(\t0)
	and	\v0,\a2,\a1
	and	\v0,\v0,\v1
	and	\v0,\v0,\a0
	andi	\v0,\v0,31
	bne	\v0,\zero,.Lsubdiv_child_next_\index
	or	\v0,\a2,\a1
	or	\v0,\v0,\v1
	or	\v0,\v0,\a0
	andi	\v0,\v0,0x20
	bne	\v0,\zero,.Lsubdiv_child_recurse_\index
	addiu	\v0,\t7,SP_SUBDIV_LAST_FRAME
	lw	\a2,SP_PRIM_OUT(\t7)
	lwc2	\GTE_SXY0,8(\t2)
	lwc2	\GTE_SXY1,8(\t1)
	lwc2	\GTE_SXY2,8(\t3)
	.if	\gouraud
	swc2	\GTE_SXY0,20(\a2)
	.else
	swc2	\GTE_SXY0,16(\a2)
	.endif
	swc2	\GTE_SXY1,8(\a2)
	c2	GTE_NCLIP
	.if	\gouraud
	lw	\v0,12(\t1)
	lw	\v1,12(\t2)
	sw	\v0,4(\a2)
	lw	\a0,12(\t3)
	sw	\v1,16(\a2)
	lw	\v0,12(\t0)
	sw	\a0,40(\a2)
	sw	\v0,28(\a2)
	.else
	lw	\v1,SP_CLIP_CODE(\t7)
	addiu	\v0,\a2,40
	lui	\a0,0x7700
	subu	\v0,\v0,\a0
	sw	\v0,0(\a2)
	sw	\v1,4(\a2)
	lhu	\t4,SP_SUBDIV_MAX_AREA(\t7)
	.endif
	mfc2	\a1,\GTE_MAC0
	lwc2	\GTE_SXY0,8(\t0)
	lwl	\v0,SP_CLIP_TEX+1(\t7)
	lw	\v1,SP_CLIP_TEX(\t7)
	c2	GTE_NCLIP
	lwr	\v0,6(\t1)
	lwr	\v1,6(\t2)
	sw	\v0,12(\a2)
	lwr	\a0,6(\t3)
	.if	\gouraud
	sw	\v1,24(\a2)
	.else
	sw	\v1,20(\a2)
	.endif
	lwr	\v0,6(\t0)
	.if	\gouraud
	sw	\a0,48(\a2)
	sw	\v0,36(\a2)
	.else
	sw	\a0,36(\a2)
	sw	\v0,28(\a2)
	.endif
	mfc2	\v0,\GTE_MAC0
	.if	\gouraud
	lhu	\v1,SP_SUBDIV_MAX_AREA(\t7)
	.else
	swc2	\GTE_SXY0,24(\a2)
	.endif
	subu	\v0,\a1,\v0
	bgez	\v0,.Lsubdiv_child_abs_area_\index
	.if	\gouraud
	swc2	\GTE_SXY0,32(\a2)
	.else
	swc2	\GTE_SXY2,32(\a2)
	.endif
	subu	\v0,\zero,\v0
.Lsubdiv_child_abs_area_\index:
	.if	\gouraud
	sltu	\v0,\v1,\v0
	swc2	\GTE_SXY2,44(\a2)
	.else
	sltu	\v0,\t4,\v0
	.endif
	bne	\v0,\zero,.Lsubdiv_child_recurse_\index
	addiu	\v0,\t7,SP_SUBDIV_LAST_FRAME
	.if	\gouraud
	lbu	\v1,SP_CLIP_CODE+3(\t7)
	addiu	\v0,\a2,52
	lui	\a0,0x7400
	subu	\v0,\v0,\a0
	sw	\v0,0(\a2)
	sb	\v1,7(\a2)
	.endif
	sw	\a2,SP_SUBDIV_LAST(\t7)
	.if	\gouraud
	addiu	\a2,\a2,52
	.else
	addiu	\a2,\a2,40
	.endif
	sw	\a2,SP_PRIM_OUT(\t7)
	j	.Lsubdiv_child_test_\index
	addiu	\a3,\a3,-1
.Lsubdiv_child_recurse_\index:
	beq	\t5,\v0,.Lsubdiv_child_next_\index
	.if	\gouraud
	sll	\v0,\a3,6
	lbu	\a0,31(\t5)
	nop
	andi	\v1,\a0,0x3f
	or	\a0,\v1,\v0
	sb	\a0,31(\t5)
	.else
	andi	\a0,\a3,1
	sb	\a3,28(\t5)
	.endif
	beq	\a0,\zero,.Lsubdiv_push_even_\index
	addiu	\t5,\t5,96
	sw	\t0,0(\t5)
	sw	\t1,4(\t5)
	sw	\t2,8(\t5)
	j	.Lsubdiv_push_\index
	sw	\t3,12(\t5)
.Lsubdiv_child_next_\index:
	addiu	\a3,\a3,-1
.Lsubdiv_child_test_\index:
	bgez	\a3,.Lsubdiv_child_loop_\index
	addiu	\v0,\a3,-1
	addiu	\v0,\t7,SP_SUBDIV_STACK
	beq	\t5,\v0,.Lsubdiv_finish_\index
	nop
	.if	\gouraud
	lbu	\a3,-65(\t5)
	addiu	\t5,\t5,-96
	.else
	lbu	\a3,-68(\t5)
	.endif
	j	.Lsubdiv_child_next_\index
	.if	\gouraud
	srl	\a3,\a3,6
	.else
	addiu	\t5,\t5,-96
	.endif
.Lsubdiv_finish_\index:
	lw	\a2,SP_PRIM_OUT(\t7)
	lw	\v0,SP_PRIM_LIMIT(\t7)
	lw	\v1,SP_SUBDIV_FIRST(\t7)
	sltu	\v0,\v0,\a2
	beq	\v0,\zero,.Lsubdiv_splice_\index
	nop
	j	.Lsubdiv_done_\index
	sw	\v1,SP_PRIM_OUT(\t7)
.Lsubdiv_splice_\index:
	lw	\a0,SP_CLIP_BUCKET(\t7)
	beq	\a2,\v1,.Lsubdiv_done_\index
	sll	\a1,\v1,8
	lw	\v1,SP_SUBDIV_LAST(\t7)
	lwl	\v0,2(\a0)
	swl	\a1,2(\a0)
	swl	\v0,2(\v1)
.Lsubdiv_done_\index:
	lw	\out,SP_PRIM_OUT(\t6)
	lw	\face,SP_SAVE_FACE(\t6)
	lw	\v0,SP_PRIM_LIMIT(\t6)
	nop
	sltu	\v0,\out,\v0
	bne	\v0,\zero,.Lnext_\index
	nop
	j	\done
	sw	\out,SP_PRIM_OUT(\t6)
.Lemit_\index:
	lw	\v0,SP_PRIM_LIMIT(\t6)
	lwl	\v1,2(\bucket)
	.if	\gouraud
	sw	\t8,4(\t7)
	.else
	swc2	\GTE_RGB2,4(\s0)
	.endif
	sltu	\a0,\v0,\out
	sw	\t0,12(\out)
	.if	\gouraud
	sw	\t2,24(\t7)
	sw	\a3,48(\t7)
	swl	\a3,37(\t7)
	swc2	\GTE_RGB0,16(\t7)
	swc2	\GTE_RGB1,40(\t7)
	swc2	\GTE_RGB2,28(\t7)
	lui	\v0,0xc00
	swc2	\GTE_SXY0,44(\t7)
	.else
	sw	\t1,20(\s0)
	sw	\a3,36(\s0)
	swl	\a3,29(\s0)
	lui	\v0,0x900
	swc2	\GTE_SXY0,32(\s0)
	.endif
	lw	\a1,SP_CLIP_INPUT+24(\t6)
	swc2	\GTE_SXY1,8(\out)
	srl	\v1,\v1,8
	.if	\gouraud
	sw	\a1,20(\t7)
	.else
	sw	\a1,16(\s0)
	.endif
	or	\v1,\v1,\v0
	.if	\gouraud
	swc2	\GTE_SXY2,32(\t7)
	.else
	swc2	\GTE_SXY2,24(\s0)
	.endif
	sll	\v0,\out,8
	sw	\v1,0(\out)
	.if	\gouraud
	addiu	\t7,\t7,52
	.else
	addiu	\s0,\s0,40
	.endif
	bne	\a0,\zero,.Lsave_prim_\index
	swl	\v0,2(\bucket)
.Lnext_\index:
	lw	\v0,SP_SAVE_END(\t6)
	.if	\gouraud
	addiu	\s0,\s0,36
	.else
	addiu	\s1,\s1,24
	.endif
	bne	\face,\v0,.Lloop_\index
	nop
.Lsave_prim_\index:
	sw	\out,SP_PRIM_OUT(\t6)
	.endm

/* race_render_clipped_object_part(const void *part)
 *   In:        $a0 = trackside object LOD part header (vertex table ptr
 *                        @ +0; F3..GT4 stream ptrs @ +4..+32; u16 vert_count
 *                        @ +44; u16 counts @ +48..+62); Scratchpad camera,
 *                        frustum, OT, prim, depth-shift, and COP2 RT/TR/LLM/
 *                        LCM/fog state loaded by caller
 *   Out:       updates SP_PRIM_OUT and links clipped/subdivided primitives
 *              into SP_OT
 *   Clobbers:  $at, $v0-$v1, $a0-$a3, $t0-$t9, hi/lo; Scratchpad SP_VERT_CACHE and clip/
 *              subdivision workspace (156..944); COP2 RT reset to Q12 identity
 *              (4096), TR zeroed, COP2 data V0-V1/RGBC/IR0-IR3/SXY0-SXYP/
 *              RGB0-RGB2/MAC0-MAC3/LZCS/LZCR and ctrl FLAG
 *   Preserves: $s0-$s7, $gp, $sp, $fp, $ra */
	.globl	race_render_clipped_object_part
	.ent	race_render_clipped_object_part
race_render_clipped_object_part:
.set noreorder
.set noat
	addiu $sp, $sp, -16448
	sw \s5, 16436($sp)
	addu \s5, \a0, \zero
	sw \ra, 16444($sp)
	sw \s6, 16440($sp)
	sw \s4, 16432($sp)
	sw \s3, 16428($sp)
	sw \s2, 16424($sp)
	sw \s1, 16420($sp)
	sw \s0, 16416($sp)
	lhu \v0, 44(\s5)
	nop
	beq \v0, \zero, .Lreturn
	addiu \a3, $sp, 16
	lw \t2, 0(\s5)
	addiu \v0, $sp, 32
	lui $at, SP_BASE_HI
	sw \v0, SP_VERT_CACHE($at)
	lhu \v0, 44(\s5)
	addiu \s1, \zero, 1
	sll \v0, \v0, 0x3
	addu \v0, \t2, \v0
	addiu \s0, \v0, 8
	lwc2 \GTE_VXY0, 0(\t2)
	lwc2 \GTE_VZ0, 4(\t2)
	lw \t5, 12(\t2)
	c2 GTE_RTPS
/* Pipelined vertex transform loop: stores view XYZ, abs-OR, SXY, and 6-bit frustum clip mask. */
.Lvert_loop:
	bgez \t0, .Lvert_vx_nonneg
	sh \t0, 0(\a3)
	subu \t0, \zero, \t0
.Lvert_vx_nonneg:
	bgez \v1, .Lvert_plane1_in
	addu \v0, \t0, \zero
	ori \a1, \a1, 0x2
.Lvert_plane1_in:
	bgez \t1, .Lvert_vy_nonneg
	sh \t1, 2(\a3)
	subu \t1, \zero, \t1
.Lvert_vy_nonneg:
	bgez \t4, .Lvert_plane2_in
	or \v0, \v0, \t1
	ori \a1, \a1, 0x4
.Lvert_plane2_in:
	bgez \a2, .Lvert_vz_nonneg
	sh \a2, 6(\a3)
	subu \a2, \zero, \a2
.Lvert_vz_nonneg:
	bgez \a0, .Lvert_plane3_in
	or \v0, \v0, \a2
	ori \a1, \a1, 0x8
.Lvert_plane3_in:
	bgez \t3, .Lvert_plane4_in
	sw \v0, 12(\a3)
	ori \a1, \a1, 0x10
.Lvert_plane4_in:
	bgez \t7, .Lvert_flag_ok
	sw \t6, 8(\a3)
	ori \a1, \a1, 0x20
.Lvert_flag_ok:
	mfc2 \t0, \GTE_IR1
	mfc2 \t1, \GTE_IR2
	mfc2 \a2, \GTE_IR3
	cfc2 \t7, \GTE_FLAG
	mfc2 \t6, \GTE_SXY2
	c2 GTE_MVMVA_LLM_IR_SF1
	andi \v0, \t0, 0xffff
	lw \a0, 8(\t2)
	sll \v1, \t1, 0x10
	or \v0, \v0, \v1
	mtc2 \v0, \GTE_VXY1
	mtc2 \a2, \GTE_VZ1
	mfc2 \v1, \GTE_IR1
	mfc2 \t4, \GTE_IR2
	c2 GTE_MVMVA_LCM_V1_SF1
	sh \a1, 4(\a3)
	mtc2 \a0, \GTE_VXY0
	mtc2 \t5, \GTE_VZ0
	addiu \t2, \t2, 8
	addiu \a3, \a3, 16
	lw \t5, 12(\t2)
	mfc2 \a0, \GTE_IR1
	mfc2 \t3, \GTE_IR2
	c2 GTE_RTPS
	bne \t2, \s0, .Lvert_loop
	slt \a1, \a2, \s1
/* Reset GTE TR = 0 and RT = Q12 identity for clip helpers and subdivision. */
	ctc2 \zero, \GTE_TRX
	ctc2 \zero, \GTE_TRY
	ctc2 \zero, \GTE_TRZ
	addiu $at, \zero, 4096
	ctc2 $at, \GTE_RT11_RT12
	ctc2 \zero, \GTE_RT13_RT21
	ctc2 $at, \GTE_RT22_RT23
	ctc2 \zero, \GTE_RT31_RT32
	ctc2 $at, \GTE_RT33

.Lf3_pass:
	plain_triangles 0,0,\t5,\t4,\a3,\a2,\a1,\t0,.Lf4_pass
.Lf4_pass:
	plain_quads 1,0,\s3,\t7,\t2,\s2,\t6,\t0,\t1,\t3,\a3,\t8,\t9,\s4,\a1,\v1,\v0,.Lg3_pass
.Lg3_pass:
	plain_triangles 2,1,\t4,\t5,\t0,\a3,\a2,\a1,.Lg4_pass
.Lg4_pass:
	plain_quads 3,1,\s2,\t6,\t1,\t8,\t3,\a3,\t0,\t2,\t7,\t9,\s4,\s3,\a3,\v0,\v1,.Lft3_pass
.Lft3_pass:
	textured_triangles 4,0,\t7,\t4,\t3,\s3,\s0,\t5,\a3,\t0,\t2,\t6,\t1,\t2,\s1,\s2,\t5,\t6,\a2,\t0,\a1,\v0,\v1,.Lft4_pass
.Lft4_pass:
	textured_quads 5,0,\v1,\s1,\s0,\a1,\t8,\t2,\s2,\t7,\t0,\t1,\t3,\a3,\t9,\s3,\s2,\a1,\t3,\a0,\a2,\t0,\v1,\v0,\t1,.Lgt3_pass
.Lgt3_pass:
	textured_triangles 6,1,\t6,\t5,\t2,\s4,\t7,\t4,\t0,\a3,\t3,\s0,\t3,\s1,\s2,\s3,\t6,\t4,\a3,\t4,\v0,\v1,\v0,.Lgt4_pass
.Lgt4_pass:
	textured_quads 7,1,\a0,\s0,\t7,\v1,\s2,\t1,\s1,\t3,\a3,\t0,\t2,\t8,\s3,\s4,\t9,\a2,\s1,\t0,\t1,\t2,\a3,\v1,\t2,.Lreturn

.Lreturn:
	lw \ra, 16444($sp)
	lw \s6, 16440($sp)
	lw \s5, 16436($sp)
	lw \s4, 16432($sp)
	lw \s3, 16428($sp)
	lw \s2, 16424($sp)
	lw \s1, 16420($sp)
	lw \s0, 16416($sp)
	jr \ra
	addiu $sp, $sp, 16448
.set at
.set reorder
	.end	race_render_clipped_object_part
	.endm

	render_with_registers
