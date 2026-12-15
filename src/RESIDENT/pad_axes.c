static int pad_apply_axis_deadzone(int value)
{
    int outputBase = 0;
    int activeRangeWidth = 91;

    if (value >= activeRangeWidth) {
        if (value < 165)
            return 128;
        outputBase = 128;
        value -= 165;
    }
    return value * 128 / activeRangeWidth + outputBase;
}

#include "pad_buttons.h"

struct PadAxes {
    char pad[12];
    struct PadButtons buttons;
    unsigned short flags;
    short axis[4];
};
extern struct BitMapping pad_analog_button_bit_map[];

void pad_update_buttons_and_axes(struct PadAxes *pad, unsigned buttons, const unsigned short *rawAxes)
{
    struct PadButtons *buttonState = &pad->buttons;

    pad_buttons_update(buttonState, pad_map_button_bits(buttons, pad_analog_button_bit_map, 16));
    pad->flags |= 15;
    pad->axis[0] = pad_apply_axis_deadzone(rawAxes[0]);
    pad->axis[1] = pad_apply_axis_deadzone(rawAxes[1]);
    pad->axis[2] = pad_apply_axis_deadzone(rawAxes[2]);
    pad->axis[3] = pad_apply_axis_deadzone(rawAxes[3]);
}
