#include "gt2_config.h"
#include "sound_driver.h"
#include <sys/types.h>
#include <libcd.h>
#include "key_rect.h"
#include "cd_position.h"
#include "display_state.h"
#include "runtime_hooks.h"
#include "resident_hooks.h"

struct DisplayMode {
    unsigned char pad0[116];
    unsigned char unk74;
    unsigned char pad75[15];
    unsigned int pending;
    unsigned char pad88[215];
    unsigned char unk15f;
    unsigned char unk160;
    unsigned char unk161;
    unsigned char pad162[3];
    unsigned char unk165;
    unsigned char busy;
};

struct CdAudioVol { char pad[24]; unsigned short master, cd_l, cd_r, scale; };

static int cd_stream_dispatch_sequence(struct DisplayMode *, int);

struct StreamDriver {
    void *prev, *next;
    unsigned int (*vsync)(void);
    unsigned int priority, field10;
    void (*callback)(void);
    unsigned short master, cd_l, cd_r, scale;
    char pad20[12];
    unsigned int (*sector)();
    char pad30[76];
    unsigned int continuation;
    unsigned int retry;
    unsigned int pending;
    unsigned int command;
    unsigned int result[2];
    unsigned char pad94[206];
    unsigned char opcode;
    unsigned char pad163[3];
    volatile unsigned char busy;
    unsigned char pad167[5];
};
struct StreamDriver g_cd_stream_state;
int cd_stream_request_sequence(struct DisplayMode *, int);

__asm__(".text\n"
        ".align 2\n"
        ".globl cd_stream_init_driver\n"
        "cd_stream_init_driver:\n"
        "\tlui $4, %hi(g_cd_stream_state)\n"
        "\taddiu $4, $4, %lo(g_cd_stream_state)\n");
static int cd_stream_init_driver(struct StreamDriver *driver)
    __asm__(".L_cd_stream_init_driver_body");
static int cd_stream_init_driver(struct StreamDriver *driver)
{
    extern unsigned int cd_stream_vsync_update(void), cd_stream_default_sector_hook(void);
    extern void cd_stream_default_callback(void);
    extern void cd_stream_apply_audio_volume(void *);
    extern void cd_stream_sync_callback(unsigned char, unsigned char *);
    extern void cd_stream_ready_callback(unsigned char, unsigned int *);
    extern void vsync_list_add(void *, void *);
    extern void *memset(void *, int, unsigned int);

    memset(driver, 0, sizeof(*driver));
    driver->vsync = cd_stream_vsync_update;
    driver->priority = 0x30000;
    driver->sector = cd_stream_default_sector_hook;
    driver->callback = cd_stream_default_callback;
    driver->master = driver->cd_l = driver->cd_r = 0x8000;
    driver->scale = 0;
    cd_stream_apply_audio_volume(driver);
    CdSyncCallback((CdlCB)cd_stream_sync_callback);
    CdReadyCallback((CdlCB)cd_stream_ready_callback);
    vsync_list_add(&g_display_vsync_state.list, driver);
    return cd_stream_request_sequence((struct DisplayMode *)driver, 1);
}

int cd_stream_cmd(int command);
__asm__(".text\n"
        ".align 2\n"
        ".globl cd_stream_cmd\n"
        "cd_stream_cmd:\n"
        "\tmove $5, $4\n"
        "\tlui $4, %hi(g_cd_stream_state)\n"
        "\taddiu $4, $4, %lo(g_cd_stream_state)\n");
int cd_stream_request_sequence(struct DisplayMode *dm, int arg)
{
    int old = irq_critical_lock(0);
    int ret;
    dm->unk165 = 0;
    ret = cd_stream_dispatch_sequence(dm, arg);
    irq_critical_lock(old);
    return ret;
}

typedef struct {
    unsigned char pad_0x0[76];
    unsigned int field_0x4c;
    unsigned char pad_0x50[24];
    unsigned int field_0x68;
} CdStreamDriverContext;

unsigned int cd_stream_clear_request_state(CdStreamDriverContext *arg1);

__asm__(".text\n"
        ".align 2\n"
        ".globl cd_stream_wait_idle\n"
        "cd_stream_wait_idle:\n"
        "\tlui $4, %hi(g_cd_stream_state)\n"
        "\taddiu $4, $4, %lo(g_cd_stream_state)\n");
static void cd_stream_wait_idle(struct StreamDriver *driver)
    __asm__(".L_cd_stream_wait_idle_body");
static void cd_stream_wait_idle(struct StreamDriver *driver)
{
    while (driver->busy)
        ;
}

__asm__(".text\n"
        ".align 2\n"
        ".globl cd_stream_poll_completion\n"
        "cd_stream_poll_completion:\n"
        "\tlui $4, %hi(g_cd_stream_state)\n"
        "\taddiu $4, $4, %lo(g_cd_stream_state)\n");
static void cd_stream_poll_completion(struct StreamDriver *driver)
    __asm__(".L_cd_stream_poll_completion_body");
static void cd_stream_poll_completion(struct StreamDriver *driver)
{
    cd_stream_clear_request_state((CdStreamDriverContext *)driver);
    cd_stream_request_sequence((struct DisplayMode *)driver, 2);
}

typedef struct {
    unsigned char field_0x0;
    unsigned char field_0x1;
} CdTrackTime;

unsigned int cd_stream_get_track_start_lba(unsigned int arg1, unsigned int arg2)
{
    CdTrackTime *var1;
    unsigned char var2;
    unsigned char var3;
    unsigned int var4;
    int v7;
    struct { unsigned char f0; unsigned char f1; unsigned char f2; unsigned char f3; } local_10;

    v7 = (arg2 << 1) + 146;
    var1 = (CdTrackTime *)(arg1 + v7);
    var2 = var1->field_0x0;
    local_10.f0 = var2;
    var3 = var1->field_0x1;
    local_10.f2 = 0;
    local_10.f3 = 0;
    local_10.f1 = var3;
    var4 = cd_position_to_lba(&local_10);
    return var4;
}

unsigned int cd_stream_clear_request_state(CdStreamDriverContext *arg1)
{
    unsigned int var1;
    unsigned int var2;

    var1 = irq_critical_lock(0);
    arg1->field_0x68 = 0;
    arg1->field_0x4c = 0;
    var2 = irq_critical_lock(var1);
    return var2;
}

struct StreamSequence;
static void cd_stream_run_sequence(struct StreamSequence *, unsigned int);
extern const unsigned int cd_stream_init_sequence_entry;
extern const unsigned int cd_stream_read_toc_sequence[7];
extern const unsigned int cd_stream_failure_sequence_entry;
extern const unsigned int cd_stream_pause_sequence[3];
extern const unsigned int *const cd_stream_sequence_table[10];

static int cd_stream_dispatch_sequence(struct DisplayMode *dm, int index)
{
    unsigned int value = (unsigned int)cd_stream_sequence_table[index];
    int result = 0;

    if (dm->busy != 3) {
        cd_stream_run_sequence((struct StreamSequence *)dm, value);
        result = 1;
    } else if (!dm->unk15f) {
        dm->pending = value;
        result = 1;
    }
    return result;
}

static void cd_stream_apply_audio_volume(struct CdAudioVol *s)
{
    struct SpuRegs *spu = SPU_REGS;
    int m, l, r;
    m = s->master;
    m = m * s->scale >> 15;
    l = s->cd_l;
    l = l * m >> 15;
    r = s->cd_r;
    r = r * m >> 15;
    if (l > 0x7fff) l = 0x7fff;
    if (l < -0x8000) l = 0x8000;
    spu->cd_vol_l = l;
    if (r > 0x7fff) r = 0x7fff;
    if (r < -0x8000) r = 0x8000;
    spu->cd_vol_r = r;
}

static void cd_stream_update_mode_flags(struct DisplayMode *dm, int value)
{
    int old = dm->unk74;
    int changed = dm->unk160 != 0;
    dm->unk74 = value;
    if ((old ^ value) & 0x80)
        changed = 1;
    dm->unk160 = changed;
    dm->unk161 = value & 0x41;
}

struct StreamRequest {
    signed char flag;
    unsigned char mode, file, channel;
    int sector, field8, fieldc, rest[4];
};

struct StreamSequence {
    unsigned char pad[16];
    short delay, step;
    void (*complete)(void);
    unsigned short volume[3], scale;
    struct StreamRequest queued, active;
    int sector, field64, saved;
    unsigned char location[4], filter[4], mode[4], track[4];
    unsigned int *continuation, *retry, *pending;
    unsigned int command;
    unsigned char pad8c[210];
    unsigned char field15e, field15f, changed, modeFlags, opcode, field163;
    unsigned char field164, field165, busy, field167, field168, field169, field16a;
};

/* Skeleton: CD command stream and nested control-word dispatch. */
static void cd_stream_run_sequence(struct StreamSequence *s, unsigned int value)
{
    unsigned int *next = (unsigned int *)value;
    unsigned int word, operand;
    unsigned char opcode, *param;
    int sector, saved;

    s->opcode = 0;
    s->retry = 0;
    s->continuation = 0;
    if (!next)
        goto pending;
    for (;;) {
        s->busy = 1;
        word = *next++;
        s->command = word;
        if (!word) {
pending:
            next = s->pending;
            s->busy = 0;
            s->active.fieldc = 0;
            s->pending = 0;
            if (next)
                continue;
            s->complete();
            return;
        }
        if ((int)word >= 0) {
            s->continuation = next;
            opcode = word & 31;
            param = 0;
            if (opcode == 2) param = s->location;
            if (opcode == 13) param = s->filter;
            if (opcode == 14) param = s->mode;
            if (opcode == 20) param = s->track;
            s->busy = 3;
            s->opcode = opcode;
            CdControlF(opcode, param);
            return;
        }
        operand = word & 0xffff;
        switch ((word >> 27) & 15) {
        case 0:
            switch (operand) {
            case 0: return;
            case 1:
                if (s->changed) {
                    s->delay = 4;
                    s->retry = next;
                    return;
                }
                break;
            case 2:
                next = (unsigned int *)*next;
                break;
            case 3: {
                int flag = s->active.flag;
                unsigned int *branch = (unsigned int *)*next++;
                if (flag)
                    next = branch;
                else
                    s->field164 = 1;
                break;
            }
            case 4:
                s->active = s->queued;
                saved = s->active.fieldc;
                s->active.fieldc = 0;
                s->field167 = 1;
                s->field164 = 0;
                s->filter[0] = s->active.file;
                s->filter[1] = s->active.channel;
                s->saved = saved;
                break;
            case 5:
                s->active.fieldc = s->saved;
                s->field165 = 1;
                break;
            case 6:
                s->step = 8192;
                break;
            case 7:
                s->field16a = 1;
                s->step = -8192;
                if (!s->scale) break;
                if (s->modeFlags) {
                    s->delay = 4;
                    s->retry = next;
                    return;
                }
                break;
            case 8: break;
            case 9: s->field15f = 0; break;
            }
            break;
        case 1: s->field15e = operand; break;
        case 2: cd_stream_update_mode_flags((struct DisplayMode *)s, operand); break;
        case 3: cd_stream_update_mode_flags((struct DisplayMode *)s, operand | s->active.mode); break;
        case 4:
            sector = s->sector;
            if (!operand) sector = s->active.sector;
            s->sector = sector;
            cd_lba_to_position(sector, s->location);
            break;
        }
    }
}

static void cd_stream_set_continuation(void *arg, unsigned int value)
{
    struct StreamDriver {
        unsigned char pad[124];
        unsigned int field7c;
        unsigned char pad80[230];
        unsigned char busy;
    } *driver = arg;

    driver->field7c = value;
    if (driver->busy != 3)
        cd_stream_run_sequence((struct StreamSequence *)driver, value);
}

static int cd_stream_try_run_pending_sequence(struct DisplayMode *dm)
{
    unsigned int value = dm->pending;

    if (dm->busy != 3 && value) {
        dm->pending = 0;
        cd_stream_run_sequence((struct StreamSequence *)dm, value);
        return 1;
    }
    return 0;
}

typedef struct {
    unsigned char pad_0x0[116];
    unsigned char field_0x74;
    unsigned char pad_0x75[7];
    unsigned int field_0x7c;
    unsigned int field_0x80;
    unsigned int field_0x84;
    unsigned char pad_0x88[212];
    unsigned char field_0x15c;
    unsigned char field_0x15d;
    unsigned char field_0x15e;
    unsigned char field_0x15f;
    unsigned char pad_0x160;
    unsigned char field_0x161;
    unsigned char field_0x162;
    unsigned char field_0x163;
    unsigned char pad_0x164[2];
    unsigned char field_0x166;
    unsigned char pad_0x167;
    unsigned char field_0x168;
    unsigned char field_0x169;
} CdStreamRecoveryState;

static void cd_stream_prepare_error_recovery(CdStreamRecoveryState *arg1)
{
    unsigned int *p = (unsigned int *)&cd_stream_read_toc_sequence[0];
    arg1->field_0x74 = 0;
    arg1->field_0x162 = 0;
    arg1->field_0x15f = 1;
    arg1->field_0x7c = (unsigned int)p;
    arg1->field_0x80 = (unsigned int)(p - 1);
    arg1->field_0x84 = 0;
    arg1->field_0x166 = 1;
    arg1->field_0x163 = 0;
    arg1->field_0x15e = 1;
    arg1->field_0x168 = 0;
    arg1->field_0x15c = 0;
    arg1->field_0x15d = 0;
    arg1->field_0x169 = 0;
    arg1->field_0x161 = 0;
}

extern unsigned char cd_bcd_to_binary_table[];

__asm__(".text\n"
        ".align 2\n"
        "cd_stream_sync_callback:\n"
        "\tmove $6, $5\n"
        "\tmove $5, $4\n"
        "\tlui $4, %hi(g_cd_stream_state)\n"
        "\taddiu $4, $4, %lo(g_cd_stream_state)\n");
struct CommandState {
    char pad[16];
    short delay;
    char pad12[54];
    unsigned int end;
    char pad4c[20];
    unsigned int sector;
    unsigned char field64, field65, repeats, pad67[17], track, pad79[3];
    unsigned int continuation, retry, pending, command;
    struct CommandResult { unsigned int status, value; } result;
    unsigned char times[100][2];
    unsigned char first, last, pad15e[2], flag160, flag161, opcode;
    unsigned char mode, pad164, playing, busy, pad167, error, ready, paused;
};
static void cd_stream_sync_callback(struct CommandState *, unsigned char, unsigned char *) __asm__(".L_cd_stream_sync_callback_body");
static void cd_stream_sync_callback(struct CommandState *driver, unsigned char event, unsigned char *data)
{
    unsigned int command = driver->command;
    unsigned int next = driver->continuation;
    struct CommandResult *result = (struct CommandResult *)data;
    unsigned int status, opcode;
    unsigned int value;

    driver->busy = 2;
    {
        unsigned int first = result->status;
        unsigned int second = result->value;
        driver->result.value = second;
        driver->result.status = first;
        status = first;
    }
    opcode = driver->opcode;
    switch (event) {
    case 5:
        switch (opcode) {
        case 19: case 20:
            next = (unsigned int)&cd_stream_init_sequence_entry;
            break;
        case 16: case 17:
            next -= 4;
            if (status & 16) goto error;
            break;
        case 9:
            if (status & 16) goto error;
            if (status & 2) next -= 4;
            break;
        case 6: case 21: case 27:
            if ((status & 0x4001) == 0x4001) driver->error = 1;
        default:
            if (status & 16) goto error;
            if (command & 0x8000) next -= 4;
            else {
            failed:
                next = (unsigned int)&cd_stream_failure_sequence_entry;
            }
            break;
        }
        break;
    error:
        cd_stream_prepare_error_recovery((CdStreamRecoveryState *)driver);
        return;
    case 2:
        if ((command & 0x40) && !(status & 2)) {
            next -= 4;
            break;
        }
        if ((command & 0x80) && (status & 0x40)) {
            next -= 4;
            break;
        }
        if ((command & 0x100) && !(status & 2)) {
            goto failed;
        }
        if ((command & 0x200) && !(status & 0x20)) {
            next -= 4;
            break;
        }
        switch (opcode) {
        case 19: {
            int first = data[1], last = data[2];
            driver->track = first;
            driver->first = cd_bcd_to_binary_table[first];
            driver->last = cd_bcd_to_binary_table[last];
            goto repeat;
        }
        case 20: {
            int minute = data[1], second = data[2];
            int track = cd_bcd_to_binary_table[driver->track];
            int last = driver->last;
            int index;
            int n = driver->track + 1;
            if ((n & 15) >= 10) n += 6;
            driver->track = n;
            index = track - 1;
            if (!track) index = last;
            driver->times[index][0] = minute;
            driver->times[index][1] = second;
            if (!track) {
                driver->ready = 1;
                command &= ~0x20;
            } else if (track <= last) {
                if (track == last) driver->track = 0;
                goto another;
            }
            break;
        }
        case 16: {
            unsigned int old = driver->sector;
            value = cd_position_to_lba(data);
            driver->field64 = data[4];
            driver->field65 = data[5];
            driver->sector = value;
            if (old == value && ++driver->repeats > 10) goto error;
            if (driver->sector < driver->end) next -= 8;
            break;
        }
        case 3:
            driver->mode = 1;
            driver->playing = 1;
            return;
        case 6: case 27:
            driver->flag160 = 0;
            driver->paused = 0;
            driver->mode = 2;
            driver->repeats = 0;
            break;
        case 9:
            driver->mode = 0;
            driver->paused = 1;
            driver->flag161 = 0;
            break;
        another:
            next -= 4;
        repeat:
            driver->delay = 0;
            goto dispatch;
        }
        if (cd_stream_try_run_pending_sequence((struct DisplayMode *)driver)) return;
        break;
    default:
        return;
    }
dispatch:
    value = command & 0x20;
    driver->retry = next;
    if (value) return;
    cd_stream_run_sequence((struct StreamSequence *)driver, next);
}

__asm__(".text\n"
        ".align 2\n"
        "cd_stream_ready_callback:\n"
        "\tmove $6, $5\n"
        "\tmove $5, $4\n"
        "\tlui $4, %hi(g_cd_stream_state)\n"
        "\taddiu $4, $4, %lo(g_cd_stream_state)\n");
typedef int (*SectorCallback)(unsigned int, unsigned int *);
struct SectorState {
    char pad[16];
    short delay;
    char pad12[54];
    unsigned int end;
    SectorCallback callback;
    char pad50[16];
    unsigned int sector;
    char pad64[24];
    unsigned int continuation;
    char pad80[12];
    unsigned int result[2];
    char pad94[207];
        unsigned char mode, pad164[6], paused;
};

static void cd_stream_ready_callback(struct SectorState *, unsigned char, volatile unsigned int *)
    __asm__(".L_cd_stream_ready_callback_body");
static void cd_stream_ready_callback(struct SectorState *driver, unsigned char event, volatile unsigned int *result)
{
    unsigned int header[3];
    unsigned char *position;
    SectorCallback callback;
    int command;
    unsigned int status = result[0];
    driver->result[1] = result[1];
    driver->result[0] = status;
    if (event == 5 && (status & 16)) {
        cd_stream_prepare_error_recovery((CdStreamRecoveryState *)driver);
        return;
    }
    if (cd_stream_try_run_pending_sequence((struct DisplayMode *)driver) || event != 1)
        return;
    callback = driver->callback;
    if (driver->mode != 1) {
        CdGetSector(header, 3);
        position = (unsigned char *)header;
    } else {
        if (((unsigned char *)result)[4] & 128)
            return;
        callback = 0;
        position = (unsigned char *)result + 3;
    }
    if (driver->paused)
        return;
    driver->delay = 8;
    driver->sector = cd_position_to_lba(position);
    command = 0;
    if (callback)
        command = callback(driver->sector, header);
    if (command)
        cd_stream_dispatch_sequence((struct DisplayMode *)driver, command);
    else if (driver->sector >= driver->end)
        cd_stream_set_continuation(driver, driver->continuation);
}

__asm__(".text\n.align 2\ncd_stream_vsync_update:\n\tlui $4, %hi(g_cd_stream_state)\n\taddiu $4, $4, %lo(g_cd_stream_state)\n");
static unsigned int cd_stream_vsync_update(struct StreamSequence *s) __asm__(".L_cd_stream_vsync_update_body");
static unsigned int cd_stream_vsync_update(struct StreamSequence *s)
{
    int step = s->step;
    int scale = s->scale;
    int timer;
    unsigned int retry;

    if (step) {
        scale += step;
        if (scale < 0)
            scale = 0;
        if (scale > 32767)
            scale = 32768;
        s->scale = scale;
        if (!(scale & 32767))
            s->step = 0;
        cd_stream_apply_audio_volume((struct CdAudioVol *)s);
    }
    timer = s->delay;
    retry = (unsigned int)s->retry;
    if (!timer) {
        timer = 8;
        if (retry)
            cd_stream_run_sequence(s, retry);
    }
    s->delay = timer - 1;
    return timer - 1;
}


const unsigned int cd_stream_init_sequence_entry = 0x80000007U;
const unsigned int cd_stream_read_toc_sequence[7] = {
    0x88000001U, 0x00008061U, 0x00000033U, 0x00000034U, 0x88000000U, 0x80000009U, 0x00000000U,
};
const unsigned int cd_stream_failure_sequence_entry = 0x88000002U;
const unsigned int cd_stream_pause_sequence[3] = {
    0x80000007U, 0x00000009U, 0x00000000U,
};
extern const unsigned int cd_stream_empty_sequence[1];
extern const unsigned int cd_stream_play_sequence[16];
extern const unsigned int cd_stream_filtered_read_s_sequence[21];
extern const unsigned int cd_stream_read_n_sequence[20];
extern const unsigned int cd_stream_seek_l_sequence[11];
const unsigned int *const cd_stream_sequence_table[10] = {
    cd_stream_empty_sequence, &cd_stream_init_sequence_entry, cd_stream_pause_sequence, &cd_stream_play_sequence[0], &cd_stream_play_sequence[2],
    &cd_stream_filtered_read_s_sequence[0], &cd_stream_filtered_read_s_sequence[2], &cd_stream_read_n_sequence[0], &cd_stream_read_n_sequence[2], cd_stream_seek_l_sequence,
};
const unsigned int cd_stream_empty_sequence[1] = { 0x00000000U };
const unsigned int cd_stream_play_sequence[16] = {
    0x80000004U, 0xA0000000U, 0xA0000001U, 0x80000007U,
    0x00000002U, 0x90000005U, 0x0000000EU, 0x80000001U,
    0x88000000U, 0x80000006U, 0x00000003U, 0x80000007U,
    0x00000009U, 0x80000003U, (unsigned int)&cd_stream_play_sequence[1], 0x00000000U,
};
const unsigned int cd_stream_filtered_read_s_sequence[21] = {
    0x80000004U, 0xA0000000U, 0xA0000001U, 0x80000007U,
    0x00000002U, 0x0000000DU, 0x98000028U, 0x0000000EU,
    0x80000001U, 0x88000000U, 0x80000005U, 0x0000001BU,
    0x00000081U, 0x80000006U, 0x00000301U, 0x00000030U,
    0x80000007U, 0x00000009U, 0x80000003U, (unsigned int)&cd_stream_filtered_read_s_sequence[1],
    0x00000000U,
};
const unsigned int cd_stream_read_n_sequence[20] = {
    0x80000004U, 0xA0000000U, 0xA0000001U, 0x80000007U,
    0x00000002U, 0x98000020U, 0x0000000EU, 0x80000001U,
    0x88000000U, 0x80000005U, 0x00000006U, 0x00000081U,
    0x80000006U, 0x00000301U, 0x00000030U, 0x80000007U,
    0x00000009U, 0x80000003U, (unsigned int)&cd_stream_read_n_sequence[1], 0x00000000U,
};
const unsigned int cd_stream_seek_l_sequence[11] = {
    0x80000004U, 0xA0000000U, 0xA0000001U, 0x80000007U,
    0x00000002U, 0x98000020U, 0x0000000EU, 0x80000001U,
    0x00000015U, 0x00000000U, 0x00000000U,
};
