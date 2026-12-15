#include <asm.h>
#include <kernel_call.h>

	.set	noreorder
	.text
	.word	0x00017350, 0x00460000	/* "Ps", a byte that differs by library, then five more; nothing reads them */
	.globl	puts
puts:
	KERNEL_JUMP(0xb0, 63)
	nop
	nop
