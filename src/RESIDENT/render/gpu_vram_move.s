	.text
	.set	noreorder
	.set	noat

# gpu_submit_vram_move(unsigned int *packet)
#   Stamps GP0 0x80000000 (VRAM-to-VRAM move) into packet[0] and tail-calls
#   gpu_write_gp0_words(packet, 4).
#   In:        $a0 = packet buffer
#   Out:       none
#   Clobbers:  $at, $v0, $v1, $a0-$a3, $t0-$t9, hi, lo
#   Preserves: $s0-$s7, $gp, $sp, $fp, $ra
	.globl	gpu_submit_vram_move
	.ent	gpu_submit_vram_move
gpu_submit_vram_move:
	lui	$v0, 0x8000
	sw	$v0, 0($a0)
	j	gpu_write_gp0_words
	addiu	$a1, $zero, 4
	.end	gpu_submit_vram_move

# gpu_submit_packet_words(const unsigned int *tagged_packet)
#   Extracts the upper word-count byte $at tagged_packet+3 into $a1, advances $a0
#   past the tag word, and falls through into gpu_write_gp0_words.
#   In:        $a0 = tagged GPU packet
#   Out:       none
#   Clobbers:  $at, $v0, $v1, $a0-$a3, $t0-$t9, hi, lo
#   Preserves: $s0-$s7, $gp, $sp, $fp, $ra
	.globl	gpu_submit_packet_words
	.ent	gpu_submit_packet_words
gpu_submit_packet_words:
	lbu	$a1, 3($a0)
	addiu	$a0, $a0, 4
	.end	gpu_submit_packet_words
