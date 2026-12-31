#include <memory.h>

#include "runtime/vsync_list.h"
#include "render/display_state.h"
#include "../resident_internal.h"

void draw_task_noop_callback(void)
{
}

typedef struct DrawTask {
    unsigned char draw_task_state[8];
    unsigned int callback;
    unsigned int priority;
} DrawTask;

void draw_task_init_and_add(DrawTask *task)
{
    memset(task, 0, 16);
    task->callback = (unsigned int)draw_task_noop_callback;
    task->priority = 0;
    vsync_list_add(&g_display_vsync_state.list, task);
}

void draw_task_remove(unsigned int task)
{
    vsync_list_remove(&g_display_vsync_state.list, task);
}
