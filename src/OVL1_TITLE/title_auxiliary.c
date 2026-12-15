#include "title_context.h"
#include "gt2_config.h"
#include "gt2_timing.h"
#include "title.h"
void title_option_selection_draw(void)
{
}


extern void set_mode_flag__8BaseMenu(void *menu);

void title_choice3_root_enter(int param)
{
    struct TitleTask *task = ((struct TitleEntryContext *)g_title_menu_ptr)->task;

    task->state = GT2_THIRD_SECOND_FRAMES;
    task->param = param;
    set_mode_flag__8BaseMenu((void *)7);
}
