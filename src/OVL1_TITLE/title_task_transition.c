#include "title_context.h"
#include "gt2_config.h"
#include "gt2_timing.h"
#include "title.h"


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
        result = (--task->state == 0) ? 4 : 0;
    return result;
}
