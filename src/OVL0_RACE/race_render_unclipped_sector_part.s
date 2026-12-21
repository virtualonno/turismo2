/* Hand-written COP2/GTE Scratchpad (0x1f800000) unclipped track sector
 * renderer. Renders eight primitive passes in order (F3, F4, G3, G4, FT3,
 * FT4, GT3, GT4) with GTE depth-cued lighting via DPCS/DPCT, mip-level
 * selection, and 6-level affine midpoint subdivision with T-junction seam
 * fillers in Scratchpad 0x1f8000e8..0x1f800387.
 *
 * Uses numeric GPRs ($0-$31, $sp) and numeric COP2 registers ($0-$31);
 * COP2 $0 (VXY0 / RT11_RT12) is distinct from GPR $0 (zero). */

	.text
	.set	noreorder
	.set	noat

/* GTE COP2 command encodings (c2 <imm25>). */
	.equ	GTE_RTPS,		0x180001	/* cmd=0x01 sf=1 lm=0: single-vertex perspective */
	.equ	GTE_RTPT,		0x280030	/* cmd=0x30 sf=1 lm=0: triple-vertex perspective */
	.equ	GTE_NCLIP,		0x1400006	/* cmd=0x06 sf=0 lm=0: 2D normal-clip cross product */
	.equ	GTE_DPCS,		0x780010	/* cmd=0x10 sf=1 lm=0: single-color depth cue */
	.equ	GTE_DPCT,		0xf8002a	/* cmd=0x2a sf=1 lm=0: triple-color depth cue */

	.equ	Scratch,0x1f80
	.equ	Ot,100
	.equ	Out,104
	.equ	Limit,108
	.equ	Vertices,112
	.equ	Shift,154
	.equ	Bucket,156
	.equ	Color,160
	.equ	Texture,164
	.equ	Input,168
	.equ	Stack,232
	.equ	FrameSize,96
	.equ	LastFrame,Stack+6*FrameSize
	.equ	First,904
	.equ	Last,908
	.equ	Tag,912
	.equ	MaxArea,916
	.equ	TriArea,920
	.equ	QuadArea,924
	.equ	Mip,928
	.equ	Mode,932
	.equ	Current,936
	.equ	EndFace,940
	.equ	NextFace,944
	.equ	Prefetch,952

	.macro	project_tri base,face
	lw	$3,Vertices(\base)
	lw	$8,0(\face)
	lw	$12,4(\face)
	sll	$2,$8,3
	andi	$2,$2,0xff8
	addu	$2,$2,$3
	lw	$6,0($2)
	lw	$7,4($2)
	sra	$2,$8,6
	andi	$2,$2,0xff8
	addu	$2,$2,$3
	lw	$4,0($2)
	lw	$5,4($2)
	sra	$2,$8,15
	andi	$2,$2,0xff8
	addu	$2,$2,$3
	lw	$3,0($2)
	lw	$2,4($2)
	mtc2	$6,$0
	mtc2	$7,$1
	mtc2	$4,$4
	mtc2	$5,$5
	mtc2	$3,$2
	mtc2	$2,$3
	c2	GTE_RTPT
	.endm

	.macro	clip_tri base,face,gouraud,ot,z,shift,bucket,area,test,skip
	lw	$3,8(\face)
	.if	\gouraud
	lw	$4,12(\face)
	lw	$5,16(\face)
	.endif
	lw	\ot,Ot(\base)
	srl	$2,$8,21
	andi	$2,$2,0xc0
	addu	\ot,\ot,$2
	mtc2	$3,$6
	.if	\gouraud
	mtc2	$3,$20
	mtc2	$4,$21
	mtc2	$5,$22
	.endif
	cfc2	$7,$31
	mfc2	$2,$17
	mfc2	\z,$18
	mfc2	$3,$19
	c2	GTE_NCLIP
	slt	$1,$2,$3
	beqz	$1,1f
	 lhu	\shift,Shift(\base)
	move	$2,$3
1:
	slt	$1,$2,\z
	beqz	$1,2f
	 sra	$2,$2,3
	sra	$2,\z,3
2:
	srav	$2,$2,\shift
	slti	\bucket,$2,4096
	bnez	\bucket,3f
	 sll	$2,$2,2
	addiu	$2,$0,16380
3:
	addu	\bucket,\ot,$2
	mfc2	\area,$24
	nop
	bltz	$7,\skip
	 and	\test,\area,$8
	beqz	\area,\skip
	 nop
	bltz	\test,\skip
	 nop
	lw	$2,Mode(\base)
	lui	$2,0x800
	and	$2,$12,$2
	addiu	$2,$0,0
	mtc2	$2,$8
	.if	\gouraud
	c2	GTE_DPCT
	.else
	c2	GTE_DPCS
	.endif
	.endm

	.macro	begin_split frame,base,quad,len
	lui	$3,Scratch
	ori	$3,$3,Input
	lui	\frame,Scratch
	move	\base,\frame
	lw	$2,Out(\base)
	ori	\frame,\frame,Stack
	sw	$3,0(\frame)
	lui	$3,Scratch
	ori	$3,$3,Input+16
	sw	$3,4(\frame)
	lui	$3,Scratch
	ori	$3,$3,Input+32
	sw	$3,8(\frame)
	.if	\quad
	lui	$3,Scratch
	ori	$3,$3,Input+48
	sw	$3,12(\frame)
	.endif
	sw	$2,First(\base)
	sw	$2,Last(\base)
	sll	$2,$2,8
	swl	$2,Tag+2(\base)
	addiu	$23,$0,\len
	sb	$23,Tag+3(\base)
	.endm

	.macro	tri_midpoints load,store,field
	\load	$5,\field($6)
	\load	$3,\field($7)
	\load	$4,\field($8)
	addu	$2,$5,$3
	sra	$2,$2,1
	.if	\field
	\store	$2,\field($9)
	.else
	\store	$2,16($10)
	.endif
	addu	$2,$3,$4
	sra	$2,$2,1
	\store	$2,16+\field($9)
	addu	$2,$4,$5
	sra	$2,$2,1
	\store	$2,32+\field($9)
	.endm

	.macro	quad_midpoints load,store,field,frame,mid
	\load	$6,\field($8)
	\load	$3,\field($9)
	\load	$5,\field($10)
	addu	$7,$6,$3
	sra	$2,$7,1
	\store	$2,16+\field(\mid)
	\load	$4,\field($11)
	addu	$2,$3,$5
	sra	$2,$2,1
	\store	$2,32+\field(\mid)
	addu	$3,$5,$4
	sra	$2,$3,1
	\store	$2,48+\field(\mid)
	addu	$2,$4,$6
	sra	$2,$2,1
	\store	$2,64+\field(\mid)
	addu	$2,$7,$3
	sra	$2,$2,2
	.if	\field
	\store	$2,\field(\mid)
	.else
	\store	$2,16(\frame)
	.endif
	.endm

	.macro	even_rgb rgb
	lui	$1,0xfe
	ori	$1,$1,0xfefe
	and	\rgb,\rgb,$1
	.endm

	.macro	tri_colors
	lw	$5,12($6)
	lw	$3,12($7)
	even_rgb $5
	lw	$4,12($8)
	even_rgb $3
	addu	$2,$5,$3
	sra	$2,$2,1
	sw	$2,12($9)
	even_rgb $4
	addu	$2,$3,$4
	sra	$2,$2,1
	sw	$2,28($9)
	addu	$2,$4,$5
	sra	$2,$2,1
	sw	$2,44($9)
	.endm

	.macro	quad_colors mid
	lw	$6,12($8)
	lw	$2,12($9)
	even_rgb $6
	lw	$3,12($10)
	even_rgb $2
	addu	$5,$6,$2
	sra	$5,$5,1
	sw	$5,28(\mid)
	lw	$4,12($11)
	even_rgb $3
	addu	$2,$2,$3
	sra	$2,$2,1
	sw	$2,44(\mid)
	even_rgb $4
	addu	$3,$3,$4
	sra	$3,$3,1
	sw	$3,60(\mid)
	even_rgb $5
	addu	$2,$4,$6
	sra	$2,$2,1
	sw	$2,76(\mid)
	even_rgb $3
	addu	$2,$5,$3
	sra	$2,$2,1
	sw	$2,12(\mid)
	.endm

	.macro	project_midpoints quad,gouraud,frame,mid,screen,end
	addiu	\mid,\frame,16
	.if	\quad
	lw	$8,0(\frame)
	lw	$9,4(\frame)
	lw	$10,8(\frame)
	lw	$11,12(\frame)
	quad_midpoints lh,sh,0,\frame,\mid
	quad_midpoints lh,sh,2,\frame,\mid
	quad_midpoints lh,sh,4,\frame,\mid
	.if	\gouraud
	quad_colors \mid
	.endif
	.else
	lw	$6,0(\frame)
	lw	$7,4(\frame)
	lw	$8,8(\frame)
	tri_midpoints lh,sh,0
	tri_midpoints lh,sh,2
	tri_midpoints lh,sh,4
	.if	\gouraud
	tri_colors
	.endif
	.endif
	lwc2	$0,0(\mid)
	lwc2	$1,4(\mid)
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
	cfc2	$2,$31
	.endif
	lwc2	$0,8(\screen)
	lwc2	$1,12(\screen)
	swc2	$14,0(\screen)
	c2	GTE_RTPS
	addiu	\mid,\mid,16
	bne	\mid,\end,1b
	 addiu	\screen,\screen,16
	.endm

	.macro	clip_child p,q,r,out,step
	lwc2	$12,8(\p)
	lwc2	$13,8(\q)
	lwc2	$14,8(\r)
	swc2	$12,8(\out)
	swc2	$13,8+\step(\out)
	c2	GTE_NCLIP
	.endm

	.macro	draw_edges quad,gouraud,base,frame,out,color,clut,page,tag,index,prev,mid,last,link,step,offset,tmp
	lw	\out,Out(\base)
	.if	\gouraud
	lbu	\color,Color+3(\base)
	.else
	lw	\color,Color(\base)
	.endif
	lwl	\clut,Texture+1(\base)
	lw	\page,Texture(\base)
	lui	\tag,0x7900-0x200*\gouraud
	.if	\quad
	.if	\gouraud
	addiu	\color,\color,-8
	.else
	lui	$2,0xf800
	addu	\color,\color,$2
	.endif
	addiu	$4,$0,3
	addiu	\prev,$4,-1
$Ledge\@:
	andi	\index,\prev,3
	sll	$4,$4,2
	addu	$4,\frame,$4
	.else
	addiu	\index,$0,2
	addiu	\prev,\frame,8
$Ledge\@:
	bnez	\index,1f
	 addiu	\offset,\index,-1
	addiu	\offset,$0,2
1:
	.endif
	sll	\tmp,\offset,4
	addiu	\tmp,\tmp,16+16*\quad
	addu	\mid,\frame,\tmp
	.if	\quad
	sll	\offset,\offset,2
	addu	\offset,\frame,\offset
	lw	$4,0($4)
	lw	\last,0(\offset)
	.else
	sll	$2,\offset,2
	addu	$2,\frame,$2
	lw	$4,0(\prev)
	lw	\last,0($2)
	.endif
	addiu	\link,\out,32+8*\gouraud
	clip_child $4,\mid,\last,\out,\step
	lwr	\clut,6($4)
	lwr	\page,6(\mid)
	sw	\clut,12(\out)
	lwr	$2,6(\last)
	sw	\page,12+\step(\out)
	subu	\link,\link,\tag
	sw	$2,12+2*\step(\out)
	sw	\link,0(\out)
	mfc2	$2,$24
	.if	\gouraud
	lw	$4,12($4)
	beqz	$2,2f
	 swc2	$14,32(\out)
	lw	$3,12(\mid)
	sw	$4,4(\out)
	lw	$2,12(\last)
	sw	$3,16(\out)
	sw	$2,28(\out)
	sb	\color,7(\out)
	.else
	swc2	$14,24(\out)
	.if	\quad
	sw	\color,4(\out)
	beqz	$2,2f
	 move	$4,\prev
	.else
	beqz	$2,2f
	 sw	\color,4(\out)
	.endif
	.endif
	sw	\out,Last(\base)
	addiu	\out,\out,32+8*\gouraud
	.if	\quad
	.if	\gouraud
2:
	move	$4,\prev
	.else
	move	$4,\prev
2:
	.endif
	sw	\out,Out(\base)
	bgez	$4,$Ledge\@
	 addiu	\prev,$4,-1
	.else
2:
	addiu	\prev,\prev,-4
	addiu	\index,\index,-1
	bgez	\index,$Ledge\@
	 sw	\out,Out(\base)
	.endif
	.endm

	.macro	check_split base,index,children,exit
	lw	$3,Out(\base)
	lw	$2,Limit(\base)
	lw	$4,First(\base)
	sltu	$2,$2,$3
	beqz	$2,\children
	 addiu	\index,$0,3
	j	\exit
	 sw	$4,Out(\base)
	.endm

	.macro	finish_split gouraud,base,frame,index,resume,exit
	addiu	$2,\base,Stack
	beq	\frame,$2,1f
	 nop
	.if	\gouraud
	lbu	\index,31-FrameSize(\frame)
	addiu	\frame,\frame,-FrameSize
	j	\resume
	 srl	\index,\index,6
	.else
	lbu	\index,28-FrameSize(\frame)
	j	\resume
	 addiu	\frame,\frame,-FrameSize
	.endif
1:
	lw	$6,Out(\base)
	lw	$2,Limit(\base)
	lw	$3,First(\base)
	sltu	$2,$2,$6
	beqz	$2,2f
	 nop
	j	\exit
	 sw	$3,Out(\base)
2:
	lw	$4,Bucket(\base)
	beq	$6,$3,\exit
	 sll	$5,$3,8
	lw	$3,Last(\base)
	lwl	$2,2($4)
	swl	$5,2($4)
	swl	$2,2($3)
	.endm

	.macro	split_tri gouraud,base,len,step
	begin_split $10,\base,0,\len
$Lsplit_tri\@:
	project_midpoints 0,\gouraud,$10,$9,$3,$11
	.if	\gouraud
	draw_edges 0,1,\base,$10,$5,$16,$12,$11,$15,$6,$9,$8,$7,$3,12,$3,$2
	.else
	draw_edges 0,0,\base,$10,$6,$15,$11,$9,$13,$7,$8,$3,$2,$5,8,$2,$3
	.endif
	check_split \base,$6,$Lchildren\@,$Lexit\@
$Lchildren\@:
	addiu	$2,$0,3
$Lchild\@:
	bne	$6,$2,$Lcorner\@
	 sll	$2,$6,2
	addiu	$11,$10,16
	addiu	$9,$10,32
	j	$Lemit\@
	 addiu	$8,$10,48
$Lcorner\@:
	addu	$2,$10,$2
	lw	$11,0($2)
	sll	$2,$6,4
	addiu	$2,$2,16
	addu	$9,$10,$2
	beqz	$6,1f
	 addiu	$3,$10,16
	addiu	$2,$6,-1
	sll	$2,$2,4
	j	2f
	 addu	$2,$3,$2
1:
	addiu	$2,$10,48
2:
	move	$8,$2
$Lemit\@:
	lw	$4,Out(\base)
	clip_child $11,$9,$8,$4,\step
	.if	\gouraud
	addiu	$7,$4,40
	lui	$3,0x7700
	lhu	$12,MaxArea(\base)
	lwl	$2,Texture+1(\base)
	lwr	$2,6($11)
	lw	$5,Texture(\base)
	lwr	$5,6($9)
	sw	$2,12($4)
	mfc2	$2,$24
	swc2	$14,32($4)
	bgez	$2,3f
	 subu	$7,$7,$3
	subu	$2,$0,$2
3:
	sltu	$2,$12,$2
	sw	$7,0($4)
	.else
	lw	$13,Color(\base)
	addiu	$2,$4,32
	lui	$3,0x7900
	subu	$2,$2,$3
	sw	$2,0($4)
	lhu	$7,MaxArea(\base)
	lwl	$5,Texture+1(\base)
	lwr	$5,6($11)
	mfc2	$2,$24
	lw	$3,Texture(\base)
	bgez	$2,3f
	 swc2	$14,24($4)
	subu	$2,$0,$2
3:
	sltu	$2,$7,$2
	sw	$13,4($4)
	.endif
	beqz	$2,$Laccept\@
	 addiu	$2,\base,LastFrame
	beq	$10,$2,$Lresume\@
	.if	\gouraud
	 sll	$2,$6,6
	lbu	$3,31($10)
	nop
	andi	$3,$3,0x3f
	or	$3,$3,$2
	sb	$3,31($10)
	.else
	 nop
	sb	$6,28($10)
	.endif
	addiu	$10,$10,FrameSize
	sw	$11,0($10)
	sw	$9,4($10)
	j	$Lsplit_tri\@
	 sw	$8,8($10)
$Laccept\@:
	.if	\gouraud
	lwr	$2,6($8)
	sw	$5,24($4)
	lw	$3,12($11)
	sw	$2,36($4)
	lw	$2,12($9)
	sw	$3,4($4)
	lw	$3,12($8)
	sw	$2,16($4)
	lbu	$2,Color+3(\base)
	sw	$3,28($4)
	sb	$2,7($4)
	.else
	lwr	$3,6($9)
	sw	$5,12($4)
	lwr	$2,6($8)
	sw	$3,20($4)
	sw	$2,28($4)
	.endif
	sw	$4,Last(\base)
	addiu	$4,$4,4+4*\len
	sw	$4,Out(\base)
$Lresume\@:
	addiu	$6,$6,-1
	bgez	$6,$Lchild\@
	 addiu	$2,$0,3
	finish_split \gouraud,\base,$10,$6,$Lresume\@,$Lexit\@
$Lexit\@:
	.endm

	.macro	select_mip ptr,limit,area
	sltu	$1,\limit,\area
	bnez	$1,1f
	 nop
	addi	\ptr,\ptr,16
1:
	.endm

	.macro	texture_tri gouraud,len,next,done
	lw	$4,Mip($14)
	lui	$3,7
	ori	$3,$3,0xffe0
	sra	$2,$12,4
	and	$2,$2,$3
	addu	$2,$2,$4
	lhu	$3,12($2)
	nop
	select_mip $2,$3,$5
	lw	$6,0($2)
	lw	$7,4($2)
	lw	$8,8($2)
	lw	$2,TriArea($14)
	bgez	$5,1f
	 subu	$3,$2,$5
	addu	$3,$2,$5
1:
	bgez	$3,$Lsmall_tri\@
	 nop
	sw	$9,Out($14)
	sw	$11,Current($14)
	sw	$10,Bucket($14)
	sw	$7,Texture($14)
	swl	$6,Texture+1($14)
	swc2	$0,Input($14)
	swc2	$1,Input+4($14)
	swc2	$4,Input+16($14)
	swc2	$5,Input+20($14)
	swc2	$2,Input+32($14)
	swc2	$3,Input+36($14)
	sh	$6,Input+6($14)
	sh	$7,Input+22($14)
	sh	$8,Input+38($14)
	swc2	$12,Input+8($14)
	swc2	$14,Input+24($14)
	swc2	$13,Input+40($14)
	swc2	$22,Color($14)
	.if	\gouraud
	swc2	$22,Input+12($14)
	swc2	$20,Input+28($14)
	swc2	$21,Input+44($14)
	split_tri 1,$13,\len,12
	.else
	split_tri 0,$12,\len,8
	.endif
	lw	$9,Out($14)
	lw	$4,Limit($14)
	lw	$11,Current($14)
	sltu	$2,$9,$4
	bnez	$2,\next
	 nop
	j	\done
	 sw	$9,Out($14)
$Lsmall_tri\@:
	.endm

	.macro	triangles index,gouraud,textured,base,face,end,bucket,area,test,limit,link,len,step,done
	lui	\base,Scratch
	lhu	$3,48+2*\index($25)
	lw	\face,4+4*\index($25)
	sll	$2,$3,1+\gouraud
	addu	$2,$2,$3
	sll	$2,$2,2
	beqz	$3,\done
	 addu	\end,\face,$2
	.if	\textured
	lhu	$2,TriArea(\base)
	nop
	sh	$2,MaxArea(\base)
	.endif
	lw	$9,Out(\base)
$Ltri\@:
	project_tri \base,\face
	.if	\gouraud
	clip_tri \base,\face,1,$6,$5,$4,\bucket,\area,\test,$Lnext_tri\@
	.else
	clip_tri \base,\face,0,$4,$6,$5,\bucket,\area,\test,$Lnext_tri\@
	.endif
	.if	\textured
	texture_tri \gouraud,\len,$Lnext_tri\@,\done
	.endif
	lw	\limit,Limit(\base)
	lwl	\link,2(\bucket)
	.if	\gouraud
	swc2	$20,4($9)
	swc2	$21,4+\step($9)
	swc2	$22,4+2*\step($9)
	.else
	swc2	$22,4($9)
	.endif
	.if	\textured
	sw	$6,12($9)
	sw	$7,12+\step($9)
	sw	$8,12+2*\step($9)
	.endif
	sll	$2,$9,8
	swl	$2,2(\bucket)
	swc2	$12,8($9)
	swc2	$13,8+2*\step($9)
	swc2	$14,8+\step($9)
	addiu	$2,$0,\len
	sb	$2,3($9)
	sltu	$2,\limit,$9
	swl	\link,2($9)
	bnez	$2,$Lend_tri\@
	 addiu	$9,$9,4+4*\len
$Lnext_tri\@:
	addiu	\face,\face,12+8*\gouraud
	bne	\face,\end,$Ltri\@
	 nop
$Lend_tri\@:
	sw	$9,Out(\base)
	.endm

	.macro	project_quad textured,base,verts,ot,flags,ext,xy0,z0,xy1,z1,xy2,p2,area,mask,stride,skip,loop
	lw	\verts,Vertices(\base)
	lw	$5,0($12)
	lw	$4,4($12)
	sll	$2,$5,3
	andi	$2,$2,0xff8
	addu	$2,$2,\verts
	lw	\xy0,0($2)
	lw	\z0,4($2)
	sra	$2,$5,6
	andi	$2,$2,0xff8
	addu	$2,$2,\verts
	lw	\xy1,0($2)
	lw	\z1,4($2)
	sra	\p2,$5,15
	andi	\p2,\p2,0xff8
	addu	\p2,\p2,\verts
	lw	\xy2,0(\p2)
	sw	$5,NextFace(\base)
	sw	$4,NextFace+4(\base)
\loop:
	.if	\textured
	lw	\verts,Vertices(\base)
	.endif
	lw	\ot,Ot(\base)
	lw	\flags,NextFace(\base)
	lw	\ext,NextFace+4(\base)
	lw	$2,4(\p2)
	.if	\textured
	sw	\xy1,Input+16(\base)
	sw	\z1,Input+20(\base)
	.endif
	mtc2	\xy0,$4
	mtc2	\z0,$5
	mtc2	\xy1,$0
	mtc2	\z1,$1
	mtc2	\xy2,$2
	mtc2	$2,$3
	lw	$5,\stride($12)
	c2	GTE_RTPT
	lui	$2,0x800
	and	$2,\ext,$2
	sll	$2,\ext,3
	andi	$2,$2,0xff8
	lw	$4,4+\stride($12)
	sw	$5,NextFace(\base)
	addu	$2,$2,\verts
	sll	$3,$5,3
	andi	$3,$3,0xff8
	addu	$3,$3,\verts
	lw	$6,0($2)
	sw	$4,NextFace+4(\base)
	sra	$4,$5,6
	andi	$4,$4,0xff8
	addu	$4,$4,\verts
	sra	\p2,$5,15
	lw	$2,4($2)
	cfc2	$8,$31
	swc2	$12,Input+24(\base)
	mfc2	$5,$17
	mfc2	$7,$18
	mfc2	$9,$19
	lw	\xy0,0($3)
	c2	GTE_NCLIP
	mtc2	$6,$0
	mtc2	$2,$1
	andi	\p2,\p2,0xff8
	addu	\p2,\p2,\verts
	lw	\z0,4($3)
	slt	$1,$9,$5
	mfc2	\area,$24
	c2	GTE_RTPS
	beqz	$1,1f
	 subu	\area,$0,\area
	move	$9,$5
1:
	lw	\xy1,0($4)
	slt	$1,$9,$7
	beqz	$1,2f
	 srl	$2,\flags,21
	move	$9,$7
2:
	andi	$2,$2,0xc0
	addu	\ot,\ot,$2
	lw	\z1,4($4)
	.if	\textured
	lui	\mask,7
	ori	\mask,\mask,0xffe0
	.endif
	cfc2	$2,$31
	mfc2	$3,$19
	c2	GTE_NCLIP
	lw	\xy2,0(\p2)
	or	$2,$8,$2
	bltz	$2,\skip
	 slt	$1,$9,$3
	beqz	$1,3f
	 sra	$9,$9,3
	sra	$9,$3,3
3:
	.endm

	.macro	clip_quad base,ot,flags,area,prev,rgb,bucket,skip,gouraud,second,third,textured=0,mip=0,total=0
	.if	\textured
	lw	\mip,Mip(\base)
	.endif
	lw	\rgb,8($12)
	mfc2	$2,$24
	addiu	\prev,\area,-1
	.if	\textured
	addu	\total,\area,$2
	.endif
	or	$3,\area,$2
	beqz	$3,\skip
	 addiu	$2,$2,-1
	lhu	$3,Shift(\base)
	.if	\gouraud
	lw	\second,12($12)
	.endif
	mtc2	\rgb,$6
	and	$2,\prev,$2
	and	$2,$2,\flags
	srav	$9,$9,$3
	bltz	$2,\skip
	 slti	\bucket,$9,4096
	.if	\gouraud
	lw	\third,16($12)
	.endif
	bnez	\bucket,1f
	 sll	$9,$9,2
	addiu	$9,$0,16380
1:
	addu	\bucket,\ot,$9
	.endm

	.macro	shade_quad gouraud,rgb,second,third,textured=0,uv=0
	.if	\gouraud
	lw	$2,20($12)
	.endif
	.if	\textured
	lw	\uv,4($4)
	lw	$3,8($4)
	.endif
	mfc2	\rgb,$22
	.if	\gouraud
	mtc2	\second,$20
	mtc2	\third,$21
	mtc2	$2,$22
	nop
	nop
	c2	GTE_DPCT
	.endif
	.endm

	.macro	link_quad base,out,bucket,limit,rgb,gouraud,len,step,done
	lw	\limit,Limit(\base)
	sw	\rgb,4(\out)
	.if	\gouraud
	swc2	$20,4+\step(\out)
	swc2	$21,4+3*\step(\out)
	swc2	$22,4+2*\step(\out)
	.endif
	lw	$3,Input+24(\base)
	lwl	$2,2(\bucket)
	swc2	$13,8(\out)
	sw	$3,8+\step(\out)
	swc2	$14,8+2*\step(\out)
	swc2	$12,8+3*\step(\out)
	lui	$3,256*\len
	srl	$2,$2,8
	or	$2,$2,$3
	sw	$2,0(\out)
	sll	$2,\out,8
	swl	$2,2(\bucket)
	sltu	$2,\limit,\out
	bnez	$2,\done
	 addiu	\out,\out,4+4*\len
	.endm

	.macro	plain_quads index,gouraud,out,end,ot,flags,stride,len,step,done
	lhu	$3,48+2*\index($25)
	lw	$12,4+4*\index($25)
	beqz	$3,\done
	 lui	$13,Scratch
	sll	$2,$3,1
	addu	$2,$2,$3
	sll	$2,$2,2+\gouraud
	addu	\end,$12,$2
	lw	\out,Out($13)
	.if	\gouraud
	project_quad 0,$13,$15,\ot,\flags,$3,$21,$20,$19,$18,$17,$11,$6,0,\stride,$Lnext_quad\@,$Lquad\@
	.else
	project_quad 0,$13,$14,\ot,\flags,$3,$20,$19,$18,$16,$7,$10,$6,0,\stride,$Lnext_quad\@,$Lquad\@
	.endif
	clip_quad $13,\ot,\flags,$6,$4,$5,$6,$Lnext_quad\@,\gouraud,$7,$3
	lw	$2,Mode($13)
	addiu	$2,$0,0
	mtc2	$2,$8
	c2	GTE_DPCS
	shade_quad \gouraud,$5,$7,$3
	link_quad $13,\out,$6,$4,$5,\gouraud,\len,\step,$Lend_quad\@
$Lnext_quad\@:
	addiu	$12,$12,\stride
	bne	$12,\end,$Lquad\@
	 nop
$Lend_quad\@:
	sw	\out,Out($13)
	.endm

	.macro	split_quad gouraud,base,frame,mid,screen,end,len,step
	begin_split \frame,\base,1,\len
$Lsplit_quad\@:
	project_midpoints 1,\gouraud,\frame,\mid,\screen,\end
	.if	\gouraud
	draw_edges 1,1,\base,\frame,$5,$11,$9,$8,$12,$3,$10,$7,$6,$3,12,$3,$2
	.else
	draw_edges 1,0,\base,\frame,$6,$10,$9,$7,$11,$2,$8,$3,$2,$5,8,$2,$3
	.endif
	check_split \base,$7,$Lchildren\@,$Lexit\@
$Lpush\@:
	sw	$10,0(\frame)
	sw	$9,4(\frame)
	sw	$11,8(\frame)
	j	$Lsplit_quad\@
	 sw	$8,12(\frame)
$Lchildren\@:
	addiu	$2,$7,-1
$Lchild\@:
	andi	$4,$2,3
	sll	$2,$7,2
	addu	$2,\frame,$2
	lw	$10,0($2)
	sll	$2,$7,4
	addiu	$2,$2,32
	addu	$9,\frame,$2
	addiu	$11,\frame,16
	sll	$2,$4,4
	addiu	$2,$2,32
	addu	$8,\frame,$2
	lw	$6,Out(\base)
	lwc2	$12,8($9)
	lwc2	$13,8($10)
	lwc2	$14,8($11)
	swc2	$12,8+\step($6)
	swc2	$13,8($6)
	c2	GTE_NCLIP
	.if	\gouraud
	lw	$2,12($10)
	lw	$3,12($9)
	sw	$2,4($6)
	lw	$4,12($11)
	sw	$3,16($6)
	lw	$2,12($8)
	sw	$4,28($6)
	sw	$2,40($6)
	.else
	lw	$3,Color(\base)
	addiu	$2,$6,40
	lui	$4,0x7700
	subu	$2,$2,$4
	sw	$2,0($6)
	sw	$3,4($6)
	lhu	$12,MaxArea(\base)
	.endif
	mfc2	$5,$24
	lwc2	$12,8($8)
	lwl	$2,Texture+1(\base)
	lw	$3,Texture(\base)
	c2	GTE_NCLIP
	lwr	$2,6($10)
	lwr	$3,6($9)
	sw	$2,12($6)
	lwr	$4,6($11)
	sw	$3,12+\step($6)
	lwr	$2,6($8)
	sw	$4,12+3*\step($6)
	sw	$2,12+2*\step($6)
	mfc2	$2,$24
	.if	\gouraud
	lhu	$3,MaxArea(\base)
	subu	$2,$5,$2
	bgez	$2,1f
	 swc2	$12,32($6)
	subu	$2,$0,$2
1:
	sltu	$2,$3,$2
	swc2	$14,44($6)
	.else
	swc2	$12,24($6)
	subu	$2,$5,$2
	bgez	$2,1f
	 swc2	$14,32($6)
	subu	$2,$0,$2
1:
	sltu	$2,$12,$2
	.endif
	bnez	$2,$Ldescend\@
	 addiu	$2,\base,LastFrame
	.if	\gouraud
	lbu	$3,Color+3(\base)
	addiu	$2,$6,52
	lui	$4,0x7400
	subu	$2,$2,$4
	sw	$2,0($6)
	sb	$3,7($6)
	.endif
	sw	$6,Last(\base)
	addiu	$6,$6,4+4*\len
	sw	$6,Out(\base)
	j	$Lmore\@
	 addiu	$7,$7,-1
$Ldescend\@:
	beq	\frame,$2,$Lresume\@
	.if	\gouraud
	 sll	$2,$7,6
	lbu	$4,31(\frame)
	nop
	andi	$3,$4,0x3f
	or	$4,$3,$2
	sb	$4,31(\frame)
	.else
	 andi	$4,$7,1
	sb	$7,28(\frame)
	.endif
	beqz	$4,$Lpush\@
	 addiu	\frame,\frame,FrameSize
	sw	$8,0(\frame)
	sw	$10,4(\frame)
	sw	$9,8(\frame)
	j	$Lsplit_quad\@
	 sw	$11,12(\frame)
$Lresume\@:
	addiu	$7,$7,-1
$Lmore\@:
	bgez	$7,$Lchild\@
	 addiu	$2,$7,-1
	finish_split \gouraud,\base,\frame,$7,$Lresume\@,$Lexit\@
$Lexit\@:
	.endm

	.macro	textured_quads index,gouraud,count,base,flags,xy0,z0,xy1,p2,mask,mip,area,bucket,uv,rgb,limit,len,step,stride,done
	lhu	\count,48+2*\index($25)
	lw	$12,4+4*\index($25)
	beqz	\count,\done
	 lui	\base,Scratch
	sll	$2,\count,1
	addu	$2,$2,\count
	sll	$2,$2,2+\gouraud
	lhu	$3,QuadArea(\base)
	addu	$2,$12,$2
	sh	$3,MaxArea(\base)
	sw	$2,EndFace(\base)
	lw	$10,Out(\base)
	.if	\gouraud
	project_quad 1,\base,$11,$18,\flags,$17,\xy0,\z0,\xy1,$13,$16,\p2,$6,\mask,\stride,$Lnext_quad\@,$Lquad\@
	clip_quad \base,$18,\flags,$6,$4,\rgb,\bucket,$Lnext_quad\@,1,$19,$14,1,\mip,\area
	.else
	project_quad 1,\base,$11,$18,\flags,$17,\xy0,\z0,\xy1,$13,$16,\p2,$11,\mask,\stride,$Lnext_quad\@,$Lquad\@
	clip_quad \base,$18,\flags,$11,$5,\rgb,\bucket,$Lnext_quad\@,0,0,0,1,\mip,\area
	.endif
	sra	$4,$17,4
	and	$4,$4,\mask
	bgez	\area,1f
	 addu	$4,$4,\mip
	subu	\area,$0,\area
1:
	lw	$2,Mode(\base)
	lhu	$2,12($4)
	addiu	$3,$0,0
	select_mip $4,$2,\area
	lw	\mip,0($4)
	mtc2	$3,$8
	sw	\xy0,Prefetch(\base)
	sw	\z0,Prefetch+4(\base)
	c2	GTE_DPCS
	shade_quad \gouraud,\rgb,$19,$14,1,\uv
	lw	$2,QuadArea(\base)
	nop
	slt	$2,$2,\area
	beqz	$2,$Lsmall_quad\@
	 nop
	sw	\xy1,Prefetch+8(\base)
	sw	$13,Prefetch+12(\base)
	sw	$16,Prefetch+16(\base)
	sw	$10,Out(\base)
	sw	$12,Current(\base)
	sw	\bucket,Bucket(\base)
	.if	\gouraud
	sw	\rgb,Color(\base)
	.else
	swc2	$22,Color(\base)
	.endif
	swc2	$4,Input(\base)
	swc2	$5,Input+4(\base)
	swc2	$2,Input+32(\base)
	swc2	$3,Input+36(\base)
	swc2	$0,Input+48(\base)
	swc2	$1,Input+52(\base)
	swc2	$13,Input+8(\base)
	swc2	$12,Input+40(\base)
	swc2	$14,Input+56(\base)
	sw	\uv,Texture(\base)
	swl	\mip,Texture+1(\base)
	srl	$2,$3,16
	sh	\mip,Input+6(\base)
	sh	\uv,Input+22(\base)
	sh	$3,Input+38(\base)
	sh	$2,Input+54(\base)
	.if	\gouraud
	sw	\rgb,Input+12(\base)
	swc2	$20,Input+28(\base)
	swc2	$21,Input+44(\base)
	swc2	$22,Input+60(\base)
	split_quad 1,$19,$18,$17,$16,$21,\len,\step
	.else
	split_quad 0,$14,$13,$12,$3,$16,\len,\step
	.endif
	lw	$10,Out(\base)
	lw	\limit,Limit(\base)
	lw	$12,Current(\base)
	lw	\xy0,Prefetch(\base)
	lw	\z0,Prefetch+4(\base)
	lw	\xy1,Prefetch+8(\base)
	lw	$13,Prefetch+12(\base)
	lw	$16,Prefetch+16(\base)
	sltu	$2,$10,\limit
	bnez	$2,$Lnext_quad\@
	 nop
	j	\done
	 sw	$10,Out(\base)
$Lsmall_quad\@:
	sw	\mip,12($10)
	sw	\uv,12+\step($10)
	sw	$3,12+3*\step($10)
	swl	$3,13+2*\step($10)
	link_quad \base,$10,\bucket,\limit,\rgb,\gouraud,\len,\step,$Lend_quad\@
$Lnext_quad\@:
	lw	$2,EndFace(\base)
	addiu	$12,$12,\stride
	bne	$12,$2,$Lquad\@
	 nop
$Lend_quad\@:
	sw	$10,Out(\base)
	.endm

/* race_render_unclipped_sector_part(const void *sector_part)
 *   In:        $4 (a0) = track sector geometry part header (vertex table ptr
 *                        @ +0; F3..GT4 stream ptrs @ +4..+32; u16 counts
 *                        @ +48..+62); Scratchpad camera, OT, prim, sector
 *                        depth-shift (Shift=154), and COP2 RT/TR/fog state
 *                        loaded by caller
 *   Out:       updates Scratchpad Out (104) and links unclipped/subdivided
 *              sector primitives into Ot (100)
 *   Clobbers:  $1-$15, $24-$25; Scratchpad Vertices (112) and subdivision/mip/
 *              prefetch workspace (156..968); COP2 data V0-V2/RGBC/IR0/
 *              SXY0-SXY2/SZ1-SZ3/RGB0-RGB2/MAC0 and ctrl FLAG (calls
 *              gpu_dma_sync during GT4 midpoint subdivision)
 *   Preserves: $16-$23, $28-$31 */
	.globl	race_render_unclipped_sector_part
	.ent	race_render_unclipped_sector_part
race_render_unclipped_sector_part:
	addiu	$sp,$sp,-56
	move	$25,$4
	sw	$31,48($sp)
	sw	$23,44($sp)
	sw	$22,40($sp)
	sw	$21,36($sp)
	sw	$20,32($sp)
	sw	$19,28($sp)
	sw	$18,24($sp)
	sw	$17,20($sp)
	sw	$16,16($sp)
	lw	$2,0($25)
	lui	$1,Scratch
	sw	$2,Vertices($1)
	triangles 0,0,0,$11,$10,$13,$5,$2,$3,$3,$4,4,4,$Lf4
$Lf4:
	plain_quads 1,0,$11,$21,$15,$17,12,5,4,$Lg3
$Lg3:
	triangles 2,1,0,$11,$10,$13,$5,$2,$3,$3,$4,6,8,$Lg4
$Lg4:
	plain_quads 3,1,$10,$22,$14,$16,24,8,8,$Lft3
$Lft3:
	triangles 4,0,1,$14,$11,$16,$10,$5,$2,$4,$3,7,8,$Lft4
$Lft4:
	textured_quads 5,0,$3,$15,$22,$21,$20,$14,$24,$19,$7,$6,$8,$5,$4,$5,9,8,12,$Lgt3
$Lgt3:
	triangles 6,1,1,$14,$11,$17,$10,$5,$2,$4,$3,9,12,$Lgt4
$Lgt4:
	textured_quads 7,1,$4,$20,$14,$25,$21,$15,$22,$24,$8,$5,$11,$6,$7,$4,12,12,24,$Ldone
$Ldone:
	lw	$31,48($sp)
	lw	$23,44($sp)
	lw	$22,40($sp)
	lw	$21,36($sp)
	lw	$20,32($sp)
	lw	$19,28($sp)
	lw	$18,24($sp)
	lw	$17,20($sp)
	lw	$16,16($sp)
	jr	$31
	 addiu	$sp,$sp,56
	.end	race_render_unclipped_sector_part
