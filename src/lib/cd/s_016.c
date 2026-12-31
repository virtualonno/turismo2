#include "cd_int.h"

static int needs_location[32] = {
    0, 0, 0, 1, 0, 0, 1, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 1, 1, 0,
    0, 0, 0, 1, 0, 0, 0, 0
};
extern CdlCB CD_cbsync;
extern int CD_status;
int CD_cw(unsigned char, unsigned char *, unsigned char *, int);
int CD_sync(int, unsigned char *);

static inline int control(unsigned char cmd, unsigned char *param, unsigned char *result, int mode)
{
    int retry;
    int callback = CD_cbsync;
    retry = 3;
    do {
        CD_cbsync = 0;
        if (cmd != 1 && (*(unsigned char *)&CD_status & 16))
            CD_cw(1, 0, 0, 0);
        if (param && needs_location[cmd] && CD_cw(2, param, result, 0))
            continue;
        CD_cbsync = callback;
        if (!CD_cw(cmd, param, result, mode))
            return 0;
    } while (retry--);
    CD_cbsync = callback;
    return -1;
}

int CdControl(unsigned char cmd, unsigned char *param, unsigned char *result)
{
    return control(cmd, param, result, 0) == 0;
}

int CdControlF(unsigned char cmd, unsigned char *param)
{
    return control(cmd, param, 0, 1) == 0;
}

int CdControlB(unsigned char cmd, unsigned char *param, unsigned char *result)
{
    return control(cmd, param, result, 0) == 0 ? CD_sync(0, result) == 2 : 0;
}
