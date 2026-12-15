#include "display_state.h"

struct CardOpState g_card_op_state;

__asm__(".text\n"
        ".align 2\n"
        ".globl card_poll_operation_status\n"
        "card_poll_operation_status:\n"
        "\tlui $4, %hi(g_card_op_state)\n"
        "\taddiu $4, $4, %lo(g_card_op_state)\n");
static int card_op_is_busy_body(struct CardOpState *op)
    __asm__(".L_card_op_is_busy_body_body");
static int card_op_is_busy_body(struct CardOpState *op)
{
    if (*(int *)op->slot)
        return 1;
    return op->busy;
}
