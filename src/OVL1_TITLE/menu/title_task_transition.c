#include "../title_context.h"
#include "gt2_config.h"
#include "gt2_timing.h"
#include "title/title.h"

enum {
    TITLE_TASK_STATE_IDLE = 0
};

void base_menu_stop_cd_stream(int param);

void title_task_sound_transition_enter(int param)
{
    ((struct TitleEntryContext *)g_title_menu_ptr)->task->state = GT2_THIRD_SECOND_FRAMES;
    base_menu_stop_cd_stream(param);
}

int title_task_sound_transition_update(void)
{
    int result = 0;
    struct TitleTask *task = ((struct TitleEntryContext *)g_title_menu_ptr)->task;
    if (task->state > 0)
        result = (--task->state == TITLE_TASK_STATE_IDLE) ? 4 : TITLE_TASK_STATE_IDLE;
    return result;
}
