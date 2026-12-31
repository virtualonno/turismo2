#include "psx_thunks.h"
#include "card/card_sector_info.h"
#include "gt2_crt.h"
#include "card/card_manager.h"
#include "render/display_state.h"
#include "runtime/runtime_hooks.h"

enum {
    CARD_TRANSFER_RESULT_OK = 0,
    CARD_TRANSFER_RESULT_RETRY = 5,
    CARD_TRANSFER_PHASE_INITIAL = 0,
    CARD_TRANSFER_PHASE_COMPARE = 1,
    CARD_TRANSFER_PHASE_READ = 2,
    CARD_TRANSFER_PHASE_REPAIR = 3,
    CARD_TRANSFER_COMMAND_WRITE = 7
};

PSX_ENTRY_cardHandleSectorTransferResult();
static int cardHandleSectorTransferResult_body(struct CardOpState *, int, int *, int *);
static int cardHandleSectorTransferResult_body(struct CardOpState *op, int result, int *sector, int *buffer)
{
    unsigned int *slot = op->slot;
    int command = op->command;
    int phase = op->phase;
    unsigned char *next;
    int step, index, retries, nextSector;
    unsigned int left, count, offset;

    switch (result) {
    case CARD_TRANSFER_RESULT_OK:
        switch (phase) {
        case CARD_TRANSFER_PHASE_INITIAL:
            if (command == CARD_TRANSFER_COMMAND_WRITE)
                op->phase = CARD_TRANSFER_PHASE_READ;
            break;
        case CARD_TRANSFER_PHASE_COMPARE:
            op->phase = CARD_TRANSFER_PHASE_READ;
            if (crt_memcmp((unsigned char *)g_card_manager_state.buf, op->data, 128)) {
repair:
                index = card_register_bad_sector(slot, op->sector);
                if (index == -1)
                    goto stop;
                *sector = index + 16;
                *buffer = (int)g_card_manager_state.buf;
                card_init_bad_sector_record((unsigned char *)g_card_manager_state.buf, op->sector);
                op->phase = CARD_TRANSFER_PHASE_REPAIR;
                return 7;
            }
            break;
        case CARD_TRANSFER_PHASE_READ:
            op->phase = CARD_TRANSFER_PHASE_COMPARE;
            *sector = op->sector;
            *buffer = (int)g_card_manager_state.buf;
            return 6;
        case CARD_TRANSFER_PHASE_REPAIR:
            op->phase = CARD_TRANSFER_PHASE_READ;
            *sector = card_resolve_sector(slot, op->sector);
            *buffer = (int)op->data;
            return 7;
        }
        next = op->data;
        count = op->count;
        next += 128;
        left = count - 128;
        op->data = next;
        *buffer = (int)next;
        if (left > count)
            left = 0;
        op->count = left;
        if (!left) {
            op->busy = 0;
            goto stop;
        }
        step = op->step + 1;
        op->step = step;
        offset = op->offset;
        if (op->map)
            step = op->map[step];
        nextSector = card_file_sector_to_physical((signed char *)op, step + (offset >> 7));
        op->sector = nextSector;
        *sector = card_resolve_sector(slot, nextSector);
        op->retries = 10;
        break;
    case CARD_TRANSFER_RESULT_RETRY: {
        unsigned char *data;
        int current;
        data = op->data;
        retries = op->retries;
        current = op->sector;
        *buffer = (int)data;
        *sector = current;
        op->retries = retries - 1;
        if (retries)
            break;
        op->retries = 10;
        if (command == CARD_TRANSFER_COMMAND_WRITE && phase != CARD_TRANSFER_PHASE_REPAIR)
            goto repair;
    }
    default:
stop:
        *slot = 0;
        return 0;
    }
    return op->command;
}
