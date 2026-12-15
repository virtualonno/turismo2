#include "card_sector_info.h"
#include "crt_memcmp.h"
#include "card_manager.h"
#include "display_state.h"
#include "runtime_hooks.h"

__asm__(".text\n"
        ".align 2\n"
        ".globl cardHandleSectorTransferResult\n"
        "cardHandleSectorTransferResult:\n"
        "\tmove $7, $6\n"
        "\tmove $6, $5\n"
        "\tmove $5, $4\n"
        "\tlui $4, %hi(g_card_op_state)\n"
        "\taddiu $4, $4, %lo(g_card_op_state)\n");
static int cardHandleSectorTransferResult(struct CardOpState *, int, int *, int *)
    __asm__(".L_cardHandleSectorTransferResult_body");
static int cardHandleSectorTransferResult(struct CardOpState *op, int result, int *sector, int *buffer)
{
    unsigned int *slot = op->slot;
    int command = op->command;
    int phase = op->phase;
    unsigned char *next;
    int step, index, retries, nextSector;
    unsigned int left, count, offset;

    switch (result) {
    case 0:
        switch (phase) {
        case 0:
            if (command == 7)
                op->phase = 2;
            break;
        case 1:
            op->phase = 2;
            if (crt_memcmp((unsigned char *)g_card_manager_state.buf, op->data, 128)) {
repair:
                index = card_register_bad_sector(slot, op->sector);
                if (index == -1)
                    goto stop;
                *sector = index + 16;
                *buffer = (int)g_card_manager_state.buf;
                card_init_bad_sector_record((unsigned char *)g_card_manager_state.buf, op->sector);
                op->phase = 3;
                return 7;
            }
            break;
        case 2:
            op->phase = 1;
            *sector = op->sector;
            *buffer = (int)g_card_manager_state.buf;
            return 6;
        case 3:
            op->phase = 2;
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
    case 5: {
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
        if (command == 7 && phase != 3)
            goto repair;
    }
    default:
stop:
        *slot = 0;
        return 0;
    }
    return op->command;
}
