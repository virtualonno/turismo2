	.text
	.set	noreorder

	.globl	cd_get_sector
	.ent	cd_get_sector
cd_get_sector:
	j	CdGetSector
	nop
	.end	cd_get_sector
