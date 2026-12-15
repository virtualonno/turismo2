; LIBCARD C112
	opt	c+,at-,m-
	include	"kernel.inc"

	xdef	_bu_init

	section	.text

_bu_init:
	bios	$a0,$70
