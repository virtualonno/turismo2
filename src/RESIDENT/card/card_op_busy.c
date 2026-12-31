#include "psx_thunks.h"
#include "render/display_state.h"

struct CardOpState g_card_op_state;

PSX_ENTRY_card_poll_operation_status();
static int card_op_is_busy_body(struct CardOpState *op);
static int card_op_is_busy_body(struct CardOpState *op)
{
    if (*(int *)op->slot)
        return 1;
    return op->busy;
}
