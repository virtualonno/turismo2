/*
 * Interrupt-driven CD-ROM XA/DA audio streaming and sector-read state machine,
 * driven from LibCD CdSync/CdReady callbacks and the VSync callback chain.
 */
#include "gt2_config.h"
#include "sound_driver.h"
#include <sys/types.h>
#include <libcd.h>
#include "key_rect.h"
#include "cd_position.h"
#include "display_state.h"
#include "runtime_hooks.h"
#include "resident_hooks.h"

#include "cd_stream.h"

CdStreamDriverContext g_cd_stream_state;
static int cd_stream_dispatch_sequence(CdStreamDriverContext *, int);
static void cd_stream_apply_audio_volume(CdStreamDriverContext *);

__asm__(".text\n"
        ".align 2\n"
        ".globl cd_stream_init_driver\n"
        "cd_stream_init_driver:\n"
        "\tlui $4, %hi(g_cd_stream_state)\n"
        "\taddiu $4, $4, %lo(g_cd_stream_state)\n");
static int cd_stream_init_driver(CdStreamDriverContext *driver)
    __asm__(".L_cd_stream_init_driver_body");
static int cd_stream_init_driver(CdStreamDriverContext *driver)
{
    extern unsigned int cd_stream_vsync_update(void), cd_stream_default_sector_hook(void);
    extern void cd_stream_default_callback(void);
    extern void cd_stream_sync_callback(unsigned char, unsigned char *);
    extern void cd_stream_ready_callback(unsigned char, unsigned int *);
    extern void vsync_list_add(void *, void *);
    extern void *memset(void *, int, unsigned int);

    memset(driver, 0, sizeof(*driver));
    driver->vsync = cd_stream_vsync_update;
    driver->priority = 0x30000;
    driver->queued.callback = (CdSectorCallback)cd_stream_default_sector_hook;
    driver->complete = cd_stream_default_callback;
    driver->master = driver->cd_l = driver->cd_r = 0x8000;
    driver->scale = 0;
    cd_stream_apply_audio_volume(driver);
    CdSyncCallback((CdlCB)cd_stream_sync_callback);
    CdReadyCallback((CdlCB)cd_stream_ready_callback);
    vsync_list_add(&g_display_vsync_state.list, driver);
    return cd_stream_request_sequence(driver, 1);
}

int cd_stream_cmd(int command);
__asm__(".text\n"
        ".align 2\n"
        ".globl cd_stream_cmd\n"
        "cd_stream_cmd:\n"
        "\tmove $5, $4\n"
        "\tlui $4, %hi(g_cd_stream_state)\n"
        "\taddiu $4, $4, %lo(g_cd_stream_state)\n");
int cd_stream_request_sequence(CdStreamDriverContext *driver, int index)
{
    int old = irq_critical_lock(0);
    int ret;
    driver->playing = 0;
    ret = cd_stream_dispatch_sequence(driver, index);
    irq_critical_lock(old);
    return ret;
}

__asm__(".text\n"
        ".align 2\n"
        ".globl cd_stream_wait_idle\n"
        "cd_stream_wait_idle:\n"
        "\tlui $4, %hi(g_cd_stream_state)\n"
        "\taddiu $4, $4, %lo(g_cd_stream_state)\n");
static void cd_stream_wait_idle(volatile CdStreamDriverContext *driver)
    __asm__(".L_cd_stream_wait_idle_body");
static void cd_stream_wait_idle(volatile CdStreamDriverContext *driver)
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
static void cd_stream_poll_completion(CdStreamDriverContext *driver)
    __asm__(".L_cd_stream_poll_completion_body");
static void cd_stream_poll_completion(CdStreamDriverContext *driver)
{
    cd_stream_clear_request_state(driver);
    cd_stream_request_sequence(driver, 2);
}

/* GetTD reports BCD minute/second pairs, indexed from track one. */
unsigned int cd_stream_get_track_start_lba(const CdStreamDriverContext *driver, unsigned int track)
{
    const CdTrackTime *start = &driver->times[track - 1];
    CdlLOC position;
    unsigned char second;

    position.minute = start->minute;
    second = start->second;
    position.sector = 0;
    position.track = 0;
    position.second = second;
    return cd_position_to_lba(&position);
}

unsigned int cd_stream_clear_request_state(CdStreamDriverContext *driver)
{
    unsigned int previous = irq_critical_lock(0);
    driver->saved = 0;
    driver->active.callback = 0;
    return irq_critical_lock(previous);
}

static void cd_stream_run_sequence(CdStreamDriverContext *, unsigned int);
extern const unsigned int cd_stream_init_sequence_entry;
extern const unsigned int cd_stream_read_toc_sequence[7];
extern const unsigned int cd_stream_failure_sequence_entry;
extern const unsigned int cd_stream_pause_sequence[3];
extern const unsigned int *const cd_stream_sequence_table[10];

static int cd_stream_dispatch_sequence(CdStreamDriverContext *driver, int index)
{
    unsigned int value = (unsigned int)cd_stream_sequence_table[index];
    int result = 0;

    if (driver->busy != 3) {
        cd_stream_run_sequence(driver, value);
        result = 1;
    } else if (!driver->recovering) {
        driver->pending = value;
        result = 1;
    }
    return result;
}

static void cd_stream_apply_audio_volume(CdStreamDriverContext *s)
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

static void cd_stream_update_mode_flags(CdStreamDriverContext *driver, int value)
{
    int old = driver->mode[0];
    int changed = driver->changed != 0;
    driver->mode[0] = value;
    if ((old ^ value) & 0x80)
        changed = 1;
    driver->changed = changed;
    driver->mode_flags = value & 0x41;
}

static void cd_stream_run_sequence(CdStreamDriverContext *s, unsigned int value)
{
    unsigned int *next = (unsigned int *)value;
    unsigned int word, operand;
    unsigned char opcode, *param;
    int sector;
    CdSectorCallback saved;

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
            next = (unsigned int *)s->pending;
            s->busy = 0;
            s->active.callback = 0;
            s->pending = 0;
            if (next)
                continue;
            s->complete();
            return;
        }
        if ((int)word >= 0) {
            s->continuation = (unsigned int)next;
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
                    s->retry = (unsigned int)next;
                    return;
                }
                break;
            case 2:
                next = (unsigned int *)*next;
                break;
            case 3: {
                int flag = s->active.loop;
                unsigned int *branch = (unsigned int *)*next++;
                if (flag)
                    next = branch;
                else
                    s->branch_skipped = 1;
                break;
            }
            case 4:
                s->active = s->queued;
                saved = s->active.callback;
                s->active.callback = 0;
                s->streaming = 1;
                s->branch_skipped = 0;
                s->filter[0] = s->active.file;
                s->filter[1] = s->active.channel;
                s->saved = saved;
                break;
            case 5:
                s->active.callback = s->saved;
                s->playing = 1;
                break;
            case 6:
                s->step = 8192;
                break;
            case 7:
                s->paused = 1;
                s->step = -8192;
                if (!s->scale) break;
                if (s->mode_flags) {
                    s->delay = 4;
                    s->retry = (unsigned int)next;
                    return;
                }
                break;
            case 8: break;
            case 9: s->recovering = 0; break;
            }
            break;
        case 1: s->sequence_flag = operand; break;
        case 2: cd_stream_update_mode_flags(s, operand); break;
        case 3: cd_stream_update_mode_flags(s, operand | s->active.mode); break;
        case 4:
            sector = s->sector;
            if (!operand) sector = s->active.start_sector;
            s->sector = sector;
            cd_lba_to_position(sector, (CdlLOC *)s->location);
            break;
        }
    }
}

static void cd_stream_set_continuation(CdStreamDriverContext *driver, unsigned int value)
{
    driver->continuation = value;
    if (driver->busy != 3)
        cd_stream_run_sequence(driver, value);
}

static int cd_stream_try_run_pending_sequence(CdStreamDriverContext *driver)
{
    unsigned int value = driver->pending;

    if (driver->busy != 3 && value) {
        driver->pending = 0;
        cd_stream_run_sequence(driver, value);
        return 1;
    }
    return 0;
}

static void cd_stream_prepare_error_recovery(CdStreamDriverContext *driver)
{
    unsigned int *p = (unsigned int *)&cd_stream_read_toc_sequence[0];
    driver->mode[0] = 0;
    driver->opcode = 0;
    driver->recovering = 1;
    driver->continuation = (unsigned int)p;
    driver->retry = (unsigned int)(p - 1);
    driver->pending = 0;
    driver->busy = 1;
    driver->playback_mode = 0;
    driver->sequence_flag = 1;
    driver->error = 0;
    driver->first = 0;
    driver->last = 0;
    driver->ready = 0;
    driver->mode_flags = 0;
}

extern unsigned char cd_bcd_to_binary_table[];

__asm__(".text\n"
        ".align 2\n"
        "cd_stream_sync_callback:\n"
        "\tmove $6, $5\n"
        "\tmove $5, $4\n"
        "\tlui $4, %hi(g_cd_stream_state)\n"
        "\taddiu $4, $4, %lo(g_cd_stream_state)\n");
static void cd_stream_sync_callback(CdStreamDriverContext *, unsigned char, unsigned char *) __asm__(".L_cd_stream_sync_callback_body");
/* CD-ROM controller sync interrupt handler dispatching command completions,
 * LBA seek continuations, and automatic error recovery for queued stream reads. */
static void cd_stream_sync_callback(CdStreamDriverContext *driver, unsigned char event, unsigned char *data)
{
    unsigned int command = driver->command;
    unsigned int next = driver->continuation;
    CdCommandResult *result = (CdCommandResult *)data;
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
        cd_stream_prepare_error_recovery(driver);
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
            driver->track[0] = first;
            driver->first = cd_bcd_to_binary_table[first];
            driver->last = cd_bcd_to_binary_table[last];
            goto repeat;
        }
        case 20: {
            int minute = data[1], second = data[2];
            int track = cd_bcd_to_binary_table[driver->track[0]];
            int last = driver->last;
            int index;
            int n = driver->track[0] + 1;
            if ((n & 15) >= 10) n += 6;
            driver->track[0] = n;
            index = track - 1;
            if (!track) index = last;
            driver->times[index].minute = minute;
            driver->times[index].second = second;
            if (!track) {
                driver->ready = 1;
                command &= ~0x20;
            } else if (track <= last) {
                if (track == last) driver->track[0] = 0;
                goto another;
            }
            break;
        }
        case 16: {
            unsigned int old = driver->sector;
            value = cd_position_to_lba((CdlLOC *)data);
            driver->file = data[4];
            driver->channel = data[5];
            driver->sector = value;
            if (old == value && ++driver->repeats > 10) goto error;
            if (driver->sector < driver->active.end_sector) next -= 8;
            break;
        }
        case 3:
            driver->playback_mode = 1;
            driver->playing = 1;
            return;
        case 6: case 27:
            driver->changed = 0;
            driver->paused = 0;
            driver->playback_mode = 2;
            driver->repeats = 0;
            break;
        case 9:
            driver->playback_mode = 0;
            driver->paused = 1;
            driver->mode_flags = 0;
            break;
        another:
            next -= 4;
        repeat:
            driver->delay = 0;
            goto dispatch;
        }
        if (cd_stream_try_run_pending_sequence(driver)) return;
        break;
    default:
        return;
    }
dispatch:
    value = command & 0x20;
    driver->retry = next;
    if (value) return;
    cd_stream_run_sequence(driver, next);
}

__asm__(".text\n"
        ".align 2\n"
        "cd_stream_ready_callback:\n"
        "\tmove $6, $5\n"
        "\tmove $5, $4\n"
        "\tlui $4, %hi(g_cd_stream_state)\n"
        "\taddiu $4, $4, %lo(g_cd_stream_state)\n");
static void cd_stream_ready_callback(CdStreamDriverContext *, unsigned char, volatile unsigned int *)
    __asm__(".L_cd_stream_ready_callback_body");
static void cd_stream_ready_callback(CdStreamDriverContext *driver, unsigned char event, volatile unsigned int *result)
{
    unsigned int header[3];
    unsigned char *position;
    CdSectorCallback callback;
    int command;
    unsigned int status = result[0];
    driver->result.value = result[1];
    driver->result.status = status;
    if (event == 5 && (status & 16)) {
        cd_stream_prepare_error_recovery(driver);
        return;
    }
    if (cd_stream_try_run_pending_sequence(driver) || event != 1)
        return;
    callback = driver->active.callback;
    if (driver->playback_mode != 1) {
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
    driver->sector = cd_position_to_lba((CdlLOC *)position);
    command = 0;
    if (callback)
        command = callback(driver->sector, header);
    if (command)
        cd_stream_dispatch_sequence(driver, command);
    else if (driver->sector >= driver->active.end_sector)
        cd_stream_set_continuation(driver, driver->continuation);
}

__asm__(".text\n.align 2\ncd_stream_vsync_update:\n\tlui $4, %hi(g_cd_stream_state)\n\taddiu $4, $4, %lo(g_cd_stream_state)\n");
static unsigned int cd_stream_vsync_update(CdStreamDriverContext *s) __asm__(".L_cd_stream_vsync_update_body");
static unsigned int cd_stream_vsync_update(CdStreamDriverContext *s)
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
        cd_stream_apply_audio_volume(s);
    }
    timer = s->delay;
    retry = s->retry;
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
