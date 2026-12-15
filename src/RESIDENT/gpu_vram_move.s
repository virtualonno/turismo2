	.text
	.set	noreorder
	.set	noat

	.globl	gpu_submit_vram_move
	.ent	gpu_submit_vram_move
gpu_submit_vram_move:
	lui	$2, 0x8000
	sw	$2, 0($4)
	j	gpu_write_gp0_words
	addiu	$5, $0, 4
	.end	gpu_submit_vram_move

	.globl	gpu_submit_packet_words
	.ent	gpu_submit_packet_words
gpu_submit_packet_words:
	lbu	$5, 3($4)
	addiu	$4, $4, 4
	.end	gpu_submit_packet_words
