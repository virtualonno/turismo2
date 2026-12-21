#include "gt2_config.h"
#include "compiler.h"
#include "vsync_list.h"
#include "card_manager.h"
#include "display_state.h"
#include "runtime_hooks.h"
#include <sys/types.h>
#include <libapi.h>
#include <kernel.h>
#include <memory.h>

struct CardManagerState g_card_manager_state;

typedef struct {
    unsigned char _unk_0x00[68];
    int value;
    char rest[540];
} DrawEntry;

struct CardEvent {
    unsigned long desc;
    long spec;
    long (*handler)();
};

extern long card_event_flag_handlers(void);
#define CARD_EVENT_HANDLER(i) ((long (*)())((char *)card_event_flag_handlers + (i) * 8))

void vsync_list_add(void *, void *);
extern void card_vsync_entry(struct CardManagerState *) __asm__("card_manager_vsync_update");

__asm__(".text\n"
        ".align 2\n"
        ".globl card_manager_init\n"
        "card_manager_init:\n"
        "\tlui $4, %hi(g_card_manager_state)\n"
        "\taddiu $4, $4, %lo(g_card_manager_state)\n");
static void card_manager_init(struct CardManagerState *mc)
    __asm__(".L_card_manager_init_body");
static void card_manager_init(struct CardManagerState *mc)
{
    static const struct CardEvent init_events[9] GT2_ALIGNED(8) = {
        { HwCARD, EvSpIOE, CARD_EVENT_HANDLER(0) },
        { HwCARD, EvSpERROR, CARD_EVENT_HANDLER(1) },
        { HwCARD, EvSpTIMOUT, CARD_EVENT_HANDLER(2) },
        { HwCARD, EvSpNEW, CARD_EVENT_HANDLER(3) },
        { SwCARD, EvSpIOE, CARD_EVENT_HANDLER(4) },
        { SwCARD, EvSpERROR, CARD_EVENT_HANDLER(5) },
        { SwCARD, EvSpTIMOUT, CARD_EVENT_HANDLER(6) },
        { SwCARD, EvSpNEW, CARD_EVENT_HANDLER(7) },
        { HwCARD, EvSpUNKNOWN, CARD_EVENT_HANDLER(8) }
    };
    struct CardEvent events[9];
    struct CardEvent *event;
    long *handle;
    struct CardVsyncHook *hook;

    memcpy(events, init_events, sizeof(events));

    memset(mc, 0, sizeof(*mc));
    hook = &mc->hook;
    hook->callback = card_vsync_entry;
    hook->priority = 0xfffe0000;
    mc->slots[0].chan = 0;
    mc->slots[0].type = 1;
    mc->slots[1].chan = 16;
    mc->slots[1].type = 1;
    EnterCriticalSection();
    handle = mc->events;
    event = events;
    do {
        *handle = OpenEvent(event->desc, event->spec, EvMdINTR, event->handler);
        EnableEvent(*handle++);
        event++;
    } while (event != events + 9);
    ExitCriticalSection();
    vsync_list_add(&g_display_vsync_state.list, &mc->hook);
}

__asm__(".text\n"
        ".align 2\n"
        ".globl card_manager_shutdown\n"
        "card_manager_shutdown:\n"
        "\tlui $4, %hi(g_card_manager_state)\n"
        "\taddiu $4, $4, %lo(g_card_manager_state)\n");
static void card_manager_shutdown(struct CardManagerState *mc)
    __asm__(".L_card_manager_shutdown_body");
static void card_manager_shutdown(struct CardManagerState *mc)
{
    long *handle;

    vsync_list_remove(&g_display_vsync_state.list, &mc->hook);
    EnterCriticalSection();
    handle = mc->events;
    do {
        CloseEvent(*handle++);
    } while (handle != mc->events + 9);
    ExitCriticalSection();
}

int exchange_draw_entry_value(DrawEntry *entries, int index, int value)
{
    DrawEntry *entry = &entries[index];
    int old = entry->value;
    entry->value = value;
    return old;
}
