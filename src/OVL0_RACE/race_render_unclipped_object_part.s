/* Hand-written COP2/GTE Scratchpad (0x1f800000) unclipped trackside object
 * renderer. Renders eight primitive passes in order: F3, F4, G3, G4 and
 * FT3, FT4, GT3, GT4 (with GTE depth-cued lighting via DPCS/DPCT and 6-level
 * affine midpoint subdivision with T-junction seam fillers in Scratchpad
 * 0x1f8000e8..0x1f800387). */

	.text
	.align	2

/* GTE COP2 command encodings (c2 <imm25>). */
	.equ	GTE_RTPS,		0x180001	/* cmd=0x01 sf=1 lm=0: single-vertex perspective */
	.equ	GTE_RTPT,		0x280030	/* cmd=0x30 sf=1 lm=0: triple-vertex perspective */
	.equ	GTE_NCLIP,		0x1400006	/* cmd=0x06 sf=0 lm=0: 2D normal-clip cross product */
	.equ	GTE_DPCS,		0x780010	/* cmd=0x10 sf=1 lm=0: single-color depth cue */
	.equ	GTE_DPCT,		0xf8002a	/* cmd=0x2a sf=1 lm=0: triple-color depth cue */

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
	.macro	render_with_registers zero=$0,v0=$2,v1=$3,a0=$4,a1=$5,a2=$6,a3=$7,t0=$8,t1=$9,t2=$10,t3=$11,t4=$12,t5=$13,t6=$14,t7=$15,s0=$16,s1=$17,s2=$18,t8=$24,t9=$25,ra=$31,GTE_VXY0=$0,GTE_VZ0=$1,GTE_VXY1=$2,GTE_VZ1=$3,GTE_VXY2=$4,GTE_VZ2=$5,GTE_RGBC=$6,GTE_IR0=$8,GTE_IR3=$11,GTE_SXY0=$12,GTE_SXY1=$13,GTE_SXY2=$14,GTE_SZ1=$17,GTE_SZ2=$18,GTE_SZ3=$19,GTE_RGB0=$20,GTE_RGB1=$21,GTE_RGB2=$22,GTE_MAC0=$24,GTE_FLAG=$31

	.macro	plain_triangles index,gouraud,base,flags,done
	lhu	\v1,48+2*\index(\s0)
	lw	\t2,4+4*\index(\s0)
	beq	\v1,\zero,\done
	lui	\base,SP_BASE_HI
	lw	\t0,SP_PRIM_OUT(\base)
	.if	\gouraud
	sll	\v0,\v1,2
	.else
	sll	\v0,\v1,1
	.endif
	addu	\v0,\v0,\v1
	sll	\v0,\v0,2
	addu	\t5,\t2,\v0
.Lloop_\index:
	lw	\v1,SP_VERT_CACHE(\base)
	lw	\t1,0(\t2)
	lw	\flags,4(\t2)
	sll	\v0,\t1,3
	andi	\v0,\v0,0x1ff8
	addu	\v0,\v0,\v1
	lw	\a2,0(\v0)
	lw	\a3,4(\v0)
	sra	\v0,\t1,7
	andi	\v0,\v0,0x1ff8
	addu	\v0,\v0,\v1
	lw	\a0,0(\v0)
	lw	\a1,4(\v0)
	sra	\v0,\t1,17
	andi	\v0,\v0,0x1ff8
	addu	\v0,\v0,\v1
	lw	\v1,0(\v0)
	lw	\v0,4(\v0)
	mtc2	\a2,\GTE_VXY0
	mtc2	\a3,\GTE_VZ0
	mtc2	\a0,\GTE_VXY2
	mtc2	\a1,\GTE_VZ2
	mtc2	\v1,\GTE_VXY1
	mtc2	\v0,\GTE_VZ1
	c2	GTE_RTPT
	lw	\v0,8(\t2)
	.if	\gouraud
	lw	\v1,12(\t2)
	lw	\a0,16(\t2)
	mtc2	\v0,\GTE_RGBC
	mtc2	\v0,\GTE_RGB0
	mtc2	\v1,\GTE_RGB1
	mtc2	\a0,\GTE_RGB2
	.else
	nop
	mtc2	\v0,\GTE_RGBC
	.endif
	cfc2	\v0,\GTE_FLAG
	mfc2	\a1,\GTE_SZ1
	mfc2	\a3,\GTE_SZ2
	mfc2	\a2,\GTE_SZ3
	c2	GTE_NCLIP
	mfc2	\v1,\GTE_MAC0
	nop
	bltz	\v0,.Lnext_\index
	and	\a0,\v1,\t1
	beq	\v1,\zero,.Lnext_\index
	nop
	bltz	\a0,.Lnext_\index
	nop
	lw	\v0,SP_RENDER_MODE(\base)
	addiu	\v0,\zero,1024
	and	\v0,\flags,\v0
	addiu	\v0,\zero,0
	mtc2	\v0,\GTE_IR0
	.if	\gouraud
	c2	GTE_DPCT
	.else
	c2	GTE_DPCS
	.endif
	lw	\v1,SP_OBJECT_SHIFT(\base)
	srl	\v0,\t1,30
	andi	\v0,\v0,1
	lw	\a0,SP_OT(\base)
	slt	$at,\a1,\a2
	bne	$at,\v0,.Lz_v01_\index
	nop
	addu	\a1,\a2,\zero
.Lz_v01_\index:
	slt	$at,\a1,\a3
	bne	$at,\v0,.Lz_done_\index
	sra	\a1,\a1,0
	sra	\a1,\a3,0
.Lz_done_\index:
	sllv	\a1,\a1,\v1
	srl	\a1,\a1,13
	subu	\v0,\zero,\v0
	andi	\v0,\v0,0x60
	addu	\a1,\a1,\v0
	slti	\a2,\a1,4096
	bne	\a2,\zero,.Lot_clamped_\index
	sll	\a1,\a1,2
	addiu	\a1,\zero,16380
.Lot_clamped_\index:
	addu	\a2,\a0,\a1
	lw	\v1,SP_PRIM_LIMIT(\base)
	lwl	\a0,2(\a2)
	.if	\gouraud
	swc2	\GTE_RGB0,4(\t0)
	swc2	\GTE_RGB1,12(\t0)
	swc2	\GTE_RGB2,20(\t0)
	.else
	swc2	\GTE_RGB2,4(\t0)
	.endif
	sll	\v0,\t0,8
	swl	\v0,2(\a2)
	swc2	\GTE_SXY0,8(\t0)
	.if	\gouraud
	swc2	\GTE_SXY1,24(\t0)
	swc2	\GTE_SXY2,16(\t0)
	addiu	\v0,\zero,6
	.else
	swc2	\GTE_SXY1,16(\t0)
	swc2	\GTE_SXY2,12(\t0)
	addiu	\v0,\zero,4
	.endif
	sb	\v0,3(\t0)
	sltu	\v0,\v1,\t0
	swl	\a0,2(\t0)
	bne	\v0,\zero,.Lsave_prim_\index
	.if	\gouraud
	addiu	\t0,\t0,28
.Lnext_\index:
	addiu	\t2,\t2,20
	.else
	addiu	\t0,\t0,20
.Lnext_\index:
	addiu	\t2,\t2,12
	.endif
	bne	\t2,\t5,.Lloop_\index
	nop
.Lsave_prim_\index:
	sw	\t0,SP_PRIM_OUT(\base)
	.endm

	.macro	plain_quads index,gouraud,bucket,rgb,done
	lhu	\v1,48+2*\index(\s0)
	lw	\t5,4+4*\index(\s0)
	beq	\v1,\zero,\done
	lui	\t6,SP_BASE_HI
	lw	\t3,SP_PRIM_OUT(\t6)
	sll	\v0,\v1,1
	addu	\v0,\v0,\v1
	.if	\gouraud
	sll	\v0,\v0,3
	.else
	sll	\v0,\v0,2
	.endif
	addu	\t8,\t5,\v0
.Lloop_\index:
	lw	\v1,SP_VERT_CACHE(\t6)
	lw	\t4,0(\t5)
	lw	\t7,4(\t5)
	sll	\v0,\t4,3
	andi	\v0,\v0,0x1ff8
	addu	\v0,\v0,\v1
	lw	\t1,0(\v0)
	lw	\t2,4(\v0)
	sra	\v0,\t4,7
	andi	\v0,\v0,0x1ff8
	addu	\v0,\v0,\v1
	lw	\a2,0(\v0)
	lw	\a3,4(\v0)
	sra	\v0,\t4,17
	andi	\v0,\v0,0x1ff8
	addu	\v0,\v0,\v1
	lw	\a0,0(\v0)
	lw	\a1,4(\v0)
	sll	\v0,\t7,3
	andi	\v0,\v0,0x1ff8
	addu	\v0,\v0,\v1
	lw	\t0,0(\v0)
	lw	\v0,4(\v0)
	mtc2	\t1,\GTE_VXY2
	mtc2	\t2,\GTE_VZ2
	mtc2	\a2,\GTE_VXY0
	mtc2	\a3,\GTE_VZ0
	mtc2	\a0,\GTE_VXY1
	mtc2	\a1,\GTE_VZ1
	c2	GTE_RTPT
	cfc2	\v1,\GTE_FLAG
	swc2	\GTE_SXY0,SP_CLIP_INPUT+24(\t6)
	mfc2	\a1,\GTE_SZ1
	mfc2	\t1,\GTE_SZ2
	mfc2	\t2,\GTE_SZ3
	c2	GTE_NCLIP
	mtc2	\t0,\GTE_VXY0
	mtc2	\v0,\GTE_VZ0
	mfc2	\a0,\GTE_MAC0
	c2	GTE_RTPS
	cfc2	\v0,\GTE_FLAG
	mfc2	\t0,\GTE_SZ3
	c2	GTE_NCLIP
	mfc2	\a2,\GTE_MAC0
	or	\v0,\v1,\v0
	bltz	\v0,.Lnext_\index
	nop
	subu	\a0,\zero,\a0
	addiu	\a3,\a0,-1
	or	\v0,\a0,\a2
	beq	\v0,\zero,.Lnext_\index
	addiu	\v1,\a2,-1
	and	\v0,\a3,\v1
	and	\v0,\v0,\t4
	bltz	\v0,.Lnext_\index
	nop
	srl	\v1,\t4,30
	andi	\v1,\v1,1
	slt	$at,\a1,\t1
	bne	$at,\v1,.Lz_v01_\index
	nop
	addu	\a1,\t1,\zero
.Lz_v01_\index:
	slt	$at,\a1,\t2
	bne	$at,\v1,.Lz_v02_\index
	nop
	addu	\a1,\t2,\zero
.Lz_v02_\index:
	slt	$at,\a1,\t0
	bne	$at,\v1,.Lz_done_\index
	sra	\a1,\a1,0
	sra	\a1,\t0,0
.Lz_done_\index:
	lw	\v0,SP_OBJECT_SHIFT(\t6)
	lw	\a0,SP_OT(\t6)
	sllv	\a1,\a1,\v0
	srl	\a1,\a1,13
	subu	\v1,\zero,\v1
	andi	\v1,\v1,0x60
	addu	\a1,\a1,\v1
	slti	\bucket,\a1,4096
	bne	\bucket,\zero,.Lot_clamped_\index
	sll	\a1,\a1,2
	addiu	\a1,\zero,16380
.Lot_clamped_\index:
	addu	\bucket,\a0,\a1
	lw	\rgb,8(\t5)
	.if	\gouraud
	lw	\v1,12(\t5)
	lw	\a0,16(\t5)
	lw	\a1,20(\t5)
	.endif
	lw	\v0,SP_RENDER_MODE(\t6)
	addiu	\v0,\zero,1024
	and	\v0,\t7,\v0
	addiu	\v0,\zero,0
	mtc2	\rgb,\GTE_RGBC
	mtc2	\v0,\GTE_IR0
	nop
	c2	GTE_DPCS
	mfc2	\rgb,\GTE_RGB2
	.if	\gouraud
	mtc2	\v1,\GTE_RGB0
	mtc2	\a0,\GTE_RGB1
	mtc2	\a1,\GTE_RGB2
	nop
	nop
	c2	GTE_DPCT
	.endif
	lw	\a0,SP_PRIM_LIMIT(\t6)
	sw	\rgb,4(\t3)
	.if	\gouraud
	swc2	\GTE_RGB0,12(\t3)
	swc2	\GTE_RGB1,28(\t3)
	swc2	\GTE_RGB2,20(\t3)
	.endif
	lw	\v1,SP_CLIP_INPUT+24(\t6)
	lwl	\v0,2(\bucket)
	swc2	\GTE_SXY1,8(\t3)
	.if	\gouraud
	sw	\v1,16(\t3)
	swc2	\GTE_SXY2,24(\t3)
	swc2	\GTE_SXY0,32(\t3)
	lui	\v1,0x800
	.else
	sw	\v1,12(\t3)
	swc2	\GTE_SXY2,16(\t3)
	swc2	\GTE_SXY0,20(\t3)
	lui	\v1,0x500
	.endif
	srl	\v0,\v0,8
	or	\v0,\v0,\v1
	sw	\v0,0(\t3)
	sll	\v0,\t3,8
	swl	\v0,2(\bucket)
	sltu	\v0,\a0,\t3
	bne	\v0,\zero,.Lsave_prim_\index
	.if	\gouraud
	addiu	\t3,\t3,36
.Lnext_\index:
	addiu	\t5,\t5,24
	.else
	addiu	\t3,\t3,24
.Lnext_\index:
	addiu	\t5,\t5,12
	.endif
	bne	\t5,\t8,.Lloop_\index
	nop
.Lsave_prim_\index:
	sw	\t3,SP_PRIM_OUT(\t6)
	.endm

	.macro	textured_triangles index,gouraud,face,area,split_base,page,child,corner,limit,uv,done
	lhu	\v1,48+2*\index(\s0)
	lw	\face,4+4*\index(\s0)
	beq	\v1,\zero,\done
	lui	\t7,SP_BASE_HI
	addiu	\v0,\zero,1152
	sh	\v0,SP_SUBDIV_MAX_AREA(\t7)
	lw	\t0,SP_PRIM_OUT(\t7)
	.if	\gouraud
	sll	\v0,\v1,5
	.else
	sll	\v0,\v1,1
	addu	\v0,\v0,\v1
	sll	\v0,\v0,3
	.endif
	addu	\s1,\face,\v0
.Lloop_\index:
	lw	\v1,SP_VERT_CACHE(\t7)
	lw	\t3,0(\face)
	lw	\t4,4(\face)
	sll	\v0,\t3,3
	andi	\v0,\v0,0x1ff8
	addu	\v0,\v0,\v1
	lw	\a2,0(\v0)
	lw	\a3,4(\v0)
	sra	\v0,\t3,7
	andi	\v0,\v0,0x1ff8
	addu	\v0,\v0,\v1
	lw	\a0,0(\v0)
	lw	\a1,4(\v0)
	sra	\v0,\t3,17
	andi	\v0,\v0,0x1ff8
	addu	\v0,\v0,\v1
	lw	\v1,0(\v0)
	lw	\v0,4(\v0)
	mtc2	\a2,\GTE_VXY0
	mtc2	\a3,\GTE_VZ0
	mtc2	\a0,\GTE_VXY2
	mtc2	\a1,\GTE_VZ2
	mtc2	\v1,\GTE_VXY1
	mtc2	\v0,\GTE_VZ1
	c2	GTE_RTPT
	lw	\v0,8(\face)
	.if	\gouraud
	lw	\v1,24(\t1)
	lw	\a0,28(\t1)
	mtc2	\v0,\GTE_RGBC
	mtc2	\v0,\GTE_RGB0
	mtc2	\v1,\GTE_RGB1
	mtc2	\a0,\GTE_RGB2
	.else
	nop
	mtc2	\v0,\GTE_RGBC
	.endif
	cfc2	\v0,\GTE_FLAG
	mfc2	\a1,\GTE_SZ1
	mfc2	\a3,\GTE_SZ2
	mfc2	\a2,\GTE_SZ3
	c2	GTE_NCLIP
	mfc2	\area,\GTE_MAC0
	nop
	bltz	\v0,.Lnext_\index
	and	\v1,\area,\t3
	beq	\area,\zero,.Lnext_\index
	nop
	bltz	\v1,.Lnext_\index
	nop
	lw	\v0,SP_RENDER_MODE(\t7)
	addiu	\v0,\zero,1024
	and	\v0,\t4,\v0
	addiu	\v0,\zero,0
	mtc2	\v0,\GTE_IR0
	.if	\gouraud
	c2	GTE_DPCT
	.else
	c2	GTE_DPCS
	.endif
	lw	\v1,SP_OBJECT_SHIFT(\t7)
	srl	\v0,\t3,30
	andi	\v0,\v0,1
	lw	\a0,SP_OT(\t7)
	slt	$at,\a1,\a2
	bne	$at,\v0,.Lz_v01_\index
	nop
	addu	\a1,\a2,\zero
.Lz_v01_\index:
	slt	$at,\a1,\a3
	bne	$at,\v0,.Lz_done_\index
	sra	\a1,\a1,0
	sra	\a1,\a3,0
.Lz_done_\index:
	sllv	\a1,\a1,\v1
	srl	\a1,\a1,13
	subu	\v0,\zero,\v0
	andi	\v0,\v0,0x60
	addu	\a1,\a1,\v0
	slti	\a2,\a1,4096
	bne	\a2,\zero,.Lot_clamped_\index
	sll	\a1,\a1,2
	addiu	\a1,\zero,16380
.Lot_clamped_\index:
	addu	\a2,\a0,\a1
	lw	\a1,12(\face)
	lw	\a3,16(\face)
	lw	\t3,20(\face)
	bgez	\area,.Lsubdiv_check_\index
	slti	\v0,\area,1153
	subu	\area,\zero,\area
	slti	\v0,\area,1153
.Lsubdiv_check_\index:
	bne	\v0,\zero,.Lemit_\index
	nop
	sw	\t0,SP_PRIM_OUT(\t7)
	sw	\face,SP_SAVE_FACE(\t7)
	sw	\a2,SP_CLIP_BUCKET(\t7)
	sw	\a3,SP_CLIP_TEX(\t7)
	swl	\a1,SP_CLIP_TEX+1(\t7)
	swc2	\GTE_VXY0,SP_CLIP_INPUT(\t7)
	swc2	\GTE_VZ0,SP_CLIP_INPUT+4(\t7)
	swc2	\GTE_VXY2,SP_CLIP_INPUT+16(\t7)
	swc2	\GTE_VZ2,SP_CLIP_INPUT+20(\t7)
	swc2	\GTE_VXY1,SP_CLIP_INPUT+32(\t7)
	swc2	\GTE_VZ1,SP_CLIP_INPUT+36(\t7)
	sh	\a1,SP_CLIP_INPUT+6(\t7)
	sh	\a3,SP_CLIP_INPUT+22(\t7)
	sh	\t3,SP_CLIP_INPUT+38(\t7)
	swc2	\GTE_SXY0,SP_CLIP_INPUT+8(\t7)
	swc2	\GTE_SXY2,SP_CLIP_INPUT+24(\t7)
	swc2	\GTE_SXY1,SP_CLIP_INPUT+40(\t7)
	swc2	\GTE_RGB2,SP_CLIP_CODE(\t7)
	.if	\gouraud
	swc2	\GTE_RGB2,SP_CLIP_INPUT+12(\t7)
	swc2	\GTE_RGB0,SP_CLIP_INPUT+28(\t7)
	swc2	\GTE_RGB1,SP_CLIP_INPUT+44(\t7)
	.endif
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
	addiu	\s2,\zero,9
	.else
	addiu	\s2,\zero,7
	.endif
	sb	\s2,SP_SUBDIV_TAG+3(\split_base)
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
	lbu	\t9,SP_CLIP_CODE+3(\t5)
	.else
	lw	\t9,SP_CLIP_CODE(\t4)
	.endif
	lwl	\t6,SP_CLIP_TEX+1(\split_base)
	lw	\page,SP_CLIP_TEX(\split_base)
	.if	\gouraud
	lui	\t8,0x7700
	.else
	lui	\t8,0x7900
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
	lwr	\t6,6(\a2)
	lwr	\page,6(\t0)
	sw	\t6,12(\a1)
	lwr	\v0,6(\a3)
	.if	\gouraud
	sw	\t4,24(\a1)
	.else
	sw	\t5,20(\a1)
	.endif
	subu	\v1,\v1,\t8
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
	sb	\t9,7(\a1)
	.else
	sw	\t9,4(\a1)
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
	sw	\corner,8(\t2)
.Lsubdiv_child_init_\index:
	addiu	\v0,\zero,3
.Lsubdiv_child_loop_\index:
	bne	\child,\v0,.Lsubdiv_child_corner_\index
	sll	\v0,\child,2
	addiu	\t3,\t2,16
	addiu	\t1,\t2,32
	j	.Lsubdiv_child_area_\index
	addiu	\corner,\t2,48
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
	addu	\corner,\v0,\zero
.Lsubdiv_child_area_\index:
	lbu	\a1,15(\t3)
	lbu	\v1,15(\t1)
	lbu	\a0,15(\corner)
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
	lwc2	\GTE_SXY2,8(\corner)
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
	lw	\t5,SP_CLIP_CODE(\t4)
	addiu	\v0,\a0,32
	lui	\v1,0x7900
	subu	\v0,\v0,\v1
	sw	\v0,0(\a0)
	.endif
	lhu	\limit,SP_SUBDIV_MAX_AREA(\split_base)
	lwl	\uv,SP_CLIP_TEX+1(\split_base)
	lwr	\uv,6(\t3)
	.if	\gouraud
	lw	\a1,SP_CLIP_TEX(\t5)
	lwr	\a1,6(\t1)
	sw	\v0,12(\a0)
	.endif
	mfc2	\v0,\GTE_MAC0
	.if	\gouraud
	swc2	\GTE_SXY2,32(\a0)
	.else
	lw	\v1,SP_CLIP_TEX(\t4)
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
	sw	\t5,4(\a0)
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
	lbu	\v0,SP_CLIP_CODE+3(\t5)
	sw	\v1,28(\a0)
	sb	\v0,7(\a0)
	.else
	lwr	\v1,6(\t1)
	sw	\a1,12(\a0)
	lwr	\v0,6(\a3)
	sw	\v1,20(\a0)
	sw	\v0,28(\a0)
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
	lw	\t0,SP_PRIM_OUT(\t7)
	lw	\a0,SP_PRIM_LIMIT(\t7)
	lw	\face,SP_SAVE_FACE(\t7)
	sltu	\v0,\t0,\a0
	bne	\v0,\zero,.Lnext_\index
	nop
	j	\done
	sw	\t0,SP_PRIM_OUT(\t7)
.Lemit_\index:
	lw	\a0,SP_PRIM_LIMIT(\t7)
	lwl	\v1,2(\a2)
	.if	\gouraud
	swc2	\GTE_RGB0,4(\t0)
	swc2	\GTE_RGB1,16(\t0)
	swc2	\GTE_RGB2,28(\t0)
	.else
	swc2	\GTE_RGB2,4(\t0)
	.endif
	sw	\a1,12(\t0)
	.if	\gouraud
	sw	\a3,24(\t0)
	sw	\t3,36(\t0)
	.else
	sw	\a3,20(\t0)
	sw	\t3,28(\t0)
	.endif
	sll	\v0,\t0,8
	swl	\v0,2(\a2)
	swc2	\GTE_SXY0,8(\t0)
	.if	\gouraud
	swc2	\GTE_SXY1,32(\t0)
	swc2	\GTE_SXY2,20(\t0)
	addiu	\v0,\zero,9
	.else
	swc2	\GTE_SXY1,24(\t0)
	swc2	\GTE_SXY2,16(\t0)
	addiu	\v0,\zero,7
	.endif
	sb	\v0,3(\t0)
	sltu	\v0,\a0,\t0
	swl	\v1,2(\t0)
	bne	\v0,\zero,.Lsave_prim_\index
	.if	\gouraud
	addiu	\t0,\t0,40
.Lnext_\index:
	addiu	\t1,\t1,32
	.else
	addiu	\t0,\t0,32
.Lnext_\index:
	addiu	\t2,\t2,24
	.endif
	bne	\face,\s1,.Lloop_\index
	nop
.Lsave_prim_\index:
	sw	\t0,SP_PRIM_OUT(\t7)
	.endm

	.macro	textured_quads index,gouraud,count,rgb,tex0,tex1,tex2,done
	lhu	\count,48+2*\index(\s0)
	lw	\t4,4+4*\index(\s0)
	beq	\count,\zero,\done
	lui	\t8,SP_BASE_HI
	addiu	\v0,\zero,2048
	sh	\v0,SP_SUBDIV_MAX_AREA(\t8)
	lw	\t3,SP_PRIM_OUT(\t8)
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
	addu	\v0,\t4,\v0
	sw	\v0,SP_SAVE_END(\t8)
.Lloop_\index:
	lw	\v1,SP_VERT_CACHE(\t8)
	lw	\t5,0(\t4)
	lw	\t7,4(\t4)
	sll	\v0,\t5,3
	andi	\v0,\v0,0x1ff8
	addu	\v0,\v0,\v1
	lw	\t1,0(\v0)
	lw	\t2,4(\v0)
	sra	\v0,\t5,7
	andi	\v0,\v0,0x1ff8
	addu	\v0,\v0,\v1
	lw	\a0,0(\v0)
	lw	\a1,4(\v0)
	sw	\a0,SP_CLIP_INPUT+16(\t8)
	sw	\a1,SP_CLIP_INPUT+20(\t8)
	sra	\v0,\t5,17
	andi	\v0,\v0,0x1ff8
	addu	\v0,\v0,\v1
	lw	\a2,0(\v0)
	lw	\a3,4(\v0)
	sll	\v0,\t7,3
	andi	\v0,\v0,0x1ff8
	addu	\v0,\v0,\v1
	lw	\t0,0(\v0)
	lw	\v0,4(\v0)
	mtc2	\t1,\GTE_VXY2
	mtc2	\t2,\GTE_VZ2
	mtc2	\a0,\GTE_VXY0
	mtc2	\a1,\GTE_VZ0
	mtc2	\a2,\GTE_VXY1
	mtc2	\a3,\GTE_VZ1
	c2	GTE_RTPT
	cfc2	\v1,\GTE_FLAG
	swc2	\GTE_SXY0,SP_CLIP_INPUT+24(\t8)
	mfc2	\a1,\GTE_SZ1
	mfc2	\t1,\GTE_SZ2
	mfc2	\t2,\GTE_SZ3
	c2	GTE_NCLIP
	mtc2	\t0,\GTE_VXY0
	mtc2	\v0,\GTE_VZ0
	mfc2	\a0,\GTE_MAC0
	c2	GTE_RTPS
	cfc2	\v0,\GTE_FLAG
	mfc2	\t6,\GTE_SZ3
	c2	GTE_NCLIP
	mfc2	\a2,\GTE_MAC0
	or	\v0,\v1,\v0
	bltz	\v0,.Lnext_\index
	nop
	subu	\a0,\zero,\a0
	addiu	\a3,\a0,-1
	addu	\t0,\a0,\a2
	or	\v0,\a0,\a2
	beq	\v0,\zero,.Lnext_\index
	addiu	\v1,\a2,-1
	and	\v0,\a3,\v1
	and	\v0,\v0,\t5
	bltz	\v0,.Lnext_\index
	nop
	srl	\v1,\t5,30
	andi	\v1,\v1,1
	slt	$at,\a1,\t1
	bne	$at,\v1,.Lz_v01_\index
	nop
	addu	\a1,\t1,\zero
.Lz_v01_\index:
	slt	$at,\a1,\t2
	bne	$at,\v1,.Lz_v02_\index
	nop
	addu	\a1,\t2,\zero
.Lz_v02_\index:
	slt	$at,\a1,\t6
	bne	$at,\v1,.Lz_done_\index
	sra	\a1,\a1,0
	sra	\a1,\t6,0
.Lz_done_\index:
	lw	\v0,SP_OBJECT_SHIFT(\t8)
	lw	\a0,SP_OT(\t8)
	sllv	\a1,\a1,\v0
	srl	\a1,\a1,13
	subu	\v1,\zero,\v1
	andi	\v1,\v1,0x60
	addu	\a1,\a1,\v1
	slti	\a3,\a1,4096
	bne	\a3,\zero,.Lot_clamped_\index
	sll	\a1,\a1,2
	addiu	\a1,\zero,16380
.Lot_clamped_\index:
	addu	\a3,\a0,\a1
	lw	\rgb,8(\t4)
	.if	\gouraud
	lw	\v1,24(\t4)
	lw	\a0,28(\t4)
	lw	\a1,32(\t4)
	.endif
	lw	\v0,SP_RENDER_MODE(\t8)
	addiu	\v0,\zero,1024
	and	\v0,\t7,\v0
	addiu	\v0,\zero,0
	mtc2	\rgb,\GTE_RGBC
	mtc2	\v0,\GTE_IR0
	nop
	c2	GTE_DPCS
	mfc2	\rgb,\GTE_RGB2
	.if	\gouraud
	mtc2	\v1,\GTE_RGB0
	mtc2	\a0,\GTE_RGB1
	mtc2	\a1,\GTE_RGB2
	nop
	nop
	c2	GTE_DPCT
	.endif
	lw	\tex0,12(\t4)
	lw	\tex1,16(\t4)
	lw	\tex2,20(\t4)
	bgez	\t0,.Lsubdiv_check_\index
	slti	\v0,\t0,2049
	subu	\t0,\zero,\t0
	slti	\v0,\t0,2049
.Lsubdiv_check_\index:
	bne	\v0,\zero,.Lemit_\index
	nop
	sw	\t3,SP_PRIM_OUT(\t8)
	sw	\t4,SP_SAVE_FACE(\t8)
	sw	\a3,SP_CLIP_BUCKET(\t8)
	.if	\gouraud
	sw	\a2,SP_CLIP_CODE(\t8)
	.else
	swc2	\GTE_RGB2,SP_CLIP_CODE(\t8)
	.endif
	swc2	\GTE_VXY2,SP_CLIP_INPUT(\t8)
	swc2	\GTE_VZ2,SP_CLIP_INPUT+4(\t8)
	swc2	\GTE_VXY1,SP_CLIP_INPUT+32(\t8)
	swc2	\GTE_VZ1,SP_CLIP_INPUT+36(\t8)
	swc2	\GTE_VXY0,SP_CLIP_INPUT+48(\t8)
	swc2	\GTE_VZ0,SP_CLIP_INPUT+52(\t8)
	swc2	\GTE_SXY1,SP_CLIP_INPUT+8(\t8)
	swc2	\GTE_SXY0,SP_CLIP_INPUT+40(\t8)
	swc2	\GTE_SXY2,SP_CLIP_INPUT+56(\t8)
	sw	\tex1,SP_CLIP_TEX(\t8)
	swl	\tex0,SP_CLIP_TEX+1(\t8)
	srl	\v0,\tex2,16
	sh	\tex0,SP_CLIP_INPUT+6(\t8)
	sh	\tex1,SP_CLIP_INPUT+22(\t8)
	sh	\tex2,SP_CLIP_INPUT+38(\t8)
	sh	\v0,SP_CLIP_INPUT+54(\t8)
	.if	\gouraud
	sw	\a2,SP_CLIP_INPUT+12(\t8)
	swc2	\GTE_RGB0,SP_CLIP_INPUT+28(\t8)
	swc2	\GTE_RGB1,SP_CLIP_INPUT+44(\t8)
	swc2	\GTE_RGB2,SP_CLIP_INPUT+60(\t8)
	.endif
	lui	\a2,SP_BASE_HI
	ori	\a2,\a2,SP_CLIP_INPUT
	lui	\t6,SP_BASE_HI
	lw	\a3,SP_PRIM_OUT(\t6)
	addu	\t5,\t6,\zero
	ori	\t5,\t5,SP_SUBDIV_STACK
	addu	\a1,\t6,\zero
	ori	\a1,\a1,SP_SUBDIV_STACK
	addu	\t0,\t6,\zero
	ori	\t0,\t0,SP_SUBDIV_STACK+16
	addu	\v1,\t6,\zero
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
	sw	\a3,SP_SUBDIV_FIRST(\t6)
	sw	\a3,SP_SUBDIV_LAST(\t6)
	sll	\a3,\a3,8
	swl	\a3,SP_SUBDIV_TAG+2(\t6)
	.if	\gouraud
	addiu	\s2,\zero,12
	.else
	addiu	\s2,\zero,9
	.endif
	sb	\s2,SP_SUBDIV_TAG+3(\t6)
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
	addiu	\t7,\t4,80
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
	lhu	\t0,SP_NEAR_Z(\t6)
	lhu	\v0,SP_WIDTH(\t6)
	lhu	\v1,SP_HEIGHT(\t6)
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
	bne	\t4,\t7,.Lsubdiv_proj_loop_\index
	sb	\a0,-1(\t4)
	lw	\a1,SP_PRIM_OUT(\t6)
	.if	\gouraud
	lbu	\t7,SP_CLIP_CODE+3(\t6)
	.else
	lw	\t7,SP_CLIP_CODE(\t6)
	.endif
	lwl	\t4,SP_CLIP_TEX+1(\t6)
	lw	\t3,SP_CLIP_TEX(\t6)
	.if	\gouraud
	lui	\t9,0x7700
	addiu	\t7,\t7,-8
	.else
	lui	\t9,0x7900
	lui	\v0,0xf800
	addu	\t7,\t7,\v0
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
	subu	\v1,\v1,\t9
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
	sb	\t7,7(\a1)
	.else
	sw	\t7,4(\a1)
	.endif
	sw	\a1,SP_SUBDIV_LAST(\t6)
	.if	\gouraud
	addiu	\a1,\a1,40
	.else
	addiu	\a1,\a1,32
	.endif
.Lsubdiv_seam_next_\index:
	addiu	\t2,\t2,-4
	addiu	\t1,\t1,-1
	sw	\a1,SP_PRIM_OUT(\t6)
	bgez	\t1,.Lsubdiv_seam_loop_\index
	addiu	\v1,\t1,-1
	lw	\v1,SP_PRIM_OUT(\t6)
	lw	\v0,SP_PRIM_LIMIT(\t6)
	lw	\a0,SP_SUBDIV_FIRST(\t6)
	sltu	\v0,\v0,\v1
	beq	\v0,\zero,.Lsubdiv_child_init_\index
	addiu	\a3,\zero,3
	j	.Lsubdiv_done_\index
	sw	\a0,SP_PRIM_OUT(\t6)
.Lsubdiv_push_even_\index:
	sw	\t1,0(\t5)
	sw	\t2,4(\t5)
	sw	\t3,8(\t5)
	j	.Lsubdiv_push_\index
	sw	\t0,12(\t5)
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
	addiu	\v0,\t6,SP_SUBDIV_LAST_FRAME
	lw	\a2,SP_PRIM_OUT(\t6)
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
	lw	\v1,SP_CLIP_CODE(\t6)
	addiu	\v0,\a2,40
	lui	\a0,0x7700
	subu	\v0,\v0,\a0
	sw	\v0,0(\a2)
	sw	\v1,4(\a2)
	lhu	\t4,SP_SUBDIV_MAX_AREA(\t6)
	.endif
	mfc2	\a1,\GTE_MAC0
	lwc2	\GTE_SXY0,8(\t0)
	lwl	\v0,SP_CLIP_TEX+1(\t6)
	lw	\v1,SP_CLIP_TEX(\t6)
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
	lhu	\v1,SP_SUBDIV_MAX_AREA(\t6)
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
	addiu	\v0,\t6,SP_SUBDIV_LAST_FRAME
	.if	\gouraud
	lbu	\v1,SP_CLIP_CODE+3(\t6)
	addiu	\v0,\a2,52
	lui	\a0,0x7400
	subu	\v0,\v0,\a0
	sw	\v0,0(\a2)
	sb	\v1,7(\a2)
	.endif
	sw	\a2,SP_SUBDIV_LAST(\t6)
	.if	\gouraud
	addiu	\a2,\a2,52
	.else
	addiu	\a2,\a2,40
	.endif
	sw	\a2,SP_PRIM_OUT(\t6)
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
	addiu	\v0,\t6,SP_SUBDIV_STACK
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
	lw	\a2,SP_PRIM_OUT(\t6)
	lw	\v0,SP_PRIM_LIMIT(\t6)
	lw	\v1,SP_SUBDIV_FIRST(\t6)
	sltu	\v0,\v0,\a2
	beq	\v0,\zero,.Lsubdiv_splice_\index
	nop
	j	.Lsubdiv_done_\index
	sw	\v1,SP_PRIM_OUT(\t6)
.Lsubdiv_splice_\index:
	lw	\a0,SP_CLIP_BUCKET(\t6)
	beq	\a2,\v1,.Lsubdiv_done_\index
	sll	\a1,\v1,8
	lw	\v1,SP_SUBDIV_LAST(\t6)
	lwl	\v0,2(\a0)
	swl	\a1,2(\a0)
	swl	\v0,2(\v1)
.Lsubdiv_done_\index:
	lw	\t3,SP_PRIM_OUT(\t8)
	lw	\a0,SP_PRIM_LIMIT(\t8)
	lw	\t4,SP_SAVE_FACE(\t8)
	sltu	\v0,\t3,\a0
	bne	\v0,\zero,.Lnext_\index
	nop
	j	\done
	sw	\t3,SP_PRIM_OUT(\t8)
.Lemit_\index:
	sw	\tex0,12(\t3)
	.if	\gouraud
	sw	\a1,24(\t3)
	sw	\v1,48(\t3)
	swl	\v1,37(\t3)
	.else
	sw	\a2,20(\t3)
	sw	\a0,36(\t3)
	swl	\a0,29(\t3)
	.endif
	lw	\a0,SP_PRIM_LIMIT(\t8)
	sw	\rgb,4(\t3)
	.if	\gouraud
	swc2	\GTE_RGB0,16(\t3)
	swc2	\GTE_RGB1,40(\t3)
	swc2	\GTE_RGB2,28(\t3)
	.endif
	lw	\v1,SP_CLIP_INPUT+24(\t8)
	lwl	\v0,2(\a3)
	swc2	\GTE_SXY1,8(\t3)
	.if	\gouraud
	sw	\v1,20(\t3)
	swc2	\GTE_SXY2,32(\t3)
	swc2	\GTE_SXY0,44(\t3)
	lui	\v1,0xc00
	.else
	sw	\v1,16(\t3)
	swc2	\GTE_SXY2,24(\t3)
	swc2	\GTE_SXY0,32(\t3)
	lui	\v1,0x900
	.endif
	srl	\v0,\v0,8
	or	\v0,\v0,\v1
	sw	\v0,0(\t3)
	sll	\v0,\t3,8
	swl	\v0,2(\a3)
	sltu	\v0,\a0,\t3
	bne	\v0,\zero,.Lsave_prim_\index
	.if	\gouraud
	addiu	\t3,\t3,52
	.else
	addiu	\t3,\t3,40
	.endif
.Lnext_\index:
	lw	\v0,SP_SAVE_END(\t8)
	.if	\gouraud
	addiu	\t4,\t4,36
	.else
	addiu	\t4,\t4,24
	.endif
	bne	\t4,\v0,.Lloop_\index
	nop
.Lsave_prim_\index:
	sw	\t3,SP_PRIM_OUT(\t8)
	.endm

/* race_render_unclipped_object_part(const void *part)
 *   In:        $a0 = trackside object LOD part header (vertex table ptr
 *                        @ +0; F3, F4, G3, G4, FT3, FT4, GT3, GT4 stream ptrs
 *                        @ +4..+32; u16 counts @ +48..+62); Scratchpad camera,
 *                        OT, prim, depth-shift, and COP2 RT/TR/fog state
 *                        loaded by caller
 *   Out:       updates SP_PRIM_OUT and links primitives into SP_OT
 *   Clobbers:  $at, $v0-$v1, $a0-$a3, $t0-$t9; Scratchpad SP_VERT_CACHE and subdivision
 *              workspace (156..940); COP2 data V0-V2/RGBC/IR0/SXY0-SXY2/
 *              SZ1-SZ3/RGB0-RGB2/MAC0 and ctrl FLAG
 *   Preserves: $s0-$s7, $gp, $sp, $fp, $ra; COP2 RT/TR/LLM/LCM/BK/FC */
	.globl	race_render_unclipped_object_part
	.ent	race_render_unclipped_object_part
race_render_unclipped_object_part:
.set noreorder
.set noat
	addiu $sp, $sp, -16
	sw \s0, 0($sp)
	addu \s0, \a0, \zero
	sw \s2, 8($sp)
	sw \s1, 4($sp)
	lw \v0, 0(\s0)
	lui $at, SP_BASE_HI
	sw \v0, SP_VERT_CACHE($at)

.Lf3_pass:
	plain_triangles 0,0,\t4,\t3,.Lf4_pass
.Lf4_pass:
	plain_quads 1,0,\a2,\v1,.Lg3_pass
.Lg3_pass:
	plain_triangles 2,1,\t3,\t4,.Lg4_pass
.Lg4_pass:
	plain_quads 3,1,\a3,\a2,.Lft3_pass
.Lft3_pass:
	textured_triangles 4,0,\t2,\t1,\t4,\t5,\a2,\a3,\t0,\a1,.Lft4_pass
.Lft4_pass:
	textured_quads 5,0,\v1,\v1,\a1,\a2,\a0,.Lgt3_pass
.Lgt3_pass:
	textured_triangles 6,1,\t1,\t2,\t5,\t4,\a3,\t0,\t4,\v0,.Lgt4_pass
.Lgt4_pass:
	textured_quads 7,1,\a0,\a2,\a0,\a1,\v1,.Lreturn

.Lreturn:
	lw \s2, 8($sp)
	lw \s1, 4($sp)
	lw \s0, 0($sp)
	jr \ra
	addiu $sp, $sp, 16
.set at
.set reorder
	.end	race_render_unclipped_object_part
	.endm

	render_with_registers
