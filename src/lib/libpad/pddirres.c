#include "pad/libpad_int.h"

typedef unsigned char Byte;
typedef struct PadDir PadInfo;
struct PadDir {
    void *info;
    Byte (*act)[5];
    void *modes;
    int reserved[2];
    void (*send)(PadInfo *);
    int (*recv)(PadInfo *);
    int cmd_param_words[3];
    Byte *tx, *param, *output;
    Byte txlen, outlen, paramlen, cmd, prev;
    Byte unused[3];
    volatile Byte *rx; Byte *buffer;
    Byte len, pos, step, index, comb_remaining, state, retry, sio_status_flags;
    int failures;
    Byte flag, gap[6], enable[6], map[6], data[128];
    Byte mode_count, current_mode, mode_detail;
    unsigned short engine;
    Byte type, count, comb_count, tail[5];
};
static PadInfo ports[2];
static Byte rx[2][35], buffer[2][35];
static volatile unsigned short *sio = (volatile unsigned short *)0x1f801040;
extern struct PadDir *_padInfoDir;
extern void (*_padFuncClrInfo)(struct PadDir *), (*_padFuncCurrLimit)(PadInfo *), (*_padFuncClrCmdNo)(PadInfo *), (*_padFuncRecvAuto)(PadInfo *);
extern int (*_padFuncGetTxd)(PadInfo *), (*_padFuncSendAuto)(PadInfo *), (*_padFuncChkEng)(PadInfo *);
extern PadInfo *(*_padFuncPort2Info)(int);
extern void bzero(void *, int), _padCmdParaMode(PadInfo *, int), _padSendAtLoadInfo(PadInfo *);
extern int _padInitSioMode(PadInfo *), _padRecvAtLoadInfo(PadInfo *);
static void nextPort(int), clearInfo(PadInfo *), currentLimit(PadInfo *), clearCmd(PadInfo *), recvAuto(PadInfo *);
static int getTxd(PadInfo *), sendAuto(PadInfo *), checkEngine(PadInfo *);
static PadInfo *portInfo(int);
void _dirFailAuto(PadInfo *, int);

void _padInitDirPort(void)
{
    bzero(ports, sizeof(ports));
    _padInfoDir = ports;
    ports[0].rx = rx[0];
    ports[0].buffer = buffer[0];
    ports[1].rx = rx[1];
    ports[1].buffer = buffer[1];
    _padFuncNextPort = nextPort;
    _padFuncClrInfo = clearInfo;
    _padFuncGetTxd = getTxd;
    _padFuncCurrLimit = currentLimit;
    _padFuncPort2Info = portInfo;
    _padFuncClrCmdNo = clearCmd;
    _padFuncSendAuto = sendAuto;
    _padFuncChkEng = checkEngine;
    _padFuncRecvAuto = recvAuto;
}

static void clearInfo(PadInfo *p)
{
    int i;
    Byte *m;
    if (p->state) {
        p->state = 0;
        p->step = 0;
        p->engine = 0;
        p->send = 0;
        p->recv = 0;
        p->mode_count = 0;
        p->current_mode = 0;
        p->engine = 0;
        p->count = 0;
        p->comb_count = 0;
        p->info = 0;
        p->act = 0;
        p->modes = 0;
        m = p->map;
        for (i = 0; i < 6; i++) *m++ = 255;
    }
}

static void nextPort(int result)
{
    PadInfo *p;
    int done;
    do {
        p = &ports[_padSioChan];
        if (result != -9) {
            if (!result) _padFixResult[_padSioChan] = 0;
            else {
                _dirFailAuto(p, result);
                clearCmd(p);
            }
        }
        _padSioState = 0;
        sio[5] = 0;
        if (++_padSioChan <= _padChanStop)
            done = _padInitSioMode(&ports[_padSioChan]);
        else done = 1;
        result = 0xffff;
    } while (!done);
}

static void clearCmd(PadInfo *p)
{
    p->prev = p->cmd;
    p->cmd = 0;
}

static int getTxd(PadInfo *p)
{
    int i = p->pos - 3;
    switch (p->cmd) {
    case 0:
        if (i < 6 && !p->enable[i]) return 0;
        return i < p->txlen ? p->tx[i] : 0;
    case 77:
        return i < p->paramlen ? p->param[i] : 255;
    default:
        return i < p->paramlen ? p->param[i] : 0;
    }
}

static void currentLimit(PadInfo *p)
{
    int i, j, n, mask, on, total;
    Byte *tx, *m;
    bzero(p->enable, 6);
    if (p->engine && p->tx) {
        n = p->txlen <= 6 ? p->txlen : 6;
        for (i = 0; i < p->count; i++) {
            on = 0;
            mask = p->act[i][2] ? 255 : 1;
            for (j = 0, m = p->map, tx = p->tx; j < n; m++, j++, tx++) {
                if (*m == i && (*tx & mask)) {
                    on = 1;
                    break;
                }
            }
            if (on) {
                total = _padTotalCurr + p->act[i][3];
                if (total <= 60) _padTotalCurr = total;
                else on = 0;
            }
            if (on) {
                for (j = 0, m = p->map, tx = p->enable; j < n; j++, tx++)
                    if (*m++ == i) *tx = 1;
            }
        }
    } else if ((p->type == 4 || p->type == 5 || p->type == 7) && !p->engine && p->txlen >= 2) {
        if ((p->tx[0] & 0xc0) == 0x40 && (p->tx[1] & 1) && _padTotalCurr + 10 <= 60) {
            p->enable[0] = p->enable[1] = 1;
            _padTotalCurr += 10;
        }
    } else if (p->type == 3) p->enable[0] = 1;
    else if (!p->engine) {
        for (j = 0; j < 6; j++) p->enable[j] = 1;
    }
}

static PadInfo *portInfo(int port)
{
    PadInfo *p = ports;
    if (port & 0xf0) p++;
    return p;
}

static int sendAuto(PadInfo *p)
{
    if (p->rx[0] == 0xf3) {
        if (!p->type) {
            _padCmdParaMode(p, 0);
            return 0;
        }
        if (p->step == 255) {
            _padCmdParaMode(p, 0);
            return 0;
        }
        if (p->state == 2) _padFuncClrInfo(p);
    }
    switch (p->step) {
    case 0: return 0;
    case 255: break;
    case 1: _padCmdParaMode(p, 1); break;
    case 254: _padCmdParaMode(p, 0); break;
    default:
        if (p->send) p->send(p);
        else _padSendAtLoadInfo(p);
    }
    return 0;
}

static void recvAuto(PadInfo *p)
{
    int i, old;
    if (!(p->rx[0] & 0xf0)) {
        p->output[0] = 255;
        p->output[1] = 0;
        p->type = 0;
        p->outlen = 0;
        _padFuncClrInfo(p);
        return;
    }
    old = p->type;
    p->type = p->rx[0] >> 4;
    if (p->type == 15) p->type = old;
    else {
        p->output[0] = 0;
        p->output[1] = p->rx[0];
        p->outlen = p->len;
        for (i = 2; i < p->len; i++) p->output[i] = p->rx[i];
    }
    if ((!p->rx[1] && (p->step != 1 || p->send) && !p->flag) || p->type != old)
        _padFuncClrInfo(p);
    p->retry = 0;
    if (p->step == 255 || (p->step && !p->cmd)) return;
    if (p->step >= 2 && p->step < 254 && p->rx[0] != 0xf3) {
        _padFuncClrInfo(p);
        return;
    }
    switch (p->step) {
    case 0: p->state = 1; p->step++; break;
    case 1: p->index = 0; p->step++; break;
    case 254: p->step = 255; break;
    default:
        if (p->recv) p->step += p->recv(p);
        else p->step += _padRecvAtLoadInfo(p);
    }
}

void _dirFailAuto(PadInfo *p, int result)
{
    p->failures++;
    if (p->step) {
        if (p->step == 1) {
            if (p->retry > 10) {
                p->state = 2;
                p->step = 255;
            } else p->retry++;
            return;
        }
        if (p->retry <= 10) {
            p->retry++;
            return;
        }
        if (p->state) _padFuncClrInfo(p);
    }
    if (p->rx[0] != 0xf3) {
        p->output[0] = 255;
        p->output[1] = 0;
        p->type = 0;
        p->outlen = 0;
    }
}

static int checkEngine(PadInfo *p)
{
    if (!p->engine || p->step != 255) return 1;
    return 0;
}
