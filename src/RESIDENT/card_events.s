	.text
	.set	noreorder

# card_event_flag_handlers
#   Nine-entry memory-card BIOS event handler jump table ORing event bits
#   0x001..0x100 into g_card_manager_state + 56 and returning 0.
#   In:        none
#   Out:       v0 = 0
#   Clobbers:  a0, a1
#   Preserves: s0-s7, gp, sp, fp, ra
	.globl	card_event_flag_handlers
	.ent	card_event_flag_handlers
card_event_flag_handlers:
	j	.Lcard_event
	addiu	$5,$zero,1
	j	.Lcard_event
	addiu	$5,$zero,2
	j	.Lcard_event
	addiu	$5,$zero,4
	j	.Lcard_event
	addiu	$5,$zero,8
	j	.Lcard_event
	addiu	$5,$zero,16
	j	.Lcard_event
	addiu	$5,$zero,32
	j	.Lcard_event
	addiu	$5,$zero,64
	j	.Lcard_event
	addiu	$5,$zero,128
	addiu	$5,$zero,256
.Lcard_event:
	la	$4,g_card_manager_state
	lhu	$2,56($4)
	nop
	or	$2,$2,$5
	sh	$2,56($4)
	jr	$ra
	move	$2,$zero
	.end	card_event_flag_handlers
