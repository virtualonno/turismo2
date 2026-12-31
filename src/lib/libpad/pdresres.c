#include "pad/libpad_int.h"

typedef unsigned char Byte;
typedef struct PadDir PadInfo;

typedef struct PadComb {
    Byte len;
    Byte pad[3];
    Byte *data;
} PadComb;

struct PadDir {
    unsigned short *info;
    Byte (*act)[5];
    PadComb *modes;
    PadInfo *sub;
    PadInfo *self;
    void (*send)(PadInfo *);
    int (*recv)(PadInfo *);
    int cmd_param_words[3];
    Byte *tx, *param, *output;
    Byte txlen, outlen, paramlen, cmd, prev;
    Byte mtapFlag, unused[2];
    Byte *rx;
    Byte *buffer;
    Byte len, pos, step, index, comb_remaining, state, retry, sio_status_flags;
    int failures;
    Byte flag, gap[6], enable[6], map[6], data[128];
    Byte mode_count, current_mode, mode_detail;
    unsigned short engine;
    Byte type, count, comb_count, query_substate;
    unsigned short size, previous;
};

typedef struct IntRegs {
    volatile unsigned int stat;
    volatile unsigned int mask;
} IntRegs;

typedef struct SioRegs {
    volatile unsigned char data;
    unsigned char pad1[3];
    volatile unsigned short stat;
    unsigned short pad2;
    volatile unsigned short mode;
    volatile unsigned short ctrl;
    unsigned short pad3;
    volatile unsigned short baud;
} SioRegs;

int _padInitSioMode(PadInfo *);
static void padSioProc(PadInfo *);
int _padSioRW(PadInfo *, int);
int _padSioRW2(PadInfo *, int);
void _padSetCmd(PadInfo *, unsigned char, unsigned char *, unsigned char);
void _padSendAtLoadInfo(PadInfo *);
int _padRecvAtLoadInfo(PadInfo *);
int _padGetActSize(PadInfo *);
int _padLoadActInfo(PadInfo *, Byte *);
static void padSendActInfo(PadInfo *);
static int padRecvActInfo(PadInfo *);
void _padCmdParaMode(PadInfo *, int);
static void padCmdQueryModel(PadInfo *);
static void padCmdQueryMode(PadInfo *, int);
static void padCmdQueryAct(PadInfo *, int);
static void padCmdQueryComb(PadInfo *, int);
static void padCmdQuery4B(PadInfo *);
static int padSioState0(PadInfo *);
static int padSioState1(PadInfo *);
static int padSioState2(PadInfo *);
static int padSioState3(PadInfo *);
static int padSioState4(PadInfo *);

#if SDK_RELEASE >= 470
static unsigned char lib_id[8] = { 'P', 's', 0x0c, 0, 0, 0, 0x46, 0x20 };
#else
static unsigned char lib_id[8] = { 'P', 's', 0x0c, 0, 0, 0, 0x46, 0 };
#endif

void (*_padFuncNextPort)(int) = 0;
void (*_padFuncClrInfo)(struct PadDir *) = 0;
int (*_padFuncGetTxd)(PadInfo *) = 0;
void (*_padFuncCurrLimit)(PadInfo *) = 0;
int (*_padFuncPtr2Port)(PadInfo *) = 0;
PadInfo *(*_padFuncPort2Info)(int) = 0;
int (*_padFuncSendAuto)(PadInfo *) = 0;
int (*_padFuncChkEng)(PadInfo *) = 0;
void (*_padFuncRecvAuto)(PadInfo *) = 0;
void (*_padFuncClrCmdNo)(PadInfo *) = 0;
void (*_padFuncIntGun)(void) = 0;
void (*_padFuncSetGunPort)(void) = 0;
void (*_padFuncGetGunPos)(void) = 0;
struct PadDir *_padInfoDir = 0;
int _padIntExec = 0;
int _padGunExec = 0;
int _padSioChan = 0;
int _padSioState = 0;
int _padTotalCurr = 0;
int _padModeMtap = 0;
int _padChanStart = 0;
int _padChanStop = 1;
int _padFixResult[2] = { -1, -1 };
int _padVsyncParam[4] = { 0, (int)_padIntPad, (int)_padIsVsync, 0 };
int _padCalledIntPad = 0;

int _padRestPeriod[2];

static IntRegs *interruptRegs = (IntRegs *)0x1f801070;
static SioRegs *sioRegs = (SioRegs *)0x1f801040;
static int sioBytesLeft = 0;
static int isAutoMtap = 0;
static int isMtap = 0;
static int (*padSioStateTbl[])(PadInfo *) = {
    padSioState0,
    padSioState1,
    padSioState2,
    padSioState3,
    padSioState4,
};

static Byte *actPtr;
static int rc2Start;
static int rc2Limit;
static int rc2Mode;

int _padIsVsync(void)
{
    if (!(interruptRegs->mask & 1))
        return 0;
    if (!(interruptRegs->stat & 1))
        return 0;
    if (_padFuncIntGun)
        _padFuncIntGun();
    return 1;
}

int _padIntPad(void)
{
    if (sioRegs->ctrl & 2) {
        sioRegs->ctrl = 0;
        return 0;
    }
    _padCalledIntPad = 1;
    if (_padChanStart && _padRestPeriod[0] < 150)
        _padRestPeriod[0]++;
    if (!_padChanStop && _padRestPeriod[1] < 150)
        _padRestPeriod[1]++;
    if (_padIntExec && _padChanStart <= _padChanStop) {
        _padSioState = 0;
        _padSioChan = _padChanStart;
        if (!_padInitSioMode(&_padInfoDir[_padSioChan]))
            _padFuncNextPort(0xffff);
        _padTotalCurr = 0;
        while (_padSioChan <= _padChanStop)
            padSioProc(&_padInfoDir[_padSioChan]);
        sioRegs->baud = 0x88;
    }
    return 0;
}

int _padInitSioMode(PadInfo *p)
{
    sioRegs->ctrl = 64;
    sioRegs->ctrl = 0;
    sioRegs->mode = 13;
    sioRegs->baud = 136;
    _padSetRC2wait(p->type == 8 ? 80 : 145);
    sioRegs->ctrl = _padSioChan ? 0x3003 : 0x1003;
    if (_padFixResult[_padSioChan] >= 0) {
        while (_padFixResult[_padSioChan] > 0) {
            --_padFixResult[_padSioChan];
            _padFuncRecvAuto(&p->sub[_padFixResult[_padSioChan]]);
        }
        if (!_padFixResult[_padSioChan]) {
            _padFixResult[_padSioChan] = -1;
            _padFuncRecvAuto(p);
            _padFuncClrCmdNo(p);
        }
    }
    if (sioRegs->stat & 0x200) {
        sioRegs->ctrl |= 0x10;
        if (sioRegs->stat & 0x200) {
            while (!_padChkRC2wait())
                ;
            sioRegs->data = 1;
            _padSetRC2wait(2000);
            if (!_padClrIntSio0())
                return 0;
            _padWaitRXready();
            sioRegs->data;
            _padSetRC2wait(430);
            while (!(interruptRegs->stat & 0x80)) {
                if (_padChkRC2wait())
                    return 0;
            }
            sioRegs->data = 66;
            _padSetRC2wait(60);
            if (!_padClrIntSio0())
                return 0;
            _padWaitRXready();
            sioRegs->data;
            _padSetRC2wait(430);
            while (!(interruptRegs->stat & 0x80)) {
                if (_padChkRC2wait())
                    return 0;
            }
            sioRegs->data = 1;
            _padSetRC2wait(60);
            if (!_padClrIntSio0())
                return 0;
            _padWaitRXready();
            sioRegs->data;
            return 0;
        }
        interruptRegs->stat = ~0x80;
    }
    if (p->flag && p->cmd)
        return 0;
    return 1;
}

static void padSioProc(PadInfo *p)
{
    int ret;

    ret = padSioStateTbl[_padSioState++](p);
    if (ret >= 0) {
        if (_padSioState != 0) {
            if (_padSioState != 3 || p->rx[0] != 0x80) {
                _padSetRC2wait(60);
                if (!_padClrIntSio0())
                    _padFuncNextPort(-3);
            }
        }
        if (_padSioState >= 5)
            _padSioState--;
    } else {
        _padFuncNextPort(ret);
    }
}

int _padSioRW(PadInfo *p, int tx)
{
    int rx;
    int baud;

    if (tx < 0) {
        rx = sioRegs->data;
        p->len = 0xff;
        p->pos = 1;
        *p->buffer = ~tx;
        while (!(sioRegs->stat & 1))
            ;
        while (!_padChkRC2wait())
            ;
        sioRegs->data = ~tx;
    } else {
        int id = p->rx[0];
        if ((id >> 4) == 8 && p->len >= 9)
            baud = 34;
        else
            baud = 136;

        rc2Start = *(volatile unsigned short *)0x1f801120;
        rc2Limit = 430;
        rc2Mode = *(volatile unsigned short *)0x1f801124;

        while (!(sioRegs->stat & 2))
            ;

        rx = sioRegs->data;
        sioRegs->baud = baud;

        while (!(interruptRegs->stat & 0x80)) {
            if (_padChkRC2wait())
                return -20;
        }

        sioRegs->data = tx;

        if (baud == 34) {
            interruptRegs->stat = ~0x80;
            sioRegs->ctrl |= 0x10;
        }

        p->pos++;
        p->rx[p->len] = rx;
        p->len++;
    }
    return rx;
}

int _padSioRW2(PadInfo *p, int tx)
{
    int baud;
    int rx;
    int id;

    id = p->rx[0];
    if ((id >> 4) == 8 && p->len >= 9)
        baud = 34;
    else
        baud = 136;

    while (!(sioRegs->stat & 2))
        ;

    _padSetRC2wait(400);

    rx = sioRegs->data;
    if (p->len != 0 || (rx >> 4) != 8)
        sioRegs->baud = baud;
    else
        sioRegs->baud = 34;

    while (!(interruptRegs->stat & 0x80)) {
        int cur;
        *(volatile unsigned short *)0x1f801124;
        cur = *(volatile unsigned short *)0x1f801120;
        if (cur < rc2Start) {
            if (*(volatile unsigned short *)0x1f801128)
                cur += *(volatile unsigned short *)0x1f801128;
            else
                cur += 0x10000;
        }
        if (*(volatile unsigned short *)0x1f801124 & 0x200) {
            if (cur - rc2Start >= rc2Limit)
                return -2;
        } else {
            if (((cur - rc2Start) >> 3) >= rc2Limit)
                return -2;
        }
    }

    if (p->type != 8 && _padSioState == 2) {
        _padSetRC2wait(60);
        while (!_padChkRC2wait())
            ;
    }

    sioRegs->data = tx;

    if (_padSioState == 3 && rx == 0x80) {
        interruptRegs->stat = ~0x80;
        sioRegs->ctrl |= 0x10;
    }

    p->pos++;
    if (p->len != 0xff)
        p->rx[p->len] = rx;
    p->len++;
    return rx;
}

inline int _padClrIntSio0(void)
{
    interruptRegs->stat = ~0x80;
    while (sioRegs->stat & 0x80) {
        if (_padChkRC2wait())
            return 0;
    }
    sioRegs->ctrl |= 0x10;
    return 1;
}

inline void _padWaitRXready(void)
{
    SioRegs *sio = sioRegs;
    while (!(sio->stat & 2))
        ;
}

void _padSetCmd(PadInfo *p, unsigned char cmd, unsigned char *param, unsigned char paramlen)
{
    p->cmd = cmd;
    p->param = param;
    p->paramlen = paramlen;
}

void _padSendAtLoadInfo(PadInfo *p)
{
    switch (p->step) {
    case 2:
        padCmdQueryModel(p);
        break;
    case 3:
        padCmdQueryMode(p, p->current_mode);
        break;
    case 4:
        padCmdQueryComb(p, p->index);
        break;
    }
}

int _padRecvAtLoadInfo(PadInfo *p)
{
    switch (p->step) {
    case 2:
        if (p->rx[7])
            return 0;
        if (p->mode_count == p->rx[3] && p->current_mode == p->rx[4] &&
            p->count == p->rx[5] && p->comb_count == p->rx[6])
            p->previous = 0;
        else
            p->previous = 0xffff;
        p->mode_count = p->rx[3];
        p->current_mode = p->rx[4];
        p->engine = 0;
        p->count = p->rx[5];
        p->comb_count = p->rx[6];
        p->size = 0;
        if (p->previous)
            return 0;
        p->query_substate = 0;
        break;
    case 3:
        if (p->rx[2] || p->rx[3])
            return 0;
        p->engine = (p->rx[4] << 8) + p->rx[5];
        if (p->previous != p->engine) {
            p->previous = p->engine;
            return 0;
        }
        p->previous = 0xffff;
        p->query_substate = 0;
        p->index = 0;
        break;
    case 4: {
        int size;
        if (p->rx[2] || p->rx[3])
            return 0;
        size = p->size + 8;
        p->size = size + ((p->rx[4] + 3) & ~3);
        if (++p->index < p->comb_count)
            return 0;
        if (_padGetActSize(p) > 128) {
            _padFuncClrInfo(p);
            p->step = 254;
            p->state = 2;
        } else if (p->previous != p->size) {
            p->previous = p->size;
            p->index = 0;
            p->size = 0;
            return 0;
        } else {
            p->previous = 0;
            p->query_substate = 0;
            p->step = 255;
            _padLoadActInfo(p, p->data);
            p->step = 2;
        }
        return 0;
    }
    }
    return 1;
}

int _padGetActSize(PadInfo *p)
{
    int sz1 = ((p->mode_count + 1) >> 1) << 2;
    int sz2 = ((p->count * 5 + 3) & ~3) + 4;
    return sz1 + sz2 + p->size;
}

int _padLoadActInfo(PadInfo *p, Byte *buf)
{
    int addr;

    if (!buf || p->act || _padFuncChkEng(p))
        return 0;
    p->state = 4;
    addr = (((int)buf + 3) >> 2) * 4;
    p->info = (unsigned short *)addr;
    p->step = 1;
    p->send = padSendActInfo;
    p->recv = padRecvActInfo;
    p->index = 0;
    addr += ((p->mode_count + 1) >> 1) << 2;
    p->act = (Byte (*)[5])addr;
    addr += (p->count * 5 + 3) & ~3;
    p->modes = (PadComb *)addr;
    return 1;
}

static void padSendActInfo(PadInfo *p)
{
    switch (p->step) {
    case 2:
        padCmdQueryMode(p, p->index);
        break;
    case 3:
        padCmdQueryAct(p, p->index);
        break;
    case 4:
        if (p->comb_remaining == 0)
            padCmdQueryComb(p, p->index);
        else
            padCmdQuery4B(p);
        break;
    }
}

static int padRecvActInfo(PadInfo *p)
{
    switch (p->step) {
    case 2:
        if (p->rx[2] || p->rx[3])
            return 0;
        p->info[p->index] = (p->rx[4] << 8) + p->rx[5];
        if (p->previous != p->info[p->index]) {
            p->previous = p->info[p->index];
            return 0;
        }
        p->previous = 0;
        p->query_substate = 0;
        if (++p->index < p->mode_count)
            return 0;
        p->index = 0;
        break;
    case 3: {
        Byte *act;
        int b5;
        if (p->rx[2] || p->rx[3])
            return 0;
        act = p->act[p->index];
        if (act[0] == p->rx[4] &&
            act[1] == (p->rx[5] & 0x7f) &&
            act[2] == p->rx[6] &&
            act[3] == p->rx[7] &&
            act[4] == ((b5 = p->rx[5]) >> 7))
            p->previous = 0;
        else
            p->previous = 0xffff;
        act[0] = p->rx[4];
        act[1] = p->rx[5] & 0x7f;
        act[2] = p->rx[6];
        act[3] = p->rx[7];
        b5 = p->rx[5];
        act[4] = b5 >> 7;
        if (p->previous)
            return 0;
        p->query_substate = 0;
        if (++p->index < p->count)
            return 0;
        p->index = 0;
        p->comb_remaining = 0;
        break;
    }
    case 4: {
        PadComb *m;
        Byte *src;
        int n;
        if (p->rx[2]) {
            p->comb_remaining = 0;
            return 0;
        }
        m = &p->modes[p->index];
        if (p->comb_remaining == 0) {
            n = 3;
            m->len = p->comb_remaining = p->rx[4];
            src = (Byte *)&p->rx[5];
            if (p->index == 0)
                actPtr = m->data = (Byte *)&p->modes[p->comb_count];
            else
                actPtr = m->data = m[-1].data + ((m[-1].len + 3) & ~3);
        } else {
            n = 5;
            src = (Byte *)&p->rx[3];
        }
        while (n--) {
            if (!p->comb_remaining)
                break;
            if (actPtr >= &p->data[128]) {
                p->index = 0;
                p->comb_remaining = 0;
                return 0;
            }
            if (*actPtr != *src)
                p->previous = 0xffff;
            *actPtr++ = *src++;
            p->comb_remaining--;
        }
        if (p->comb_remaining)
            return 0;
        if (p->previous) {
            p->previous = 0;
            p->comb_remaining = 0;
            return 0;
        }
        if (++p->index >= p->comb_count) {
            p->state = 6;
            p->step = 254;
            p->query_substate = 0;
            return 0;
        }
        p->comb_remaining = 0;
        p->query_substate = 0;
        return 0;
    }
    }
    return 1;
}

void _padCmdParaMode(PadInfo *p, int mode)
{
    p->cmd = 0x43;
    p->param = (Byte *)&p->cmd_param_words[2];
    *(Byte *)&p->cmd_param_words[2] = mode;
    p->paramlen = 1;
}

static void padCmdQueryModel(PadInfo *p)
{
    p->cmd = 0x45;
    p->param = 0;
    p->paramlen = 0;
}

static void padCmdQueryMode(PadInfo *p, int index)
{
    p->cmd = 0x4c;
    p->param = (Byte *)&p->cmd_param_words[2];
    *(Byte *)&p->cmd_param_words[2] = index;
    p->paramlen = 1;
}

static void padCmdQueryAct(PadInfo *p, int index)
{
    p->cmd = 0x46;
    p->param = (Byte *)&p->cmd_param_words[2];
    *(Byte *)&p->cmd_param_words[2] = index;
    p->paramlen = 1;
}

static void padCmdQueryComb(PadInfo *p, int index)
{
    p->cmd = 0x47;
    p->param = (Byte *)&p->cmd_param_words[2];
    *(Byte *)&p->cmd_param_words[2] = index;
    p->paramlen = 1;
}

static void padCmdQuery4B(PadInfo *p)
{
    p->cmd = 0x4b;
    p->param = 0;
    p->paramlen = 0;
}

inline void _padSetRC2wait(int limit)
{
    rc2Start = *(volatile unsigned short *)0x1f801120;
    rc2Limit = limit;
}

int _padChkRC2wait(void)
{
    int cur = *(volatile unsigned short *)0x1f801120;

    if (cur < rc2Start) {
        if (*(volatile unsigned short *)0x1f801128)
            cur += *(volatile unsigned short *)0x1f801128;
        else
            cur += 0x10000;
    }
    if (*(volatile unsigned short *)0x1f801124 & 0x200)
        return (cur - rc2Start) >= rc2Limit;
    return ((cur - rc2Start) >> 3) >= rc2Limit;
}

static int padSioState0(PadInfo *p)
{
    isAutoMtap = _padFuncSendAuto(p);
    p->rx[0] = 0;
    return _padSioRW(p, -2);
}

static int padSioState1(PadInfo *p)
{
    if (_padSioChan == _padChanStart && _padGunExec) {
        _padFuncGetGunPos();
        _padFuncSetGunPort();
    }
    if (isAutoMtap) {
        _padFuncSendAuto(&p->sub[0]);
        _padFuncSendAuto(&p->sub[1]);
    }
    if (p->cmd)
        return _padSioRW2(p, p->cmd);
    return _padSioRW2(p, 0x42);
}

static int padSioState2(PadInfo *p)
{
    int ret;

    if (isAutoMtap) {
        _padFuncSendAuto(&p->sub[2]);
        _padFuncSendAuto(&p->sub[3]);
    }
    ret = _padSioRW2(p, p->cmd ? 0 : _padModeMtap);
    if (ret < 0)
        return ret;
    sioBytesLeft = (ret & 0xf) * 2;
    if (sioBytesLeft == 0)
        sioBytesLeft = 32;
    return 0;
}

static int padSioState3(PadInfo *p)
{
    int ret;
    int id;

    isMtap = (_padModeMtap && (((id = p->rx[0]) >> 4) == 8) && !p->cmd);
    if (!isMtap) {
        if (!p->cmd && !p->prev && (p == p->self || !p->mtapFlag) && !p->output[0])
            _padFuncCurrLimit(p);
    }
    ret = _padSioRW2(p, ((Byte (*)(PadInfo *, int))_padFuncGetTxd)(p, isMtap));
    if (ret == 0x5a || ret == 0 || ret < 0)
        return ret;
    return -4;
}

static int padSioState4(PadInfo *p)
{
    int mtap;
    int i;
    int other;
    int ret;
    PadInfo *fix;

    if (isMtap) {
        if (!p->cmd && !p->prev && (p == p->self || !p->mtapFlag) && !p->output[0])
            _padFuncCurrLimit(p);
    }
    mtap = isMtap;
    if (mtap) {
        for (i = -1; i < 4; i++) {
            if (--sioBytesLeft <= 0)
                break;
            if (i >= 0) {
                PadInfo *sub = &p->sub[i];
                if (!sub->cmd && !sub->prev && (sub == sub->self || !sub->mtapFlag) && !sub->output[0])
                    _padFuncCurrLimit(sub);
            }
            ret = _padSioRW2(p, ((Byte (*)(PadInfo *, int))_padFuncGetTxd)(p, 1));
            if (ret < 0)
                return ret;
            _padSetRC2wait(60);
            if (!_padClrIntSio0())
                return -3;
        }
    }
    fix = 0;
    other = !_padSioChan;
    while (sioBytesLeft > 1) {
        if (_padFixResult[other] < 0)
            break;
        if (_padFixResult[other] > 0) {
            fix = &_padInfoDir[other].sub[_padFixResult[other]] - 1;
            _padFuncRecvAuto(fix);
        }
        switch (_padFixResult[other]) {
        case 4:
            _padFixResult[other] = 3;
            break;
        case 3:
            _padFuncRecvAuto(fix - 1);
            _padFixResult[other] = 1;
            break;
        case 1:
        case 0:
            fix = &_padInfoDir[other];
            _padFuncRecvAuto(fix);
            _padFuncClrCmdNo(fix);
            _padFixResult[other] = -1;
            break;
        }
        ret = _padSioRW(p, ((Byte (*)(PadInfo *, int))_padFuncGetTxd)(p, mtap));
        if (ret < 0)
            return ret;
        _padSetRC2wait(60);
        if (!_padClrIntSio0())
            return -3;
        sioBytesLeft--;
    }
    while (--sioBytesLeft > 0) {
        ret = _padSioRW(p, ((Byte (*)(PadInfo *, int))_padFuncGetTxd)(p, mtap));
        if (ret < 0)
            return ret;
        if (sioRegs->baud != 34) {
            _padSetRC2wait(60);
            if (!_padClrIntSio0())
                return -3;
        }
    }
    _padWaitRXready();
    p->rx[p->len++] = sioRegs->data;
    _padFuncNextPort(0);
    return 0;
}
