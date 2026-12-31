#include "bit_mapping.h"
#include "runtime/runtime_hooks.h"
#include <memory.h>
#include "menu/level_mapping.h"
#include "title_ui/title_selection_types.h"
struct PadRepeat { char delay, limit; };
static struct PadRepeat s_default_pad_repeat = { 30, 37 };

void pad_buttons_init(struct PadButtons *pad)
{
    memset(pad, 0, sizeof(*pad));
    *(struct PadRepeat *)&pad->delay = s_default_pad_repeat;
    pad->current = ~0U;
}

void pad_buttons_update(struct PadButtons *pad, unsigned buttons)
{
    unsigned repeat = pad->repeat;
    int delay = pad->delay;
    int limit = pad->limit;
    unsigned previous = pad->current;
    unsigned changed = previous ^ buttons;
    unsigned held = pad->held;
    unsigned mask = pad->mask;
    unsigned bit = 1;
    unsigned char *p = pad->timer;
    pad->mask = ~0U;
    pad->current = buttons;
    pad->held = held | buttons;
    pad->pressed |= changed & buttons;
    pad->released = (pad->released | (changed & previous)) & mask;
    do {
        int timer_count = *p;
        if (buttons & bit)
            ++timer_count;
        else
            timer_count = 0;
        ++p;
        if (timer_count == limit)
            timer_count = delay;
        p[-1] = timer_count;
        if (timer_count == delay)
            repeat |= bit;
        bit <<= 1;
    } while (p != pad->timer + 32);
    pad->repeat = repeat;
}

static void pad_buttons_clear_events(struct PadButtons *pad)
{
    int saved = irq_critical_lock(0);
    pad->held = 0;
    pad->pressed = 0;
    pad->released = 0;
    pad->repeat = 0;
    irq_critical_lock(saved);
}

void *pad_buttons_consume_events(struct PadButtons *pad, void *out)
{
    unsigned state = irq_critical_lock(0);
    *(TitleSlotButtons *)out = *(TitleSlotButtons *)&pad->held;
    pad_buttons_clear_events(pad);
    irq_critical_lock(state);
    return out;
}


struct PadSourceButtonsView {
    unsigned int header_words[3];
    unsigned int current_buttons;
    unsigned int previous_buttons;
};

unsigned int pad_source_reset_buttons(unsigned int pad_source_addr)
{
    unsigned int saved_irq_state;
    unsigned int buttons_addr;
    unsigned int restore_result;

    saved_irq_state = irq_critical_lock(0);
    buttons_addr = pad_source_addr + 12;
    *(unsigned int *)buttons_addr = 0;
    ((struct PadSourceButtonsView *)pad_source_addr)->previous_buttons = 0xffffffff;
    pad_buttons_clear_events((struct PadButtons *)buttons_addr);
    restore_result = irq_critical_lock(saved_irq_state);
    return restore_result;
}

unsigned pad_map_button_bits(unsigned bits, const struct BitMapping *map, int count)
{
    unsigned result = 0;
    while (count != 0) {
        unsigned from = 1U << map->from;
        unsigned to = map->to;
        if (bits & from)
            result |= 1U << to;
        ++map;
        --count;
    }
    return result;
}

unsigned pad_map_level_thresholds(const unsigned short *levels, const struct LevelMapping *map, int count)
{
    unsigned result = 0;
    while (count != 0) {
        int level = map->level;
        int value = levels[map->index];
        int bit = map->bit;
        if (value >= level)
            result |= 1U << bit;
        ++map;
        --count;
    }
    return result;
}
