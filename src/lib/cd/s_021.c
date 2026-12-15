unsigned int CD_getsector(unsigned int addr, unsigned int size);

unsigned int CdGetSector(void *arg1, unsigned int arg2)
{
    unsigned int var1;

    var1 = CD_getsector(arg1, arg2);
    return var1 == 0;
}
