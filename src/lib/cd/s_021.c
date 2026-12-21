unsigned int CD_getsector(unsigned int addr, unsigned int size);

unsigned int CdGetSector(void *madr, unsigned int size)
{
    unsigned int pending;

    pending = CD_getsector(madr, size);
    return pending == 0;
}
