/* Hand-written COP2/GTE Scratchpad (0x1f800000) clipped track sector renderer.
 * Projects sector vertices into an 8 KiB stack cache with 6-bit frustum clip
 * masks, resets GTE RT/TR to identity/zero, and renders eight primitive passes
 * (F3, F4, G3, G4, FT3, FT4, GT3, GT4) with 3D backface culling for overflowed
 * vertices, mip-level selection, polygon clipping via clip_and_emit_polygon /
 * ClipAndSubmitGouraudPolygon, and 6-level clipped affine midpoint subdivision
 * with LZCS vertex rescaling in Scratchpad 0x1f8000e8..0x1f800387.
 *
 * Uses numeric GPRs ($0-$31, $sp) and numeric COP2 registers ($0-$31);
 * COP2 $0 (VXY0 / RT11_RT12) is distinct from GPR $0 (zero). */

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

	.equ	Scratch,0x1f80
	.equ	Width,94
	.equ	Height,96
	.equ	NearZ,98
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

	.macro	tri_backface_cull base,skip
	lh	$3,Input+16(\base)
	lh	$7,Input+18(\base)
	ctc2	$3,$0
	lh	$8,Input+20(\base)
	ctc2	$7,$2
	lh	$2,Input+32(\base)
	ctc2	$8,$4
	lh	$3,Input+34(\base)
	mtc2	$2,$9
	lh	$2,Input+36(\base)
	mtc2	$3,$10
	mtc2	$2,$11
	lh	$2,Input(\base)
	lh	$5,Input+2(\base)
	c2	GTE_OP
	lh	$6,Input+4(\base)
	mfc2	$3,$25
	mfc2	$7,$26
	mult	$2,$3
	mflo	$4
	mfhi	$3
	mfc2	$8,$27
	addiu	$2,$0,4096
	mult	$5,$7
	ctc2	$2,$0
	ctc2	$2,$2
	ctc2	$2,$4
	mflo	$2
	mfhi	$5
	addu	$4,$4,$2
	sltu	$2,$4,$2
	mult	$6,$8
	addu	$3,$3,$5
	addu	$3,$3,$2
	mflo	$2
	mfhi	$5
	addu	$4,$4,$2
	sltu	$2,$4,$2
	addu	$3,$3,$5
	addu	$3,$3,$2
	bgez	$3,\skip
	.endm

	.macro	quad_backface_cull base,skip
	lh	$2,Input+16(\base)
	lh	$3,Input+18(\base)
	ctc2	$2,$0
	lh	$2,Input+20(\base)
	ctc2	$3,$2
	lh	$3,Input+48(\base)
	ctc2	$2,$4
	lh	$4,Input+50(\base)
	mtc2	$3,$9
	lh	$2,Input+52(\base)
	mtc2	$4,$10
	mtc2	$2,$11
	lwc2	$0,Input(\base)
	lwc2	$1,Input+4(\base)
	c2	GTE_OP
	lwc2	$2,Input+32(\base)
	lwc2	$3,Input+36(\base)
	mfc2	$2,$25
	mfc2	$3,$26
	mfc2	$4,$27
	sra	$6,$2,24
	andi	$6,$6,0xffff
	sra	$5,$3,24
	sll	$5,$5,16
	or	$6,$6,$5
	ctc2	$6,$0
	sra	$6,$4,24
	andi	$6,$6,0xffff
	sra	$5,$2,12
	andi	$5,$5,0xfff
	sll	$5,$5,16
	or	$6,$6,$5
	ctc2	$6,$1
	sra	$6,$3,12
	andi	$6,$6,0xfff
	sra	$5,$4,12
	andi	$5,$5,0xfff
	sll	$5,$5,16
	or	$6,$6,$5
	ctc2	$6,$2
	andi	$6,$2,0xfff
	andi	$5,$3,0xfff
	sll	$5,$5,16
	or	$6,$6,$5
	ctc2	$6,$3
	andi	$6,$4,0xfff
	ctc2	$6,$4
	c2	GTE_MVMVA_RT_V0_SF0
	mfc2	$4,$27
	mfc2	$2,$26
	mfc2	$5,$25
	c2	GTE_MVMVA_RT_V1_SF0
	sra	$4,$4,12
	addu	$2,$2,$4
	sra	$2,$2,12
	addu	$3,$5,$2
	mfc2	$4,$27
	mfc2	$2,$26
	mfc2	$5,$25
	sra	$4,$4,12
	addu	$2,$2,$4
	sra	$2,$2,12
	addu	$2,$5,$2
	subu	$2,$0,$2
	addiu	$1,$0,4096
	ctc2	$1,$0
	ctc2	$0,$1
	ctc2	$1,$2
	ctc2	$0,$3
	ctc2	$1,$4
	or	$3,$3,$2
	bgez	$3,\skip
	.endm

	.macro	rescale_vertex base,off
	lh	$2,\off(\base)
	lh	$3,\off+2(\base)
	lh	$4,\off+4(\base)
	sllv	$2,$2,$5
	sllv	$3,$3,$5
	sllv	$4,$4,$5
	sh	$2,\off(\base)
	sh	$3,\off+2(\base)
	sh	$4,\off+4(\base)
	.endm

	.macro	rescale_verts base,quad,c0,c1,c2,c3,target
	lw	\c0,Stack(\base)
	lw	\c1,Stack+4(\base)
	lw	\c2,Stack+8(\base)
	.if	\quad
	lw	\c3,Stack+12(\base)
	lh	$5,12(\c0)
	lh	$3,12(\c1)
	lh	$4,12(\c2)
	lh	$2,12(\c3)
	or	$3,$5,$3
	or	$2,$4,$2
	or	$5,$3,$2
	.else
	lh	$2,12(\c0)
	lh	$3,12(\c1)
	lh	$4,12(\c2)
	or	$5,$2,$3
	or	$5,$5,$4
	.endif
	mtc2	$5,$30
	nop
	nop
	mfc2	$5,$31
	nop
	addiu	$5,$5,-17
	blez	$5,\target
	 nop
	rescale_vertex \base,Input
	rescale_vertex \base,Input+16
	.if	\quad
	rescale_vertex \base,Input+32
	lh	$2,Input+48(\base)
	lh	$3,Input+50(\base)
	lh	$4,Input+52(\base)
	sllv	$2,$2,$5
	sllv	$3,$3,$5
	sllv	$4,$4,$5
	sh	$2,Input+48(\base)
	sh	$3,Input+50(\base)
	j	\target
	 sh	$4,Input+52(\base)
	.else
	lh	$2,Input+32(\base)
	lh	$3,Input+34(\base)
	lh	$4,Input+36(\base)
	sllv	$2,$2,$5
	sllv	$3,$3,$5
	sllv	$4,$4,$5
	sh	$2,Input+32(\base)
	sh	$3,Input+34(\base)
	j	\target
	 sh	$4,Input+36(\base)
	.endif
	.endm

	.macro	begin_clipped_split quad,base,frame,len
	lui	$6,Scratch
	ori	$6,$6,Input
	lui	\base,Scratch
	lw	$7,Out(\base)
	move	\frame,\base
	ori	\frame,\frame,Stack
	move	$5,\base
	ori	$5,$5,Stack
	move	$8,\base
	ori	$8,$8,Stack+12+4*\quad
	move	$3,\base
	ori	$3,$3,Input+15
1:
	lbu	$4,0($3)
	sw	$6,0($5)
	andi	$2,$4,0x20
	beqz	$2,2f
	 addiu	$5,$5,4
	lwc2	$0,0($6)
	lwc2	$1,-11($3)
	nop
	c2	GTE_RTPS
	cfc2	$2,$31
	swc2	$14,-7($3)
	bltz	$2,2f
	 andi	$4,$4,0x1f
	sb	$4,0($3)
2:
	addiu	$3,$3,16
	bne	$5,$8,1b
	 addiu	$6,$6,16
	sw	$7,First(\base)
	sw	$7,Last(\base)
	sll	$7,$7,8
	swl	$7,Tag+2(\base)
	addiu	$23,$0,\len
	sb	$23,Tag+3(\base)
	.endm

	.macro	even_rgb rgb
	lui	$1,0xfe
	ori	$1,$1,0xfefe
	and	\rgb,\rgb,$1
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

	.macro	quad_midpoints load,store,field
	\load	$6,\field($8)
	\load	$3,\field($9)
	\load	$5,\field($10)
	addu	$7,$6,$3
	sra	$2,$7,1
	\store	$2,16+\field($12)
	\load	$4,\field($11)
	addu	$2,$3,$5
	sra	$2,$2,1
	\store	$2,32+\field($12)
	addu	$3,$5,$4
	sra	$2,$3,1
	\store	$2,48+\field($12)
	addu	$2,$4,$6
	sra	$2,$2,1
	\store	$2,64+\field($12)
	addu	$2,$7,$3
	sra	$2,$2,2
	.if	\field
	\store	$2,\field($12)
	.else
	\store	$2,16($13)
	.endif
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

	.macro	quad_colors
	lw	$6,12($8)
	lw	$2,12($9)
	even_rgb $6
	lw	$3,12($10)
	even_rgb $2
	addu	$5,$6,$2
	sra	$5,$5,1
	sw	$5,28($12)
	lw	$4,12($11)
	even_rgb $3
	addu	$2,$2,$3
	sra	$2,$2,1
	sw	$2,44($12)
	even_rgb $4
	addu	$3,$3,$4
	sra	$3,$3,1
	sw	$3,60($12)
	even_rgb $5
	addu	$2,$4,$6
	sra	$2,$2,1
	sw	$2,76($12)
	even_rgb $3
	addu	$2,$5,$3
	sra	$2,$2,1
	sw	$2,12($12)
	.endm

	.macro	project_clipped_midpoints quad,gouraud,base,frame,mid,end
	addiu	\mid,\frame,16
	.if	\quad
	lw	$8,0(\frame)
	lw	$9,4(\frame)
	lw	$10,8(\frame)
	lw	$11,12(\frame)
	quad_midpoints lh,sh,0
	quad_midpoints lh,sh,2
	quad_midpoints lh,sh,4
	.if	\gouraud
	quad_colors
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
	quad_midpoints lbu,sb,6
	quad_midpoints lbu,sb,7
	.else
	tri_midpoints lbu,sb,6
	tri_midpoints lbu,sb,7
	.endif
	lhu	$8,NearZ(\base)
	lhu	$2,Width(\base)
	lhu	$3,Height(\base)
	addiu	$7,$2,-1
	addiu	$3,$3,-1
1:
	cfc2	$6,$31
	lwc2	$0,16(\mid)
	lwc2	$1,20(\mid)
	swc2	$14,8(\mid)
	mfc2	$2,$11
	c2	GTE_RTPS
	slt	$4,$2,$8
	lh	$2,8(\mid)
	lh	$5,10(\mid)
	bgez	$2,2f
	 nop
	ori	$4,$4,2
2:
	slt	$2,$7,$2
	sll	$2,$2,2
	bgez	$5,3f
	 or	$4,$4,$2
	ori	$4,$4,8
3:
	slt	$2,$3,$5
	sll	$2,$2,4
	bgez	$6,4f
	 or	$4,$4,$2
	ori	$4,$4,0x20
4:
	addiu	\mid,\mid,16
	bne	\mid,\end,1b
	 sb	$4,-1(\mid)
	.endm

	.macro	draw_clipped_edges quad,gouraud,base,frame,color,clut,page,tag,ptr,step
	lw	$5,Out(\base)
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
	addiu	$9,$0,3
	addiu	\ptr,\frame,12
	addiu	$3,$9,-1
1:
	andi	$3,$3,3
	sll	$2,$3,4
	addiu	$2,$2,32
	addu	$8,\frame,$2
	sll	$3,$3,2
	addu	$3,\frame,$3
	lw	$6,0(\ptr)
	lw	$7,0($3)
	.else
	addiu	$9,$0,2
	addiu	\ptr,\frame,8
1:
	bnez	$9,2f
	 addiu	$3,$9,-1
	addiu	$3,$0,2
2:
	sll	$2,$3,4
	addiu	$2,$2,16
	addu	$8,\frame,$2
	sll	$2,$3,2
	addu	$2,\frame,$2
	lw	$6,0(\ptr)
	lw	$7,0($2)
	.endif
	lbu	$3,15($8)
	lbu	$2,15($6)
	lbu	$4,15($7)
	or	$2,$2,$3
	or	$2,$2,$4
	andi	$2,$2,0x20
	bnez	$2,3f
	 addiu	$3,$5,32+8*\gouraud
	lwc2	$12,8($6)
	lwc2	$13,8($8)
	lwc2	$14,8($7)
	swc2	$12,8($5)
	swc2	$13,8+\step($5)
	c2	GTE_NCLIP
	lwr	\clut,6($6)
	lwr	\page,6($8)
	sw	\clut,12($5)
	lwr	$2,6($7)
	sw	\page,12+\step($5)
	subu	$3,$3,\tag
	sw	$2,12+2*\step($5)
	sw	$3,0($5)
	mfc2	$2,$24
	.if	\gouraud
	lw	$4,12($6)
	beqz	$2,3f
	 swc2	$14,8+2*\step($5)
	lw	$3,12($8)
	sw	$4,4($5)
	lw	$2,12($7)
	sw	$3,16($5)
	sw	$2,28($5)
	sb	\color,7($5)
	.else
	swc2	$14,8+2*\step($5)
	beqz	$2,3f
	 sw	\color,4($5)
	.endif
	sw	$5,Last(\base)
	addiu	$5,$5,32+8*\gouraud
3:
	addiu	\ptr,\ptr,-4
	addiu	$9,$9,-1
	.if	\quad
	sw	$5,Out(\base)
	bgez	$9,1b
	 addiu	$3,$9,-1
	.else
	bgez	$9,1b
	 sw	$5,Out(\base)
	.endif
	.endm

	.macro	finish_split base,done
	lw	$6,Out(\base)
	lw	$2,Limit(\base)
	lw	$3,First(\base)
	sltu	$2,$2,$6
	beqz	$2,1f
	 nop
	j	\done
	 sw	$3,Out(\base)
1:
	lw	$4,Bucket(\base)
	beq	$6,$3,\done
	 sll	$5,$3,8
	lw	$3,Last(\base)
	lwl	$2,2($4)
	swl	$5,2($4)
	swl	$2,2($3)
	.endm

	.macro	plain_triangles index,gouraud,out,v0,v1,v2,f0,ot,stride,len,callee,next
	lhu	$3,48+2*\index($22)
	lw	$17,4+4*\index($22)
	beqz	$3,\next
	 lui	$16,Scratch
	lw	\out,Out($16)
	.if	\gouraud
	sll	$2,$3,2
	.else
	sll	$2,$3,1
	.endif
	addu	$2,$2,$3
	sll	$2,$2,2
	addu	$18,$17,$2
$Ltri_loop\@:
	lw	$2,Vertices($16)
	lw	$14,0($17)
	lw	$13,4($17)
	sll	\v0,$14,4
	andi	\v0,\v0,0x1ff0
	addu	\v0,\v0,$2
	sra	\v1,$14,5
	andi	\v1,\v1,0x1ff0
	addu	\v1,\v1,$2
	sra	\v2,$14,14
	andi	\v2,\v2,0x1ff0
	addu	\v2,\v2,$2
	lw	\f0,4(\v0)
	lw	$9,4(\v1)
	lw	$10,4(\v2)
	sw	\v0,Stack($16)
	sw	\v1,Stack+4($16)
	sw	\v2,Stack+8($16)
	swl	\f0,Input+5($16)
	sb	\f0,Input+15($16)
	swl	$9,Input+21($16)
	sb	$9,Input+31($16)
	swl	$10,Input+37($16)
	sb	$10,Input+47($16)
	and	$2,\f0,$9
	and	$2,$2,$10
	andi	$2,$2,0x1f
	bnez	$2,$Ltri_next\@
	 nop
	lw	$3,8(\v0)
	lw	$4,8(\v1)
	lw	$2,8(\v2)
	mtc2	$3,$12
	mtc2	$2,$13
	mtc2	$4,$14
	or	$15,\f0,$9
	or	$15,$15,$10
	c2	GTE_NCLIP
	lw	\ot,Ot($16)
	srl	$2,$14,21
	andi	$2,$2,0xc0
	addu	\ot,\ot,$2
	lw	$2,Mode($16)
	lui	$2,0x800
	and	$2,$13,$2
	mfc2	$3,$24
	andi	$13,$15,0x20
	addiu	$4,$13,-32
	or	$2,$3,$13
	beqz	$2,$Ltri_next\@
	 nop
	and	$2,$3,$14
	and	$2,$2,$4
	bltz	$2,$Ltri_next\@
	 nop
	lhu	$3,Shift($16)
	slt	$1,\f0,$9
	beqz	$1,1f
	 move	$2,\f0
	move	$2,$9
1:
	slt	$1,$2,$10
	beqz	$1,2f
	 sra	$2,$2,19
	sra	$2,$10,19
2:
	srav	$2,$2,$3
	slti	$9,$2,4096
	bnez	$9,3f
	 sll	$2,$2,2
	addiu	$2,$0,16380
3:
	addu	$9,\ot,$2
	addiu	$2,$0,0
	.if	\gouraud
	lw	$5,8($17)
	lw	$3,12($17)
	lw	$4,16($17)
	mtc2	$2,$8
	mtc2	$5,$6
	mtc2	$5,$20
	mtc2	$3,$21
	mtc2	$4,$22
	nop
	nop
	c2	GTE_DPCT
	mfc2	$5,$22
	.else
	lw	$3,8($17)
	mtc2	$2,$8
	mtc2	$3,$6
	nop
	nop
	c2	GTE_DPCS
	.endif
	lw	$2,0(\v0)
	lw	$3,0(\v1)
	lw	$4,0(\v2)
	sw	$2,Input($16)
	sw	$3,Input+16($16)
	sw	$4,Input+32($16)
	beqz	$13,$Ltri_clip_check\@
	 andi	$2,$15,0x3f
	bgez	$14,$Ltri_clip_check\@
	 nop
	tri_backface_cull $16,$Ltri_next\@
	 andi	$2,$15,0x3f
$Ltri_clip_check\@:
	beqz	$2,$Ltri_emit\@
	 nop
	sw	\out,Out($16)
	sw	$9,Bucket($16)
	.if	\gouraud
	swc2	$20,Color($16)
	swc2	$20,Input+12($16)
	swc2	$21,Input+28($16)
	swc2	$22,Input+44($16)
	.else
	swc2	$22,Color($16)
	.endif
	lw	\v0,Stack($16)
	lw	\v1,Stack+4($16)
	lw	\v2,Stack+8($16)
	lh	$2,12(\v0)
	lh	$3,12(\v1)
	sh	$2,Input+6($16)
	lh	$2,12(\v2)
	sh	$3,Input+22($16)
	sh	$2,Input+38($16)
	swc2	$12,Input+8($16)
	swc2	$13,Input+40($16)
	swc2	$14,Input+24($16)
	move	$4,$16
	jal	\callee
	 addiu	$5,$0,3
	lw	\out,Out($16)
	lw	$3,Limit($16)
	nop
	sltu	$2,\out,$3
	bnez	$2,$Ltri_next\@
	 nop
	j	\next
	 sw	\out,Out($16)
$Ltri_emit\@:
	lw	$3,Limit($16)
	lwl	$2,2($9)
	.if	\gouraud
	swc2	$20,4(\out)
	swc2	$21,12(\out)
	swc2	$22,20(\out)
	sltu	$5,$3,\out
	swc2	$12,8(\out)
	swc2	$13,24(\out)
	swc2	$14,16(\out)
	.else
	swc2	$22,4(\out)
	sltu	$5,$3,\out
	swc2	$12,8(\out)
	swc2	$13,16(\out)
	swc2	$14,12(\out)
	.endif
	lui	$3,\len<<8
	sll	$4,\out,8
	srl	$2,$2,8
	or	$2,$2,$3
	sw	$2,0(\out)
	addiu	\out,\out,4*(\len+1)
	bnez	$5,$Ltri_end\@
	 swl	$4,2($9)
$Ltri_next\@:
	addiu	$17,$17,\stride
	bne	$17,$18,$Ltri_loop\@
	 nop
$Ltri_end\@:
	sw	\out,Out($16)
	.endm

	.macro	plain_quads index,gouraud,face,w1,out,v0,v1,v2,v3,f2,f3,col,lim,prev,stride,len,callee,next
	lhu	$3,48+2*\index($22)
	lw	\face,4+4*\index($22)
	beqz	$3,\next
	 lui	$16,Scratch
	lw	\out,Out($16)
	lw	$5,0(\face)
	sll	$2,$3,1
	addu	$2,$2,$3
	sll	$2,$2,2+\gouraud
	addu	$2,\face,$2
	sw	$5,NextFace($16)
	sw	$2,EndFace($16)
$Lquad_loop\@:
	lw	$4,Vertices($16)
	lw	$17,NextFace($16)
	lw	$5,\stride(\face)
	sll	\v0,$17,4
	andi	\v0,\v0,0x1ff0
	addu	\v0,\v0,$4
	sw	\v0,Stack($16)
	sra	\v1,$17,5
	lw	\w1,4(\face)
	sw	$5,NextFace($16)
	andi	\v1,\v1,0x1ff0
	addu	\v1,\v1,$4
	sw	\v1,Stack+4($16)
	sra	\v2,$17,14
	lw	$3,4(\v0)
	andi	\v2,\v2,0x1ff0
	addu	\v2,\v2,$4
	sw	\v2,Stack+8($16)
	sll	\v3,\w1,4
	andi	\v3,\v3,0x1ff0
	lw	$2,4(\v1)
	swl	$3,Input+5($16)
	sb	$3,Input+15($16)
	addu	\v3,\v3,$4
	sw	\v3,Stack+12($16)
	srl	$4,$17,21
	lw	\f2,4(\v2)
	swl	$2,Input+21($16)
	sb	$2,Input+31($16)
	and	$5,$3,$2
	or	$6,$3,$2
	andi	$4,$4,0xc0
	lw	\f3,4(\v3)
	swl	\f2,Input+37($16)
	sb	\f2,Input+47($16)
	slt	$1,$3,$2
	beqz	$1,1f
	 move	$7,$3
	move	$7,$2
1:
	lw	$15,Ot($16)
	lw	\col,8(\face)
	swl	\f3,Input+53($16)
	sb	\f3,Input+63($16)
	and	$2,\f2,\f3
	or	$3,\f2,\f3
	addu	$15,$15,$4
	lw	$25,8(\v0)
	mtc2	\col,$6
	and	$2,$5,$2
	andi	$2,$2,0x1f
	bnez	$2,$Lquad_next\@
	 or	$21,$6,$3
	lw	$20,8(\v1)
	mtc2	$25,$14
	lui	$2,0x800
	slt	$1,$7,\f2
	beqz	$1,2f
	 and	$2,\w1,$2
	move	$7,\f2
2:
	slt	$1,$7,\f3
	lhu	$3,Shift($16)
	lw	$2,Mode($16)
	lw	$5,8(\v2)
	mtc2	$20,$12
	sw	$20,Input+24($16)
	beqz	$1,3f
	 sra	$7,$7,19
	sra	$7,\f3,19
3:
	srav	$7,$7,$3
	lw	$4,8(\v3)
	mtc2	$5,$13
	slti	\f3,$7,4096
	bnez	\f3,4f
	 sll	$7,$7,2
	addiu	$7,$0,16380
4:
	c2	GTE_NCLIP
	lw	\w1,0(\v0)
	addu	\f3,$15,$7
	addiu	$3,$0,0
	mfc2	$2,$24
	mtc2	$4,$15
	subu	$2,$0,$2
	addiu	$9,$2,-1
	c2	GTE_NCLIP
	.if	\gouraud
	lw	$8,12(\face)
	mtc2	$3,$8
	sw	$25,Input+8($16)
	sw	$5,Input+40($16)
	sw	$4,Input+56($16)
	mfc2	$3,$24
	lw	$6,16(\face)
	c2	GTE_DPCS
	or	$2,$2,$3
	andi	$4,$21,0x20
	or	$2,$2,$4
	addiu	$7,$4,-32
	lw	$5,20(\face)
	beqz	$2,$Lquad_next\@
	 addiu	$3,$3,-1
	mfc2	\col,$22
	mtc2	$8,$20
	mtc2	$6,$21
	lw	$6,0(\v1)
	mtc2	$5,$22
	and	$2,$9,$3
	and	$2,$2,$17
	c2	GTE_DPCT
	and	$2,$2,$7
	lw	$3,0(\v2)
	bltz	$2,$Lquad_next\@
	 nop
	lw	$2,0(\v3)
	sw	\w1,Input($16)
	sw	$6,Input+16($16)
	sw	$3,Input+32($16)
	sw	$2,Input+48($16)
	.else
	lw	\v0,0(\v1)
	mtc2	$3,$8
	sw	$25,Input+8($16)
	sw	$5,Input+40($16)
	sw	$4,Input+56($16)
	mfc2	$3,$24
	lw	$7,0(\v2)
	c2	GTE_DPCS
	or	$2,$2,$3
	andi	$4,$21,0x20
	or	$2,$2,$4
	addiu	$5,$4,-32
	lw	$6,0(\v3)
	beqz	$2,$Lquad_next\@
	 addiu	$3,$3,-1
	mfc2	\col,$22
	and	$2,$9,$3
	and	$2,$2,$17
	and	$2,$2,$5
	bltz	$2,$Lquad_next\@
	 nop
	sw	\w1,Input($16)
	sw	\v0,Input+16($16)
	sw	$7,Input+32($16)
	sw	$6,Input+48($16)
	.endif
	beqz	$4,$Lquad_clip_check\@
	 andi	$2,$21,0x3f
	bgez	$17,$Lquad_clip_check\@
	 nop
	quad_backface_cull $16,$Lquad_next\@
	 andi	$2,$21,0x3f
$Lquad_clip_check\@:
	beqz	$2,$Lquad_emit\@
	 nop
	sw	\out,Out($16)
	sw	\f3,Bucket($16)
	.if	\gouraud
	sw	\col,Color($16)
	sw	\col,Input+12($16)
	swc2	$20,Input+28($16)
	swc2	$21,Input+44($16)
	swc2	$22,Input+60($16)
	.else
	swc2	$22,Color($16)
	.endif
	lw	\v0,Stack($16)
	lw	\v1,Stack+4($16)
	lw	\v2,Stack+8($16)
	lw	\v3,Stack+12($16)
	lh	$2,12(\v0)
	lh	$3,12(\v1)
	sh	$2,Input+6($16)
	lh	$4,12(\v2)
	sh	$3,Input+22($16)
	lh	$2,12(\v3)
	sh	$4,Input+38($16)
	sh	$2,Input+54($16)
	move	$4,$16
	jal	\callee
	 addiu	$5,$0,4
	lw	\out,Out($16)
	lw	\lim,Limit($16)
	nop
	sltu	$2,\out,\lim
	bnez	$2,$Lquad_next\@
	 nop
	j	\next
	 sw	\out,Out($16)
$Lquad_emit\@:
	lw	\lim,Limit($16)
	lwl	\prev,2(\f3)
	.if	\gouraud
	sw	\col,4(\out)
	sltu	$4,\lim,\out
	swc2	$20,12(\out)
	swc2	$21,28(\out)
	swc2	$22,20(\out)
	lui	\lim,\len<<8
	swc2	$12,32(\out)
	swc2	$13,8(\out)
	srl	\prev,\prev,8
	sw	$20,16(\out)
	or	\prev,\prev,\lim
	swc2	$14,24(\out)
	.else
	swc2	$22,4(\out)
	sltu	$4,\lim,\out
	lui	\lim,\len<<8
	swc2	$12,20(\out)
	swc2	$13,8(\out)
	srl	\prev,\prev,8
	sw	$20,12(\out)
	or	\prev,\prev,\lim
	swc2	$14,16(\out)
	.endif
	sll	\lim,\out,8
	sw	\prev,0(\out)
	addiu	\out,\out,4*(\len+1)
	bnez	$4,$Lquad_end\@
	 swl	\lim,2(\f3)
$Lquad_next\@:
	lw	$2,EndFace($16)
	addiu	\face,\face,\stride
	bne	\face,$2,$Lquad_loop\@
	 nop
$Lquad_end\@:
	sw	\out,Out($16)
	.endm

	.macro	textured_triangles index,gouraud,base,out,end_reg,w0,v0,v1,f0,f2,area,flag20,bucket,tex0,tex1,tex2,sub_base,sub_page,sub_idx,sub_p2,lim,prev,stride,len,step,next
	lhu	$3,48+2*\index($22)
	lw	$16,4+4*\index($22)
	beqz	$3,\next
	 lui	\base,Scratch
	lhu	$2,TriArea(\base)
	nop
	sh	$2,MaxArea(\base)
	lw	\out,Out(\base)
	.if	\gouraud
	sll	$2,$3,2
	.else
	sll	$2,$3,1
	.endif
	addu	$2,$2,$3
	sll	$2,$2,2
	addu	\end_reg,$16,$2
$Lttri_loop\@:
	lw	$2,Vertices(\base)
	lw	\w0,0($16)
	lw	$17,4($16)
	sll	\v0,\w0,4
	andi	\v0,\v0,0x1ff0
	addu	\v0,\v0,$2
	sra	\v1,\w0,5
	andi	\v1,\v1,0x1ff0
	addu	\v1,\v1,$2
	sra	$5,\w0,14
	andi	$5,$5,0x1ff0
	addu	$5,$5,$2
	lw	\f0,4(\v0)
	lw	$9,4(\v1)
	lw	\f2,4($5)
	sw	\v0,Stack(\base)
	sw	\v1,Stack+4(\base)
	sw	$5,Stack+8(\base)
	swl	\f0,Input+5(\base)
	sb	\f0,Input+15(\base)
	swl	$9,Input+21(\base)
	sb	$9,Input+31(\base)
	swl	\f2,Input+37(\base)
	sb	\f2,Input+47(\base)
	and	$2,\f0,$9
	and	$2,$2,\f2
	andi	$2,$2,0x1f
	bnez	$2,$Lttri_next\@
	 nop
	lw	$3,8(\v0)
	lw	$4,8(\v1)
	lw	$2,8($5)
	mtc2	$3,$12
	mtc2	$2,$13
	mtc2	$4,$14
	or	$3,\f0,$9
	or	$3,$3,\f2
	c2	GTE_NCLIP
	lw	$4,Ot(\base)
	srl	$2,\w0,21
	andi	$2,$2,0xc0
	addu	$4,$4,$2
	lw	$2,Mode(\base)
	lui	$2,0x800
	and	$2,$17,$2
	mfc2	\area,$24
	andi	\flag20,$3,0x20
	addiu	$3,\flag20,-32
	or	$2,\area,\flag20
	beqz	$2,$Lttri_next\@
	 nop
	and	$2,\area,\w0
	and	$2,$2,$3
	bltz	$2,$Lttri_next\@
	 nop
	lhu	$3,Shift(\base)
	slt	$1,\f0,$9
	beqz	$1,1f
	 move	$2,\f0
	move	$2,$9
1:
	slt	$1,$2,\f2
	beqz	$1,2f
	 sra	$2,$2,19
	sra	$2,\f2,19
2:
	srav	$2,$2,$3
	slti	\bucket,$2,4096
	bnez	\bucket,3f
	 sll	$2,$2,2
	addiu	$2,$0,16380
3:
	addu	\bucket,$4,$2
	addiu	$2,$0,0
	.if	\gouraud
	lw	$9,8($16)
	lw	$4,12($16)
	lw	$3,16($16)
	mtc2	$2,$8
	mtc2	$9,$6
	mtc2	$9,$20
	mtc2	$4,$21
	mtc2	$3,$22
	nop
	nop
	c2	GTE_DPCT
	.else
	lw	$3,8($16)
	mtc2	$2,$8
	mtc2	$3,$6
	nop
	nop
	c2	GTE_DPCS
	.endif
	lw	$4,Mip(\base)
	lui	$3,7
	ori	$3,$3,0xffe0
	sra	$2,$17,4
	and	$2,$2,$3
	addu	$2,$2,$4
	lhu	$3,12($2)
	nop
	sltu	$1,$3,\area
	bnez	$1,4f
	 nop
	addi	$2,$2,16
4:
	.if	\gouraud
	mfc2	$9,$22
	.endif
	lw	\tex0,0($2)
	lw	\tex1,4($2)
	lw	\tex2,8($2)
	lw	$2,0(\v0)
	lw	$3,0(\v1)
	lw	$4,0($5)
	sw	$2,Input(\base)
	sw	$3,Input+16(\base)
	beqz	\flag20,$Lttri_area_check\@
	 sw	$4,Input+32(\base)
	bgez	\w0,$Lttri_rescale\@
	 nop
	tri_backface_cull \base,$Lttri_next\@
	 nop
$Lttri_rescale\@:
	rescale_verts \base,0,\v0,\v1,$5,$0,$Lttri_subdiv\@
$Lttri_push\@:
	.if	\gouraud
	lbu	$3,31($10)
	nop
	andi	$3,$3,0x3f
	or	$3,$3,$2
	sb	$3,31($10)
	.else
	sb	\sub_idx,28($10)
	.endif
	addiu	$10,$10,FrameSize
	sw	$11,0($10)
	sw	$9,4($10)
	j	$Lttri_midpoints\@
	 sw	\sub_p2,8($10)
$Lttri_area_check\@:
	lw	$2,TriArea(\base)
	bgez	\area,5f
	 subu	$3,$2,\area
	addu	$3,$2,\area
5:
	bgez	$3,$Lttri_emit\@
	 nop
$Lttri_subdiv\@:
	sw	\out,Out(\base)
	sw	$16,Current(\base)
	sw	\bucket,Bucket(\base)
	.if	\gouraud
	sw	$9,Color(\base)
	sw	\tex1,Texture(\base)
	swl	\tex0,Texture+1(\base)
	mfc2	$4,$20
	sll	$9,$9,8
	swl	$9,Input+14(\base)
	mfc2	$3,$21
	sll	$4,$4,8
	swl	$4,Input+30(\base)
	sll	$3,$3,8
	swl	$3,Input+46(\base)
	.else
	swc2	$22,Color(\base)
	sw	\tex1,Texture(\base)
	swl	\tex0,Texture+1(\base)
	.endif
	sh	\tex0,Input+6(\base)
	sh	\tex1,Input+22(\base)
	sh	\tex2,Input+38(\base)
	swc2	$12,Input+8(\base)
	swc2	$13,Input+40(\base)
	swc2	$14,Input+24(\base)
	begin_clipped_split 0,\sub_base,$10,\len
$Lttri_midpoints\@:
	project_clipped_midpoints 0,\gouraud,\sub_base,$10,$9,$11
	draw_clipped_edges 0,\gouraud,\sub_base,$10,$17,$15,\sub_page,$16,$11,\step
	lw	$3,Out(\sub_base)
	lw	$2,Limit(\sub_base)
	lw	$4,First(\sub_base)
	sltu	$2,$2,$3
	beqz	$2,$Lttri_child_start\@
	 addiu	\sub_idx,$0,3
	j	$Lttri_after_subdiv\@
	 sw	$4,Out(\sub_base)
$Lttri_child_start\@:
	addiu	$2,$0,3
$Lttri_child_body\@:
	bne	\sub_idx,$2,6f
	 sll	$2,\sub_idx,2
	addiu	$11,$10,16
	addiu	$9,$10,32
	j	8f
	 addiu	\sub_p2,$10,48
6:
	addu	$2,$10,$2
	lw	$11,0($2)
	sll	$2,\sub_idx,4
	addiu	$2,$2,16
	addu	$9,$10,$2
	beqz	\sub_idx,7f
	 addiu	$3,$10,16
	addiu	$2,\sub_idx,-1
	sll	$2,$2,4
	j	9f
	 addu	$2,$3,$2
7:
	addiu	$2,$10,48
9:
	move	\sub_p2,$2
8:
	lbu	$5,15($11)
	lbu	$3,15($9)
	lbu	$4,15(\sub_p2)
	and	$2,$5,$3
	and	$2,$2,$4
	andi	$2,$2,0x1f
	bnez	$2,$Lttri_child_dec\@
	 or	$2,$5,$3
	or	$2,$2,$4
	andi	$2,$2,0x20
	bnez	$2,$Lttri_child_recurse\@
	 addiu	$2,\sub_base,LastFrame
	lw	$4,Out(\sub_base)
	lwc2	$12,8($11)
	lwc2	$13,8($9)
	lwc2	$14,8(\sub_p2)
	swc2	$12,8($4)
	swc2	$13,8+\step($4)
	c2	GTE_NCLIP
	.if	\gouraud
	addiu	$6,$4,40
	lui	$3,0x7700
	lhu	$12,MaxArea(\sub_base)
	lwl	$2,Texture+1(\sub_base)
	lwr	$2,6($11)
	lw	$5,Texture(\sub_base)
	lwr	$5,6($9)
	sw	$2,12($4)
	mfc2	$2,$24
	swc2	$14,32($4)
	bgez	$2,10f
	 subu	$6,$6,$3
	subu	$2,$0,$2
10:
	sltu	$2,$12,$2
	sw	$6,0($4)
	bnez	$2,$Lttri_child_recurse\@
	 addiu	$2,\sub_base,LastFrame
	lwr	$2,6(\sub_p2)
	sw	$5,24($4)
	lw	$3,12($11)
	sw	$2,36($4)
	lw	$2,12($9)
	sw	$3,4($4)
	lw	$3,12(\sub_p2)
	sw	$2,16($4)
	lbu	$2,Color+3(\sub_base)
	sw	$3,28($4)
	sb	$2,7($4)
	sw	$4,Last(\sub_base)
	addiu	$4,$4,40
	sw	$4,Out(\sub_base)
	.else
	lw	$14,Color(\sub_base)
	addiu	$2,$4,32
	lui	$3,0x7900
	subu	$2,$2,$3
	sw	$2,0($4)
	lhu	$8,MaxArea(\sub_base)
	lwl	$5,Texture+1(\sub_base)
	lwr	$5,6($11)
	mfc2	$2,$24
	lw	$3,Texture(\sub_base)
	bgez	$2,10f
	 swc2	$14,24($4)
	subu	$2,$0,$2
10:
	sltu	$2,$8,$2
	sw	$14,4($4)
	bnez	$2,$Lttri_child_recurse\@
	 addiu	$2,\sub_base,LastFrame
	lwr	$3,6($9)
	sw	$5,12($4)
	lwr	$2,6(\sub_p2)
	sw	$3,20($4)
	sw	$2,28($4)
	sw	$4,Last(\sub_base)
	addiu	$4,$4,32
	sw	$4,Out(\sub_base)
	.endif
	j	$Lttri_child_loop\@
	 addiu	\sub_idx,\sub_idx,-1
$Lttri_child_recurse\@:
	.if	\gouraud
	bne	$10,$2,$Lttri_push\@
	 sll	$2,\sub_idx,6
	.else
	bne	$10,$2,$Lttri_push\@
	 nop
	.endif
$Lttri_child_dec\@:
	addiu	\sub_idx,\sub_idx,-1
$Lttri_child_loop\@:
	bgez	\sub_idx,$Lttri_child_body\@
	 addiu	$2,$0,3
	addiu	$2,\sub_base,Stack
	beq	$10,$2,$Lttri_finish\@
	 nop
	.if	\gouraud
	lbu	\sub_idx,-65($10)
	addiu	$10,$10,-FrameSize
	j	$Lttri_child_dec\@
	 srl	\sub_idx,\sub_idx,6
	.else
	lbu	\sub_idx,-68($10)
	j	$Lttri_child_dec\@
	 addiu	$10,$10,-FrameSize
	.endif
$Lttri_finish\@:
	finish_split \sub_base,$Lttri_after_subdiv\@
$Lttri_after_subdiv\@:
	lw	\out,Out(\base)
	lw	\lim,Limit(\base)
	lw	$16,Current(\base)
	sltu	$2,\out,\lim
	bnez	$2,$Lttri_next\@
	 nop
	j	\next
	 sw	\out,Out(\base)
$Lttri_emit\@:
	lw	\lim,Limit(\base)
	lwl	\prev,2(\bucket)
	.if	\gouraud
	swc2	$20,4(\out)
	swc2	$21,16(\out)
	swc2	$22,28(\out)
	sw	\tex0,12(\out)
	sw	\tex1,24(\out)
	sw	\tex2,36(\out)
	sltu	$5,\lim,\out
	swc2	$12,8(\out)
	swc2	$13,32(\out)
	swc2	$14,20(\out)
	.else
	swc2	$22,4(\out)
	sw	\tex0,12(\out)
	sw	\tex1,20(\out)
	sw	\tex2,28(\out)
	sltu	$5,\lim,\out
	swc2	$12,8(\out)
	swc2	$13,24(\out)
	swc2	$14,16(\out)
	.endif
	lui	\lim,\len<<8
	sll	$4,\out,8
	srl	\prev,\prev,8
	or	\prev,\prev,\lim
	sw	\prev,0(\out)
	addiu	\out,\out,4*(\len+1)
	bnez	$5,$Lttri_end\@
	 swl	$4,2(\bucket)
$Lttri_next\@:
	addiu	$16,$16,\stride
	bne	$16,\end_reg,$Lttri_loop\@
	 nop
$Lttri_end\@:
	sw	\out,Out(\base)
	.endm

	.macro	textured_quads index,gouraud,cnt,face,w0,w1,out,v0,f2,f3,ot,col,s_v0,v0_pos,area1,area2,flag20,flag20m,t1_neg,tex0,tex1,tex2,mip_ptr,mip_area,stride,len,step,next
	lhu	\cnt,48+2*\index($22)
	lw	\face,4+4*\index($22)
	beqz	\cnt,\next
	 lui	$14,Scratch
	lhu	$2,QuadArea($14)
	nop
	sh	$2,MaxArea($14)
	lw	\out,Out($14)
	.if	\gouraud
	lw	$3,0(\face)
	.else
	lw	$5,0(\face)
	.endif
	sll	$2,\cnt,1
	addu	$2,$2,\cnt
	sll	$2,$2,2+\gouraud
	addu	$2,\face,$2
	.if	\gouraud
	sw	$3,NextFace($14)
	.else
	sw	$5,NextFace($14)
	.endif
	sw	$2,EndFace($14)
$Ltquad_loop\@:
	lw	$4,Vertices($14)
	lw	\w0,NextFace($14)
	.if	\gouraud
	lw	$3,\stride(\face)
	.else
	lw	$5,\stride(\face)
	.endif
	sll	\v0,\w0,4
	andi	\v0,\v0,0x1ff0
	addu	\v0,\v0,$4
	sw	\v0,Stack($14)
	sra	$11,\w0,5
	lw	\w1,4(\face)
	.if	\gouraud
	sw	$3,NextFace($14)
	.else
	sw	$5,NextFace($14)
	.endif
	andi	$11,$11,0x1ff0
	addu	$11,$11,$4
	sw	$11,Stack+4($14)
	sra	$12,\w0,14
	lw	$3,4(\v0)
	andi	$12,$12,0x1ff0
	addu	$12,$12,$4
	sw	$12,Stack+8($14)
	sll	$13,\w1,4
	andi	$13,$13,0x1ff0
	lw	$2,4($11)
	swl	$3,Input+5($14)
	sb	$3,Input+15($14)
	addu	$13,$13,$4
	sw	$13,Stack+12($14)
	srl	$4,\w0,21
	lw	\f2,4($12)
	swl	$2,Input+21($14)
	sb	$2,Input+31($14)
	and	$5,$3,$2
	or	$6,$3,$2
	andi	$4,$4,0xc0
	lw	\f3,4($13)
	swl	\f2,Input+37($14)
	sb	\f2,Input+47($14)
	slt	$1,$3,$2
	beqz	$1,1f
	 move	$7,$3
	move	$7,$2
1:
	lw	\ot,Ot($14)
	lw	\col,8(\face)
	swl	\f3,Input+53($14)
	sb	\f3,Input+63($14)
	and	$2,\f2,\f3
	or	$3,\f2,\f3
	addu	\ot,\ot,$4
	lw	\s_v0,8(\v0)
	mtc2	\col,$6
	and	$2,$5,$2
	andi	$2,$2,0x1f
	bnez	$2,$Ltquad_next\@
	.if	\gouraud
	 or	$6,$6,$3
	.else
	 or	$8,$6,$3
	.endif
	lw	$5,8($11)
	mtc2	\s_v0,$14
	lui	$2,0x800
	slt	$1,$7,\f2
	beqz	$1,2f
	 and	$2,\w1,$2
	move	$7,\f2
2:
	slt	$1,$7,\f3
	lhu	$3,Shift($14)
	lw	$2,Mode($14)
	lw	$4,8($12)
	mtc2	$5,$12
	sw	$5,Input+24($14)
	beqz	$1,3f
	 sra	$7,$7,19
	sra	$7,\f3,19
3:
	srav	$7,$7,$3
	lw	$3,8($13)
	mtc2	$4,$13
	slti	$21,$7,4096
	bnez	$21,4f
	 sll	$7,$7,2
	addiu	$7,$0,16380
4:
	c2	GTE_NCLIP
	lw	\v0_pos,0(\v0)
	addu	$21,\ot,$7
	addiu	$2,$0,0
	mfc2	\area1,$24
	mtc2	$3,$15
	subu	\area1,$0,\area1
	addiu	\t1_neg,\area1,-1
	c2	GTE_NCLIP
	.if	\gouraud
	lw	$5,12(\face)
	mtc2	$2,$8
	sw	\s_v0,Input+8($14)
	sw	$4,Input+40($14)
	sw	$3,Input+56($14)
	mfc2	\area2,$24
	lw	$4,16(\face)
	c2	GTE_DPCS
	or	$2,\area1,\area2
	andi	\flag20,$6,0x20
	or	$2,$2,\flag20
	addiu	\flag20m,\flag20,-32
	lw	$3,20(\face)
	beqz	$2,$Ltquad_next\@
	 addiu	$6,\area2,-1
	mfc2	\col,$22
	mtc2	$5,$20
	mtc2	$4,$21
	lw	$11,0($11)
	mtc2	$3,$22
	and	$2,\t1_neg,$6
	and	$2,$2,\w0
	c2	GTE_DPCT
	and	$2,$2,\flag20m
	lw	$5,Mip($14)
	lw	$6,0($12)
	lui	$4,7
	bltz	$2,$Ltquad_next\@
	 ori	$4,$4,0xffe0
	sra	\mip_ptr,\w1,4
	and	\mip_ptr,\mip_ptr,$4
	addu	\mip_ptr,\mip_ptr,$5
	lw	$2,0($13)
	lhu	$5,12(\mip_ptr)
	sw	\v0_pos,Input($14)
	sw	$11,Input+16($14)
	sw	$6,Input+32($14)
	addu	\mip_area,\area1,\area2
	bgez	\mip_area,5f
	 sw	$2,Input+48($14)
	subu	\mip_area,$0,\mip_area
5:
	sltu	$1,$5,\mip_area
	.else
	lw	$15,0($11)
	mtc2	$2,$8
	sw	\s_v0,Input+8($14)
	sw	$4,Input+40($14)
	sw	$3,Input+56($14)
	mfc2	\area2,$24
	lw	$11,0($12)
	c2	GTE_DPCS
	or	$2,\area1,\area2
	andi	\flag20,$8,0x20
	or	$2,$2,\flag20
	addiu	\flag20m,\flag20,-32
	lw	$10,0($13)
	beqz	$2,$Ltquad_next\@
	 addiu	$3,\area2,-1
	mfc2	\col,$22
	and	$2,\t1_neg,$3
	and	$2,$2,\w0
	and	$2,$2,\flag20m
	lw	$4,Mip($14)
	lui	$3,7
	bltz	$2,$Ltquad_next\@
	 ori	$3,$3,0xffe0
	sra	\mip_ptr,\w1,4
	and	\mip_ptr,\mip_ptr,$3
	addu	\mip_ptr,\mip_ptr,$4
	lhu	$4,12(\mip_ptr)
	sw	\v0_pos,Input($14)
	sw	$15,Input+16($14)
	sw	$11,Input+32($14)
	addu	\mip_area,\area1,\area2
	bgez	\mip_area,5f
	 sw	$10,Input+48($14)
	subu	\mip_area,$0,\mip_area
5:
	sltu	$1,$4,\mip_area
	.endif
	bnez	$1,6f
	 nop
	addi	\mip_ptr,\mip_ptr,16
6:
	lw	\tex0,0(\mip_ptr)
	lw	\tex1,4(\mip_ptr)
	lw	\tex2,8(\mip_ptr)
	beqz	\flag20,$Ltquad_area_check\@
	 nop
	bgez	\w0,$Ltquad_rescale\@
	 nop
	quad_backface_cull $14,$Ltquad_next\@
	 nop
$Ltquad_rescale\@:
	rescale_verts $14,1,\v0,$11,$12,$13,$Ltquad_subdiv\@
$Ltquad_push_even\@:
	sw	$9,0($13)
	sw	$10,4($13)
	sw	$11,8($13)
	j	$Ltquad_midpoints\@
	 sw	$8,12($13)
$Ltquad_area_check\@:
	lw	$2,QuadArea($14)
	nop
	slt	$2,$2,\mip_area
	beqz	$2,$Ltquad_emit\@
	 nop
$Ltquad_subdiv\@:
	sw	\out,Out($14)
	sw	\face,Current($14)
	sw	$21,Bucket($14)
	.if	\gouraud
	sw	\col,Color($14)
	mfc2	$5,$20
	sll	\col,\col,8
	swl	\col,Input+14($14)
	mfc2	$4,$21
	sll	$5,$5,8
	swl	$5,Input+30($14)
	mfc2	$3,$22
	sll	$4,$4,8
	swl	$4,Input+46($14)
	sll	$3,$3,8
	swl	$3,Input+62($14)
	.else
	swc2	$22,Color($14)
	.endif
	sw	\tex1,Texture($14)
	swl	\tex0,Texture+1($14)
	srl	$2,\tex2,16
	sh	\tex0,Input+6($14)
	sh	\tex1,Input+22($14)
	sh	\tex2,Input+38($14)
	sh	$2,Input+54($14)
	begin_clipped_split 1,$15,$13,\len
$Ltquad_midpoints\@:
	project_clipped_midpoints 1,\gouraud,$15,$13,$12,$16
	draw_clipped_edges 1,\gouraud,$15,$13,$16,$12,$11,$17,$10,\step
	lw	$3,Out($15)
	lw	$2,Limit($15)
	lw	$4,First($15)
	sltu	$2,$2,$3
	beqz	$2,$Ltquad_child_start\@
	 addiu	$7,$0,3
	j	$Ltquad_after_subdiv\@
	 sw	$4,Out($15)
$Ltquad_child_start\@:
	addiu	$2,$7,-1
$Ltquad_child_body\@:
	andi	$4,$2,3
	sll	$3,$7,2
	addu	$3,$13,$3
	sll	$2,$7,4
	addiu	$2,$2,32
	addu	$10,$13,$2
	addiu	$11,$13,16
	sll	$2,$4,4
	addiu	$2,$2,32
	addu	$8,$13,$2
	lw	$9,0($3)
	lbu	$5,15($10)
	lbu	$3,15($11)
	lbu	$6,15($9)
	lbu	$4,15($8)
	and	$2,$6,$5
	and	$2,$2,$3
	and	$2,$2,$4
	andi	$2,$2,0x1f
	bnez	$2,$Ltquad_child_dec\@
	 or	$2,$6,$5
	or	$2,$2,$3
	or	$2,$2,$4
	andi	$2,$2,0x20
	bnez	$2,$Ltquad_child_recurse\@
	 addiu	$2,$15,LastFrame
	lw	$6,Out($15)
	lwc2	$12,8($10)
	lwc2	$13,8($9)
	lwc2	$14,8($11)
	swc2	$12,8+\step($6)
	swc2	$13,8($6)
	c2	GTE_NCLIP
	.if	\gouraud
	lw	$2,12($9)
	lw	$3,12($10)
	sw	$2,4($6)
	lw	$4,12($11)
	sw	$3,16($6)
	lw	$2,12($8)
	sw	$4,40($6)
	sw	$2,28($6)
	.else
	lw	$3,Color($15)
	addiu	$2,$6,40
	lui	$4,0x7700
	subu	$2,$2,$4
	sw	$2,0($6)
	sw	$3,4($6)
	lhu	$12,MaxArea($15)
	.endif
	mfc2	$5,$24
	lwc2	$12,8($8)
	lwl	$2,Texture+1($15)
	lw	$3,Texture($15)
	c2	GTE_NCLIP
	lwr	$2,6($9)
	lwr	$3,6($10)
	sw	$2,12($6)
	lwr	$4,6($11)
	sw	$3,12+\step($6)
	lwr	$2,6($8)
	sw	$4,12+3*\step($6)
	sw	$2,12+2*\step($6)
	mfc2	$2,$24
	.if	\gouraud
	lhu	$3,MaxArea($15)
	subu	$2,$5,$2
	bgez	$2,7f
	 swc2	$12,32($6)
	subu	$2,$0,$2
7:
	sltu	$2,$3,$2
	swc2	$14,44($6)
	bnez	$2,$Ltquad_child_recurse\@
	 addiu	$2,$15,LastFrame
	lbu	$3,Color+3($15)
	addiu	$2,$6,52
	lui	$4,0x7400
	subu	$2,$2,$4
	sw	$2,0($6)
	sb	$3,7($6)
	.else
	swc2	$12,24($6)
	subu	$2,$5,$2
	bgez	$2,7f
	 swc2	$14,32($6)
	subu	$2,$0,$2
7:
	sltu	$2,$12,$2
	bnez	$2,$Ltquad_child_recurse\@
	 addiu	$2,$15,LastFrame
	.endif
	sw	$6,Last($15)
	addiu	$6,$6,40+12*\gouraud
	sw	$6,Out($15)
	j	$Ltquad_child_loop\@
	 addiu	$7,$7,-1
$Ltquad_child_recurse\@:
	.if	\gouraud
	beq	$13,$2,$Ltquad_child_dec\@
	 sll	$2,$7,6
	lbu	$4,31($13)
	nop
	andi	$3,$4,0x3f
	or	$4,$3,$2
	sb	$4,31($13)
	beqz	$4,$Ltquad_push_even\@
	 addiu	$13,$13,FrameSize
	.else
	beq	$13,$2,$Ltquad_child_dec\@
	 andi	$4,$7,1
	sb	$7,28($13)
	beqz	$4,$Ltquad_push_even\@
	 addiu	$13,$13,FrameSize
	.endif
	sw	$8,0($13)
	sw	$9,4($13)
	sw	$10,8($13)
	j	$Ltquad_midpoints\@
	 sw	$11,12($13)
$Ltquad_child_dec\@:
	addiu	$7,$7,-1
$Ltquad_child_loop\@:
	bgez	$7,$Ltquad_child_body\@
	 addiu	$2,$7,-1
	addiu	$2,$15,Stack
	beq	$13,$2,$Ltquad_finish\@
	 nop
	.if	\gouraud
	lbu	$7,-65($13)
	addiu	$13,$13,-FrameSize
	j	$Ltquad_child_dec\@
	 srl	$7,$7,6
	.else
	lbu	$7,-68($13)
	j	$Ltquad_child_dec\@
	 addiu	$13,$13,-FrameSize
	.endif
$Ltquad_finish\@:
	finish_split $15,$Ltquad_after_subdiv\@
$Ltquad_after_subdiv\@:
	lw	\out,Out($14)
	lw	$2,Limit($14)
	lw	\face,Current($14)
	sltu	$2,\out,$2
	bnez	$2,$Ltquad_next\@
	 nop
	j	\next
	 sw	\out,Out($14)
$Ltquad_emit\@:
	lw	$2,Limit($14)
	lwl	$3,2($21)
	.if	\gouraud
	sw	\col,4(\out)
	sltu	$4,$2,\out
	sw	\tex0,12(\out)
	sw	\tex1,24(\out)
	sw	\tex2,48(\out)
	swl	\tex2,37(\out)
	swc2	$20,16(\out)
	swc2	$21,40(\out)
	swc2	$22,28(\out)
	lui	$2,\len<<8
	swc2	$12,44(\out)
	lw	$5,Input+24($14)
	swc2	$13,8(\out)
	srl	$3,$3,8
	sw	$5,20(\out)
	or	$3,$3,$2
	swc2	$14,32(\out)
	.else
	swc2	$22,4(\out)
	sltu	$4,$2,\out
	sw	\tex0,12(\out)
	sw	\tex1,20(\out)
	sw	\tex2,36(\out)
	swl	\tex2,29(\out)
	lui	$2,\len<<8
	swc2	$12,32(\out)
	lw	$5,Input+24($14)
	swc2	$13,8(\out)
	srl	$3,$3,8
	sw	$5,16(\out)
	or	$3,$3,$2
	swc2	$14,24(\out)
	.endif
	sll	$2,\out,8
	sw	$3,0(\out)
	addiu	\out,\out,4*(\len+1)
	bnez	$4,$Ltquad_end\@
	 swl	$2,2($21)
$Ltquad_next\@:
	lw	$2,EndFace($14)
	addiu	\face,\face,\stride
	bne	\face,$2,$Ltquad_loop\@
	 nop
$Ltquad_end\@:
	sw	\out,Out($14)
	.endm

/* race_render_clipped_sector_part(const void *sector_part)
 *   In:        $4 (a0) = track sector geometry part header (vertex table ptr
 *                        @ +0; F3..GT4 stream ptrs @ +4..+32; u32 vert_count
 *                        @ +44; u16 counts @ +48..+62); Scratchpad camera,
 *                        frustum, OT, prim, sector depth-shift (Shift=154),
 *                        and COP2 RT/TR/LLM/LCM/fog state loaded by caller
 *   Out:       updates Scratchpad Out (104) and links clipped/subdivided
 *              sector primitives into Ot (100)
 *   Clobbers:  $1-$15, $24-$25, hi/lo; Scratchpad Vertices (112) and clip/
 *              subdivision/mip workspace (156..944); COP2 RT reset to Q12
 *              identity (4096), TR zeroed, COP2 data V0-V1/RGBC/IR0-IR3/
 *              SXY0-SXYP/RGB0-RGB2/MAC0-MAC3/LZCS/LZCR and ctrl FLAG
 *   Preserves: $16-$23, $28-$31 */
	.globl	race_render_clipped_sector_part
	.ent	race_render_clipped_sector_part
race_render_clipped_sector_part:
	addiu	$sp,$sp,-8264
	sw	$22,8248($sp)
	move	$22,$4
	sw	$31,8256($sp)
	sw	$23,8252($sp)
	sw	$21,8244($sp)
	sw	$20,8240($sp)
	sw	$19,8236($sp)
	sw	$18,8232($sp)
	sw	$17,8228($sp)
	sw	$16,8224($sp)
	lw	$2,44($22)
	nop
	beqz	$2,$Ldone
	 addiu	$7,$sp,16
	lw	$10,0($22)
	addiu	$2,$sp,32
	lui	$1,Scratch
	sw	$2,Vertices($1)
	lw	$2,44($22)
	addiu	$17,$0,1
	sll	$2,$2,3
	addu	$2,$10,$2
	addiu	$16,$2,8
	lwc2	$0,0($10)
	lwc2	$1,4($10)
	lw	$13,12($10)
	c2	GTE_RTPS
$Lproject:
	bgez	$8,1f
	 sh	$8,0($7)
	subu	$8,$0,$8
1:
	bgez	$3,2f
	 move	$2,$8
	ori	$5,$5,2
2:
	bgez	$9,3f
	 sh	$9,2($7)
	subu	$9,$0,$9
3:
	bgez	$12,4f
	 or	$2,$2,$9
	ori	$5,$5,4
4:
	bgez	$6,5f
	 sh	$6,6($7)
	subu	$6,$0,$6
5:
	bgez	$4,6f
	 or	$2,$2,$6
	ori	$5,$5,8
6:
	bgez	$11,7f
	 sw	$2,12($7)
	ori	$5,$5,0x10
7:
	bgez	$15,8f
	 sw	$14,8($7)
	ori	$5,$5,0x20
8:
	mfc2	$8,$9
	mfc2	$9,$10
	mfc2	$6,$11
	cfc2	$15,$31
	mfc2	$14,$14
	c2	GTE_MVMVA_LLM_IR_SF1
	andi	$2,$8,0xffff
	lw	$4,8($10)
	sll	$3,$9,16
	or	$2,$2,$3
	mtc2	$2,$2
	mtc2	$6,$3
	mfc2	$3,$9
	mfc2	$12,$10
	c2	GTE_MVMVA_LCM_V1_SF1
	sh	$5,4($7)
	mtc2	$4,$0
	mtc2	$13,$1
	addiu	$10,$10,8
	addiu	$7,$7,16
	lw	$13,12($10)
	mfc2	$4,$9
	mfc2	$11,$10
	c2	GTE_RTPS
	bne	$10,$16,$Lproject
	 slt	$5,$6,$17
	ctc2	$0,$5
	ctc2	$0,$6
	ctc2	$0,$7
	addiu	$1,$0,4096
	ctc2	$1,$0
	ctc2	$0,$1
	ctc2	$1,$2
	ctc2	$0,$3
	ctc2	$1,$4
	plain_triangles 0,0,$12,$7,$6,$5,$8,$11,12,4,clip_and_emit_polygon,$Lf4
$Lf4:
	plain_quads 1,0,$19,$18,$24,$10,$11,$12,$13,$9,$14,$8,$3,$2,12,5,clip_and_emit_polygon,$Lg3
$Lg3:
	plain_triangles 2,1,$11,$8,$7,$6,$5,$12,20,6,ClipAndSubmitGouraudPolygon,$Lg4
$Lg4:
	plain_quads 3,1,$18,$19,$14,$9,$12,$13,$11,$8,$10,$24,$2,$3,24,8,ClipAndSubmitGouraudPolygon,$Lft3
$Lft3:
	textured_triangles 4,0,$12,$11,$19,$15,$7,$6,$8,$10,$13,$14,$9,$10,$17,$18,$13,$14,$6,$7,$3,$2,12,7,8,$Lft4
$Lft4:
	textured_quads 5,0,$3,$25,$17,$20,$16,$10,$9,$15,$24,$8,$18,$19,$5,$6,$7,$4,$9,$9,$15,$8,$2,$3,12,9,8,$Lgt3
$Lgt3:
	textured_triangles 6,1,$13,$10,$20,$14,$8,$7,$6,$11,$12,$15,$11,$17,$18,$19,$14,$12,$7,$8,$2,$3,20,9,12,$Lgt4
$Lgt4:
	textured_quads 7,1,$4,$18,$24,$19,$15,$9,$8,$10,$16,$17,$25,$20,$7,$8,$10,$9,$16,$8,$16,$7,$3,$4,24,12,12,$Ldone
$Ldone:
	lw	$31,8256($sp)
	lw	$23,8252($sp)
	lw	$22,8248($sp)
	lw	$21,8244($sp)
	lw	$20,8240($sp)
	lw	$19,8236($sp)
	lw	$18,8232($sp)
	lw	$17,8228($sp)
	lw	$16,8224($sp)
	jr	$31
	 addiu	$sp,$sp,8264
	.end	race_render_clipped_sector_part
