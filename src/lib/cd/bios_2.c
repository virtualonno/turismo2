static volatile unsigned char *cdStatus = (volatile unsigned char *)0x1f801800;
static volatile unsigned char *cdRequest = (volatile unsigned char *)0x1f801803;
static volatile unsigned int *cdDelay = (volatile unsigned int *)0x1f801020;
static volatile unsigned int *commonDelay = (volatile unsigned int *)0x1f801018;
static volatile unsigned int *dmaPriority = (volatile unsigned int *)0x1f8010f0;
static volatile unsigned int *cdDmaControl = (volatile unsigned int *)0x1f8010b8;
static volatile unsigned int *cdDmaAddress = (volatile unsigned int *)0x1f8010b0;
static volatile unsigned int *cdDmaBlock = (volatile unsigned int *)0x1f8010b4;

unsigned int CD_getsector(unsigned int addr, unsigned int size)
{
    *cdStatus = 0;
    *cdRequest = 128;
    *commonDelay = 0x20943;
    *cdDelay = 0x1323;
    *dmaPriority |= 0x8000;
    *cdDmaAddress = addr;
    *cdDmaBlock = size | 0x10000;
    while (!(*cdStatus & 0x40)) {
    }
    *cdDmaControl = 0x11000000;
    while (*cdDmaControl & 0x1000000) {
    }
    *cdDelay = 0x1325;
    return 0;
}
