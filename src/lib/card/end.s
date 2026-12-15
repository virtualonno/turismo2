; _ExitCard: writes three nops over the kernel exception handler's words at +$70..+$7b.
	opt	c+
#include <hilo.h>
#include <kernel_call.h>

	xref	EnterCriticalSection
	xref	ExitCriticalSection
	xref	FlushCache
	xdef	_ExitCard

	section	.text

_ExitCard:
	sw	ra,saved_ra
	jal	EnterCriticalSection
	nop
	addiu	t1,zero,86
	addiu	t2,zero,$b0
	jalr	t2
	nop
	lw	v0,C0TBL_EXCEPTION(v0)
	lui	t2,HI(.Lpatch)
	addiu	t2,t2,LO(.Lpatch)
	lui	t1,HI(.Lpatch_end)
	addiu	t1,t1,LO(.Lpatch_end)
.Lcopy:
	lw	v1,0(t2)
	nop
	sw	v1,$70(v0)
	addiu	t2,t2,4
	bne	t2,t1,.Lcopy
	addiu	v0,v0,4
	jal	FlushCache
	nop
	jal	ExitCriticalSection
	nop
	lw	ra,saved_ra
	nop
	jr	ra
	nop
.Lpatch:
	nop
	nop
	nop
.Lpatch_end:
	nop

bss	group	bss
	section	.bss,bss
saved_ra:
	dsw	1
unused:			; 12 bytes: nothing reads them
	dsw	3
