#include <memory.h>

#include "vsync_list.h"
#include "display_state.h"

void draw_task_noop_callback(void)
{
}

typedef struct {
    unsigned char pad_0x0[8];
    unsigned int callback;
    unsigned int field_0xc;
} DrawTask;
extern void vsync_list_add(struct VsyncList *list, struct VsyncHook *hook);

void draw_task_init_and_add(DrawTask *task)
{
    memset(task, 0, 16);
    task->callback = (unsigned int)draw_task_noop_callback;
    task->field_0xc = 0;
    vsync_list_add(&g_display_vsync_state.list, task);
}

void draw_task_remove(unsigned int task)
{
    vsync_list_remove(&g_display_vsync_state.list, task);
}
