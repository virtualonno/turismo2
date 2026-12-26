#include "psx_thunks.h"
#include "display_state.h"

struct CardOpState g_card_op_state;

PSX_ENTRY_card_poll_operation_status();
static int card_op_is_busy_body(struct CardOpState *op)
    __asm__(".L_card_op_is_busy_body_body");
static int card_op_is_busy_body(struct CardOpState *op)
{
    if (*(int *)op->slot)
        return 1;
    return op->busy;
}
