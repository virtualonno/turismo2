; _patch_card: writes a jump to .Lhook over five words at +$28 of the address the exception handler's
; words at +$70 and +$74 load. _patch_card2: exchanges the four words at ChangeClearPAD's entry + $9c8
; with .Lswap's four, which call .Lswap; a second call exchanges them back.
	opt	c+
#include <hilo.h>
#include <kernel_call.h>

	xref	EnterCriticalSection
	xref	FlushCache
	xdef	_patch_card_info
	xdef	_patch_card
	xdef	_patch_card2
	xdef	_copy_memcard_patch

	section	.text

_patch_card_info:
	sw	ra,saved_ra
	addiu	t1,zero,87
	addiu	t2,zero,$b0
	jalr	ra,t2
	nop
	addiu	t2,zero,9
	lw	v0,$16c(v0)
	nop
	addi	v1,v0,$1988
	opt	m-
	jal	FlushCache
	sw	zero,0(v1)
	opt	m+
	lw	ra,saved_ra
	nop
	jr	ra
	nop

.Lmemcard_patch:
	lhu	t7,10(v1)
	lui	t0,0
	or	t8,t7,v0
	ori	t9,t8,$12
	sh	t9,10(v1)
	addiu	t0,zero,40
.Ldelay40:
	addiu	t0,t0,-1
	bne	t0,zero,.Ldelay40
	nop
	jr	ra
	nop
.Lhook:
	lw	v0,$1074(v1)
	nop
	andi	v0,v0,$80
	beq	v0,zero,.Lhook_done
	nop
.Lhook_wait:
	lw	v0,$1044(v1)
	nop
	andi	v0,v0,$80
	bne	v0,zero,.Lhook_wait
	nop
	lui	v0,1
	lw	v0,-$2004(v0)
	nop
	jr	v0
	nop
.Lhook_done:
	jr	ra
	nop
.Lmemcard_patch_end:

.Lhook_jump:
	lui	v0,$a001
	addiu	v0,v0,-$2054
	jr	v0
	nop
	nop
.Lhook_jump_end:

.Lswap_jump:
	lui	t0,$a001
	addiu	t0,t0,-$2080
	jalr	ra,t0
	nop
	nop
.Lswap_jump_end:

_patch_card:
	sw	ra,saved_ra
	jal	EnterCriticalSection
	nop
	addiu	t1,zero,86
	addiu	t2,zero,$b0
	jalr	ra,t2
	nop
	lw	v0,C0TBL_EXCEPTION(v0)
	nop
	lw	v1,$70(v0)
	nop
	andi	t1,v1,$ffff
	sll	t1,t1,16
	lw	v1,$74(v0)
	nop
	andi	t2,v1,$ffff
	addu	v1,t1,t2
	addiu	v0,v1,$28
	la	t2,.Lhook_jump
	la	t1,.Lhook_jump_end
.Lcopy1:
	lw	v1,0(t2)
	nop
	sw	v1,0(v0)
	addiu	t2,t2,4
	bne	t2,t1,.Lcopy1
	addiu	v0,v0,4
	opt	m-
	lui	at,1
	jal	FlushCache
	sw	v0,-$2004(at)
	opt	m+
	lw	ra,saved_ra
	nop
	jr	ra
	nop

_patch_card2:
	sw	ra,saved_ra
	jal	EnterCriticalSection
	nop
	addiu	t1,zero,87
	addiu	t2,zero,$b0
	jalr	ra,t2
	nop
	lw	v0,B0TBL_CHANGECLEARPAD(v0)
	nop
	lw	v1,$9c8(v0)
	la	t2,.Lswap_jump
	la	t1,.Lswap_jump_end
.Lcopy2:
	lw	t0,0(t2)
	nop
	sw	t0,$9c8(v0)
	addiu	t2,t2,4
	bne	t2,t1,.Lcopy2
	addiu	v0,v0,4
	jal	FlushCache
	nop
	lw	ra,saved_ra
	nop
	jr	ra
	nop

_copy_memcard_patch:
	ori	v0,zero,$df80
	la	t2,.Lmemcard_patch
	la	t1,.Lmemcard_patch_end
.Lcopy3:
	lw	v1,0(t2)
	nop
	sw	v1,0(v0)
	addiu	t2,t2,4
	bne	t2,t1,.Lcopy3
	addiu	v0,v0,4
	jr	ra
	nop
	nop
	nop
	nop

bss	group	bss
	section	.bss,bss
saved_ra:
	dsw	1
unused:			; 12 bytes: nothing reads them
	dsw	3
