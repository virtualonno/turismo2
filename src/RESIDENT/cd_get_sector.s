	.text
	.set	noreorder

# cd_get_sector(void *madr, int size)
#   Tail-jump forwarding stub to Sony LIBCD CdGetSector.
#   In:        none (arguments forwarded unchanged to CdGetSector)
#   Out:       none (return value from CdGetSector)
#   Clobbers:  at, v0, v1, a0-a3, t0-t9, hi, lo
#   Preserves: s0-s7, gp, sp, fp, ra
	.globl	cd_get_sector
	.ent	cd_get_sector
cd_get_sector:
	j	CdGetSector
	nop
	.end	cd_get_sector
