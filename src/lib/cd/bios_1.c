/*
 * Low-level CD-ROM BIOS interface, interrupt handler, and command transport.
 */
#include <sys/types.h>
#include <stdio.h>
#include <libetc.h>
#include "cd_int.h"
#include "runtime/etc_int.h"

#define INTR_FLAG_ACK	1
#define INTR_FLAG_SYNC	2
#define INTR_FLAG_READY	4

/* "Ps", a byte that differs by library, then five more; nothing reads them */
static u_char lib_id[8] = { 'P', 's', 0x04, 0, 0, 0, 0x46, 0 };

CdlCB CD_cbsync = 0;
CdlCB CD_cbready = 0;
int CD_debug = 0;
int CD_status = 0;
int CD_status1 = 0;
int CD_nopen = 0;
CdlLOC CD_pos = { 2, 0, 0, 0 };
u_char CD_mode = 0;
u_char CD_com = 0;
int DS_active = 0;

char *CD_comstr[CD_COM_MAX] = {
    "CdlSync", "CdlNop", "CdlSetloc", "CdlPlay",
    "CdlForward", "CdlBackward", "CdlReadN", "CdlStandby",
    "CdlStop", "CdlPause", "CdlReset", "CdlMute",
    "CdlDemute", "CdlSetfilter", "CdlSetmode", "?",
    "CdlGetlocL", "CdlGetlocP", "?", "CdlGetTN",
    "CdlGetTD", "CdlSeekL", "CdlSeekP", "?",
    "?", "?", "?", "CdlReadS",
    "?", "?", "?", "?",
};

char *CD_intstr[CD_INT_MAX] = {
    "NoIntr", "DataReady", "Complete", "Acknowledge",
    "DataEnd", "DiskError", "?", "?",
};

static struct {
    int sync[CD_COM_MAX];
    int ready[CD_COM_MAX];
    int stat[CD_COM_MAX];
    int nparam[CD_COM_MAX];
} Com = {
    { 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 0, 0, 0, 0, 0,
      0, 0, 1, 0, 0, 1, 1, 0, 0, 0, 1, 0, 0, 0, 0, 0 },
    { 0, 0, 0, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0,
      0, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0 },
    { 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
      0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1 },
    { 0, 0, 3, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 2, 1, 0,
      0, 0, 1, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
};

static volatile u_char *CD_REG0 = (volatile u_char *)CDROM_REG0_ADDR;
static volatile u_char *CD_REG3 = (volatile u_char *)CDROM_REG3_ADDR;
static volatile u_long *COM_DELAY = (volatile u_long *)COM_DELAY_ADDR;
static volatile u_char *CD_REG1 = (volatile u_char *)CDROM_REG1_ADDR;
static volatile u_char *CD_REG2 = (volatile u_char *)CDROM_REG2_ADDR;
static volatile u_short *SPU_REG = (volatile u_short *)SPU_REG_BASE;

static volatile u_char Intr[3] = { 0 };
static u_char Result[3][CD_RESULT_SIZE];

static struct {
    int time;
    int cnt;
    char *func;
} Alarm;

u_long StMode;

static inline void callback(void);

static inline void cpy(u_char *dst, volatile u_char *src, int n)
{
    if (dst) {
        while (n--)
            *dst++ = *src++;
    }
}

static inline void set_alarm(char *func)
{
    Alarm.time = VSync(-1) + CD_ALARM_VSYNC;
    Alarm.cnt = 0;
    Alarm.func = func;
}

static inline int get_alarm(void)
{
    if (Alarm.time < VSync(-1) || Alarm.cnt++ > CD_ALARM_LIMIT) {
        puts("CD timeout: ");
        printf("%s:(%s) Sync=%s, Ready=%s\n", Alarm.func, CD_comstr[CD_com],
               CD_intstr[Intr[0]], CD_intstr[Intr[1]]);
        CD_flush();
        return -1;
    }
    return 0;
}

static int getintr(void)
{
    volatile u_char intr;
    volatile u_char result[CD_RESULT_SIZE];
    int i, nres;
    int err = 0;

    *CD_REG0 = CD_BANK_INTR;
    if ((intr = *CD_REG3 & CD_INT_MASK) == 0)
        return 0;
    while (intr != (*CD_REG3 & CD_INT_MASK))
        intr = *CD_REG3 & CD_INT_MASK;
    for (nres = 0; nres < CD_RESULT_SIZE; nres++) {
        if (!(*CD_REG0 & CD_STAT_RSLRRDY))
            break;
        result[nres] = *CD_REG1;
    }
    for (i = nres; i < CD_RESULT_SIZE; i++)
        result[i] = 0;
    *CD_REG0 = CD_BANK_INTR;
    *CD_REG3 = CD_INT_MASK;
    *CD_REG2 = CD_INT_MASK;
    if (intr != CdlAcknowledge || Com.stat[CD_com]) {
        if (!(CD_status & CdlStatShellOpen) && (result[0] & CdlStatShellOpen))
            CD_nopen++;
        CD_status = result[0];
        CD_status1 = result[1];
        err = CD_status & CD_STAT_ERROR_BITS;
    }
    if (intr == CdlDiskError && CD_debug >= 3) {
        printf("DiskError: ");
        if (CD_debug >= 3)
            printf("com=%s,code=(%02x:%02x)\n", CD_comstr[CD_com], CD_status, CD_status1);
    }
    switch (intr) {
    case CdlAcknowledge:
        if (err) {
            Intr[0] = CdlDiskError;
            cpy(Result[0], result, CD_RESULT_SIZE);
            return INTR_FLAG_SYNC;
        }
        if (Com.sync[CD_com]) {
            Intr[0] = CdlAcknowledge;
            cpy(Result[0], result, CD_RESULT_SIZE);
            return INTR_FLAG_ACK;
        }
        Intr[0] = CdlComplete;
        cpy(Result[0], result, CD_RESULT_SIZE);
        return INTR_FLAG_SYNC;
    case CdlComplete:
        Intr[0] = err ? CdlDiskError : CdlComplete;
        cpy(Result[0], result, CD_RESULT_SIZE);
        return INTR_FLAG_SYNC;
    case CdlDataReady:
        if (err && nres == 1)
            err = 0;
        Intr[1] = err ? CdlDiskError : CdlDataReady;
        cpy(Result[1], result, CD_RESULT_SIZE);
        *CD_REG0 = CD_BANK_COMMAND;
        *CD_REG3 = CD_REQ_CLEAR;
        return INTR_FLAG_READY;
    case CdlDataEnd:
        Intr[1] = Intr[2] = CdlDataEnd;
        cpy(Result[2], result, CD_RESULT_SIZE);
        cpy(Result[1], result, CD_RESULT_SIZE);
        return INTR_FLAG_READY;
    case CdlDiskError:
        Intr[0] = Intr[1] = CdlDiskError;
        cpy(Result[0], result, CD_RESULT_SIZE);
        cpy(Result[1], result, CD_RESULT_SIZE);
        return INTR_FLAG_SYNC | INTR_FLAG_READY;
    }
    puts("CDROM: unknown intr");
    printf("(%d)\n", intr);
    return 0;
}

static inline void callback(void)
{
    int reg_index;
    int cb_flags;

    reg_index = *CD_REG0 & CD_STAT_INDEX_MASK;
    while ((cb_flags = getintr()) != 0) {
        if (cb_flags & INTR_FLAG_READY) {
            if (CD_cbready)
                (*CD_cbready)(Intr[1], Result[1]);
        }
        if (cb_flags & INTR_FLAG_SYNC) {
            if (CD_cbsync)
                (*CD_cbsync)(Intr[0], Result[0]);
        }
    }
    *CD_REG0 = reg_index;
}

int CD_sync(int mode, u_char *result)
{
    int intr;

    set_alarm("CD_sync");
    for (;;) {
        if (get_alarm())
            return -1;
        if (CheckCallback())
            callback();
        if ((intr = Intr[0]) == CdlComplete || intr == CdlDiskError) {
            Intr[0] = CdlComplete;
            cpy(result, Result[0], CD_RESULT_SIZE);
            return intr;
        }
        if (mode)
            return CdlNoIntr;
    }
}

int CD_ready(int mode, u_char *result)
{
    int intr;

    set_alarm("CD_ready");
    for (;;) {
        if (get_alarm())
            return -1;
        if (CheckCallback())
            callback();
        if ((intr = Intr[2]) != CdlNoIntr) {
            Intr[2] = CdlNoIntr;
            cpy(result, Result[2], CD_RESULT_SIZE);
            return intr;
        }
        if ((intr = Intr[1]) != CdlNoIntr) {
            Intr[1] = CdlNoIntr;
            cpy(result, Result[1], CD_RESULT_SIZE);
            return intr;
        }
        if (mode)
            return CdlNoIntr;
    }
}

int CD_cw(u_char com, u_char *param, u_char *result, int async)
{
    int i;

    if (CD_debug >= 2)
        printf("%s...\n", CD_comstr[com]);
    if (Com.nparam[com] && !param) {
        if (CD_debug >= 1)
            printf("%s: no param\n", CD_comstr[com]);
        return -2;
    }
    CD_sync(0, 0);
    if (com == CdlSetloc) {
        for (i = 0; i < 4; i++)
            ((u_char *)&CD_pos)[i] = param[i];
    }
    if (com == CdlSetmode)
        CD_mode = param[0];
    Intr[0] = CdlNoIntr;
    if (Com.ready[com])
        Intr[1] = CdlNoIntr;
    *CD_REG0 = CD_BANK_COMMAND;
    for (i = 0; i < Com.nparam[com]; i++)
        *CD_REG2 = param[i];
    *CD_REG1 = CD_com = com;
    if (async)
        return 0;
    set_alarm("CD_cw");
    while (Intr[0] == CdlNoIntr) {
        if (get_alarm())
            return -1;
        if (CheckCallback())
            callback();
    }
    cpy(result, Result[0], CD_RESULT_SIZE);
    return Intr[0] == CdlDiskError ? -1 : 0;
}

int CD_vol(CdlATV *vol)
{
    *CD_REG0 = CD_BANK_ATV_LEFT;
    *CD_REG2 = vol->val0;
    *CD_REG3 = vol->val1;
    *CD_REG0 = CD_BANK_ATV_RIGHT;
    *CD_REG1 = vol->val2;
    *CD_REG2 = vol->val3;
    *CD_REG3 = CD_ADVC_APPLY;
    return 0;
}

void CD_flush(void)
{
    *CD_REG0 = CD_BANK_INTR;
    while (*CD_REG3 & CD_INT_MASK) {
        *CD_REG0 = CD_BANK_INTR;
        *CD_REG3 = CD_INT_MASK;
        *CD_REG2 = CD_INT_MASK;
    }
    Intr[1] = Intr[2] = CdlNoIntr;
    Intr[0] = CdlComplete;
    *CD_REG0 = CD_BANK_COMMAND;
    *CD_REG3 = CD_REQ_CLEAR;
    *COM_DELAY = COM_DELAY_DEFAULT;
}

int CD_initvol(void)
{
    CdlATV vol;

    if (SPU_REG[SPU_REG_CUR_MVOL_L] == 0 && SPU_REG[SPU_REG_CUR_MVOL_R] == 0) {
        SPU_REG[SPU_REG_MVOL_L] = SPU_VOL_MAX;
        SPU_REG[SPU_REG_MVOL_R] = SPU_VOL_MAX;
    }
    SPU_REG[SPU_REG_CDVOL_L] = SPU_VOL_MAX;
    SPU_REG[SPU_REG_CDVOL_R] = SPU_VOL_MAX;
    SPU_REG[SPU_REG_SPUCNT] = SPUCNT_CD_INIT;

    vol.val0 = vol.val2 = CD_ATV_UNITY;
    vol.val1 = vol.val3 = 0;
    *CD_REG0 = CD_BANK_ATV_LEFT;
    *CD_REG2 = vol.val0;
    *CD_REG3 = vol.val1;
    *CD_REG0 = CD_BANK_ATV_RIGHT;
    *CD_REG1 = vol.val2;
    *CD_REG2 = vol.val3;
    *CD_REG3 = CD_ADVC_APPLY;
    return 0;
}

void CD_initintr(void)
{
    CD_cbready = 0;
    CD_cbsync = 0;
    CD_status1 = 0;
    CD_status = 0;
    ResetCallback();
    InterruptCallback(PSX_IRQ_CDROM, callback);
}

static struct {
    volatile u_char *intr;
    u_char *result;
    u_char *com;
    int *status;
    CdlLOC *pos;
    char *id;
} Addr = {
    Intr,
    Result[0],
    &CD_com,
    &CD_status,
    &CD_pos,
    "$Id: bios.c,v 1.86 1997/03/28 07:42:42 makoto Exp yos $",
};

int CD_init(void)
{
    puts("CD_init:");
    printf("addr=%08x\n", &Addr);
    CD_com = 0;
    CD_mode = 0;
    CD_cbready = 0;
    CD_cbsync = 0;
    CD_status1 = 0;
    CD_status = 0;
    ResetCallback();
    InterruptCallback(PSX_IRQ_CDROM, callback);
    *CD_REG0 = CD_BANK_INTR;
    while (*CD_REG3 & CD_INT_MASK) {
        *CD_REG0 = CD_BANK_INTR;
        *CD_REG3 = CD_INT_MASK;
        *CD_REG2 = CD_INT_MASK;
    }
    Intr[1] = Intr[2] = CdlNoIntr;
    Intr[0] = CdlComplete;
    *CD_REG0 = CD_BANK_COMMAND;
    *CD_REG3 = CD_REQ_CLEAR;
    *COM_DELAY = COM_DELAY_DEFAULT;
    CD_cw(CdlNop, 0, 0, 0);
    if (CD_status & CdlStatShellOpen)
        CD_cw(CdlNop, 0, 0, 0);
    if (CD_cw(CdlReset, 0, 0, 0))
        return -1;
    if (CD_cw(CdlDemute, 0, 0, 0))
        return -1;
    if (CD_sync(0, 0) != CdlComplete)
        return -1;
    return 0;
}

static volatile u_long *DMA_CHCR = (volatile u_long *)DMA3_CHCR_ADDR;

int CD_datasync(int mode)
{
    set_alarm("CD_datasync");
    for (;;) {
        if (get_alarm())
            return -1;
        if ((*DMA_CHCR & DMA_CHCR_BUSY) == 0)
            return 0;
        if (mode)
            return 1;
    }
}

void CD_set_test_parmnum(int n)
{
    Com.nparam[CD_CMD_TEST] = n;
}
