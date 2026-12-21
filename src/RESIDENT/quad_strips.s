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
	.globl	render_shaded_quad_strip_gte
	.ent	render_shaded_quad_strip_gte
render_shaded_quad_strip_gte:
	addiu	$sp,$sp,-32
	sw	$21,20($sp)
	move	$21,$4
	move	$10,$5
	sw	$23,28($sp)
	sw	$22,24($sp)
	sw	$20,16($sp)
	sw	$19,12($sp)
	sw	$18,8($sp)
	sw	$17,4($sp)
	sw	$16,0($sp)
	lw	$6,0($10)
	addiu	$10,$10,4
	lw	$11,Out($21)
	lhu	$23,Shift($21)
	lw	$2,Ot($21)
	lb	$17,Flip($21)
	addiu	$22,$2,4

$Lstrip:
	lw	$5,0($10)
	lw	$12,4($10)
	mtc2	$5,$0
	mtc2	$12,$1
	addiu	$25,$0,0
	c2	RTPS
	srl	$3,$12,16
	lw	$2,8($10)
	lw	$5,PairSize($10)
	lw	$12,PairSize+4($10)
	cfc2	$4,$31
	mtc2	$2,$0
	mtc2	$3,$1
	addiu	$9,$0,0
	c2	RTPS
	addiu	$10,$10,PairSize
	sll	$2,$6,1
	addu	$2,$2,$6
	sll	$2,$2,2
	addu	$16,$10,$2
	lw	$20,Color($21)
	lui	$19,0x2800
	addiu	$18,$0,5
	mtc2	$5,$0
	mtc2	$12,$1
	cfc2	$2,$31
	addiu	$13,$0,-1
	or	$14,$4,$2

$Lquad:
	swc2	$12,12($11)
	swc2	$14,20($11)
	mfc2	$2,$13
	mfc2	$3,$16
	mfc2	$4,$17
	mfc2	$5,$18
	mfc2	$7,$19
	c2	RTPS
	lw	$8,8($10)
	sw	$25,8($11)
	sw	$2,16($11)
	move	$25,$2
	srl	$6,$9,31
	slt	$1,$3,$4
	bne	$1,$6,1f
	 sra	$9,$9,31
	move	$3,$4
1:
	slt	$1,$3,$5
	bne	$1,$6,2f
	 srl	$9,$9,8
	move	$3,$5
2:
	cfc2	$15,$31
	c2	NCLIP
	lw	$24,PairSize($10)
	and	$9,$9,$20
	or	$9,$9,$19
	srl	$2,$12,16
	mtc2	$8,$0
	mtc2	$2,$1
	mfc2	$8,$24
	c2	RTPS
	lw	$12,PairSize+4($10)
	slt	$1,$3,$7
	bne	$1,$6,3f
	 sra	$3,$3,DepthShift
	sra	$3,$7,DepthShift
3:
	sllv	$3,$3,$23
	sra	$3,$3,13
	slti	$1,$3,Buckets
	bnez	$1,4f
	 sll	$3,$3,2
	addiu	$3,$0,(Buckets-1)*4
4:
	addu	$3,$3,$22
	lwl	$4,2($3)
	sw	$9,4($11)
	sb	$18,3($11)
	cfc2	$5,$31
	c2	NCLIP
	bltz	$13,$Lskip
	 addiu	$10,$10,PairSize
	sll	$2,$11,8
	swl	$4,2($11)
	swl	$2,2($3)
	addiu	$11,$11,QuadSize
$Lskip:
	move	$13,$14
	or	$14,$15,$5
	or	$13,$13,$14
	mtc2	$24,$0
	mtc2	$12,$1
	mfc2	$2,$24
	nor	$8,$8,$0
	bgez	$17,5f
	 and	$9,$8,$2
	or	$9,$8,$2
5:
	bne	$10,$16,$Lquad
	 xor	$9,$9,$17
	lw	$6,-PairSize($10)
	addiu	$10,$10,4-PairSize
	bnez	$6,$Lstrip
	 sw	$11,Out($21)

	lw	$23,28($sp)
	lw	$22,24($sp)
	lw	$21,20($sp)
	lw	$20,16($sp)
	lw	$19,12($sp)
	lw	$18,8($sp)
	lw	$17,4($sp)
	lw	$16,0($sp)
	jr	$31
	 addiu	$sp,$sp,32
	.end	render_shaded_quad_strip_gte
