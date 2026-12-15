#include "vsync_list.h"
#include "runtime_hooks.h"

struct VsyncHook {
    struct VsyncHook *prev;
    struct VsyncHook *next;
    void (*callback)(void);
    unsigned int priority;
};

struct VsyncList {
    struct VsyncHook *head;
};

void vsync_list_add(struct VsyncList *list, struct VsyncHook *hook)
{
    int previous_irq_state = irq_critical_lock(0);
    struct VsyncHook *prev = 0;
    unsigned int priority = hook->priority;
    struct VsyncHook *current_hook = list->head;

    for (;;) {
        struct VsyncHook *next;
        if (!current_hook)
            break;
        next = current_hook->next;
        if (priority < current_hook->priority)
            break;
        prev = current_hook;
        current_hook = next;
    }
    hook->prev = prev;
    hook->next = current_hook;
    if (current_hook)
        current_hook->prev = hook;
    if (prev)
        prev->next = hook;
    else
        list->head = hook;
    irq_critical_lock(previous_irq_state);
}

static __inline__ struct VsyncHook *get_prev(struct VsyncHook *hook) { return hook->prev; }
static __inline__ struct VsyncHook *get_next(struct VsyncHook *hook) { return hook->next; }
void vsync_list_remove(struct VsyncList *list, struct VsyncHook *hook)
{
    int previous_irq_state = irq_critical_lock(0);
    struct VsyncHook *prev = get_prev(hook);
    struct VsyncHook *next = get_next(hook);
    if (next)
        next->prev = prev;
    if (prev)
        prev->next = next;
    else
        list->head = next;
    irq_critical_lock(previous_irq_state);
}

void vsync_list_dispatch(struct VsyncList *list)
{
    struct VsyncHook *p = list->head;

    for (;;) {
        struct VsyncHook *hook = p;
        if (!hook)
            break;
        p = hook->next;
        hook->callback();
    }
}
