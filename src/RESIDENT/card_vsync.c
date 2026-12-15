#include "gt2_config.h"
#include "vsync_list.h"
#include "card_manager.h"
#include "display_state.h"
#include "runtime_hooks.h"
#include <sys/types.h>
#include <libapi.h>
#include <kernel.h>
#include <memory.h>


unsigned int card_sector_checksum(const unsigned int *words);

__asm__(".text\n"
        ".align 2\n"
        ".globl card_manager_vsync_update\n"
        "card_manager_vsync_update:\n"
        "\tlui $4, %hi(g_card_manager_state)\n"
        "\taddiu $4, $4, %lo(g_card_manager_state)\n");
static void card_manager_vsync_update(struct CardManagerState *mc)
    __asm__(".L_card_manager_vsync_update_body");
static inline unsigned char *card_slot_entry(struct CardSlotState *slot, int index)
{
    return slot->entries[index];
}
/* VSync state machine polling both PS1 memory-card ports, driving async BIOS
 * sector reads/writes, directory scans, and XOR checksum verification. */
static void card_manager_vsync_update(struct CardManagerState *mc)
{
    struct CardSlotState *slot;
    int port;
    int busy;
    int *arg0;
    int *arg1;
    unsigned int pad;
    unsigned int state;
    int status;
    int count;
    int event;
    CardHandler handler;
    int chan;
    unsigned int retry;
    int value;

    event = 0;
    busy = 0;
    port = mc->port;
    slot = &mc->slots[port];
    pad = mc->pad;
    state = slot->state;
    count = slot->count;
    status = 1;
    switch (state) {
    case 0:
        break;
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
    case 7:
            if (pad & 0x102) {
                event = 1;
            } else if (pad & 4) {
                event = 2;
            } else if (pad & 8) {
                event = 3;
            } else if (pad & 1) {
                event = 4;
            }
        break;
    default:
            if (pad & 0x20) {
                event = 1;
            } else if (pad & 0x40) {
                event = 2;
            } else if (pad & 0x80) {
                event = 3;
            } else if (pad & 0x10) {
                event = 4;
            }
        break;
    }
    handler = slot->handler;
    arg0 = &mc->arg0;
    arg1 = &mc->arg1;
    switch (event) {
    case 0:
        if (state != 0) {
            return;
        }
        state = 1;
        break;
    case 1:
        retry = slot->retry++;
        if (retry < 2) {
        clear_retry:
            pad = 0;
            goto retrying;
        }
        status = 5;
        if (handler != 0) {
            state = handler(status, arg0, arg1);
            if (state != 0) {
            retrying:
                status = 1;
                break;
            }
        }
        goto reset;
    case 2:
        retry = slot->retry++;
        if (retry < 2) {
            goto clear_retry;
        }
        status = 4;
        if (handler != 0) {
            handler(status, arg0, arg1);
        }
        goto reset;
    case 3:
        status = 2;
        switch (state) {
#if !GT2_ABORT_SCAN_ON_CARD_SWAP
        case 3:
        case 4:
        case 5:
#endif
        case 6:
        case 7:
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
            handler(status, arg0, arg1);
        }
        state = 2;
        break;
    case 4:
        slot->retry = 0;
        switch (state) {
        case 1:
            if (slot->unk607 == 0) {
                state = 3;
                break;
            }
        case 6:
        case 7:
        finish:
            if (handler != 0) {
                state = handler(0, arg0, arg1);
                if (state != 0) {
                    break;
                }
            }
            status = 0;
            if (slot->unk606 == 0) {
                status = 3;
            }
        reset:
            if (slot->unk604 == 0) {
                port ^= 1;
            }
            pad = 0;
            state = 0;
            break;
        case 3:
            if (card_sector_checksum(mc->buf) == 0 && *(unsigned short *)mc->buf == 0x434d) {
                state++;
                count = 0;
                slot->unk606 = 1;
                slot->unk607 = 0;
                slot->unk608 = 0;
                break;
            }
            status = 3;
            slot->unk606 = 0;
            slot->unk607 = 1;
            slot->unk608 = 0;
            goto reset;
        case 4:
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
        case 5: {
            unsigned char *entry = card_slot_entry(slot, count);
            count++;
            if (card_sector_checksum(mc->buf) == 0) {
                card_decode_directory_sector(entry, count, mc->buf);
            } else {
                card_clear_directory_entry(entry);
            }
            if (count != 15) {
                break;
            }
            slot->unk607 = 1;
            card_validate_directory_and_rebuild_free_list(slot);
            goto finish;
        }
        case 2:
        default:
            state++;
            break;
        }
        break;
    }
    if (busy == 0) {
        chan = slot->chan;
        switch (state) {
        case 1:
            if (_card_info(chan) != 0) {
                pad = 0;
            }
            break;
        case 2:
            if (_card_clear(chan) != 0) {
                pad = 0;
            }
            break;
        case 3:
            if (_card_read(chan, 0, (unsigned char *)mc->buf) != 0) {
                pad = 0;
            }
            break;
        case 4:
            if (_card_read(chan, count + 16, (unsigned char *)mc->buf) != 0) {
                pad = 0;
            }
            break;
        case 5:
            if (_card_read(chan, card_resolve_sector(slot, count + 1), (unsigned char *)mc->buf) != 0) {
                pad = 0;
            }
            break;
        case 6:
            if (_card_read(chan, *arg0, (unsigned char *)*arg1) != 0) {
                pad = 0;
            }
            break;
        case 7:
            if (_card_write(chan, *arg0, (unsigned char *)*arg1) != 0) {
                pad = 0;
            }
            break;
        }
    }
    mc->port = port;
    mc->pad = pad;
    slot->state = state;
    slot->status = status;
    slot->count = count;
    if (status != 1) {
        slot->type = status;
        slot->retry = 0;
    }
}
