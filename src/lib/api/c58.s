; LIBAPI C58
	opt	c+,at-,m-
	include	"kernel.inc"

	xdef	_exit

	section	.text

_exit:
	bios	$a0,$3a
