#include "compiler.h"
#include "psx_thunks.h"
/*
 * Interrupt-driven CD-ROM XA/DA audio streaming and sector-read state machine,
 * driven from LibCD CdSync/CdReady callbacks and the VSync callback chain.
 */
#include "gt2_config.h"
#include "audio/sound_driver.h"
#include <sys/types.h>
#include <memory.h>
#include <libcd.h>
#include "menu/key_rect.h"
#include "cd/cd_position.h"
#include "render/display_state.h"
#include "runtime/runtime_hooks.h"
#include "runtime/resident_hooks.h"

#include "cd/cd_stream.h"
#include "../resident_internal.h"


enum {
    CD_STREAM_OPCODE_NONE = 0,
    CD_STREAM_RETRY_DELAY = 4,
    CD_STREAM_READY_DELAY = 8,
    CD_STREAM_BUSY_IDLE = 0,
    CD_STREAM_BUSY_RUNNING = 1,
    CD_STREAM_FLAG_CLEAR = 0,
    CD_STREAM_FLAG_SET = 1,
    CD_STREAM_PENDING_NONE = 0,
    CD_STREAM_RETRY_NONE = 0,
    CD_STREAM_CONTINUATION_NONE = 0,
    CD_STREAM_OPCODE_LOCATION = 2,
    CD_STREAM_OPCODE_FILTER = 13,
    CD_STREAM_OPCODE_MODE = 14,
    CD_STREAM_OPCODE_TRACK = 20,
    CD_STREAM_BUSY_ACTIVE = 3,
    CD_STREAM_PLAYBACK_OFF = 0,
    CD_STREAM_PLAYBACK_ON = 1,
    CD_STREAM_PLAYBACK_CHANGED = 2,
    CD_STREAM_EVENT_COMMAND = 1,
    CD_STREAM_SEQUENCE_END = 0,
    CD_STREAM_SEQUENCE_WAIT_FOR_CHANGE = 1,
    CD_STREAM_SEQUENCE_JUMP = 2,
    CD_STREAM_SEQUENCE_BRANCH = 3,
    CD_STREAM_SEQUENCE_LOAD_ACTIVE = 4,
    CD_STREAM_SEQUENCE_PLAY = 5,
    CD_STREAM_SEQUENCE_STEP = 6,
    CD_STREAM_SEQUENCE_PAUSE = 7,
    CD_STREAM_SEQUENCE_NOOP = 8,
    CD_STREAM_SEQUENCE_RECOVER = 9,
    CD_STREAM_COMMAND_CONTROL = 0,
    CD_STREAM_COMMAND_SET_FLAG = 1,
    CD_STREAM_COMMAND_SET_MODE = 2,
    CD_STREAM_COMMAND_SET_ACTIVE_MODE = 3,
    CD_STREAM_COMMAND_SET_LOCATION = 4,
    CD_STREAM_SYNC_EVENT_RESPONSE = 2,
    CD_STREAM_SYNC_EVENT_ERROR = 5,
    CD_STREAM_OPCODE_READ_TOC = 19,
    CD_STREAM_OPCODE_READ_TIME = 20,
    CD_STREAM_OPCODE_SET_LOCATION = 16,
    CD_STREAM_OPCODE_PLAY = 3,
    CD_STREAM_OPCODE_STOP = 6,
    CD_STREAM_OPCODE_PAUSE = 9,
    CD_STREAM_OPCODE_READ_SECTOR = 27,
    CD_STREAM_OPCODE_SET_FILTER = 17,
    CD_STREAM_OPCODE_READ = 21
};

CdStreamDriverContext g_cd_stream_state;
static int cd_stream_dispatch_sequence(CdStreamDriverContext *, int);
static void cd_stream_apply_audio_volume(CdStreamDriverContext *);

PSX_ENTRY_cd_stream_init_driver();
static int cd_stream_init_driver_body(CdStreamDriverContext *driver);
static int cd_stream_init_driver_body(CdStreamDriverContext *driver)
{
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

PSX_ENTRY_cd_stream_cmd();
int cd_stream_request_sequence(CdStreamDriverContext *driver, int index)
{
    int old = irq_critical_lock(0);
    int ret;
    driver->playing = CD_STREAM_FLAG_CLEAR;
    ret = cd_stream_dispatch_sequence(driver, index);
    irq_critical_lock(old);
    return ret;
}

PSX_ENTRY_cd_stream_wait_idle();
static void cd_stream_wait_idle_body(volatile CdStreamDriverContext *driver);
static void cd_stream_wait_idle_body(volatile CdStreamDriverContext *driver)
{
    while (driver->busy)
        ;
}

PSX_ENTRY_cd_stream_poll_completion();
static void cd_stream_poll_completion_body(CdStreamDriverContext *driver);
static void cd_stream_poll_completion_body(CdStreamDriverContext *driver)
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
    driver->saved = CD_STREAM_FLAG_CLEAR;
    driver->active.callback = CD_STREAM_FLAG_CLEAR;
    return irq_critical_lock(previous);
}

static void cd_stream_run_sequence(CdStreamDriverContext *, unsigned int);

static int cd_stream_dispatch_sequence(CdStreamDriverContext *driver, int index)
{
    unsigned int value = (unsigned int)cd_stream_sequence_table[index];
    int result = 0;

    if (driver->busy != CD_STREAM_BUSY_ACTIVE) {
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
    int changed = driver->changed != CD_STREAM_FLAG_CLEAR;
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

    s->opcode = CD_STREAM_OPCODE_NONE;
    s->retry = CD_STREAM_RETRY_NONE;
    s->continuation = CD_STREAM_CONTINUATION_NONE;
    if (!next)
        goto pending;
    for (;;) {
        s->busy = CD_STREAM_BUSY_RUNNING;
        word = *next++;
        s->command = word;
        if (!word) {
pending:
            next = (unsigned int *)s->pending;
            s->busy = CD_STREAM_BUSY_IDLE;
            s->active.callback = CD_STREAM_FLAG_CLEAR;
            s->pending = CD_STREAM_PENDING_NONE;
            if (next)
                continue;
            s->complete();
            return;
        }
        if ((int)word >= 0) {
            s->continuation = (unsigned int)next;
            opcode = word & 31;
            param = 0;
            if (opcode == CD_STREAM_OPCODE_LOCATION) param = s->location;
            if (opcode == CD_STREAM_OPCODE_FILTER) param = s->filter;
            if (opcode == CD_STREAM_OPCODE_MODE) param = s->mode;
            if (opcode == CD_STREAM_OPCODE_TRACK) param = s->track;
            s->busy = CD_STREAM_BUSY_ACTIVE;
            s->opcode = opcode;
            CdControlF(opcode, param);
            return;
        }
        operand = word & 0xffff;
        switch ((word >> 27) & 15) {
        case CD_STREAM_COMMAND_CONTROL:
            switch (operand) {
            case CD_STREAM_SEQUENCE_END: return;
            case CD_STREAM_SEQUENCE_WAIT_FOR_CHANGE:
                if (s->changed) {
                    s->delay = CD_STREAM_RETRY_DELAY;
                    s->retry = (unsigned int)next;
                    return;
                }
                break;
            case CD_STREAM_SEQUENCE_JUMP:
                next = (unsigned int *)*next;
                break;
            case CD_STREAM_SEQUENCE_BRANCH: {
                int flag = s->active.loop;
                unsigned int *branch = (unsigned int *)*next++;
                if (flag)
                    next = branch;
                else
                    s->branch_skipped = CD_STREAM_FLAG_SET;
                break;
            }
            case CD_STREAM_SEQUENCE_LOAD_ACTIVE:
                s->active = s->queued;
                saved = s->active.callback;
                s->active.callback = 0;
                s->streaming = CD_STREAM_FLAG_SET;
                s->branch_skipped = CD_STREAM_FLAG_CLEAR;
                s->filter[0] = s->active.file;
                s->filter[1] = s->active.channel;
                s->saved = saved;
                break;
            case CD_STREAM_SEQUENCE_PLAY:
                s->active.callback = s->saved;
                s->playing = CD_STREAM_FLAG_SET;
                break;
            case CD_STREAM_SEQUENCE_STEP:
                s->step = 8192;
                break;
            case CD_STREAM_SEQUENCE_PAUSE:
                s->paused = CD_STREAM_FLAG_SET;
                s->step = -8192;
                if (!s->scale) break;
                if (s->mode_flags) {
                    s->delay = CD_STREAM_RETRY_DELAY;
                    s->retry = (unsigned int)next;
                    return;
                }
                break;
            case CD_STREAM_SEQUENCE_NOOP: break;
            case CD_STREAM_SEQUENCE_RECOVER: s->recovering = CD_STREAM_FLAG_CLEAR; break;
            }
            break;
        case CD_STREAM_COMMAND_SET_FLAG: s->sequence_flag = operand; break;
        case CD_STREAM_COMMAND_SET_MODE: cd_stream_update_mode_flags(s, operand); break;
        case CD_STREAM_COMMAND_SET_ACTIVE_MODE: cd_stream_update_mode_flags(s, operand | s->active.mode); break;
        case CD_STREAM_COMMAND_SET_LOCATION:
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
    if (driver->busy != CD_STREAM_BUSY_ACTIVE)
        cd_stream_run_sequence(driver, value);
}

static int cd_stream_try_run_pending_sequence(CdStreamDriverContext *driver)
{
    unsigned int value = driver->pending;

    if (driver->busy != CD_STREAM_BUSY_ACTIVE && value) {
        driver->pending = CD_STREAM_PENDING_NONE;
        cd_stream_run_sequence(driver, value);
        return 1;
    }
    return 0;
}

static void cd_stream_prepare_error_recovery(CdStreamDriverContext *driver)
{
    unsigned int *p = (unsigned int *)&cd_stream_read_toc_sequence[0];
    driver->mode[0] = CD_STREAM_FLAG_CLEAR;
    driver->opcode = CD_STREAM_OPCODE_NONE;
    driver->recovering = CD_STREAM_FLAG_SET;
    driver->continuation = (unsigned int)p;
    driver->retry = (unsigned int)(p - 1);
    driver->pending = CD_STREAM_PENDING_NONE;
    driver->busy = CD_STREAM_BUSY_RUNNING;
    driver->playback_mode = CD_STREAM_PLAYBACK_OFF;
    driver->sequence_flag = CD_STREAM_FLAG_SET;
    driver->error = CD_STREAM_FLAG_CLEAR;
    driver->first = CD_STREAM_FLAG_CLEAR;
    driver->last = CD_STREAM_FLAG_CLEAR;
    driver->ready = CD_STREAM_FLAG_CLEAR;
    driver->mode_flags = CD_STREAM_FLAG_CLEAR;
}

PSX_ENTRY_cd_stream_sync_callback();
static void cd_stream_sync_callback_body(CdStreamDriverContext *, unsigned char, unsigned char *);
/* CD-ROM controller sync interrupt handler dispatching command completions,
 * LBA seek continuations, and automatic error recovery for queued stream reads. */
static void cd_stream_sync_callback_body(CdStreamDriverContext *driver, unsigned char event, unsigned char *data)
{
    unsigned int command = driver->command;
    unsigned int next = driver->continuation;
    CdCommandResult *result = (CdCommandResult *)data;
    unsigned int status, opcode;
    unsigned int value;

    driver->busy = CD_STREAM_PLAYBACK_CHANGED;
    {
        unsigned int first = result->status;
        unsigned int second = result->value;
        driver->result.value = second;
        driver->result.status = first;
        status = first;
    }
    opcode = driver->opcode;
    switch (event) {
    case CD_STREAM_SYNC_EVENT_ERROR:
        switch (opcode) {
        case CD_STREAM_OPCODE_READ_TOC: case CD_STREAM_OPCODE_READ_TIME:
            next = (unsigned int)&cd_stream_init_sequence_entry;
            break;
        case CD_STREAM_OPCODE_SET_LOCATION: case CD_STREAM_OPCODE_SET_FILTER:
            next -= 4;
            if (status & 16) goto error;
            break;
        case CD_STREAM_OPCODE_PAUSE:
            if (status & 16) goto error;
            if (status & 2) next -= 4;
            break;
        case CD_STREAM_OPCODE_STOP: case CD_STREAM_OPCODE_READ: case CD_STREAM_OPCODE_READ_SECTOR:
            if ((status & 0x4001) == 0x4001) driver->error = CD_STREAM_FLAG_SET;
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
    case CD_STREAM_SYNC_EVENT_RESPONSE:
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
        case CD_STREAM_OPCODE_READ_TOC: {
            int first = data[1], last = data[2];
            driver->track[0] = first;
            driver->first = cd_bcd_to_binary_table[first];
            driver->last = cd_bcd_to_binary_table[last];
            goto repeat;
        }
        case CD_STREAM_OPCODE_READ_TIME: {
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
                driver->ready = CD_STREAM_FLAG_SET;
                command &= ~0x20;
            } else if (track <= last) {
                if (track == last) driver->track[0] = 0;
                goto another;
            }
            break;
        }
        case CD_STREAM_OPCODE_SET_LOCATION: {
            unsigned int old = driver->sector;
            value = cd_position_to_lba((CdlLOC *)data);
            driver->file = data[4];
            driver->channel = data[5];
            driver->sector = value;
            if (old == value && ++driver->repeats > 10) goto error;
            if (driver->sector < driver->active.end_sector) next -= 8;
            break;
        }
        case CD_STREAM_OPCODE_PLAY:
            driver->playback_mode = CD_STREAM_PLAYBACK_ON;
            driver->playing = CD_STREAM_FLAG_SET;
            return;
        case CD_STREAM_OPCODE_STOP: case CD_STREAM_OPCODE_READ_SECTOR:
            driver->changed = CD_STREAM_FLAG_CLEAR;
            driver->paused = CD_STREAM_FLAG_CLEAR;
            driver->playback_mode = CD_STREAM_PLAYBACK_CHANGED;
            driver->repeats = CD_STREAM_FLAG_CLEAR;
            break;
        case CD_STREAM_OPCODE_PAUSE:
            driver->playback_mode = CD_STREAM_PLAYBACK_OFF;
            driver->paused = CD_STREAM_FLAG_SET;
            driver->mode_flags = CD_STREAM_FLAG_CLEAR;
            break;
        another:
            next -= 4;
        repeat:
            driver->delay = CD_STREAM_FLAG_CLEAR;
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

PSX_ENTRY_cd_stream_ready_callback();
static void cd_stream_ready_callback_body(CdStreamDriverContext *, unsigned char, volatile unsigned int *);
static void cd_stream_ready_callback_body(CdStreamDriverContext *driver, unsigned char event, volatile unsigned int *result)
{
    unsigned int header[3];
    unsigned char *position;
    CdSectorCallback callback;
    int command;
    unsigned int status = result[0];
    driver->result.value = result[1];
    driver->result.status = status;
    if (event == CD_STREAM_SYNC_EVENT_ERROR && (status & 16)) {
        cd_stream_prepare_error_recovery(driver);
        return;
    }
    if (cd_stream_try_run_pending_sequence(driver) || event != CD_STREAM_EVENT_COMMAND)
        return;
    callback = driver->active.callback;
    if (driver->playback_mode != CD_STREAM_PLAYBACK_ON) {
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
    driver->delay = CD_STREAM_READY_DELAY;
    driver->sector = cd_position_to_lba((CdlLOC *)position);
    command = 0;
    if (callback)
        command = callback(driver->sector, header);
    if (command)
        cd_stream_dispatch_sequence(driver, command);
    else if (driver->sector >= driver->active.end_sector)
        cd_stream_set_continuation(driver, driver->continuation);
}

PSX_ENTRY_cd_stream_vsync_update();
static unsigned int cd_stream_vsync_update_body(CdStreamDriverContext *s);
static unsigned int cd_stream_vsync_update_body(CdStreamDriverContext *s)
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

const unsigned int *const cd_stream_sequence_table[10] = {
    cd_stream_empty_sequence, &cd_stream_init_sequence_entry, cd_stream_pause_sequence, &cd_stream_play_sequence[0], &cd_stream_play_sequence[2],
    &cd_stream_filtered_read_s_sequence[0], &cd_stream_filtered_read_s_sequence[2], &cd_stream_read_n_sequence[0], &cd_stream_read_n_sequence[2], cd_stream_seek_l_sequence,
};
const unsigned int cd_stream_empty_sequence[1] = { 0x00000000U };
const unsigned int cd_stream_play_sequence[16] = {
    0x80000004U, 0xA0000000U, 0xA0000001U, 0x80000007U,
    0x00000002U, 0x90000005U, 0x0000000EU, 0x80000001U,
    0x88000000U, 0x80000006U, 0x00000003U, 0x80000007U,
    0x00000009U, 0x80000003U, CD_STREAM_SELF_ADDR(cd_stream_play_sequence), 0x00000000U,
};
const unsigned int cd_stream_filtered_read_s_sequence[21] = {
    0x80000004U, 0xA0000000U, 0xA0000001U, 0x80000007U,
    0x00000002U, 0x0000000DU, 0x98000028U, 0x0000000EU,
    0x80000001U, 0x88000000U, 0x80000005U, 0x0000001BU,
    0x00000081U, 0x80000006U, 0x00000301U, 0x00000030U,
    0x80000007U, 0x00000009U, 0x80000003U, CD_STREAM_SELF_ADDR(cd_stream_filtered_read_s_sequence),
    0x00000000U,
};
const unsigned int cd_stream_read_n_sequence[20] = {
    0x80000004U, 0xA0000000U, 0xA0000001U, 0x80000007U,
    0x00000002U, 0x98000020U, 0x0000000EU, 0x80000001U,
    0x88000000U, 0x80000005U, 0x00000006U, 0x00000081U,
    0x80000006U, 0x00000301U, 0x00000030U, 0x80000007U,
    0x00000009U, 0x80000003U, CD_STREAM_SELF_ADDR(cd_stream_read_n_sequence), 0x00000000U,
};
const unsigned int cd_stream_seek_l_sequence[11] = {
    0x80000004U, 0xA0000000U, 0xA0000001U, 0x80000007U,
    0x00000002U, 0x98000020U, 0x0000000EU, 0x80000001U,
    0x00000015U, 0x00000000U, 0x00000000U,
};
