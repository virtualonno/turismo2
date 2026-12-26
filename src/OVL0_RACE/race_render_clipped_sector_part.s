/* Hand-written COP2/GTE Scratchpad (0x1f800000) clipped track sector renderer.
 * Projects sector vertices into an 8 KiB stack cache with 6-bit frustum clip
 * masks, resets GTE RT/TR to identity/zero, and renders eight primitive passes
 * (F3, F4, G3, G4, FT3, FT4, GT3, GT4) with 3D backface culling for overflowed
 * vertices, mip-level selection, polygon clipping via clip_and_emit_polygon /
 * ClipAndSubmitGouraudPolygon, and 6-level clipped affine midpoint subdivision
 * with LZCS vertex rescaling in Scratchpad 0x1f8000e8..0x1f800387. */

	.text
	.set	noreorder
	.set	noat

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
	.macro	render_with_registers zero=$0,v0=$2,v1=$3,a0=$4,a1=$5,a2=$6,a3=$7,t0=$8,t1=$9,t2=$10,t3=$11,t4=$12,t5=$13,t6=$14,t7=$15,s0=$16,s1=$17,s2=$18,s3=$19,s4=$20,s5=$21,s6=$22,s7=$23,t8=$24,t9=$25,ra=$31,GTE_VXY0=$0,GTE_VZ0=$1,GTE_VXY1=$2,GTE_VZ1=$3,GTE_RGBC=$6,GTE_IR0=$8,GTE_IR1=$9,GTE_IR2=$10,GTE_IR3=$11,GTE_SXY0=$12,GTE_SXY1=$13,GTE_SXY2=$14,GTE_SXYP=$15,GTE_RGB0=$20,GTE_RGB1=$21,GTE_RGB2=$22,GTE_MAC0=$24,GTE_MAC1=$25,GTE_MAC2=$26,GTE_MAC3=$27,GTE_LZCS=$30,GTE_LZCR=$31,GTE_RT11_RT12=$0,GTE_RT13_RT21=$1,GTE_RT22_RT23=$2,GTE_RT31_RT32=$3,GTE_RT33=$4,GTE_TRX=$5,GTE_TRY=$6,GTE_TRZ=$7,GTE_FLAG=$31

	.macro	tri_backface_cull base,skip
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
	bgez	\v1,\skip
	.endm

	.macro	quad_backface_cull base,skip
	lh	\v0,SP_CLIP_INPUT+16(\base)
	lh	\v1,SP_CLIP_INPUT+18(\base)
	ctc2	\v0,\GTE_RT11_RT12
	lh	\v0,SP_CLIP_INPUT+20(\base)
	ctc2	\v1,\GTE_RT22_RT23
	lh	\v1,SP_CLIP_INPUT+48(\base)
	ctc2	\v0,\GTE_RT33
	lh	\a0,SP_CLIP_INPUT+50(\base)
	mtc2	\v1,\GTE_IR1
	lh	\v0,SP_CLIP_INPUT+52(\base)
	mtc2	\a0,\GTE_IR2
	mtc2	\v0,\GTE_IR3
	lwc2	\GTE_VXY0,SP_CLIP_INPUT(\base)
	lwc2	\GTE_VZ0,SP_CLIP_INPUT+4(\base)
	c2	GTE_OP
	lwc2	\GTE_VXY1,SP_CLIP_INPUT+32(\base)
	lwc2	\GTE_VZ1,SP_CLIP_INPUT+36(\base)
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
	bgez	\v1,\skip
	.endm

	.macro	rescale_vertex base,off
	lh	\v0,\off(\base)
	lh	\v1,\off+2(\base)
	lh	\a0,\off+4(\base)
	sllv	\v0,\v0,\a1
	sllv	\v1,\v1,\a1
	sllv	\a0,\a0,\a1
	sh	\v0,\off(\base)
	sh	\v1,\off+2(\base)
	sh	\a0,\off+4(\base)
	.endm

	.macro	rescale_verts base,quad,c0,c1,c2,c3,target
	lw	\c0,SP_SUBDIV_STACK(\base)
	lw	\c1,SP_SUBDIV_STACK+4(\base)
	lw	\c2,SP_SUBDIV_STACK+8(\base)
	.if	\quad
	lw	\c3,SP_SUBDIV_STACK+12(\base)
	lh	\a1,12(\c0)
	lh	\v1,12(\c1)
	lh	\a0,12(\c2)
	lh	\v0,12(\c3)
	or	\v1,\a1,\v1
	or	\v0,\a0,\v0
	or	\a1,\v1,\v0
	.else
	lh	\v0,12(\c0)
	lh	\v1,12(\c1)
	lh	\a0,12(\c2)
	or	\a1,\v0,\v1
	or	\a1,\a1,\a0
	.endif
	mtc2	\a1,\GTE_LZCS
	nop
	nop
	mfc2	\a1,\GTE_LZCR
	nop
	addiu	\a1,\a1,-17
	blez	\a1,\target
	 nop
	rescale_vertex \base,SP_CLIP_INPUT
	rescale_vertex \base,SP_CLIP_INPUT+16
	.if	\quad
	rescale_vertex \base,SP_CLIP_INPUT+32
	lh	\v0,SP_CLIP_INPUT+48(\base)
	lh	\v1,SP_CLIP_INPUT+50(\base)
	lh	\a0,SP_CLIP_INPUT+52(\base)
	sllv	\v0,\v0,\a1
	sllv	\v1,\v1,\a1
	sllv	\a0,\a0,\a1
	sh	\v0,SP_CLIP_INPUT+48(\base)
	sh	\v1,SP_CLIP_INPUT+50(\base)
	j	\target
	 sh	\a0,SP_CLIP_INPUT+52(\base)
	.else
	lh	\v0,SP_CLIP_INPUT+32(\base)
	lh	\v1,SP_CLIP_INPUT+34(\base)
	lh	\a0,SP_CLIP_INPUT+36(\base)
	sllv	\v0,\v0,\a1
	sllv	\v1,\v1,\a1
	sllv	\a0,\a0,\a1
	sh	\v0,SP_CLIP_INPUT+32(\base)
	sh	\v1,SP_CLIP_INPUT+34(\base)
	j	\target
	 sh	\a0,SP_CLIP_INPUT+36(\base)
	.endif
	.endm

	.macro	begin_clipped_split quad,base,frame,len
	lui	\a2,SP_BASE_HI
	ori	\a2,\a2,SP_CLIP_INPUT
	lui	\base,SP_BASE_HI
	lw	\a3,SP_PRIM_OUT(\base)
	move	\frame,\base
	ori	\frame,\frame,SP_SUBDIV_STACK
	move	\a1,\base
	ori	\a1,\a1,SP_SUBDIV_STACK
	move	\t0,\base
	ori	\t0,\t0,SP_SUBDIV_STACK+12+4*\quad
	move	\v1,\base
	ori	\v1,\v1,SP_CLIP_INPUT+15
1:
	lbu	\a0,0(\v1)
	sw	\a2,0(\a1)
	andi	\v0,\a0,0x20
	beqz	\v0,2f
	 addiu	\a1,\a1,4
	lwc2	\GTE_VXY0,0(\a2)
	lwc2	\GTE_VZ0,-11(\v1)
	nop
	c2	GTE_RTPS
	cfc2	\v0,\GTE_FLAG
	swc2	\GTE_SXY2,-7(\v1)
	bltz	\v0,2f
	 andi	\a0,\a0,0x1f
	sb	\a0,0(\v1)
2:
	addiu	\v1,\v1,16
	bne	\a1,\t0,1b
	 addiu	\a2,\a2,16
	sw	\a3,SP_SUBDIV_FIRST(\base)
	sw	\a3,SP_SUBDIV_LAST(\base)
	sll	\a3,\a3,8
	swl	\a3,SP_SUBDIV_TAG+2(\base)
	addiu	\s7,\zero,\len
	sb	\s7,SP_SUBDIV_TAG+3(\base)
	.endm

	.macro	even_rgb rgb
	lui	$at,0xfe
	ori	$at,$at,0xfefe
	and	\rgb,\rgb,$at
	.endm

	.macro	tri_midpoints load,store,field
	\load	\a1,\field(\a2)
	\load	\v1,\field(\a3)
	\load	\a0,\field(\t0)
	addu	\v0,\a1,\v1
	sra	\v0,\v0,1
	.if	\field
	\store	\v0,\field(\t1)
	.else
	\store	\v0,16(\t2)
	.endif
	addu	\v0,\v1,\a0
	sra	\v0,\v0,1
	\store	\v0,16+\field(\t1)
	addu	\v0,\a0,\a1
	sra	\v0,\v0,1
	\store	\v0,32+\field(\t1)
	.endm

	.macro	quad_midpoints load,store,field
	\load	\a2,\field(\t0)
	\load	\v1,\field(\t1)
	\load	\a1,\field(\t2)
	addu	\a3,\a2,\v1
	sra	\v0,\a3,1
	\store	\v0,16+\field(\t4)
	\load	\a0,\field(\t3)
	addu	\v0,\v1,\a1
	sra	\v0,\v0,1
	\store	\v0,32+\field(\t4)
	addu	\v1,\a1,\a0
	sra	\v0,\v1,1
	\store	\v0,48+\field(\t4)
	addu	\v0,\a0,\a2
	sra	\v0,\v0,1
	\store	\v0,64+\field(\t4)
	addu	\v0,\a3,\v1
	sra	\v0,\v0,2
	.if	\field
	\store	\v0,\field(\t4)
	.else
	\store	\v0,16(\t5)
	.endif
	.endm

	.macro	tri_colors
	lw	\a1,12(\a2)
	lw	\v1,12(\a3)
	even_rgb \a1
	lw	\a0,12(\t0)
	even_rgb \v1
	addu	\v0,\a1,\v1
	sra	\v0,\v0,1
	sw	\v0,12(\t1)
	even_rgb \a0
	addu	\v0,\v1,\a0
	sra	\v0,\v0,1
	sw	\v0,28(\t1)
	addu	\v0,\a0,\a1
	sra	\v0,\v0,1
	sw	\v0,44(\t1)
	.endm

	.macro	quad_colors
	lw	\a2,12(\t0)
	lw	\v0,12(\t1)
	even_rgb \a2
	lw	\v1,12(\t2)
	even_rgb \v0
	addu	\a1,\a2,\v0
	sra	\a1,\a1,1
	sw	\a1,28(\t4)
	lw	\a0,12(\t3)
	even_rgb \v1
	addu	\v0,\v0,\v1
	sra	\v0,\v0,1
	sw	\v0,44(\t4)
	even_rgb \a0
	addu	\v1,\v1,\a0
	sra	\v1,\v1,1
	sw	\v1,60(\t4)
	even_rgb \a1
	addu	\v0,\a0,\a2
	sra	\v0,\v0,1
	sw	\v0,76(\t4)
	even_rgb \v1
	addu	\v0,\a1,\v1
	sra	\v0,\v0,1
	sw	\v0,12(\t4)
	.endm

	.macro	project_clipped_midpoints quad,gouraud,base,frame,mid,end
	addiu	\mid,\frame,16
	.if	\quad
	lw	\t0,0(\frame)
	lw	\t1,4(\frame)
	lw	\t2,8(\frame)
	lw	\t3,12(\frame)
	quad_midpoints lh,sh,0
	quad_midpoints lh,sh,2
	quad_midpoints lh,sh,4
	.if	\gouraud
	quad_colors
	.endif
	.else
	lw	\a2,0(\frame)
	lw	\a3,4(\frame)
	lw	\t0,8(\frame)
	tri_midpoints lh,sh,0
	tri_midpoints lh,sh,2
	tri_midpoints lh,sh,4
	.if	\gouraud
	tri_colors
	.endif
	.endif
	lwc2	\GTE_VXY0,0(\mid)
	lwc2	\GTE_VZ0,4(\mid)
	addiu	\end,\mid,48+32*\quad
	c2	GTE_RTPS
	.if	\quad
	quad_midpoints lbu,sb,6
	quad_midpoints lbu,sb,7
	.else
	tri_midpoints lbu,sb,6
	tri_midpoints lbu,sb,7
	.endif
	lhu	\t0,SP_NEAR_Z(\base)
	lhu	\v0,SP_WIDTH(\base)
	lhu	\v1,SP_HEIGHT(\base)
	addiu	\a3,\v0,-1
	addiu	\v1,\v1,-1
1:
	cfc2	\a2,\GTE_FLAG
	lwc2	\GTE_VXY0,16(\mid)
	lwc2	\GTE_VZ0,20(\mid)
	swc2	\GTE_SXY2,8(\mid)
	mfc2	\v0,\GTE_IR3
	c2	GTE_RTPS
	slt	\a0,\v0,\t0
	lh	\v0,8(\mid)
	lh	\a1,10(\mid)
	bgez	\v0,2f
	 nop
	ori	\a0,\a0,2
2:
	slt	\v0,\a3,\v0
	sll	\v0,\v0,2
	bgez	\a1,3f
	 or	\a0,\a0,\v0
	ori	\a0,\a0,8
3:
	slt	\v0,\v1,\a1
	sll	\v0,\v0,4
	bgez	\a2,4f
	 or	\a0,\a0,\v0
	ori	\a0,\a0,0x20
4:
	addiu	\mid,\mid,16
	bne	\mid,\end,1b
	 sb	\a0,-1(\mid)
	.endm

	.macro	draw_clipped_edges quad,gouraud,base,frame,color,clut,page,tag,ptr,step
	lw	\a1,SP_PRIM_OUT(\base)
	.if	\gouraud
	lbu	\color,SP_CLIP_CODE+3(\base)
	.else
	lw	\color,SP_CLIP_CODE(\base)
	.endif
	lwl	\clut,SP_CLIP_TEX+1(\base)
	lw	\page,SP_CLIP_TEX(\base)
	lui	\tag,0x7900-0x200*\gouraud
	.if	\quad
	.if	\gouraud
	addiu	\color,\color,-8
	.else
	lui	\v0,0xf800
	addu	\color,\color,\v0
	.endif
	addiu	\t1,\zero,3
	addiu	\ptr,\frame,12
	addiu	\v1,\t1,-1
1:
	andi	\v1,\v1,3
	sll	\v0,\v1,4
	addiu	\v0,\v0,32
	addu	\t0,\frame,\v0
	sll	\v1,\v1,2
	addu	\v1,\frame,\v1
	lw	\a2,0(\ptr)
	lw	\a3,0(\v1)
	.else
	addiu	\t1,\zero,2
	addiu	\ptr,\frame,8
1:
	bnez	\t1,2f
	 addiu	\v1,\t1,-1
	addiu	\v1,\zero,2
2:
	sll	\v0,\v1,4
	addiu	\v0,\v0,16
	addu	\t0,\frame,\v0
	sll	\v0,\v1,2
	addu	\v0,\frame,\v0
	lw	\a2,0(\ptr)
	lw	\a3,0(\v0)
	.endif
	lbu	\v1,15(\t0)
	lbu	\v0,15(\a2)
	lbu	\a0,15(\a3)
	or	\v0,\v0,\v1
	or	\v0,\v0,\a0
	andi	\v0,\v0,0x20
	bnez	\v0,3f
	 addiu	\v1,\a1,32+8*\gouraud
	lwc2	\GTE_SXY0,8(\a2)
	lwc2	\GTE_SXY1,8(\t0)
	lwc2	\GTE_SXY2,8(\a3)
	swc2	\GTE_SXY0,8(\a1)
	swc2	\GTE_SXY1,8+\step(\a1)
	c2	GTE_NCLIP
	lwr	\clut,6(\a2)
	lwr	\page,6(\t0)
	sw	\clut,12(\a1)
	lwr	\v0,6(\a3)
	sw	\page,12+\step(\a1)
	subu	\v1,\v1,\tag
	sw	\v0,12+2*\step(\a1)
	sw	\v1,0(\a1)
	mfc2	\v0,\GTE_MAC0
	.if	\gouraud
	lw	\a0,12(\a2)
	beqz	\v0,3f
	 swc2	\GTE_SXY2,8+2*\step(\a1)
	lw	\v1,12(\t0)
	sw	\a0,4(\a1)
	lw	\v0,12(\a3)
	sw	\v1,16(\a1)
	sw	\v0,28(\a1)
	sb	\color,7(\a1)
	.else
	swc2	\GTE_SXY2,8+2*\step(\a1)
	beqz	\v0,3f
	 sw	\color,4(\a1)
	.endif
	sw	\a1,SP_SUBDIV_LAST(\base)
	addiu	\a1,\a1,32+8*\gouraud
3:
	addiu	\ptr,\ptr,-4
	addiu	\t1,\t1,-1
	.if	\quad
	sw	\a1,SP_PRIM_OUT(\base)
	bgez	\t1,1b
	 addiu	\v1,\t1,-1
	.else
	bgez	\t1,1b
	 sw	\a1,SP_PRIM_OUT(\base)
	.endif
	.endm

	.macro	finish_split base,done
	lw	\a2,SP_PRIM_OUT(\base)
	lw	\v0,SP_PRIM_LIMIT(\base)
	lw	\v1,SP_SUBDIV_FIRST(\base)
	sltu	\v0,\v0,\a2
	beqz	\v0,1f
	 nop
	j	\done
	 sw	\v1,SP_PRIM_OUT(\base)
1:
	lw	\a0,SP_CLIP_BUCKET(\base)
	beq	\a2,\v1,\done
	 sll	\a1,\v1,8
	lw	\v1,SP_SUBDIV_LAST(\base)
	lwl	\v0,2(\a0)
	swl	\a1,2(\a0)
	swl	\v0,2(\v1)
	.endm

	.macro	plain_triangles index,gouraud,out,vert0,vert1,v2,f0,ot,stride,len,callee,next
	lhu	\v1,48+2*\index(\s6)
	lw	\s1,4+4*\index(\s6)
	beqz	\v1,\next
	 lui	\s0,SP_BASE_HI
	lw	\out,SP_PRIM_OUT(\s0)
	.if	\gouraud
	sll	\v0,\v1,2
	.else
	sll	\v0,\v1,1
	.endif
	addu	\v0,\v0,\v1
	sll	\v0,\v0,2
	addu	\s2,\s1,\v0
$Ltri_loop_\index:
	lw	\v0,SP_VERT_CACHE(\s0)
	lw	\t6,0(\s1)
	lw	\t5,4(\s1)
	sll	\vert0,\t6,4
	andi	\vert0,\vert0,0x1ff0
	addu	\vert0,\vert0,\v0
	sra	\vert1,\t6,5
	andi	\vert1,\vert1,0x1ff0
	addu	\vert1,\vert1,\v0
	sra	\v2,\t6,14
	andi	\v2,\v2,0x1ff0
	addu	\v2,\v2,\v0
	lw	\f0,4(\vert0)
	lw	\t1,4(\vert1)
	lw	\t2,4(\v2)
	sw	\vert0,SP_SUBDIV_STACK(\s0)
	sw	\vert1,SP_SUBDIV_STACK+4(\s0)
	sw	\v2,SP_SUBDIV_STACK+8(\s0)
	swl	\f0,SP_CLIP_INPUT+5(\s0)
	sb	\f0,SP_CLIP_INPUT+15(\s0)
	swl	\t1,SP_CLIP_INPUT+21(\s0)
	sb	\t1,SP_CLIP_INPUT+31(\s0)
	swl	\t2,SP_CLIP_INPUT+37(\s0)
	sb	\t2,SP_CLIP_INPUT+47(\s0)
	and	\v0,\f0,\t1
	and	\v0,\v0,\t2
	andi	\v0,\v0,0x1f
	bnez	\v0,$Ltri_next_\index
	 nop
	lw	\v1,8(\vert0)
	lw	\a0,8(\vert1)
	lw	\v0,8(\v2)
	mtc2	\v1,\GTE_SXY0
	mtc2	\v0,\GTE_SXY1
	mtc2	\a0,\GTE_SXY2
	or	\t7,\f0,\t1
	or	\t7,\t7,\t2
	c2	GTE_NCLIP
	lw	\ot,SP_OT(\s0)
	srl	\v0,\t6,21
	andi	\v0,\v0,0xc0
	addu	\ot,\ot,\v0
	lw	\v0,SP_RENDER_MODE(\s0)
	lui	\v0,0x800
	and	\v0,\t5,\v0
	mfc2	\v1,\GTE_MAC0
	andi	\t5,\t7,0x20
	addiu	\a0,\t5,-32
	or	\v0,\v1,\t5
	beqz	\v0,$Ltri_next_\index
	 nop
	and	\v0,\v1,\t6
	and	\v0,\v0,\a0
	bltz	\v0,$Ltri_next_\index
	 nop
	lhu	\v1,SP_SECTOR_SHIFT(\s0)
	slt	$at,\f0,\t1
	beqz	$at,1f
	 move	\v0,\f0
	move	\v0,\t1
1:
	slt	$at,\v0,\t2
	beqz	$at,2f
	 sra	\v0,\v0,19
	sra	\v0,\t2,19
2:
	srav	\v0,\v0,\v1
	slti	\t1,\v0,4096
	bnez	\t1,3f
	 sll	\v0,\v0,2
	addiu	\v0,\zero,16380
3:
	addu	\t1,\ot,\v0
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
	nop
	nop
	c2	GTE_DPCT
	mfc2	\a1,\GTE_RGB2
	.else
	lw	\v1,8(\s1)
	mtc2	\v0,\GTE_IR0
	mtc2	\v1,\GTE_RGBC
	nop
	nop
	c2	GTE_DPCS
	.endif
	lw	\v0,0(\vert0)
	lw	\v1,0(\vert1)
	lw	\a0,0(\v2)
	sw	\v0,SP_CLIP_INPUT(\s0)
	sw	\v1,SP_CLIP_INPUT+16(\s0)
	sw	\a0,SP_CLIP_INPUT+32(\s0)
	beqz	\t5,$Ltri_clip_check_\index
	 andi	\v0,\t7,0x3f
	bgez	\t6,$Ltri_clip_check_\index
	 nop
	tri_backface_cull \s0,$Ltri_next_\index
	 andi	\v0,\t7,0x3f
$Ltri_clip_check_\index:
	beqz	\v0,$Ltri_emit_\index
	 nop
	sw	\out,SP_PRIM_OUT(\s0)
	sw	\t1,SP_CLIP_BUCKET(\s0)
	.if	\gouraud
	swc2	\GTE_RGB0,SP_CLIP_CODE(\s0)
	swc2	\GTE_RGB0,SP_CLIP_INPUT+12(\s0)
	swc2	\GTE_RGB1,SP_CLIP_INPUT+28(\s0)
	swc2	\GTE_RGB2,SP_CLIP_INPUT+44(\s0)
	.else
	swc2	\GTE_RGB2,SP_CLIP_CODE(\s0)
	.endif
	lw	\vert0,SP_SUBDIV_STACK(\s0)
	lw	\vert1,SP_SUBDIV_STACK+4(\s0)
	lw	\v2,SP_SUBDIV_STACK+8(\s0)
	lh	\v0,12(\vert0)
	lh	\v1,12(\vert1)
	sh	\v0,SP_CLIP_INPUT+6(\s0)
	lh	\v0,12(\v2)
	sh	\v1,SP_CLIP_INPUT+22(\s0)
	sh	\v0,SP_CLIP_INPUT+38(\s0)
	swc2	\GTE_SXY0,SP_CLIP_INPUT+8(\s0)
	swc2	\GTE_SXY1,SP_CLIP_INPUT+40(\s0)
	swc2	\GTE_SXY2,SP_CLIP_INPUT+24(\s0)
	move	\a0,\s0
	jal	\callee
	 addiu	\a1,\zero,3
	lw	\out,SP_PRIM_OUT(\s0)
	lw	\v1,SP_PRIM_LIMIT(\s0)
	nop
	sltu	\v0,\out,\v1
	bnez	\v0,$Ltri_next_\index
	 nop
	j	\next
	 sw	\out,SP_PRIM_OUT(\s0)
$Ltri_emit_\index:
	lw	\v1,SP_PRIM_LIMIT(\s0)
	lwl	\v0,2(\t1)
	.if	\gouraud
	swc2	\GTE_RGB0,4(\out)
	swc2	\GTE_RGB1,12(\out)
	swc2	\GTE_RGB2,20(\out)
	sltu	\a1,\v1,\out
	swc2	\GTE_SXY0,8(\out)
	swc2	\GTE_SXY1,24(\out)
	swc2	\GTE_SXY2,16(\out)
	.else
	swc2	\GTE_RGB2,4(\out)
	sltu	\a1,\v1,\out
	swc2	\GTE_SXY0,8(\out)
	swc2	\GTE_SXY1,16(\out)
	swc2	\GTE_SXY2,12(\out)
	.endif
	lui	\v1,\len<<8
	sll	\a0,\out,8
	srl	\v0,\v0,8
	or	\v0,\v0,\v1
	sw	\v0,0(\out)
	addiu	\out,\out,4*(\len+1)
	bnez	\a1,$Ltri_end_\index
	 swl	\a0,2(\t1)
$Ltri_next_\index:
	addiu	\s1,\s1,\stride
	bne	\s1,\s2,$Ltri_loop_\index
	 nop
$Ltri_end_\index:
	sw	\out,SP_PRIM_OUT(\s0)
	.endm

	.macro	plain_quads index,gouraud,face,w1,out,vert0,vert1,v2,v3,f2,f3,col,lim,prev,stride,len,callee,next
	lhu	\v1,48+2*\index(\s6)
	lw	\face,4+4*\index(\s6)
	beqz	\v1,\next
	 lui	\s0,SP_BASE_HI
	lw	\out,SP_PRIM_OUT(\s0)
	lw	\a1,0(\face)
	sll	\v0,\v1,1
	addu	\v0,\v0,\v1
	sll	\v0,\v0,2+\gouraud
	addu	\v0,\face,\v0
	sw	\a1,SP_NEXT_FACE(\s0)
	sw	\v0,SP_SAVE_END(\s0)
$Lquad_loop_\index:
	lw	\a0,SP_VERT_CACHE(\s0)
	lw	\s1,SP_NEXT_FACE(\s0)
	lw	\a1,\stride(\face)
	sll	\vert0,\s1,4
	andi	\vert0,\vert0,0x1ff0
	addu	\vert0,\vert0,\a0
	sw	\vert0,SP_SUBDIV_STACK(\s0)
	sra	\vert1,\s1,5
	lw	\w1,4(\face)
	sw	\a1,SP_NEXT_FACE(\s0)
	andi	\vert1,\vert1,0x1ff0
	addu	\vert1,\vert1,\a0
	sw	\vert1,SP_SUBDIV_STACK+4(\s0)
	sra	\v2,\s1,14
	lw	\v1,4(\vert0)
	andi	\v2,\v2,0x1ff0
	addu	\v2,\v2,\a0
	sw	\v2,SP_SUBDIV_STACK+8(\s0)
	sll	\v3,\w1,4
	andi	\v3,\v3,0x1ff0
	lw	\v0,4(\vert1)
	swl	\v1,SP_CLIP_INPUT+5(\s0)
	sb	\v1,SP_CLIP_INPUT+15(\s0)
	addu	\v3,\v3,\a0
	sw	\v3,SP_SUBDIV_STACK+12(\s0)
	srl	\a0,\s1,21
	lw	\f2,4(\v2)
	swl	\v0,SP_CLIP_INPUT+21(\s0)
	sb	\v0,SP_CLIP_INPUT+31(\s0)
	and	\a1,\v1,\v0
	or	\a2,\v1,\v0
	andi	\a0,\a0,0xc0
	lw	\f3,4(\v3)
	swl	\f2,SP_CLIP_INPUT+37(\s0)
	sb	\f2,SP_CLIP_INPUT+47(\s0)
	slt	$at,\v1,\v0
	beqz	$at,1f
	 move	\a3,\v1
	move	\a3,\v0
1:
	lw	\t7,SP_OT(\s0)
	lw	\col,8(\face)
	swl	\f3,SP_CLIP_INPUT+53(\s0)
	sb	\f3,SP_CLIP_INPUT+63(\s0)
	and	\v0,\f2,\f3
	or	\v1,\f2,\f3
	addu	\t7,\t7,\a0
	lw	\t9,8(\vert0)
	mtc2	\col,\GTE_RGBC
	and	\v0,\a1,\v0
	andi	\v0,\v0,0x1f
	bnez	\v0,$Lquad_next_\index
	 or	\s5,\a2,\v1
	lw	\s4,8(\vert1)
	mtc2	\t9,\GTE_SXY2
	lui	\v0,0x800
	slt	$at,\a3,\f2
	beqz	$at,2f
	 and	\v0,\w1,\v0
	move	\a3,\f2
2:
	slt	$at,\a3,\f3
	lhu	\v1,SP_SECTOR_SHIFT(\s0)
	lw	\v0,SP_RENDER_MODE(\s0)
	lw	\a1,8(\v2)
	mtc2	\s4,\GTE_SXY0
	sw	\s4,SP_CLIP_INPUT+24(\s0)
	beqz	$at,3f
	 sra	\a3,\a3,19
	sra	\a3,\f3,19
3:
	srav	\a3,\a3,\v1
	lw	\a0,8(\v3)
	mtc2	\a1,\GTE_SXY1
	slti	\f3,\a3,4096
	bnez	\f3,4f
	 sll	\a3,\a3,2
	addiu	\a3,\zero,16380
4:
	c2	GTE_NCLIP
	lw	\w1,0(\vert0)
	addu	\f3,\t7,\a3
	addiu	\v1,\zero,0
	mfc2	\v0,\GTE_MAC0
	mtc2	\a0,\GTE_SXYP
	subu	\v0,\zero,\v0
	addiu	\t1,\v0,-1
	c2	GTE_NCLIP
	.if	\gouraud
	lw	\t0,12(\face)
	mtc2	\v1,\GTE_IR0
	sw	\t9,SP_CLIP_INPUT+8(\s0)
	sw	\a1,SP_CLIP_INPUT+40(\s0)
	sw	\a0,SP_CLIP_INPUT+56(\s0)
	mfc2	\v1,\GTE_MAC0
	lw	\a2,16(\face)
	c2	GTE_DPCS
	or	\v0,\v0,\v1
	andi	\a0,\s5,0x20
	or	\v0,\v0,\a0
	addiu	\a3,\a0,-32
	lw	\a1,20(\face)
	beqz	\v0,$Lquad_next_\index
	 addiu	\v1,\v1,-1
	mfc2	\col,\GTE_RGB2
	mtc2	\t0,\GTE_RGB0
	mtc2	\a2,\GTE_RGB1
	lw	\a2,0(\vert1)
	mtc2	\a1,\GTE_RGB2
	and	\v0,\t1,\v1
	and	\v0,\v0,\s1
	c2	GTE_DPCT
	and	\v0,\v0,\a3
	lw	\v1,0(\v2)
	bltz	\v0,$Lquad_next_\index
	 nop
	lw	\v0,0(\v3)
	sw	\w1,SP_CLIP_INPUT(\s0)
	sw	\a2,SP_CLIP_INPUT+16(\s0)
	sw	\v1,SP_CLIP_INPUT+32(\s0)
	sw	\v0,SP_CLIP_INPUT+48(\s0)
	.else
	lw	\vert0,0(\vert1)
	mtc2	\v1,\GTE_IR0
	sw	\t9,SP_CLIP_INPUT+8(\s0)
	sw	\a1,SP_CLIP_INPUT+40(\s0)
	sw	\a0,SP_CLIP_INPUT+56(\s0)
	mfc2	\v1,\GTE_MAC0
	lw	\a3,0(\v2)
	c2	GTE_DPCS
	or	\v0,\v0,\v1
	andi	\a0,\s5,0x20
	or	\v0,\v0,\a0
	addiu	\a1,\a0,-32
	lw	\a2,0(\v3)
	beqz	\v0,$Lquad_next_\index
	 addiu	\v1,\v1,-1
	mfc2	\col,\GTE_RGB2
	and	\v0,\t1,\v1
	and	\v0,\v0,\s1
	and	\v0,\v0,\a1
	bltz	\v0,$Lquad_next_\index
	 nop
	sw	\w1,SP_CLIP_INPUT(\s0)
	sw	\vert0,SP_CLIP_INPUT+16(\s0)
	sw	\a3,SP_CLIP_INPUT+32(\s0)
	sw	\a2,SP_CLIP_INPUT+48(\s0)
	.endif
	beqz	\a0,$Lquad_clip_check_\index
	 andi	\v0,\s5,0x3f
	bgez	\s1,$Lquad_clip_check_\index
	 nop
	quad_backface_cull \s0,$Lquad_next_\index
	 andi	\v0,\s5,0x3f
$Lquad_clip_check_\index:
	beqz	\v0,$Lquad_emit_\index
	 nop
	sw	\out,SP_PRIM_OUT(\s0)
	sw	\f3,SP_CLIP_BUCKET(\s0)
	.if	\gouraud
	sw	\col,SP_CLIP_CODE(\s0)
	sw	\col,SP_CLIP_INPUT+12(\s0)
	swc2	\GTE_RGB0,SP_CLIP_INPUT+28(\s0)
	swc2	\GTE_RGB1,SP_CLIP_INPUT+44(\s0)
	swc2	\GTE_RGB2,SP_CLIP_INPUT+60(\s0)
	.else
	swc2	\GTE_RGB2,SP_CLIP_CODE(\s0)
	.endif
	lw	\vert0,SP_SUBDIV_STACK(\s0)
	lw	\vert1,SP_SUBDIV_STACK+4(\s0)
	lw	\v2,SP_SUBDIV_STACK+8(\s0)
	lw	\v3,SP_SUBDIV_STACK+12(\s0)
	lh	\v0,12(\vert0)
	lh	\v1,12(\vert1)
	sh	\v0,SP_CLIP_INPUT+6(\s0)
	lh	\a0,12(\v2)
	sh	\v1,SP_CLIP_INPUT+22(\s0)
	lh	\v0,12(\v3)
	sh	\a0,SP_CLIP_INPUT+38(\s0)
	sh	\v0,SP_CLIP_INPUT+54(\s0)
	move	\a0,\s0
	jal	\callee
	 addiu	\a1,\zero,4
	lw	\out,SP_PRIM_OUT(\s0)
	lw	\lim,SP_PRIM_LIMIT(\s0)
	nop
	sltu	\v0,\out,\lim
	bnez	\v0,$Lquad_next_\index
	 nop
	j	\next
	 sw	\out,SP_PRIM_OUT(\s0)
$Lquad_emit_\index:
	lw	\lim,SP_PRIM_LIMIT(\s0)
	lwl	\prev,2(\f3)
	.if	\gouraud
	sw	\col,4(\out)
	sltu	\a0,\lim,\out
	swc2	\GTE_RGB0,12(\out)
	swc2	\GTE_RGB1,28(\out)
	swc2	\GTE_RGB2,20(\out)
	lui	\lim,\len<<8
	swc2	\GTE_SXY0,32(\out)
	swc2	\GTE_SXY1,8(\out)
	srl	\prev,\prev,8
	sw	\s4,16(\out)
	or	\prev,\prev,\lim
	swc2	\GTE_SXY2,24(\out)
	.else
	swc2	\GTE_RGB2,4(\out)
	sltu	\a0,\lim,\out
	lui	\lim,\len<<8
	swc2	\GTE_SXY0,20(\out)
	swc2	\GTE_SXY1,8(\out)
	srl	\prev,\prev,8
	sw	\s4,12(\out)
	or	\prev,\prev,\lim
	swc2	\GTE_SXY2,16(\out)
	.endif
	sll	\lim,\out,8
	sw	\prev,0(\out)
	addiu	\out,\out,4*(\len+1)
	bnez	\a0,$Lquad_end_\index
	 swl	\lim,2(\f3)
$Lquad_next_\index:
	lw	\v0,SP_SAVE_END(\s0)
	addiu	\face,\face,\stride
	bne	\face,\v0,$Lquad_loop_\index
	 nop
$Lquad_end_\index:
	sw	\out,SP_PRIM_OUT(\s0)
	.endm

	.macro	textured_triangles index,gouraud,base,out,end_reg,w0,vert0,vert1,f0,f2,area,flag20,bucket,tex0,tex1,tex2,sub_base,sub_page,sub_idx,sub_p2,lim,prev,stride,len,step,next
	lhu	\v1,48+2*\index(\s6)
	lw	\s0,4+4*\index(\s6)
	beqz	\v1,\next
	 lui	\base,SP_BASE_HI
	lhu	\v0,SP_TRI_AREA(\base)
	nop
	sh	\v0,SP_SUBDIV_MAX_AREA(\base)
	lw	\out,SP_PRIM_OUT(\base)
	.if	\gouraud
	sll	\v0,\v1,2
	.else
	sll	\v0,\v1,1
	.endif
	addu	\v0,\v0,\v1
	sll	\v0,\v0,2
	addu	\end_reg,\s0,\v0
$Lttri_loop_\index:
	lw	\v0,SP_VERT_CACHE(\base)
	lw	\w0,0(\s0)
	lw	\s1,4(\s0)
	sll	\vert0,\w0,4
	andi	\vert0,\vert0,0x1ff0
	addu	\vert0,\vert0,\v0
	sra	\vert1,\w0,5
	andi	\vert1,\vert1,0x1ff0
	addu	\vert1,\vert1,\v0
	sra	\a1,\w0,14
	andi	\a1,\a1,0x1ff0
	addu	\a1,\a1,\v0
	lw	\f0,4(\vert0)
	lw	\t1,4(\vert1)
	lw	\f2,4(\a1)
	sw	\vert0,SP_SUBDIV_STACK(\base)
	sw	\vert1,SP_SUBDIV_STACK+4(\base)
	sw	\a1,SP_SUBDIV_STACK+8(\base)
	swl	\f0,SP_CLIP_INPUT+5(\base)
	sb	\f0,SP_CLIP_INPUT+15(\base)
	swl	\t1,SP_CLIP_INPUT+21(\base)
	sb	\t1,SP_CLIP_INPUT+31(\base)
	swl	\f2,SP_CLIP_INPUT+37(\base)
	sb	\f2,SP_CLIP_INPUT+47(\base)
	and	\v0,\f0,\t1
	and	\v0,\v0,\f2
	andi	\v0,\v0,0x1f
	bnez	\v0,$Lttri_next_\index
	 nop
	lw	\v1,8(\vert0)
	lw	\a0,8(\vert1)
	lw	\v0,8(\a1)
	mtc2	\v1,\GTE_SXY0
	mtc2	\v0,\GTE_SXY1
	mtc2	\a0,\GTE_SXY2
	or	\v1,\f0,\t1
	or	\v1,\v1,\f2
	c2	GTE_NCLIP
	lw	\a0,SP_OT(\base)
	srl	\v0,\w0,21
	andi	\v0,\v0,0xc0
	addu	\a0,\a0,\v0
	lw	\v0,SP_RENDER_MODE(\base)
	lui	\v0,0x800
	and	\v0,\s1,\v0
	mfc2	\area,\GTE_MAC0
	andi	\flag20,\v1,0x20
	addiu	\v1,\flag20,-32
	or	\v0,\area,\flag20
	beqz	\v0,$Lttri_next_\index
	 nop
	and	\v0,\area,\w0
	and	\v0,\v0,\v1
	bltz	\v0,$Lttri_next_\index
	 nop
	lhu	\v1,SP_SECTOR_SHIFT(\base)
	slt	$at,\f0,\t1
	beqz	$at,1f
	 move	\v0,\f0
	move	\v0,\t1
1:
	slt	$at,\v0,\f2
	beqz	$at,2f
	 sra	\v0,\v0,19
	sra	\v0,\f2,19
2:
	srav	\v0,\v0,\v1
	slti	\bucket,\v0,4096
	bnez	\bucket,3f
	 sll	\v0,\v0,2
	addiu	\v0,\zero,16380
3:
	addu	\bucket,\a0,\v0
	addiu	\v0,\zero,0
	.if	\gouraud
	lw	\t1,8(\s0)
	lw	\a0,12(\s0)
	lw	\v1,16(\s0)
	mtc2	\v0,\GTE_IR0
	mtc2	\t1,\GTE_RGBC
	mtc2	\t1,\GTE_RGB0
	mtc2	\a0,\GTE_RGB1
	mtc2	\v1,\GTE_RGB2
	nop
	nop
	c2	GTE_DPCT
	.else
	lw	\v1,8(\s0)
	mtc2	\v0,\GTE_IR0
	mtc2	\v1,\GTE_RGBC
	nop
	nop
	c2	GTE_DPCS
	.endif
	lw	\a0,SP_MIP(\base)
	lui	\v1,7
	ori	\v1,\v1,0xffe0
	sra	\v0,\s1,4
	and	\v0,\v0,\v1
	addu	\v0,\v0,\a0
	lhu	\v1,12(\v0)
	nop
	sltu	$at,\v1,\area
	bnez	$at,4f
	 nop
	addi	\v0,\v0,16
4:
	.if	\gouraud
	mfc2	\t1,\GTE_RGB2
	.endif
	lw	\tex0,0(\v0)
	lw	\tex1,4(\v0)
	lw	\tex2,8(\v0)
	lw	\v0,0(\vert0)
	lw	\v1,0(\vert1)
	lw	\a0,0(\a1)
	sw	\v0,SP_CLIP_INPUT(\base)
	sw	\v1,SP_CLIP_INPUT+16(\base)
	beqz	\flag20,$Lttri_area_check_\index
	 sw	\a0,SP_CLIP_INPUT+32(\base)
	bgez	\w0,$Lttri_rescale_\index
	 nop
	tri_backface_cull \base,$Lttri_next_\index
	 nop
$Lttri_rescale_\index:
	rescale_verts \base,0,\vert0,\vert1,\a1,\zero,$Lttri_subdiv_\index
$Lttri_push_\index:
	.if	\gouraud
	lbu	\v1,31(\t2)
	nop
	andi	\v1,\v1,0x3f
	or	\v1,\v1,\v0
	sb	\v1,31(\t2)
	.else
	sb	\sub_idx,28(\t2)
	.endif
	addiu	\t2,\t2,SP_SUBDIV_FRAME_SIZE
	sw	\t3,0(\t2)
	sw	\t1,4(\t2)
	j	$Lttri_midpoints_\index
	 sw	\sub_p2,8(\t2)
$Lttri_area_check_\index:
	lw	\v0,SP_TRI_AREA(\base)
	bgez	\area,5f
	 subu	\v1,\v0,\area
	addu	\v1,\v0,\area
5:
	bgez	\v1,$Lttri_emit_\index
	 nop
$Lttri_subdiv_\index:
	sw	\out,SP_PRIM_OUT(\base)
	sw	\s0,SP_SAVE_FACE(\base)
	sw	\bucket,SP_CLIP_BUCKET(\base)
	.if	\gouraud
	sw	\t1,SP_CLIP_CODE(\base)
	sw	\tex1,SP_CLIP_TEX(\base)
	swl	\tex0,SP_CLIP_TEX+1(\base)
	mfc2	\a0,\GTE_RGB0
	sll	\t1,\t1,8
	swl	\t1,SP_CLIP_INPUT+14(\base)
	mfc2	\v1,\GTE_RGB1
	sll	\a0,\a0,8
	swl	\a0,SP_CLIP_INPUT+30(\base)
	sll	\v1,\v1,8
	swl	\v1,SP_CLIP_INPUT+46(\base)
	.else
	swc2	\GTE_RGB2,SP_CLIP_CODE(\base)
	sw	\tex1,SP_CLIP_TEX(\base)
	swl	\tex0,SP_CLIP_TEX+1(\base)
	.endif
	sh	\tex0,SP_CLIP_INPUT+6(\base)
	sh	\tex1,SP_CLIP_INPUT+22(\base)
	sh	\tex2,SP_CLIP_INPUT+38(\base)
	swc2	\GTE_SXY0,SP_CLIP_INPUT+8(\base)
	swc2	\GTE_SXY1,SP_CLIP_INPUT+40(\base)
	swc2	\GTE_SXY2,SP_CLIP_INPUT+24(\base)
	begin_clipped_split 0,\sub_base,\t2,\len
$Lttri_midpoints_\index:
	project_clipped_midpoints 0,\gouraud,\sub_base,\t2,\t1,\t3
	draw_clipped_edges 0,\gouraud,\sub_base,\t2,\s1,\t7,\sub_page,\s0,\t3,\step
	lw	\v1,SP_PRIM_OUT(\sub_base)
	lw	\v0,SP_PRIM_LIMIT(\sub_base)
	lw	\a0,SP_SUBDIV_FIRST(\sub_base)
	sltu	\v0,\v0,\v1
	beqz	\v0,$Lttri_child_start_\index
	 addiu	\sub_idx,\zero,3
	j	$Lttri_after_subdiv_\index
	 sw	\a0,SP_PRIM_OUT(\sub_base)
$Lttri_child_start_\index:
	addiu	\v0,\zero,3
$Lttri_child_body_\index:
	bne	\sub_idx,\v0,6f
	 sll	\v0,\sub_idx,2
	addiu	\t3,\t2,16
	addiu	\t1,\t2,32
	j	8f
	 addiu	\sub_p2,\t2,48
6:
	addu	\v0,\t2,\v0
	lw	\t3,0(\v0)
	sll	\v0,\sub_idx,4
	addiu	\v0,\v0,16
	addu	\t1,\t2,\v0
	beqz	\sub_idx,7f
	 addiu	\v1,\t2,16
	addiu	\v0,\sub_idx,-1
	sll	\v0,\v0,4
	j	9f
	 addu	\v0,\v1,\v0
7:
	addiu	\v0,\t2,48
9:
	move	\sub_p2,\v0
8:
	lbu	\a1,15(\t3)
	lbu	\v1,15(\t1)
	lbu	\a0,15(\sub_p2)
	and	\v0,\a1,\v1
	and	\v0,\v0,\a0
	andi	\v0,\v0,0x1f
	bnez	\v0,$Lttri_child_dec_\index
	 or	\v0,\a1,\v1
	or	\v0,\v0,\a0
	andi	\v0,\v0,0x20
	bnez	\v0,$Lttri_child_recurse_\index
	 addiu	\v0,\sub_base,SP_SUBDIV_LAST_FRAME
	lw	\a0,SP_PRIM_OUT(\sub_base)
	lwc2	\GTE_SXY0,8(\t3)
	lwc2	\GTE_SXY1,8(\t1)
	lwc2	\GTE_SXY2,8(\sub_p2)
	swc2	\GTE_SXY0,8(\a0)
	swc2	\GTE_SXY1,8+\step(\a0)
	c2	GTE_NCLIP
	.if	\gouraud
	addiu	\a2,\a0,40
	lui	\v1,0x7700
	lhu	\t4,SP_SUBDIV_MAX_AREA(\sub_base)
	lwl	\v0,SP_CLIP_TEX+1(\sub_base)
	lwr	\v0,6(\t3)
	lw	\a1,SP_CLIP_TEX(\sub_base)
	lwr	\a1,6(\t1)
	sw	\v0,12(\a0)
	mfc2	\v0,\GTE_MAC0
	swc2	\GTE_SXY2,32(\a0)
	bgez	\v0,10f
	 subu	\a2,\a2,\v1
	subu	\v0,\zero,\v0
10:
	sltu	\v0,\t4,\v0
	sw	\a2,0(\a0)
	bnez	\v0,$Lttri_child_recurse_\index
	 addiu	\v0,\sub_base,SP_SUBDIV_LAST_FRAME
	lwr	\v0,6(\sub_p2)
	sw	\a1,24(\a0)
	lw	\v1,12(\t3)
	sw	\v0,36(\a0)
	lw	\v0,12(\t1)
	sw	\v1,4(\a0)
	lw	\v1,12(\sub_p2)
	sw	\v0,16(\a0)
	lbu	\v0,SP_CLIP_CODE+3(\sub_base)
	sw	\v1,28(\a0)
	sb	\v0,7(\a0)
	sw	\a0,SP_SUBDIV_LAST(\sub_base)
	addiu	\a0,\a0,40
	sw	\a0,SP_PRIM_OUT(\sub_base)
	.else
	lw	\t6,SP_CLIP_CODE(\sub_base)
	addiu	\v0,\a0,32
	lui	\v1,0x7900
	subu	\v0,\v0,\v1
	sw	\v0,0(\a0)
	lhu	\t0,SP_SUBDIV_MAX_AREA(\sub_base)
	lwl	\a1,SP_CLIP_TEX+1(\sub_base)
	lwr	\a1,6(\t3)
	mfc2	\v0,\GTE_MAC0
	lw	\v1,SP_CLIP_TEX(\sub_base)
	bgez	\v0,10f
	 swc2	\GTE_SXY2,24(\a0)
	subu	\v0,\zero,\v0
10:
	sltu	\v0,\t0,\v0
	sw	\t6,4(\a0)
	bnez	\v0,$Lttri_child_recurse_\index
	 addiu	\v0,\sub_base,SP_SUBDIV_LAST_FRAME
	lwr	\v1,6(\t1)
	sw	\a1,12(\a0)
	lwr	\v0,6(\sub_p2)
	sw	\v1,20(\a0)
	sw	\v0,28(\a0)
	sw	\a0,SP_SUBDIV_LAST(\sub_base)
	addiu	\a0,\a0,32
	sw	\a0,SP_PRIM_OUT(\sub_base)
	.endif
	j	$Lttri_child_loop_\index
	 addiu	\sub_idx,\sub_idx,-1
$Lttri_child_recurse_\index:
	.if	\gouraud
	bne	\t2,\v0,$Lttri_push_\index
	 sll	\v0,\sub_idx,6
	.else
	bne	\t2,\v0,$Lttri_push_\index
	 nop
	.endif
$Lttri_child_dec_\index:
	addiu	\sub_idx,\sub_idx,-1
$Lttri_child_loop_\index:
	bgez	\sub_idx,$Lttri_child_body_\index
	 addiu	\v0,\zero,3
	addiu	\v0,\sub_base,SP_SUBDIV_STACK
	beq	\t2,\v0,$Lttri_finish_\index
	 nop
	.if	\gouraud
	lbu	\sub_idx,-65(\t2)
	addiu	\t2,\t2,-SP_SUBDIV_FRAME_SIZE
	j	$Lttri_child_dec_\index
	 srl	\sub_idx,\sub_idx,6
	.else
	lbu	\sub_idx,-68(\t2)
	j	$Lttri_child_dec_\index
	 addiu	\t2,\t2,-SP_SUBDIV_FRAME_SIZE
	.endif
$Lttri_finish_\index:
	finish_split \sub_base,$Lttri_after_subdiv_\index
$Lttri_after_subdiv_\index:
	lw	\out,SP_PRIM_OUT(\base)
	lw	\lim,SP_PRIM_LIMIT(\base)
	lw	\s0,SP_SAVE_FACE(\base)
	sltu	\v0,\out,\lim
	bnez	\v0,$Lttri_next_\index
	 nop
	j	\next
	 sw	\out,SP_PRIM_OUT(\base)
$Lttri_emit_\index:
	lw	\lim,SP_PRIM_LIMIT(\base)
	lwl	\prev,2(\bucket)
	.if	\gouraud
	swc2	\GTE_RGB0,4(\out)
	swc2	\GTE_RGB1,16(\out)
	swc2	\GTE_RGB2,28(\out)
	sw	\tex0,12(\out)
	sw	\tex1,24(\out)
	sw	\tex2,36(\out)
	sltu	\a1,\lim,\out
	swc2	\GTE_SXY0,8(\out)
	swc2	\GTE_SXY1,32(\out)
	swc2	\GTE_SXY2,20(\out)
	.else
	swc2	\GTE_RGB2,4(\out)
	sw	\tex0,12(\out)
	sw	\tex1,20(\out)
	sw	\tex2,28(\out)
	sltu	\a1,\lim,\out
	swc2	\GTE_SXY0,8(\out)
	swc2	\GTE_SXY1,24(\out)
	swc2	\GTE_SXY2,16(\out)
	.endif
	lui	\lim,\len<<8
	sll	\a0,\out,8
	srl	\prev,\prev,8
	or	\prev,\prev,\lim
	sw	\prev,0(\out)
	addiu	\out,\out,4*(\len+1)
	bnez	\a1,$Lttri_end_\index
	 swl	\a0,2(\bucket)
$Lttri_next_\index:
	addiu	\s0,\s0,\stride
	bne	\s0,\end_reg,$Lttri_loop_\index
	 nop
$Lttri_end_\index:
	sw	\out,SP_PRIM_OUT(\base)
	.endm

	.macro	textured_quads index,gouraud,cnt,face,w0,w1,out,vert0,f2,f3,ot,col,s_v0,v0_pos,area1,area2,flag20,flag20m,t1_neg,tex0,tex1,tex2,mip_ptr,mip_area,stride,len,step,next
	lhu	\cnt,48+2*\index(\s6)
	lw	\face,4+4*\index(\s6)
	beqz	\cnt,\next
	 lui	\t6,SP_BASE_HI
	lhu	\v0,SP_QUAD_AREA(\t6)
	nop
	sh	\v0,SP_SUBDIV_MAX_AREA(\t6)
	lw	\out,SP_PRIM_OUT(\t6)
	.if	\gouraud
	lw	\v1,0(\face)
	.else
	lw	\a1,0(\face)
	.endif
	sll	\v0,\cnt,1
	addu	\v0,\v0,\cnt
	sll	\v0,\v0,2+\gouraud
	addu	\v0,\face,\v0
	.if	\gouraud
	sw	\v1,SP_NEXT_FACE(\t6)
	.else
	sw	\a1,SP_NEXT_FACE(\t6)
	.endif
	sw	\v0,SP_SAVE_END(\t6)
$Ltquad_loop_\index:
	lw	\a0,SP_VERT_CACHE(\t6)
	lw	\w0,SP_NEXT_FACE(\t6)
	.if	\gouraud
	lw	\v1,\stride(\face)
	.else
	lw	\a1,\stride(\face)
	.endif
	sll	\vert0,\w0,4
	andi	\vert0,\vert0,0x1ff0
	addu	\vert0,\vert0,\a0
	sw	\vert0,SP_SUBDIV_STACK(\t6)
	sra	\t3,\w0,5
	lw	\w1,4(\face)
	.if	\gouraud
	sw	\v1,SP_NEXT_FACE(\t6)
	.else
	sw	\a1,SP_NEXT_FACE(\t6)
	.endif
	andi	\t3,\t3,0x1ff0
	addu	\t3,\t3,\a0
	sw	\t3,SP_SUBDIV_STACK+4(\t6)
	sra	\t4,\w0,14
	lw	\v1,4(\vert0)
	andi	\t4,\t4,0x1ff0
	addu	\t4,\t4,\a0
	sw	\t4,SP_SUBDIV_STACK+8(\t6)
	sll	\t5,\w1,4
	andi	\t5,\t5,0x1ff0
	lw	\v0,4(\t3)
	swl	\v1,SP_CLIP_INPUT+5(\t6)
	sb	\v1,SP_CLIP_INPUT+15(\t6)
	addu	\t5,\t5,\a0
	sw	\t5,SP_SUBDIV_STACK+12(\t6)
	srl	\a0,\w0,21
	lw	\f2,4(\t4)
	swl	\v0,SP_CLIP_INPUT+21(\t6)
	sb	\v0,SP_CLIP_INPUT+31(\t6)
	and	\a1,\v1,\v0
	or	\a2,\v1,\v0
	andi	\a0,\a0,0xc0
	lw	\f3,4(\t5)
	swl	\f2,SP_CLIP_INPUT+37(\t6)
	sb	\f2,SP_CLIP_INPUT+47(\t6)
	slt	$at,\v1,\v0
	beqz	$at,1f
	 move	\a3,\v1
	move	\a3,\v0
1:
	lw	\ot,SP_OT(\t6)
	lw	\col,8(\face)
	swl	\f3,SP_CLIP_INPUT+53(\t6)
	sb	\f3,SP_CLIP_INPUT+63(\t6)
	and	\v0,\f2,\f3
	or	\v1,\f2,\f3
	addu	\ot,\ot,\a0
	lw	\s_v0,8(\vert0)
	mtc2	\col,\GTE_RGBC
	and	\v0,\a1,\v0
	andi	\v0,\v0,0x1f
	bnez	\v0,$Ltquad_next_\index
	.if	\gouraud
	 or	\a2,\a2,\v1
	.else
	 or	\t0,\a2,\v1
	.endif
	lw	\a1,8(\t3)
	mtc2	\s_v0,\GTE_SXY2
	lui	\v0,0x800
	slt	$at,\a3,\f2
	beqz	$at,2f
	 and	\v0,\w1,\v0
	move	\a3,\f2
2:
	slt	$at,\a3,\f3
	lhu	\v1,SP_SECTOR_SHIFT(\t6)
	lw	\v0,SP_RENDER_MODE(\t6)
	lw	\a0,8(\t4)
	mtc2	\a1,\GTE_SXY0
	sw	\a1,SP_CLIP_INPUT+24(\t6)
	beqz	$at,3f
	 sra	\a3,\a3,19
	sra	\a3,\f3,19
3:
	srav	\a3,\a3,\v1
	lw	\v1,8(\t5)
	mtc2	\a0,\GTE_SXY1
	slti	\s5,\a3,4096
	bnez	\s5,4f
	 sll	\a3,\a3,2
	addiu	\a3,\zero,16380
4:
	c2	GTE_NCLIP
	lw	\v0_pos,0(\vert0)
	addu	\s5,\ot,\a3
	addiu	\v0,\zero,0
	mfc2	\area1,\GTE_MAC0
	mtc2	\v1,\GTE_SXYP
	subu	\area1,\zero,\area1
	addiu	\t1_neg,\area1,-1
	c2	GTE_NCLIP
	.if	\gouraud
	lw	\a1,12(\face)
	mtc2	\v0,\GTE_IR0
	sw	\s_v0,SP_CLIP_INPUT+8(\t6)
	sw	\a0,SP_CLIP_INPUT+40(\t6)
	sw	\v1,SP_CLIP_INPUT+56(\t6)
	mfc2	\area2,\GTE_MAC0
	lw	\a0,16(\face)
	c2	GTE_DPCS
	or	\v0,\area1,\area2
	andi	\flag20,\a2,0x20
	or	\v0,\v0,\flag20
	addiu	\flag20m,\flag20,-32
	lw	\v1,20(\face)
	beqz	\v0,$Ltquad_next_\index
	 addiu	\a2,\area2,-1
	mfc2	\col,\GTE_RGB2
	mtc2	\a1,\GTE_RGB0
	mtc2	\a0,\GTE_RGB1
	lw	\t3,0(\t3)
	mtc2	\v1,\GTE_RGB2
	and	\v0,\t1_neg,\a2
	and	\v0,\v0,\w0
	c2	GTE_DPCT
	and	\v0,\v0,\flag20m
	lw	\a1,SP_MIP(\t6)
	lw	\a2,0(\t4)
	lui	\a0,7
	bltz	\v0,$Ltquad_next_\index
	 ori	\a0,\a0,0xffe0
	sra	\mip_ptr,\w1,4
	and	\mip_ptr,\mip_ptr,\a0
	addu	\mip_ptr,\mip_ptr,\a1
	lw	\v0,0(\t5)
	lhu	\a1,12(\mip_ptr)
	sw	\v0_pos,SP_CLIP_INPUT(\t6)
	sw	\t3,SP_CLIP_INPUT+16(\t6)
	sw	\a2,SP_CLIP_INPUT+32(\t6)
	addu	\mip_area,\area1,\area2
	bgez	\mip_area,5f
	 sw	\v0,SP_CLIP_INPUT+48(\t6)
	subu	\mip_area,\zero,\mip_area
5:
	sltu	$at,\a1,\mip_area
	.else
	lw	\t7,0(\t3)
	mtc2	\v0,\GTE_IR0
	sw	\s_v0,SP_CLIP_INPUT+8(\t6)
	sw	\a0,SP_CLIP_INPUT+40(\t6)
	sw	\v1,SP_CLIP_INPUT+56(\t6)
	mfc2	\area2,\GTE_MAC0
	lw	\t3,0(\t4)
	c2	GTE_DPCS
	or	\v0,\area1,\area2
	andi	\flag20,\t0,0x20
	or	\v0,\v0,\flag20
	addiu	\flag20m,\flag20,-32
	lw	\t2,0(\t5)
	beqz	\v0,$Ltquad_next_\index
	 addiu	\v1,\area2,-1
	mfc2	\col,\GTE_RGB2
	and	\v0,\t1_neg,\v1
	and	\v0,\v0,\w0
	and	\v0,\v0,\flag20m
	lw	\a0,SP_MIP(\t6)
	lui	\v1,7
	bltz	\v0,$Ltquad_next_\index
	 ori	\v1,\v1,0xffe0
	sra	\mip_ptr,\w1,4
	and	\mip_ptr,\mip_ptr,\v1
	addu	\mip_ptr,\mip_ptr,\a0
	lhu	\a0,12(\mip_ptr)
	sw	\v0_pos,SP_CLIP_INPUT(\t6)
	sw	\t7,SP_CLIP_INPUT+16(\t6)
	sw	\t3,SP_CLIP_INPUT+32(\t6)
	addu	\mip_area,\area1,\area2
	bgez	\mip_area,5f
	 sw	\t2,SP_CLIP_INPUT+48(\t6)
	subu	\mip_area,\zero,\mip_area
5:
	sltu	$at,\a0,\mip_area
	.endif
	bnez	$at,6f
	 nop
	addi	\mip_ptr,\mip_ptr,16
6:
	lw	\tex0,0(\mip_ptr)
	lw	\tex1,4(\mip_ptr)
	lw	\tex2,8(\mip_ptr)
	beqz	\flag20,$Ltquad_area_check_\index
	 nop
	bgez	\w0,$Ltquad_rescale_\index
	 nop
	quad_backface_cull \t6,$Ltquad_next_\index
	 nop
$Ltquad_rescale_\index:
	rescale_verts \t6,1,\vert0,\t3,\t4,\t5,$Ltquad_subdiv_\index
$Ltquad_push_even_\index:
	sw	\t1,0(\t5)
	sw	\t2,4(\t5)
	sw	\t3,8(\t5)
	j	$Ltquad_midpoints_\index
	 sw	\t0,12(\t5)
$Ltquad_area_check_\index:
	lw	\v0,SP_QUAD_AREA(\t6)
	nop
	slt	\v0,\v0,\mip_area
	beqz	\v0,$Ltquad_emit_\index
	 nop
$Ltquad_subdiv_\index:
	sw	\out,SP_PRIM_OUT(\t6)
	sw	\face,SP_SAVE_FACE(\t6)
	sw	\s5,SP_CLIP_BUCKET(\t6)
	.if	\gouraud
	sw	\col,SP_CLIP_CODE(\t6)
	mfc2	\a1,\GTE_RGB0
	sll	\col,\col,8
	swl	\col,SP_CLIP_INPUT+14(\t6)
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
	swl	\tex0,SP_CLIP_TEX+1(\t6)
	srl	\v0,\tex2,16
	sh	\tex0,SP_CLIP_INPUT+6(\t6)
	sh	\tex1,SP_CLIP_INPUT+22(\t6)
	sh	\tex2,SP_CLIP_INPUT+38(\t6)
	sh	\v0,SP_CLIP_INPUT+54(\t6)
	begin_clipped_split 1,\t7,\t5,\len
$Ltquad_midpoints_\index:
	project_clipped_midpoints 1,\gouraud,\t7,\t5,\t4,\s0
	draw_clipped_edges 1,\gouraud,\t7,\t5,\s0,\t4,\t3,\s1,\t2,\step
	lw	\v1,SP_PRIM_OUT(\t7)
	lw	\v0,SP_PRIM_LIMIT(\t7)
	lw	\a0,SP_SUBDIV_FIRST(\t7)
	sltu	\v0,\v0,\v1
	beqz	\v0,$Ltquad_child_start_\index
	 addiu	\a3,\zero,3
	j	$Ltquad_after_subdiv_\index
	 sw	\a0,SP_PRIM_OUT(\t7)
$Ltquad_child_start_\index:
	addiu	\v0,\a3,-1
$Ltquad_child_body_\index:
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
	andi	\v0,\v0,0x1f
	bnez	\v0,$Ltquad_child_dec_\index
	 or	\v0,\a2,\a1
	or	\v0,\v0,\v1
	or	\v0,\v0,\a0
	andi	\v0,\v0,0x20
	bnez	\v0,$Ltquad_child_recurse_\index
	 addiu	\v0,\t7,SP_SUBDIV_LAST_FRAME
	lw	\a2,SP_PRIM_OUT(\t7)
	lwc2	\GTE_SXY0,8(\t2)
	lwc2	\GTE_SXY1,8(\t1)
	lwc2	\GTE_SXY2,8(\t3)
	swc2	\GTE_SXY0,8+\step(\a2)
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
	sw	\v1,12+\step(\a2)
	lwr	\v0,6(\t0)
	sw	\a0,12+3*\step(\a2)
	sw	\v0,12+2*\step(\a2)
	mfc2	\v0,\GTE_MAC0
	.if	\gouraud
	lhu	\v1,SP_SUBDIV_MAX_AREA(\t7)
	subu	\v0,\a1,\v0
	bgez	\v0,7f
	 swc2	\GTE_SXY0,32(\a2)
	subu	\v0,\zero,\v0
7:
	sltu	\v0,\v1,\v0
	swc2	\GTE_SXY2,44(\a2)
	bnez	\v0,$Ltquad_child_recurse_\index
	 addiu	\v0,\t7,SP_SUBDIV_LAST_FRAME
	lbu	\v1,SP_CLIP_CODE+3(\t7)
	addiu	\v0,\a2,52
	lui	\a0,0x7400
	subu	\v0,\v0,\a0
	sw	\v0,0(\a2)
	sb	\v1,7(\a2)
	.else
	swc2	\GTE_SXY0,24(\a2)
	subu	\v0,\a1,\v0
	bgez	\v0,7f
	 swc2	\GTE_SXY2,32(\a2)
	subu	\v0,\zero,\v0
7:
	sltu	\v0,\t4,\v0
	bnez	\v0,$Ltquad_child_recurse_\index
	 addiu	\v0,\t7,SP_SUBDIV_LAST_FRAME
	.endif
	sw	\a2,SP_SUBDIV_LAST(\t7)
	addiu	\a2,\a2,40+12*\gouraud
	sw	\a2,SP_PRIM_OUT(\t7)
	j	$Ltquad_child_loop_\index
	 addiu	\a3,\a3,-1
$Ltquad_child_recurse_\index:
	.if	\gouraud
	beq	\t5,\v0,$Ltquad_child_dec_\index
	 sll	\v0,\a3,6
	lbu	\a0,31(\t5)
	nop
	andi	\v1,\a0,0x3f
	or	\a0,\v1,\v0
	sb	\a0,31(\t5)
	beqz	\a0,$Ltquad_push_even_\index
	 addiu	\t5,\t5,SP_SUBDIV_FRAME_SIZE
	.else
	beq	\t5,\v0,$Ltquad_child_dec_\index
	 andi	\a0,\a3,1
	sb	\a3,28(\t5)
	beqz	\a0,$Ltquad_push_even_\index
	 addiu	\t5,\t5,SP_SUBDIV_FRAME_SIZE
	.endif
	sw	\t0,0(\t5)
	sw	\t1,4(\t5)
	sw	\t2,8(\t5)
	j	$Ltquad_midpoints_\index
	 sw	\t3,12(\t5)
$Ltquad_child_dec_\index:
	addiu	\a3,\a3,-1
$Ltquad_child_loop_\index:
	bgez	\a3,$Ltquad_child_body_\index
	 addiu	\v0,\a3,-1
	addiu	\v0,\t7,SP_SUBDIV_STACK
	beq	\t5,\v0,$Ltquad_finish_\index
	 nop
	.if	\gouraud
	lbu	\a3,-65(\t5)
	addiu	\t5,\t5,-SP_SUBDIV_FRAME_SIZE
	j	$Ltquad_child_dec_\index
	 srl	\a3,\a3,6
	.else
	lbu	\a3,-68(\t5)
	j	$Ltquad_child_dec_\index
	 addiu	\t5,\t5,-SP_SUBDIV_FRAME_SIZE
	.endif
$Ltquad_finish_\index:
	finish_split \t7,$Ltquad_after_subdiv_\index
$Ltquad_after_subdiv_\index:
	lw	\out,SP_PRIM_OUT(\t6)
	lw	\v0,SP_PRIM_LIMIT(\t6)
	lw	\face,SP_SAVE_FACE(\t6)
	sltu	\v0,\out,\v0
	bnez	\v0,$Ltquad_next_\index
	 nop
	j	\next
	 sw	\out,SP_PRIM_OUT(\t6)
$Ltquad_emit_\index:
	lw	\v0,SP_PRIM_LIMIT(\t6)
	lwl	\v1,2(\s5)
	.if	\gouraud
	sw	\col,4(\out)
	sltu	\a0,\v0,\out
	sw	\tex0,12(\out)
	sw	\tex1,24(\out)
	sw	\tex2,48(\out)
	swl	\tex2,37(\out)
	swc2	\GTE_RGB0,16(\out)
	swc2	\GTE_RGB1,40(\out)
	swc2	\GTE_RGB2,28(\out)
	lui	\v0,\len<<8
	swc2	\GTE_SXY0,44(\out)
	lw	\a1,SP_CLIP_INPUT+24(\t6)
	swc2	\GTE_SXY1,8(\out)
	srl	\v1,\v1,8
	sw	\a1,20(\out)
	or	\v1,\v1,\v0
	swc2	\GTE_SXY2,32(\out)
	.else
	swc2	\GTE_RGB2,4(\out)
	sltu	\a0,\v0,\out
	sw	\tex0,12(\out)
	sw	\tex1,20(\out)
	sw	\tex2,36(\out)
	swl	\tex2,29(\out)
	lui	\v0,\len<<8
	swc2	\GTE_SXY0,32(\out)
	lw	\a1,SP_CLIP_INPUT+24(\t6)
	swc2	\GTE_SXY1,8(\out)
	srl	\v1,\v1,8
	sw	\a1,16(\out)
	or	\v1,\v1,\v0
	swc2	\GTE_SXY2,24(\out)
	.endif
	sll	\v0,\out,8
	sw	\v1,0(\out)
	addiu	\out,\out,4*(\len+1)
	bnez	\a0,$Ltquad_end_\index
	 swl	\v0,2(\s5)
$Ltquad_next_\index:
	lw	\v0,SP_SAVE_END(\t6)
	addiu	\face,\face,\stride
	bne	\face,\v0,$Ltquad_loop_\index
	 nop
$Ltquad_end_\index:
	sw	\out,SP_PRIM_OUT(\t6)
	.endm

/* race_render_clipped_sector_part(const void *sector_part)
 *   In:        $a0 = track sector geometry part header (vertex table ptr
 *                        @ +0; F3..GT4 stream ptrs @ +4..+32; u32 vert_count
 *                        @ +44; u16 counts @ +48..+62); Scratchpad camera,
 *                        frustum, OT, prim, sector depth-shift (SP_SECTOR_SHIFT=154),
 *                        and COP2 RT/TR/LLM/LCM/fog state loaded by caller
 *   Out:       updates Scratchpad SP_PRIM_OUT (104) and links clipped/subdivided
 *              sector primitives into SP_OT (100)
 *   Clobbers:  $at, $v0-$v1, $a0-$a3, $t0-$t9, hi/lo; Scratchpad SP_VERT_CACHE (112) and clip/
 *              subdivision/mip workspace (156..944); COP2 RT reset to Q12
 *              identity (4096), TR zeroed, COP2 data V0-V1/RGBC/IR0-IR3/
 *              SXY0-SXYP/RGB0-RGB2/MAC0-MAC3/LZCS/LZCR and ctrl FLAG
 *   Preserves: $s0-$s7, $gp, $sp, $fp, $ra */
	.globl	race_render_clipped_sector_part
	.ent	race_render_clipped_sector_part
race_render_clipped_sector_part:
	addiu	$sp,$sp,-8264
	sw	\s6,8248($sp)
	move	\s6,\a0
	sw	\ra,8256($sp)
	sw	\s7,8252($sp)
	sw	\s5,8244($sp)
	sw	\s4,8240($sp)
	sw	\s3,8236($sp)
	sw	\s2,8232($sp)
	sw	\s1,8228($sp)
	sw	\s0,8224($sp)
	lw	\v0,44(\s6)
	nop
	beqz	\v0,$Ldone
	 addiu	\a3,$sp,16
	lw	\t2,0(\s6)
	addiu	\v0,$sp,32
	lui	$at,SP_BASE_HI
	sw	\v0,SP_VERT_CACHE($at)
	lw	\v0,44(\s6)
	addiu	\s1,\zero,1
	sll	\v0,\v0,3
	addu	\v0,\t2,\v0
	addiu	\s0,\v0,8
	lwc2	\GTE_VXY0,0(\t2)
	lwc2	\GTE_VZ0,4(\t2)
	lw	\t5,12(\t2)
	c2	GTE_RTPS
$Lproject:
	bgez	\t0,1f
	 sh	\t0,0(\a3)
	subu	\t0,\zero,\t0
1:
	bgez	\v1,2f
	 move	\v0,\t0
	ori	\a1,\a1,2
2:
	bgez	\t1,3f
	 sh	\t1,2(\a3)
	subu	\t1,\zero,\t1
3:
	bgez	\t4,4f
	 or	\v0,\v0,\t1
	ori	\a1,\a1,4
4:
	bgez	\a2,5f
	 sh	\a2,6(\a3)
	subu	\a2,\zero,\a2
5:
	bgez	\a0,6f
	 or	\v0,\v0,\a2
	ori	\a1,\a1,8
6:
	bgez	\t3,7f
	 sw	\v0,12(\a3)
	ori	\a1,\a1,0x10
7:
	bgez	\t7,8f
	 sw	\t6,8(\a3)
	ori	\a1,\a1,0x20
8:
	mfc2	\t0,\GTE_IR1
	mfc2	\t1,\GTE_IR2
	mfc2	\a2,\GTE_IR3
	cfc2	\t7,\GTE_FLAG
	mfc2	\t6,\GTE_SXY2
	c2	GTE_MVMVA_LLM_IR_SF1
	andi	\v0,\t0,0xffff
	lw	\a0,8(\t2)
	sll	\v1,\t1,16
	or	\v0,\v0,\v1
	mtc2	\v0,\GTE_VXY1
	mtc2	\a2,\GTE_VZ1
	mfc2	\v1,\GTE_IR1
	mfc2	\t4,\GTE_IR2
	c2	GTE_MVMVA_LCM_V1_SF1
	sh	\a1,4(\a3)
	mtc2	\a0,\GTE_VXY0
	mtc2	\t5,\GTE_VZ0
	addiu	\t2,\t2,8
	addiu	\a3,\a3,16
	lw	\t5,12(\t2)
	mfc2	\a0,\GTE_IR1
	mfc2	\t3,\GTE_IR2
	c2	GTE_RTPS
	bne	\t2,\s0,$Lproject
	 slt	\a1,\a2,\s1
	ctc2	\zero,\GTE_TRX
	ctc2	\zero,\GTE_TRY
	ctc2	\zero,\GTE_TRZ
	addiu	$at,\zero,4096
	ctc2	$at,\GTE_RT11_RT12
	ctc2	\zero,\GTE_RT13_RT21
	ctc2	$at,\GTE_RT22_RT23
	ctc2	\zero,\GTE_RT31_RT32
	ctc2	$at,\GTE_RT33
	plain_triangles 0,0,\t4,\a3,\a2,\a1,\t0,\t3,12,4,clip_and_emit_polygon,$Lf4
$Lf4:
	plain_quads 1,0,\s3,\s2,\t8,\t2,\t3,\t4,\t5,\t1,\t6,\t0,\v1,\v0,12,5,clip_and_emit_polygon,$Lg3
$Lg3:
	plain_triangles 2,1,\t3,\t0,\a3,\a2,\a1,\t4,20,6,ClipAndSubmitGouraudPolygon,$Lg4
$Lg4:
	plain_quads 3,1,\s2,\s3,\t6,\t1,\t4,\t5,\t3,\t0,\t2,\t8,\v0,\v1,24,8,ClipAndSubmitGouraudPolygon,$Lft3
$Lft3:
	textured_triangles 4,0,\t4,\t3,\s3,\t7,\a3,\a2,\t0,\t2,\t5,\t6,\t1,\t2,\s1,\s2,\t5,\t6,\a2,\a3,\v1,\v0,12,7,8,$Lft4
$Lft4:
	textured_quads 5,0,\v1,\t9,\s1,\s4,\s0,\t2,\t1,\t7,\t8,\t0,\s2,\s3,\a1,\a2,\a3,\a0,\t1,\t1,\t7,\t0,\v0,\v1,12,9,8,$Lgt3
$Lgt3:
	textured_triangles 6,1,\t5,\t2,\s4,\t6,\t0,\a3,\a2,\t3,\t4,\t7,\t3,\s1,\s2,\s3,\t6,\t4,\a3,\t0,\v0,\v1,20,9,12,$Lgt4
$Lgt4:
	textured_quads 7,1,\a0,\s2,\t8,\s3,\t7,\t1,\t0,\t2,\s0,\s1,\t9,\s4,\a3,\t0,\t2,\t1,\s0,\t0,\s0,\a3,\v1,\a0,24,12,12,$Ldone
$Ldone:
	lw	\ra,8256($sp)
	lw	\s7,8252($sp)
	lw	\s6,8248($sp)
	lw	\s5,8244($sp)
	lw	\s4,8240($sp)
	lw	\s3,8236($sp)
	lw	\s2,8232($sp)
	lw	\s1,8228($sp)
	lw	\s0,8224($sp)
	jr	\ra
	 addiu	$sp,$sp,8264
	.end	race_render_clipped_sector_part
	.endm

	render_with_registers
