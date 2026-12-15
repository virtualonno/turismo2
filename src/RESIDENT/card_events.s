	.text
	.set	noreorder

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
