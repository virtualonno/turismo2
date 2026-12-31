#include "psx_thunks.h"
#include "gt2_config.h"
#include "runtime/vsync_list.h"
#include "card/card_manager.h"
#include "render/display_state.h"
#include "runtime/runtime_hooks.h"
#include <sys/types.h>
#include <libapi.h>
#include <kernel.h>
#include <memory.h>


unsigned int card_sector_checksum(const unsigned int *words);

PSX_ENTRY_card_manager_vsync_update();
enum { CARD_EVT_IDLE=0,CARD_EVT_START=1,CARD_EVT_READ=2,CARD_EVT_WRITE=3,CARD_EVT_COMPLETE=4,CARD_STATUS_IDLE=0,CARD_STATUS_BUSY=1,CARD_STATUS_SUCCESS=2,CARD_STATUS_ERROR=3,CARD_STATUS_REMOVED=4,CARD_STATUS_RETRY=5,CARD_STATE_IDLE=0,CARD_STATE_OPEN=1,CARD_STATE_READ=2,CARD_STATE_WRITE=3,CARD_STATE_VERIFY=4,CARD_STATE_CLOSE=5,CARD_STATE_ERROR=6,CARD_STATE_COMPLETE=7 };

static void card_manager_vsync_update_body(struct CardManagerState *mc);
/* VSync state machine polling both PS1 memory-card ports, driving async BIOS
 * sector reads/writes, directory scans, and XOR checksum verification. */
static void card_manager_vsync_update_body(struct CardManagerState *mc)
{
    struct CardSlotState *slot;
    int port;
    int busy;
    int *sector_arg;
    int *buf_arg;
    unsigned int pad;
    unsigned int state;
    int status;
    int count;
    int event;
    CardHandler handler;
    int chan;
    unsigned int retry;
    int value;

    event = CARD_EVT_IDLE;
    busy = 0;
    port = mc->port;
    slot = &mc->slots[port];
    pad = mc->busy_flag;
    state = slot->state;
    count = slot->count;
    status = CARD_STATUS_BUSY;
    switch (state) {
    case CARD_STATE_IDLE:
        break;
    case CARD_STATE_READ:
    case CARD_STATE_WRITE:
    case CARD_STATE_VERIFY:
    case CARD_STATE_CLOSE:
    case CARD_STATE_ERROR:
    case CARD_STATE_COMPLETE:
            if (pad & 0x102) {
                event = CARD_EVT_START;
            } else if (pad & 4) {
                event = CARD_EVT_READ;
            } else if (pad & 8) {
                event = CARD_EVT_WRITE;
            } else if (pad & 1) {
                event = CARD_EVT_COMPLETE;
            }
        break;
    default:
            if (pad & 0x20) {
                event = CARD_EVT_START;
            } else if (pad & 0x40) {
                event = CARD_EVT_READ;
            } else if (pad & 0x80) {
                event = CARD_EVT_WRITE;
            } else if (pad & 0x10) {
                event = CARD_EVT_COMPLETE;
            }
        break;
    }
    handler = slot->handler;
    sector_arg = &mc->op_sector_arg;
    buf_arg = &mc->op_buffer_arg;
    switch (event) {
    case CARD_EVT_IDLE:
        if (state != CARD_STATE_IDLE) {
            return;
        }
        state = CARD_STATE_OPEN;
        break;
    case CARD_EVT_START:
        retry = slot->retry++;
        if (retry < 2) {
        clear_retry:
            pad = 0;
            goto retrying;
        }
        status = CARD_STATUS_RETRY;
        if (handler != 0) {
            state = handler(status, sector_arg, buf_arg);
            if (state != CARD_STATE_IDLE) {
            retrying:
                status = CARD_STATUS_BUSY;
                break;
            }
        }
        goto reset;
    case CARD_EVT_READ:
        retry = slot->retry++;
        if (retry < 2) {
            goto clear_retry;
        }
        status = CARD_STATUS_REMOVED;
        if (handler != 0) {
            handler(status, sector_arg, buf_arg);
        }
        goto reset;
    case CARD_EVT_WRITE:
        status = CARD_STATUS_SUCCESS;
        switch (state) {
#if !GT2_ABORT_SCAN_ON_CARD_SWAP
        case CARD_STATE_WRITE:
        case CARD_STATE_VERIFY:
        case CARD_STATE_CLOSE:
#endif
        case CARD_STATE_ERROR:
        case CARD_STATE_COMPLETE:
            retry = slot->retry;
            if (retry < 2) {
                busy = 1;
                if (_card_clear(slot->chan) != 0) {
                    slot->retry = retry + 1;
                    goto clear_retry;
                }
                goto retrying;
            }
        }
        if (handler != 0) {
            handler(status, sector_arg, buf_arg);
        }
        state = CARD_STATE_READ;
        break;
    case CARD_EVT_COMPLETE:
        slot->retry = 0;
        switch (state) {
        case CARD_STATE_OPEN:
            if (slot->directory_loaded == 0) {
                state = CARD_STATE_WRITE;
                break;
            }
        case CARD_STATE_ERROR:
        case CARD_STATE_COMPLETE:
        finish:
            if (handler != 0) {
                state = handler(0, sector_arg, buf_arg);
                if (state != CARD_STATE_IDLE) {
                    break;
                }
            }
            status = CARD_STATUS_IDLE;
            if (slot->formatted == 0) {
                status = CARD_STATUS_ERROR;
            }
        reset:
            if (slot->hold_port == 0) {
                port ^= 1;
            }
            pad = 0;
            state = CARD_STATE_IDLE;
            break;
        case CARD_STATE_WRITE:
            if (card_sector_checksum(mc->buf) == 0 && *(unsigned short *)mc->buf == 0x434d) {
                state++;
                count = 0;
                slot->formatted = 1;
                slot->directory_loaded = 0;
                slot->op_locked = 0;
                break;
            }
            status = CARD_STATUS_ERROR;
            slot->formatted = 0;
            slot->directory_loaded = 1;
            slot->op_locked = 0;
            goto reset;
        case CARD_STATE_VERIFY:
            value = 0;
            if (card_sector_checksum(mc->buf) == 0) {
                value = mc->buf[0];
            }
            slot->words[count] = value;
            count++;
            if (count != 20) {
                break;
            }
            count = 0;
            state++;
            break;
        case CARD_STATE_CLOSE: {
            unsigned char *entry_ptr = slot->entries[count];
            unsigned char *entry = entry_ptr;
            count++;
            if (card_sector_checksum(mc->buf) == 0) {
                card_decode_directory_sector(entry_ptr, count, mc->buf);
            } else {
                card_clear_directory_entry(entry);
            }
            if (count != 15) {
                break;
            }
            slot->directory_loaded = 1;
            card_validate_directory_and_rebuild_free_list(slot);
            goto finish;
        }
        case CARD_STATE_READ:
        default:
            state++;
            break;
        }
        break;
    }
    if (busy == 0) {
        chan = slot->chan;
        switch (state) {
        case CARD_STATE_OPEN:
            if (_card_info(chan) != 0) {
                pad = 0;
            }
            break;
        case CARD_STATE_READ:
            if (_card_clear(chan) != 0) {
                pad = 0;
            }
            break;
        case CARD_STATE_WRITE:
            if (_card_read(chan, 0, (unsigned char *)mc->buf) != 0) {
                pad = 0;
            }
            break;
        case CARD_STATE_VERIFY:
            if (_card_read(chan, count + 16, (unsigned char *)mc->buf) != 0) {
                pad = 0;
            }
            break;
        case CARD_STATE_CLOSE:
            if (_card_read(chan, card_resolve_sector(slot, count + 1), (unsigned char *)mc->buf) != 0) {
                pad = 0;
            }
            break;
        case CARD_STATE_ERROR:
            if (_card_read(chan, *sector_arg, (unsigned char *)*buf_arg) != 0) {
                pad = 0;
            }
            break;
        case CARD_STATE_COMPLETE:
            if (_card_write(chan, *sector_arg, (unsigned char *)*buf_arg) != 0) {
                pad = 0;
            }
            break;
        }
    }
    mc->port = port;
    mc->busy_flag = pad;
    slot->state = state;
    slot->status = status;
    slot->count = count;
    if (status != CARD_STATUS_BUSY) {
        slot->type = status;
        slot->retry = 0;
    }
}
