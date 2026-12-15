#include "title_context.h"
#include "gt2_config.h"
#include "gt2_timing.h"
#include "title_entry.h"
#include "title_setup.h"
#include "title.h"

struct TextureState;
extern void *card_menu_bind_transition_state(struct TitleSetup *);
extern void startScreenTransitionMode4WithBuffer(void* buffer);

void title_init_menu_buffer_handler(void)
{
    struct TitleSetup *setup = &g_title_menu_handler_data;
    setup->state = g_title_ctx_state;
    setup->data = g_title_font_end + 0x40000;
    setup->textures = g_title_overlay_head.work.textures;
    card_menu_bind_transition_state(setup);
    startScreenTransitionMode4WithBuffer(0);
}

unsigned int title_update_menu_buffer_handler(unsigned int arg1, unsigned int arg2, unsigned int arg3, unsigned int arg4)
{
    extern int card_menu_update(unsigned int, ...);
    extern void play_menu_sfx(int);
    unsigned int ret = 0;
    unsigned int menu_buffer_addr;
    unsigned int handler_result;

    menu_buffer_addr = *(unsigned int *)&g_title_menu_ptr + 420;
    if (arg1 == 0) {
        menu_buffer_addr = 0;
    }
    handler_result = card_menu_update(menu_buffer_addr, arg2, arg3, arg4);
    switch (handler_result) {
    case 0:
        break;
    case 1:
        play_menu_sfx(4);
        ret = 2;
        break;
    }
    return ret;
}

void title_draw_entry_transition_items(struct TitleEntry *entry)
{
    drawScreenTransitionLabelsAndItems(entry->data + 16);
}

extern void set_mode_flag__8BaseMenu(void *menu);

void title_start_timed_menu_task(int param)
{
    struct TitleTask *task = ((struct TitleEntryContext *)g_title_menu_ptr)->task;

    task->state = GT2_THIRD_SECOND_FRAMES;
    task->param = param;
    set_mode_flag__8BaseMenu((void *)7);
}
