	.text
	.set	noreorder
	.set	noat

	.equ	RTPS,0x180001
	.equ	NCLIP,0x1400006

	.equ	Ot,100
	.equ	Out,104
	.equ	Shift,152
	.equ	Flip,920
	.equ	Color,944
	.equ	PairSize,12
	.equ	QuadSize,24
	.equ	DepthShift,0
	.equ	Buckets,4096

# render_shaded_quad_strip_gte(void *spad, const void *strip_stream)
#   Transforms packed quad-strip vertex pairs via GTE RTPS/NCLIP and links
#   Gouraud-shaded POLY_G4 primitives into the Scratchpad ordering table.
#   In:        a0 = Scratchpad render context, a1 = quad-strip stream;
#              COP2 RT/TR/OFX/OFY/H/DQA/DQB loaded by caller
#   Out:       updates Scratchpad Out cursor and links POLY_G4 into OT
#   Clobbers:  at, v0, v1, a0-a3, t0-t9; COP2 V0/IR/SXY/SZ/MAC/FLAG
#   Preserves: s0-s7, gp, sp, fp, ra
	.macro gt2_render_shaded_quad_strip_gte zero=$0,at=$1,v0=$2,v1=$3,a0=$4,a1=$5,a2=$6,a3=$7,t0=$8,t1=$9,t2=$10,t3=$11,t4=$12,t5=$13,t6=$14,t7=$15,s0=$16,s1=$17,s2=$18,s3=$19,s4=$20,s5=$21,s6=$22,s7=$23,t8=$24,t9=$25,k0=$26,k1=$27,gp=$28,sp=$29,fp=$30,ra=$31,GTE_VXY0=$0,GTE_VZ0=$1,GTE_VXY1=$2,GTE_VZ1=$3,GTE_VXY2=$4,GTE_VZ2=$5,GTE_RGBC=$6,GTE_IR0=$8,GTE_IR1=$9,GTE_IR2=$10,GTE_IR3=$11,GTE_SXY0=$12,GTE_SXY1=$13,GTE_SXY2=$14,GTE_SXYP=$15,GTE_RGB0=$16,GTE_SZ1=$17,GTE_SZ2=$18,GTE_SZ3=$19,GTE_RGB1=$21,GTE_RGB2=$22,GTE_MAC0=$24,GTE_MAC1=$25,GTE_MAC2=$26,GTE_MAC3=$27,GTE_IRGB=$28,GTE_ORGB=$29,GTE_LZCS=$30,GTE_LZCR=$31,GTE_RT11_RT12=$0,GTE_RT13_RT21=$1,GTE_RT22_RT23=$2,GTE_RT31_RT32=$3,GTE_RT33=$4,GTE_TRX=$5,GTE_TRY=$6,GTE_TRZ=$7,GTE_LIGHT0=$8,GTE_LIGHT1=$9,GTE_LIGHT2=$10,GTE_LIGHT3=$11,GTE_LIGHT4=$12,GTE_COLOR0=$16,GTE_COLOR1=$17,GTE_COLOR2=$18,GTE_COLOR3=$19,GTE_COLOR4=$20,GTE_RFC=$21,GTE_GFC=$22,GTE_BFC=$23,GTE_OFX=$24,GTE_OFY=$25,GTE_H=$26,GTE_DQA=$27,GTE_DQB=$28,GTE_FLAG=$31
	.set push
	addiu	$sp,$sp,-32
	sw	\s5,20($sp)
	move	\s5,\a0
	move	\t2,\a1
	sw	\s7,28($sp)
	sw	\s6,24($sp)
	sw	\s4,16($sp)
	sw	\s3,12($sp)
	sw	\s2,8($sp)
	sw	\s1,4($sp)
	sw	\s0,0($sp)
	lw	\a2,0(\t2)
	addiu	\t2,\t2,4
	lw	\t3,Out(\s5)
	lhu	\s7,Shift(\s5)
	lw	\v0,Ot(\s5)
	lb	\s1,Flip(\s5)
	addiu	\s6,\v0,4

$Lstrip:
	lw	\a1,0(\t2)
	lw	\t4,4(\t2)
	mtc2 \a1, \GTE_VXY0
	mtc2 \t4, \GTE_VZ0
	addiu	\t9,\zero,0
	c2	RTPS
	srl	\v1,\t4,16
	lw	\v0,8(\t2)
	lw	\a1,PairSize(\t2)
	lw	\t4,PairSize+4(\t2)
	cfc2 \a0, \GTE_FLAG
	mtc2 \v0, \GTE_VXY0
	mtc2 \v1, \GTE_VZ0
	addiu	\t1,\zero,0
	c2	RTPS
	addiu	\t2,\t2,PairSize
	sll	\v0,\a2,1
	addu	\v0,\v0,\a2
	sll	\v0,\v0,2
	addu	\s0,\t2,\v0
	lw	\s4,Color(\s5)
	lui	\s3,0x2800
	addiu	\s2,\zero,5
	mtc2 \a1, \GTE_VXY0
	mtc2 \t4, \GTE_VZ0
	cfc2 \v0, \GTE_FLAG
	addiu	\t5,\zero,-1
	or	\t6,\a0,\v0

$Lquad:
	swc2 \t4, 12(\t3)
	swc2 \t6, 20(\t3)
	mfc2 \v0, \GTE_SXY1
	mfc2 \v1, \GTE_RGB0
	mfc2 \a0, \GTE_SZ1
	mfc2 \a1, \GTE_SZ2
	mfc2 \a3, \GTE_SZ3
	c2	RTPS
	lw	\t0,8(\t2)
	sw	\t9,8(\t3)
	sw	\v0,16(\t3)
	move	\t9,\v0
	srl	\a2,\t1,31
	slt	\at,\v1,\a0
	bne	\at,\a2,1f
	 sra	\t1,\t1,31
	move	\v1,\a0
1:
	slt	\at,\v1,\a1
	bne	\at,\a2,2f
	 srl	\t1,\t1,8
	move	\v1,\a1
2:
	cfc2 \t7, \GTE_FLAG
	c2	NCLIP
	lw	\t8,PairSize(\t2)
	and	\t1,\t1,\s4
	or	\t1,\t1,\s3
	srl	\v0,\t4,16
	mtc2 \t0, \GTE_VXY0
	mtc2 \v0, \GTE_VZ0
	mfc2 \t0, \GTE_MAC0
	c2	RTPS
	lw	\t4,PairSize+4(\t2)
	slt	\at,\v1,\a3
	bne	\at,\a2,3f
	 sra	\v1,\v1,DepthShift
	sra	\v1,\a3,DepthShift
3:
	sllv	\v1,\v1,\s7
	sra	\v1,\v1,13
	slti	\at,\v1,Buckets
	bnez	\at,4f
	 sll	\v1,\v1,2
	addiu	\v1,\zero,(Buckets-1)*4
4:
	addu	\v1,\v1,\s6
	lwl	\a0,2(\v1)
	sw	\t1,4(\t3)
	sb	\s2,3(\t3)
	cfc2 \a1, \GTE_FLAG
	c2	NCLIP
	bltz	\t5,$Lskip
	 addiu	\t2,\t2,PairSize
	sll	\v0,\t3,8
	swl	\a0,2(\t3)
	swl	\v0,2(\v1)
	addiu	\t3,\t3,QuadSize
$Lskip:
	move	\t5,\t6
	or	\t6,\t7,\a1
	or	\t5,\t5,\t6
	mtc2 \t8, \GTE_VXY0
	mtc2 \t4, \GTE_VZ0
	mfc2 \v0, \GTE_MAC0
	nor	\t0,\t0,\zero
	bgez	\s1,5f
	 and	\t1,\t0,\v0
	or	\t1,\t0,\v0
5:
	bne	\t2,\s0,$Lquad
	 xor	\t1,\t1,\s1
	lw	\a2,-PairSize(\t2)
	addiu	\t2,\t2,4-PairSize
	bnez	\a2,$Lstrip
	 sw	\t3,Out(\s5)

	lw	\s7,28($sp)
	lw	\s6,24($sp)
	lw	\s5,20($sp)
	lw	\s4,16($sp)
	lw	\s3,12($sp)
	lw	\s2,8($sp)
	lw	\s1,4($sp)
	lw	\s0,0($sp)
	jr	\ra
	 addiu	$sp,$sp,32
	.set pop
	.endm

	.globl	render_shaded_quad_strip_gte
	.ent	render_shaded_quad_strip_gte
render_shaded_quad_strip_gte:
	gt2_render_shaded_quad_strip_gte
	.end	render_shaded_quad_strip_gte
