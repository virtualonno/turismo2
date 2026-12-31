/* Hand-written COP2/GTE Scratchpad (0x1f800000) unclipped track sector
 * renderer. Renders eight primitive passes in order (F3, F4, G3, G4, FT3,
 * FT4, GT3, GT4) with GTE depth-cued lighting via DPCS/DPCT, mip-level
 * selection, and 6-level affine midpoint subdivision with T-junction seam
 * fillers in Scratchpad 0x1f8000e8..0x1f800387. */

	.text
	.set	noreorder
	.set	noat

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
	.macro	render_with_registers zero=$0,v0=$2,v1=$3,a0=$4,a1=$5,a2=$6,a3=$7,t0=$8,t1=$9,t2=$10,t3=$11,t4=$12,t5=$13,t6=$14,t7=$15,s0=$16,s1=$17,s2=$18,s3=$19,s4=$20,s5=$21,s6=$22,s7=$23,t8=$24,t9=$25,ra=$31,GTE_VXY0=$0,GTE_VZ0=$1,GTE_VXY1=$2,GTE_VZ1=$3,GTE_VXY2=$4,GTE_VZ2=$5,GTE_RGBC=$6,GTE_IR0=$8,GTE_SXY0=$12,GTE_SXY1=$13,GTE_SXY2=$14,GTE_SZ1=$17,GTE_SZ2=$18,GTE_SZ3=$19,GTE_RGB0=$20,GTE_RGB1=$21,GTE_RGB2=$22,GTE_MAC0=$24,GTE_FLAG=$31

	.macro	project_tri base,face
	lw	\v1,SP_VERT_CACHE(\base)
	lw	\t0,0(\face)
	lw	\t4,4(\face)
	sll	\v0,\t0,3
	andi	\v0,\v0,0xff8
	addu	\v0,\v0,\v1
	lw	\a2,0(\v0)
	lw	\a3,4(\v0)
	sra	\v0,\t0,6
	andi	\v0,\v0,0xff8
	addu	\v0,\v0,\v1
	lw	\a0,0(\v0)
	lw	\a1,4(\v0)
	sra	\v0,\t0,15
	andi	\v0,\v0,0xff8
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
	.endm

	.macro	clip_tri base,face,gouraud,ot,z,shift,bucket,area,test,skip
	lw	\v1,8(\face)
	.if	\gouraud
	lw	\a0,12(\face)
	lw	\a1,16(\face)
	.endif
	lw	\ot,SP_OT(\base)
	srl	\v0,\t0,21
	andi	\v0,\v0,0xc0
	addu	\ot,\ot,\v0
	mtc2	\v1,\GTE_RGBC
	.if	\gouraud
	mtc2	\v1,\GTE_RGB0
	mtc2	\a0,\GTE_RGB1
	mtc2	\a1,\GTE_RGB2
	.endif
	cfc2	\a3,\GTE_FLAG
	mfc2	\v0,\GTE_SZ1
	mfc2	\z,\GTE_SZ2
	mfc2	\v1,\GTE_SZ3
	c2	GTE_NCLIP
	slt	$at,\v0,\v1
	beqz	$at,1f
	 lhu	\shift,SP_SECTOR_SHIFT(\base)
	move	\v0,\v1
1:
	slt	$at,\v0,\z
	beqz	$at,2f
	 sra	\v0,\v0,3
	sra	\v0,\z,3
2:
	srav	\v0,\v0,\shift
	slti	\bucket,\v0,4096
	bnez	\bucket,3f
	 sll	\v0,\v0,2
	addiu	\v0,\zero,16380
3:
	addu	\bucket,\ot,\v0
	mfc2	\area,\GTE_MAC0
	nop
	bltz	\a3,\skip
	 and	\test,\area,\t0
	beqz	\area,\skip
	 nop
	bltz	\test,\skip
	 nop
	lw	\v0,SP_RENDER_MODE(\base)
	lui	\v0,0x800
	and	\v0,\t4,\v0
	addiu	\v0,\zero,0
	mtc2	\v0,\GTE_IR0
	.if	\gouraud
	c2	GTE_DPCT
	.else
	c2	GTE_DPCS
	.endif
	.endm

	.macro	begin_split frame,base,quad,len
	lui	\v1,SP_BASE_HI
	ori	\v1,\v1,SP_CLIP_INPUT
	lui	\frame,SP_BASE_HI
	move	\base,\frame
	lw	\v0,SP_PRIM_OUT(\base)
	ori	\frame,\frame,SP_SUBDIV_STACK
	sw	\v1,0(\frame)
	lui	\v1,SP_BASE_HI
	ori	\v1,\v1,SP_CLIP_INPUT+16
	sw	\v1,4(\frame)
	lui	\v1,SP_BASE_HI
	ori	\v1,\v1,SP_CLIP_INPUT+32
	sw	\v1,8(\frame)
	.if	\quad
	lui	\v1,SP_BASE_HI
	ori	\v1,\v1,SP_CLIP_INPUT+48
	sw	\v1,12(\frame)
	.endif
	sw	\v0,SP_SUBDIV_FIRST(\base)
	sw	\v0,SP_SUBDIV_LAST(\base)
	sll	\v0,\v0,8
	swl	\v0,SP_SUBDIV_TAG+2(\base)
	addiu	\s7,\zero,\len
	sb	\s7,SP_SUBDIV_TAG+3(\base)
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

	.macro	quad_midpoints load,store,field,frame,mid
	\load	\a2,\field(\t0)
	\load	\v1,\field(\t1)
	\load	\a1,\field(\t2)
	addu	\a3,\a2,\v1
	sra	\v0,\a3,1
	\store	\v0,16+\field(\mid)
	\load	\a0,\field(\t3)
	addu	\v0,\v1,\a1
	sra	\v0,\v0,1
	\store	\v0,32+\field(\mid)
	addu	\v1,\a1,\a0
	sra	\v0,\v1,1
	\store	\v0,48+\field(\mid)
	addu	\v0,\a0,\a2
	sra	\v0,\v0,1
	\store	\v0,64+\field(\mid)
	addu	\v0,\a3,\v1
	sra	\v0,\v0,2
	.if	\field
	\store	\v0,\field(\mid)
	.else
	\store	\v0,16(\frame)
	.endif
	.endm

	.macro	even_rgb rgb
	lui	$at,0xfe
	ori	$at,$at,0xfefe
	and	\rgb,\rgb,$at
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

	.macro	quad_colors mid
	lw	\a2,12(\t0)
	lw	\v0,12(\t1)
	even_rgb \a2
	lw	\v1,12(\t2)
	even_rgb \v0
	addu	\a1,\a2,\v0
	sra	\a1,\a1,1
	sw	\a1,28(\mid)
	lw	\a0,12(\t3)
	even_rgb \v1
	addu	\v0,\v0,\v1
	sra	\v0,\v0,1
	sw	\v0,44(\mid)
	even_rgb \a0
	addu	\v1,\v1,\a0
	sra	\v1,\v1,1
	sw	\v1,60(\mid)
	even_rgb \a1
	addu	\v0,\a0,\a2
	sra	\v0,\v0,1
	sw	\v0,76(\mid)
	even_rgb \v1
	addu	\v0,\a1,\v1
	sra	\v0,\v0,1
	sw	\v0,12(\mid)
	.endm

	.macro	project_midpoints quad,gouraud,frame,mid,screen,end
	addiu	\mid,\frame,16
	.if	\quad
	lw	\t0,0(\frame)
	lw	\t1,4(\frame)
	lw	\t2,8(\frame)
	lw	\t3,12(\frame)
	quad_midpoints lh,sh,0,\frame,\mid
	quad_midpoints lh,sh,2,\frame,\mid
	quad_midpoints lh,sh,4,\frame,\mid
	.if	\gouraud
	quad_colors \mid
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
	quad_midpoints lbu,sb,6,\frame,\mid
	quad_midpoints lbu,sb,7,\frame,\mid
	.else
	tri_midpoints lbu,sb,6
	tri_midpoints lbu,sb,7
	.endif
	addiu	\screen,\frame,24
1:
	.if	\quad*\gouraud
	jal	gpu_dma_sync
	 nop
	.else
	cfc2	\v0,\GTE_FLAG
	.endif
	lwc2	\GTE_VXY0,8(\screen)
	lwc2	\GTE_VZ0,12(\screen)
	swc2	\GTE_SXY2,0(\screen)
	c2	GTE_RTPS
	addiu	\mid,\mid,16
	bne	\mid,\end,1b
	 addiu	\screen,\screen,16
	.endm

	.macro	clip_child p,q,r,out,step
	lwc2	\GTE_SXY0,8(\p)
	lwc2	\GTE_SXY1,8(\q)
	lwc2	\GTE_SXY2,8(\r)
	swc2	\GTE_SXY0,8(\out)
	swc2	\GTE_SXY1,8+\step(\out)
	c2	GTE_NCLIP
	.endm

	.macro	draw_edges quad,gouraud,base,frame,out,color,clut,page,tag,index,prev,mid,last,link,step,offset,tmp
	lw	\out,SP_PRIM_OUT(\base)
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
	addiu	\a0,\zero,3
	addiu	\prev,\a0,-1
$Ledge_\quad\gouraud:
	andi	\index,\prev,3
	sll	\a0,\a0,2
	addu	\a0,\frame,\a0
	.else
	addiu	\index,\zero,2
	addiu	\prev,\frame,8
$Ledge_\quad\gouraud:
	bnez	\index,1f
	 addiu	\offset,\index,-1
	addiu	\offset,\zero,2
1:
	.endif
	sll	\tmp,\offset,4
	addiu	\tmp,\tmp,16+16*\quad
	addu	\mid,\frame,\tmp
	.if	\quad
	sll	\offset,\offset,2
	addu	\offset,\frame,\offset
	lw	\a0,0(\a0)
	lw	\last,0(\offset)
	.else
	sll	\v0,\offset,2
	addu	\v0,\frame,\v0
	lw	\a0,0(\prev)
	lw	\last,0(\v0)
	.endif
	addiu	\link,\out,32+8*\gouraud
	clip_child \a0,\mid,\last,\out,\step
	lwr	\clut,6(\a0)
	lwr	\page,6(\mid)
	sw	\clut,12(\out)
	lwr	\v0,6(\last)
	sw	\page,12+\step(\out)
	subu	\link,\link,\tag
	sw	\v0,12+2*\step(\out)
	sw	\link,0(\out)
	mfc2	\v0,\GTE_MAC0
	.if	\gouraud
	lw	\a0,12(\a0)
	beqz	\v0,2f
	 swc2	\GTE_SXY2,32(\out)
	lw	\v1,12(\mid)
	sw	\a0,4(\out)
	lw	\v0,12(\last)
	sw	\v1,16(\out)
	sw	\v0,28(\out)
	sb	\color,7(\out)
	.else
	swc2	\GTE_SXY2,24(\out)
	.if	\quad
	sw	\color,4(\out)
	beqz	\v0,2f
	 move	\a0,\prev
	.else
	beqz	\v0,2f
	 sw	\color,4(\out)
	.endif
	.endif
	sw	\out,SP_SUBDIV_LAST(\base)
	addiu	\out,\out,32+8*\gouraud
	.if	\quad
	.if	\gouraud
2:
	move	\a0,\prev
	.else
	move	\a0,\prev
2:
	.endif
	sw	\out,SP_PRIM_OUT(\base)
	bgez	\a0,$Ledge_\quad\gouraud
	 addiu	\prev,\a0,-1
	.else
2:
	addiu	\prev,\prev,-4
	addiu	\index,\index,-1
	bgez	\index,$Ledge_\quad\gouraud
	 sw	\out,SP_PRIM_OUT(\base)
	.endif
	.endm

	.macro	check_split base,index,children,exit
	lw	\v1,SP_PRIM_OUT(\base)
	lw	\v0,SP_PRIM_LIMIT(\base)
	lw	\a0,SP_SUBDIV_FIRST(\base)
	sltu	\v0,\v0,\v1
	beqz	\v0,\children
	 addiu	\index,\zero,3
	j	\exit
	 sw	\a0,SP_PRIM_OUT(\base)
	.endm

	.macro	finish_split gouraud,base,frame,index,resume,exit
	addiu	\v0,\base,SP_SUBDIV_STACK
	beq	\frame,\v0,1f
	 nop
	.if	\gouraud
	lbu	\index,31-SP_SUBDIV_FRAME_SIZE(\frame)
	addiu	\frame,\frame,-SP_SUBDIV_FRAME_SIZE
	j	\resume
	 srl	\index,\index,6
	.else
	lbu	\index,28-SP_SUBDIV_FRAME_SIZE(\frame)
	j	\resume
	 addiu	\frame,\frame,-SP_SUBDIV_FRAME_SIZE
	.endif
1:
	lw	\a2,SP_PRIM_OUT(\base)
	lw	\v0,SP_PRIM_LIMIT(\base)
	lw	\v1,SP_SUBDIV_FIRST(\base)
	sltu	\v0,\v0,\a2
	beqz	\v0,2f
	 nop
	j	\exit
	 sw	\v1,SP_PRIM_OUT(\base)
2:
	lw	\a0,SP_CLIP_BUCKET(\base)
	beq	\a2,\v1,\exit
	 sll	\a1,\v1,8
	lw	\v1,SP_SUBDIV_LAST(\base)
	lwl	\v0,2(\a0)
	swl	\a1,2(\a0)
	swl	\v0,2(\v1)
	.endm

	.macro	split_tri gouraud,base,len,step
	begin_split \t2,\base,0,\len
$Lsplit_tri_tri_\gouraud:
	project_midpoints 0,\gouraud,\t2,\t1,\v1,\t3
	.if	\gouraud
	draw_edges 0,1,\base,\t2,\a1,\s0,\t4,\t3,\t7,\a2,\t1,\t0,\a3,\v1,12,\v1,\v0
	.else
	draw_edges 0,0,\base,\t2,\a2,\t7,\t3,\t1,\t5,\a3,\t0,\v1,\v0,\a1,8,\v0,\v1
	.endif
	check_split \base,\a2,$Lchildren_tri_\gouraud,$Lexit_tri_\gouraud
$Lchildren_tri_\gouraud:
	addiu	\v0,\zero,3
$Lchild_tri_\gouraud:
	bne	\a2,\v0,$Lcorner_tri_\gouraud
	 sll	\v0,\a2,2
	addiu	\t3,\t2,16
	addiu	\t1,\t2,32
	j	$Lemit_tri_\gouraud
	 addiu	\t0,\t2,48
$Lcorner_tri_\gouraud:
	addu	\v0,\t2,\v0
	lw	\t3,0(\v0)
	sll	\v0,\a2,4
	addiu	\v0,\v0,16
	addu	\t1,\t2,\v0
	beqz	\a2,1f
	 addiu	\v1,\t2,16
	addiu	\v0,\a2,-1
	sll	\v0,\v0,4
	j	2f
	 addu	\v0,\v1,\v0
1:
	addiu	\v0,\t2,48
2:
	move	\t0,\v0
$Lemit_tri_\gouraud:
	lw	\a0,SP_PRIM_OUT(\base)
	clip_child \t3,\t1,\t0,\a0,\step
	.if	\gouraud
	addiu	\a3,\a0,40
	lui	\v1,0x7700
	lhu	\t4,SP_SUBDIV_MAX_AREA(\base)
	lwl	\v0,SP_CLIP_TEX+1(\base)
	lwr	\v0,6(\t3)
	lw	\a1,SP_CLIP_TEX(\base)
	lwr	\a1,6(\t1)
	sw	\v0,12(\a0)
	mfc2	\v0,\GTE_MAC0
	swc2	\GTE_SXY2,32(\a0)
	bgez	\v0,3f
	 subu	\a3,\a3,\v1
	subu	\v0,\zero,\v0
3:
	sltu	\v0,\t4,\v0
	sw	\a3,0(\a0)
	.else
	lw	\t5,SP_CLIP_CODE(\base)
	addiu	\v0,\a0,32
	lui	\v1,0x7900
	subu	\v0,\v0,\v1
	sw	\v0,0(\a0)
	lhu	\a3,SP_SUBDIV_MAX_AREA(\base)
	lwl	\a1,SP_CLIP_TEX+1(\base)
	lwr	\a1,6(\t3)
	mfc2	\v0,\GTE_MAC0
	lw	\v1,SP_CLIP_TEX(\base)
	bgez	\v0,3f
	 swc2	\GTE_SXY2,24(\a0)
	subu	\v0,\zero,\v0
3:
	sltu	\v0,\a3,\v0
	sw	\t5,4(\a0)
	.endif
	beqz	\v0,$Laccept_tri_\gouraud
	 addiu	\v0,\base,SP_SUBDIV_LAST_FRAME
	beq	\t2,\v0,$Lresume_tri_\gouraud
	.if	\gouraud
	 sll	\v0,\a2,6
	lbu	\v1,31(\t2)
	nop
	andi	\v1,\v1,0x3f
	or	\v1,\v1,\v0
	sb	\v1,31(\t2)
	.else
	 nop
	sb	\a2,28(\t2)
	.endif
	addiu	\t2,\t2,SP_SUBDIV_FRAME_SIZE
	sw	\t3,0(\t2)
	sw	\t1,4(\t2)
	j	$Lsplit_tri_tri_\gouraud
	 sw	\t0,8(\t2)
$Laccept_tri_\gouraud:
	.if	\gouraud
	lwr	\v0,6(\t0)
	sw	\a1,24(\a0)
	lw	\v1,12(\t3)
	sw	\v0,36(\a0)
	lw	\v0,12(\t1)
	sw	\v1,4(\a0)
	lw	\v1,12(\t0)
	sw	\v0,16(\a0)
	lbu	\v0,SP_CLIP_CODE+3(\base)
	sw	\v1,28(\a0)
	sb	\v0,7(\a0)
	.else
	lwr	\v1,6(\t1)
	sw	\a1,12(\a0)
	lwr	\v0,6(\t0)
	sw	\v1,20(\a0)
	sw	\v0,28(\a0)
	.endif
	sw	\a0,SP_SUBDIV_LAST(\base)
	addiu	\a0,\a0,4+4*\len
	sw	\a0,SP_PRIM_OUT(\base)
$Lresume_tri_\gouraud:
	addiu	\a2,\a2,-1
	bgez	\a2,$Lchild_tri_\gouraud
	 addiu	\v0,\zero,3
	finish_split \gouraud,\base,\t2,\a2,$Lresume_tri_\gouraud,$Lexit_tri_\gouraud
$Lexit_tri_\gouraud:
	.endm

	.macro	select_mip ptr,limit,area
	sltu	$at,\limit,\area
	bnez	$at,1f
	 nop
	addi	\ptr,\ptr,16
1:
	.endm

	.macro	texture_tri gouraud,len,next,done
	lw	\a0,SP_MIP(\t6)
	lui	\v1,7
	ori	\v1,\v1,0xffe0
	sra	\v0,\t4,4
	and	\v0,\v0,\v1
	addu	\v0,\v0,\a0
	lhu	\v1,12(\v0)
	nop
	select_mip \v0,\v1,\a1
	lw	\a2,0(\v0)
	lw	\a3,4(\v0)
	lw	\t0,8(\v0)
	lw	\v0,SP_TRI_AREA(\t6)
	bgez	\a1,1f
	 subu	\v1,\v0,\a1
	addu	\v1,\v0,\a1
1:
	bgez	\v1,$Lsmall_tri_\gouraud
	 nop
	sw	\t1,SP_PRIM_OUT(\t6)
	sw	\t3,SP_SAVE_FACE(\t6)
	sw	\t2,SP_CLIP_BUCKET(\t6)
	sw	\a3,SP_CLIP_TEX(\t6)
	swl	\a2,SP_CLIP_TEX+1(\t6)
	swc2	\GTE_VXY0,SP_CLIP_INPUT(\t6)
	swc2	\GTE_VZ0,SP_CLIP_INPUT+4(\t6)
	swc2	\GTE_VXY2,SP_CLIP_INPUT+16(\t6)
	swc2	\GTE_VZ2,SP_CLIP_INPUT+20(\t6)
	swc2	\GTE_VXY1,SP_CLIP_INPUT+32(\t6)
	swc2	\GTE_VZ1,SP_CLIP_INPUT+36(\t6)
	sh	\a2,SP_CLIP_INPUT+6(\t6)
	sh	\a3,SP_CLIP_INPUT+22(\t6)
	sh	\t0,SP_CLIP_INPUT+38(\t6)
	swc2	\GTE_SXY0,SP_CLIP_INPUT+8(\t6)
	swc2	\GTE_SXY2,SP_CLIP_INPUT+24(\t6)
	swc2	\GTE_SXY1,SP_CLIP_INPUT+40(\t6)
	swc2	\GTE_RGB2,SP_CLIP_CODE(\t6)
	.if	\gouraud
	swc2	\GTE_RGB2,SP_CLIP_INPUT+12(\t6)
	swc2	\GTE_RGB0,SP_CLIP_INPUT+28(\t6)
	swc2	\GTE_RGB1,SP_CLIP_INPUT+44(\t6)
	split_tri 1,\t5,\len,12
	.else
	split_tri 0,\t4,\len,8
	.endif
	lw	\t1,SP_PRIM_OUT(\t6)
	lw	\a0,SP_PRIM_LIMIT(\t6)
	lw	\t3,SP_SAVE_FACE(\t6)
	sltu	\v0,\t1,\a0
	bnez	\v0,\next
	 nop
	j	\done
	 sw	\t1,SP_PRIM_OUT(\t6)
$Lsmall_tri_\gouraud:
	.endm

	.macro	triangles index,gouraud,textured,base,face,end,bucket,area,test,limit,link,len,step,done
	lui	\base,SP_BASE_HI
	lhu	\v1,48+2*\index(\t9)
	lw	\face,4+4*\index(\t9)
	sll	\v0,\v1,1+\gouraud
	addu	\v0,\v0,\v1
	sll	\v0,\v0,2
	beqz	\v1,\done
	 addu	\end,\face,\v0
	.if	\textured
	lhu	\v0,SP_TRI_AREA(\base)
	nop
	sh	\v0,SP_SUBDIV_MAX_AREA(\base)
	.endif
	lw	\t1,SP_PRIM_OUT(\base)
$Ltri_\index:
	project_tri \base,\face
	.if	\gouraud
	clip_tri \base,\face,1,\a2,\a1,\a0,\bucket,\area,\test,$Lnext_tri_\index
	.else
	clip_tri \base,\face,0,\a0,\a2,\a1,\bucket,\area,\test,$Lnext_tri_\index
	.endif
	.if	\textured
	texture_tri \gouraud,\len,$Lnext_tri_\index,\done
	.endif
	lw	\limit,SP_PRIM_LIMIT(\base)
	lwl	\link,2(\bucket)
	.if	\gouraud
	swc2	\GTE_RGB0,4(\t1)
	swc2	\GTE_RGB1,4+\step(\t1)
	swc2	\GTE_RGB2,4+2*\step(\t1)
	.else
	swc2	\GTE_RGB2,4(\t1)
	.endif
	.if	\textured
	sw	\a2,12(\t1)
	sw	\a3,12+\step(\t1)
	sw	\t0,12+2*\step(\t1)
	.endif
	sll	\v0,\t1,8
	swl	\v0,2(\bucket)
	swc2	\GTE_SXY0,8(\t1)
	swc2	\GTE_SXY1,8+2*\step(\t1)
	swc2	\GTE_SXY2,8+\step(\t1)
	addiu	\v0,\zero,\len
	sb	\v0,3(\t1)
	sltu	\v0,\limit,\t1
	swl	\link,2(\t1)
	bnez	\v0,$Lend_tri_\index
	 addiu	\t1,\t1,4+4*\len
$Lnext_tri_\index:
	addiu	\face,\face,12+8*\gouraud
	bne	\face,\end,$Ltri_\index
	 nop
$Lend_tri_\index:
	sw	\t1,SP_PRIM_OUT(\base)
	.endm

	.macro	project_quad textured,base,verts,ot,flags,ext,xy0,z0,xy1,z1,xy2,p2,area,mask,stride,skip,loop
	lw	\verts,SP_VERT_CACHE(\base)
	lw	\a1,0(\t4)
	lw	\a0,4(\t4)
	sll	\v0,\a1,3
	andi	\v0,\v0,0xff8
	addu	\v0,\v0,\verts
	lw	\xy0,0(\v0)
	lw	\z0,4(\v0)
	sra	\v0,\a1,6
	andi	\v0,\v0,0xff8
	addu	\v0,\v0,\verts
	lw	\xy1,0(\v0)
	lw	\z1,4(\v0)
	sra	\p2,\a1,15
	andi	\p2,\p2,0xff8
	addu	\p2,\p2,\verts
	lw	\xy2,0(\p2)
	sw	\a1,SP_NEXT_FACE(\base)
	sw	\a0,SP_NEXT_FACE+4(\base)
\loop:
	.if	\textured
	lw	\verts,SP_VERT_CACHE(\base)
	.endif
	lw	\ot,SP_OT(\base)
	lw	\flags,SP_NEXT_FACE(\base)
	lw	\ext,SP_NEXT_FACE+4(\base)
	lw	\v0,4(\p2)
	.if	\textured
	sw	\xy1,SP_CLIP_INPUT+16(\base)
	sw	\z1,SP_CLIP_INPUT+20(\base)
	.endif
	mtc2	\xy0,\GTE_VXY2
	mtc2	\z0,\GTE_VZ2
	mtc2	\xy1,\GTE_VXY0
	mtc2	\z1,\GTE_VZ0
	mtc2	\xy2,\GTE_VXY1
	mtc2	\v0,\GTE_VZ1
	lw	\a1,\stride(\t4)
	c2	GTE_RTPT
	lui	\v0,0x800
	and	\v0,\ext,\v0
	sll	\v0,\ext,3
	andi	\v0,\v0,0xff8
	lw	\a0,4+\stride(\t4)
	sw	\a1,SP_NEXT_FACE(\base)
	addu	\v0,\v0,\verts
	sll	\v1,\a1,3
	andi	\v1,\v1,0xff8
	addu	\v1,\v1,\verts
	lw	\a2,0(\v0)
	sw	\a0,SP_NEXT_FACE+4(\base)
	sra	\a0,\a1,6
	andi	\a0,\a0,0xff8
	addu	\a0,\a0,\verts
	sra	\p2,\a1,15
	lw	\v0,4(\v0)
	cfc2	\t0,\GTE_FLAG
	swc2	\GTE_SXY0,SP_CLIP_INPUT+24(\base)
	mfc2	\a1,\GTE_SZ1
	mfc2	\a3,\GTE_SZ2
	mfc2	\t1,\GTE_SZ3
	lw	\xy0,0(\v1)
	c2	GTE_NCLIP
	mtc2	\a2,\GTE_VXY0
	mtc2	\v0,\GTE_VZ0
	andi	\p2,\p2,0xff8
	addu	\p2,\p2,\verts
	lw	\z0,4(\v1)
	slt	$at,\t1,\a1
	mfc2	\area,\GTE_MAC0
	c2	GTE_RTPS
	beqz	$at,1f
	 subu	\area,\zero,\area
	move	\t1,\a1
1:
	lw	\xy1,0(\a0)
	slt	$at,\t1,\a3
	beqz	$at,2f
	 srl	\v0,\flags,21
	move	\t1,\a3
2:
	andi	\v0,\v0,0xc0
	addu	\ot,\ot,\v0
	lw	\z1,4(\a0)
	.if	\textured
	lui	\mask,7
	ori	\mask,\mask,0xffe0
	.endif
	cfc2	\v0,\GTE_FLAG
	mfc2	\v1,\GTE_SZ3
	c2	GTE_NCLIP
	lw	\xy2,0(\p2)
	or	\v0,\t0,\v0
	bltz	\v0,\skip
	 slt	$at,\t1,\v1
	beqz	$at,3f
	 sra	\t1,\t1,3
	sra	\t1,\v1,3
3:
	.endm

	.macro	clip_quad base,ot,flags,area,prev,rgb,bucket,skip,gouraud,second,third,textured=0,mip=0,total=0
	.if	\textured
	lw	\mip,SP_MIP(\base)
	.endif
	lw	\rgb,8(\t4)
	mfc2	\v0,\GTE_MAC0
	addiu	\prev,\area,-1
	.if	\textured
	addu	\total,\area,\v0
	.endif
	or	\v1,\area,\v0
	beqz	\v1,\skip
	 addiu	\v0,\v0,-1
	lhu	\v1,SP_SECTOR_SHIFT(\base)
	.if	\gouraud
	lw	\second,12(\t4)
	.endif
	mtc2	\rgb,\GTE_RGBC
	and	\v0,\prev,\v0
	and	\v0,\v0,\flags
	srav	\t1,\t1,\v1
	bltz	\v0,\skip
	 slti	\bucket,\t1,4096
	.if	\gouraud
	lw	\third,16(\t4)
	.endif
	bnez	\bucket,1f
	 sll	\t1,\t1,2
	addiu	\t1,\zero,16380
1:
	addu	\bucket,\ot,\t1
	.endm

	.macro	shade_quad gouraud,rgb,second,third,textured=0,uv=0
	.if	\gouraud
	lw	\v0,20(\t4)
	.endif
	.if	\textured
	lw	\uv,4(\a0)
	lw	\v1,8(\a0)
	.endif
	mfc2	\rgb,\GTE_RGB2
	.if	\gouraud
	mtc2	\second,\GTE_RGB0
	mtc2	\third,\GTE_RGB1
	mtc2	\v0,\GTE_RGB2
	nop
	nop
	c2	GTE_DPCT
	.endif
	.endm

	.macro	link_quad base,out,bucket,limit,rgb,gouraud,len,step,done
	lw	\limit,SP_PRIM_LIMIT(\base)
	sw	\rgb,4(\out)
	.if	\gouraud
	swc2	\GTE_RGB0,4+\step(\out)
	swc2	\GTE_RGB1,4+3*\step(\out)
	swc2	\GTE_RGB2,4+2*\step(\out)
	.endif
	lw	\v1,SP_CLIP_INPUT+24(\base)
	lwl	\v0,2(\bucket)
	swc2	\GTE_SXY1,8(\out)
	sw	\v1,8+\step(\out)
	swc2	\GTE_SXY2,8+2*\step(\out)
	swc2	\GTE_SXY0,8+3*\step(\out)
	lui	\v1,256*\len
	srl	\v0,\v0,8
	or	\v0,\v0,\v1
	sw	\v0,0(\out)
	sll	\v0,\out,8
	swl	\v0,2(\bucket)
	sltu	\v0,\limit,\out
	bnez	\v0,\done
	 addiu	\out,\out,4+4*\len
	.endm

	.macro	plain_quads index,gouraud,out,end,ot,flags,stride,len,step,done
	lhu	\v1,48+2*\index(\t9)
	lw	\t4,4+4*\index(\t9)
	beqz	\v1,\done
	 lui	\t5,SP_BASE_HI
	sll	\v0,\v1,1
	addu	\v0,\v0,\v1
	sll	\v0,\v0,2+\gouraud
	addu	\end,\t4,\v0
	lw	\out,SP_PRIM_OUT(\t5)
	.if	\gouraud
	project_quad 0,\t5,\t7,\ot,\flags,\v1,\s5,\s4,\s3,\s2,\s1,\t3,\a2,0,\stride,$Lnext_quad_\index,$Lquad_\index
	.else
	project_quad 0,\t5,\t6,\ot,\flags,\v1,\s4,\s3,\s2,\s0,\a3,\t2,\a2,0,\stride,$Lnext_quad_\index,$Lquad_\index
	.endif
	clip_quad \t5,\ot,\flags,\a2,\a0,\a1,\a2,$Lnext_quad_\index,\gouraud,\a3,\v1
	lw	\v0,SP_RENDER_MODE(\t5)
	addiu	\v0,\zero,0
	mtc2	\v0,\GTE_IR0
	c2	GTE_DPCS
	shade_quad \gouraud,\a1,\a3,\v1
	link_quad \t5,\out,\a2,\a0,\a1,\gouraud,\len,\step,$Lend_quad_\index
$Lnext_quad_\index:
	addiu	\t4,\t4,\stride
	bne	\t4,\end,$Lquad_\index
	 nop
$Lend_quad_\index:
	sw	\out,SP_PRIM_OUT(\t5)
	.endm

	.macro	split_quad gouraud,base,frame,mid,screen,end,len,step
	begin_split \frame,\base,1,\len
$Lsplit_quad_quad_\gouraud:
	project_midpoints 1,\gouraud,\frame,\mid,\screen,\end
	.if	\gouraud
	draw_edges 1,1,\base,\frame,\a1,\t3,\t1,\t0,\t4,\v1,\t2,\a3,\a2,\v1,12,\v1,\v0
	.else
	draw_edges 1,0,\base,\frame,\a2,\t2,\t1,\a3,\t3,\v0,\t0,\v1,\v0,\a1,8,\v0,\v1
	.endif
	check_split \base,\a3,$Lchildren_quad_\gouraud,$Lexit_quad_\gouraud
$Lpush_quad_\gouraud:
	sw	\t2,0(\frame)
	sw	\t1,4(\frame)
	sw	\t3,8(\frame)
	j	$Lsplit_quad_quad_\gouraud
	 sw	\t0,12(\frame)
$Lchildren_quad_\gouraud:
	addiu	\v0,\a3,-1
$Lchild_quad_\gouraud:
	andi	\a0,\v0,3
	sll	\v0,\a3,2
	addu	\v0,\frame,\v0
	lw	\t2,0(\v0)
	sll	\v0,\a3,4
	addiu	\v0,\v0,32
	addu	\t1,\frame,\v0
	addiu	\t3,\frame,16
	sll	\v0,\a0,4
	addiu	\v0,\v0,32
	addu	\t0,\frame,\v0
	lw	\a2,SP_PRIM_OUT(\base)
	lwc2	\GTE_SXY0,8(\t1)
	lwc2	\GTE_SXY1,8(\t2)
	lwc2	\GTE_SXY2,8(\t3)
	swc2	\GTE_SXY0,8+\step(\a2)
	swc2	\GTE_SXY1,8(\a2)
	c2	GTE_NCLIP
	.if	\gouraud
	lw	\v0,12(\t2)
	lw	\v1,12(\t1)
	sw	\v0,4(\a2)
	lw	\a0,12(\t3)
	sw	\v1,16(\a2)
	lw	\v0,12(\t0)
	sw	\a0,28(\a2)
	sw	\v0,40(\a2)
	.else
	lw	\v1,SP_CLIP_CODE(\base)
	addiu	\v0,\a2,40
	lui	\a0,0x7700
	subu	\v0,\v0,\a0
	sw	\v0,0(\a2)
	sw	\v1,4(\a2)
	lhu	\t4,SP_SUBDIV_MAX_AREA(\base)
	.endif
	mfc2	\a1,\GTE_MAC0
	lwc2	\GTE_SXY0,8(\t0)
	lwl	\v0,SP_CLIP_TEX+1(\base)
	lw	\v1,SP_CLIP_TEX(\base)
	c2	GTE_NCLIP
	lwr	\v0,6(\t2)
	lwr	\v1,6(\t1)
	sw	\v0,12(\a2)
	lwr	\a0,6(\t3)
	sw	\v1,12+\step(\a2)
	lwr	\v0,6(\t0)
	sw	\a0,12+3*\step(\a2)
	sw	\v0,12+2*\step(\a2)
	mfc2	\v0,\GTE_MAC0
	.if	\gouraud
	lhu	\v1,SP_SUBDIV_MAX_AREA(\base)
	subu	\v0,\a1,\v0
	bgez	\v0,1f
	 swc2	\GTE_SXY0,32(\a2)
	subu	\v0,\zero,\v0
1:
	sltu	\v0,\v1,\v0
	swc2	\GTE_SXY2,44(\a2)
	.else
	swc2	\GTE_SXY0,24(\a2)
	subu	\v0,\a1,\v0
	bgez	\v0,1f
	 swc2	\GTE_SXY2,32(\a2)
	subu	\v0,\zero,\v0
1:
	sltu	\v0,\t4,\v0
	.endif
	bnez	\v0,$Ldescend_quad_\gouraud
	 addiu	\v0,\base,SP_SUBDIV_LAST_FRAME
	.if	\gouraud
	lbu	\v1,SP_CLIP_CODE+3(\base)
	addiu	\v0,\a2,52
	lui	\a0,0x7400
	subu	\v0,\v0,\a0
	sw	\v0,0(\a2)
	sb	\v1,7(\a2)
	.endif
	sw	\a2,SP_SUBDIV_LAST(\base)
	addiu	\a2,\a2,4+4*\len
	sw	\a2,SP_PRIM_OUT(\base)
	j	$Lmore_quad_\gouraud
	 addiu	\a3,\a3,-1
$Ldescend_quad_\gouraud:
	beq	\frame,\v0,$Lresume_quad_\gouraud
	.if	\gouraud
	 sll	\v0,\a3,6
	lbu	\a0,31(\frame)
	nop
	andi	\v1,\a0,0x3f
	or	\a0,\v1,\v0
	sb	\a0,31(\frame)
	.else
	 andi	\a0,\a3,1
	sb	\a3,28(\frame)
	.endif
	beqz	\a0,$Lpush_quad_\gouraud
	 addiu	\frame,\frame,SP_SUBDIV_FRAME_SIZE
	sw	\t0,0(\frame)
	sw	\t2,4(\frame)
	sw	\t1,8(\frame)
	j	$Lsplit_quad_quad_\gouraud
	 sw	\t3,12(\frame)
$Lresume_quad_\gouraud:
	addiu	\a3,\a3,-1
$Lmore_quad_\gouraud:
	bgez	\a3,$Lchild_quad_\gouraud
	 addiu	\v0,\a3,-1
	finish_split \gouraud,\base,\frame,\a3,$Lresume_quad_\gouraud,$Lexit_quad_\gouraud
$Lexit_quad_\gouraud:
	.endm

	.macro	textured_quads index,gouraud,count,base,flags,xy0,z0,xy1,p2,mask,mip,area,bucket,uv,rgb,limit,len,step,stride,done
	lhu	\count,48+2*\index(\t9)
	lw	\t4,4+4*\index(\t9)
	beqz	\count,\done
	 lui	\base,SP_BASE_HI
	sll	\v0,\count,1
	addu	\v0,\v0,\count
	sll	\v0,\v0,2+\gouraud
	lhu	\v1,SP_QUAD_AREA(\base)
	addu	\v0,\t4,\v0
	sh	\v1,SP_SUBDIV_MAX_AREA(\base)
	sw	\v0,SP_SAVE_END(\base)
	lw	\t2,SP_PRIM_OUT(\base)
	.if	\gouraud
	project_quad 1,\base,\t3,\s2,\flags,\s1,\xy0,\z0,\xy1,\t5,\s0,\p2,\a2,\mask,\stride,$Lnext_quad_\index,$Lquad_\index
	clip_quad \base,\s2,\flags,\a2,\a0,\rgb,\bucket,$Lnext_quad_\index,1,\s3,\t6,1,\mip,\area
	.else
	project_quad 1,\base,\t3,\s2,\flags,\s1,\xy0,\z0,\xy1,\t5,\s0,\p2,\t3,\mask,\stride,$Lnext_quad_\index,$Lquad_\index
	clip_quad \base,\s2,\flags,\t3,\a1,\rgb,\bucket,$Lnext_quad_\index,0,0,0,1,\mip,\area
	.endif
	sra	\a0,\s1,4
	and	\a0,\a0,\mask
	bgez	\area,1f
	 addu	\a0,\a0,\mip
	subu	\area,\zero,\area
1:
	lw	\v0,SP_RENDER_MODE(\base)
	lhu	\v0,12(\a0)
	addiu	\v1,\zero,0
	select_mip \a0,\v0,\area
	lw	\mip,0(\a0)
	mtc2	\v1,\GTE_IR0
	sw	\xy0,SP_PREFETCH(\base)
	sw	\z0,SP_PREFETCH+4(\base)
	c2	GTE_DPCS
	shade_quad \gouraud,\rgb,\s3,\t6,1,\uv
	lw	\v0,SP_QUAD_AREA(\base)
	nop
	slt	\v0,\v0,\area
	beqz	\v0,$Lsmall_quad_\index
	 nop
	sw	\xy1,SP_PREFETCH+8(\base)
	sw	\t5,SP_PREFETCH+12(\base)
	sw	\s0,SP_PREFETCH+16(\base)
	sw	\t2,SP_PRIM_OUT(\base)
	sw	\t4,SP_SAVE_FACE(\base)
	sw	\bucket,SP_CLIP_BUCKET(\base)
	.if	\gouraud
	sw	\rgb,SP_CLIP_CODE(\base)
	.else
	swc2	\GTE_RGB2,SP_CLIP_CODE(\base)
	.endif
	swc2	\GTE_VXY2,SP_CLIP_INPUT(\base)
	swc2	\GTE_VZ2,SP_CLIP_INPUT+4(\base)
	swc2	\GTE_VXY1,SP_CLIP_INPUT+32(\base)
	swc2	\GTE_VZ1,SP_CLIP_INPUT+36(\base)
	swc2	\GTE_VXY0,SP_CLIP_INPUT+48(\base)
	swc2	\GTE_VZ0,SP_CLIP_INPUT+52(\base)
	swc2	\GTE_SXY1,SP_CLIP_INPUT+8(\base)
	swc2	\GTE_SXY0,SP_CLIP_INPUT+40(\base)
	swc2	\GTE_SXY2,SP_CLIP_INPUT+56(\base)
	sw	\uv,SP_CLIP_TEX(\base)
	swl	\mip,SP_CLIP_TEX+1(\base)
	srl	\v0,\v1,16
	sh	\mip,SP_CLIP_INPUT+6(\base)
	sh	\uv,SP_CLIP_INPUT+22(\base)
	sh	\v1,SP_CLIP_INPUT+38(\base)
	sh	\v0,SP_CLIP_INPUT+54(\base)
	.if	\gouraud
	sw	\rgb,SP_CLIP_INPUT+12(\base)
	swc2	\GTE_RGB0,SP_CLIP_INPUT+28(\base)
	swc2	\GTE_RGB1,SP_CLIP_INPUT+44(\base)
	swc2	\GTE_RGB2,SP_CLIP_INPUT+60(\base)
	split_quad 1,\s3,\s2,\s1,\s0,\s5,\len,\step
	.else
	split_quad 0,\t6,\t5,\t4,\v1,\s0,\len,\step
	.endif
	lw	\t2,SP_PRIM_OUT(\base)
	lw	\limit,SP_PRIM_LIMIT(\base)
	lw	\t4,SP_SAVE_FACE(\base)
	lw	\xy0,SP_PREFETCH(\base)
	lw	\z0,SP_PREFETCH+4(\base)
	lw	\xy1,SP_PREFETCH+8(\base)
	lw	\t5,SP_PREFETCH+12(\base)
	lw	\s0,SP_PREFETCH+16(\base)
	sltu	\v0,\t2,\limit
	bnez	\v0,$Lnext_quad_\index
	 nop
	j	\done
	 sw	\t2,SP_PRIM_OUT(\base)
$Lsmall_quad_\index:
	sw	\mip,12(\t2)
	sw	\uv,12+\step(\t2)
	sw	\v1,12+3*\step(\t2)
	swl	\v1,13+2*\step(\t2)
	link_quad \base,\t2,\bucket,\limit,\rgb,\gouraud,\len,\step,$Lend_quad_\index
$Lnext_quad_\index:
	lw	\v0,SP_SAVE_END(\base)
	addiu	\t4,\t4,\stride
	bne	\t4,\v0,$Lquad_\index
	 nop
$Lend_quad_\index:
	sw	\t2,SP_PRIM_OUT(\base)
	.endm

/* race_render_unclipped_sector_part(const void *sector_part)
 *   In:        $a0 = track sector geometry part header (vertex table ptr
 *                        @ +0; F3..GT4 stream ptrs @ +4..+32; u16 counts
 *                        @ +48..+62); Scratchpad camera, OT, prim, sector
 *                        depth-shift (SP_SECTOR_SHIFT=154), and COP2 RT/TR/fog state
 *                        loaded by caller
 *   Out:       updates Scratchpad SP_PRIM_OUT (104) and links unclipped/subdivided
 *              sector primitives into SP_OT (100)
 *   Clobbers:  $at, $v0-$v1, $a0-$a3, $t0-$t9; Scratchpad SP_VERT_CACHE (112) and subdivision/mip/
 *              prefetch workspace (156..968); COP2 data V0-V2/RGBC/IR0/
 *              SXY0-SXY2/SZ1-SZ3/RGB0-RGB2/MAC0 and ctrl FLAG (calls
 *              gpu_dma_sync during GT4 midpoint subdivision)
 *   Preserves: $s0-$s7, $gp, $sp, $fp, $ra */
	.globl	race_render_unclipped_sector_part
	.ent	race_render_unclipped_sector_part
race_render_unclipped_sector_part:
	addiu	$sp,$sp,-56
	move	\t9,\a0
	sw	\ra,48($sp)
	sw	\s7,44($sp)
	sw	\s6,40($sp)
	sw	\s5,36($sp)
	sw	\s4,32($sp)
	sw	\s3,28($sp)
	sw	\s2,24($sp)
	sw	\s1,20($sp)
	sw	\s0,16($sp)
	lw	\v0,0(\t9)
	lui	$at,SP_BASE_HI
	sw	\v0,SP_VERT_CACHE($at)
	triangles 0,0,0,\t3,\t2,\t5,\a1,\v0,\v1,\v1,\a0,4,4,$Lf4
$Lf4:
	plain_quads 1,0,\t3,\s5,\t7,\s1,12,5,4,$Lg3
$Lg3:
	triangles 2,1,0,\t3,\t2,\t5,\a1,\v0,\v1,\v1,\a0,6,8,$Lg4
$Lg4:
	plain_quads 3,1,\t2,\s6,\t6,\s0,24,8,8,$Lft3
$Lft3:
	triangles 4,0,1,\t6,\t3,\s0,\t2,\a1,\v0,\a0,\v1,7,8,$Lft4
$Lft4:
	textured_quads 5,0,\v1,\t7,\s6,\s5,\s4,\t6,\t8,\s3,\a3,\a2,\t0,\a1,\a0,\a1,9,8,12,$Lgt3
$Lgt3:
	triangles 6,1,1,\t6,\t3,\s1,\t2,\a1,\v0,\a0,\v1,9,12,$Lgt4
$Lgt4:
	textured_quads 7,1,\a0,\s4,\t6,\t9,\s5,\t7,\s6,\t8,\t0,\a1,\t3,\a2,\a3,\a0,12,12,24,$Ldone
$Ldone:
	lw	\ra,48($sp)
	lw	\s7,44($sp)
	lw	\s6,40($sp)
	lw	\s5,36($sp)
	lw	\s4,32($sp)
	lw	\s3,28($sp)
	lw	\s2,24($sp)
	lw	\s1,20($sp)
	lw	\s0,16($sp)
	jr	\ra
	 addiu	$sp,$sp,56
	.end	race_render_unclipped_sector_part
	.endm

	render_with_registers
