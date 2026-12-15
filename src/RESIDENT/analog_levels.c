#include "pad_calibrate_centered_axis.h"
#include "pad_buttons.h"

#include "level_range.h"
struct LevelMapping { unsigned short level; unsigned char index, bit; };
struct LevelMapping pad_level_threshold_map[3] = {
    { 0x0080, 1, 9 },
    { 0x0080, 2, 10 },
    { 0x0080, 3, 4 },
};
struct LevelCalibration { char header[8]; struct LevelRange range[3]; };
static struct LevelCalibration pad_default_level_calibration = {
    { 0x40, 0x00, 0x78, 0x00, 0x88, 0x00, 0xc0, 0x00 },
    { { 0x10, 0x00, 0xf0, 0x00 }, { 0x10, 0x00, 0xf0, 0x00 }, { 0x10, 0x00, 0xf0, 0x00 } },
};
struct LevelCalibration pad_level_calibrations[2] = {
    {
        { 0x40, 0x00, 0x78, 0x00, 0x88, 0x00, 0xc0, 0x00 },
        { { 0x10, 0x00, 0xf0, 0x00 }, { 0x10, 0x00, 0xf0, 0x00 }, { 0x10, 0x00, 0xf0, 0x00 } },
    },
    {
        { 0x40, 0x00, 0x78, 0x00, 0x88, 0x00, 0xc0, 0x00 },
        { { 0x10, 0x00, 0xf0, 0x00 }, { 0x10, 0x00, 0xf0, 0x00 }, { 0x10, 0x00, 0xf0, 0x00 } },
    },
};

static int pad_calibrate_level(int port, int channel, int value)
{
    struct LevelCalibration *calibration = &pad_level_calibrations[port];
    int range_index = channel - 1;
    int low = calibration->range[range_index].low;
    unsigned char high = calibration->range[range_index].high;
    int raw_level = (unsigned char)value;
    if (raw_level < low)
        return 0;
    if (raw_level < high)
        return ((raw_level - low) << 8) / (high - low);
    return 255;
}

unsigned pad_map_level_thresholds(const unsigned short *levels, const struct LevelMapping *map, int count);
struct PadAxes {
    short port;
    char pad[10];
    struct PadButtons buttons;
    unsigned short flags;
    short axis[4];
};
extern struct BitMapping pad_analog_button_bit_map[];

void pad_update_analog_levels(struct PadAxes *pad, unsigned buttons, const unsigned short *raw_levels)
{
    int port = pad->port;
    struct PadButtons *button_state = &pad->buttons;
    unsigned mapped_buttons;

    mapped_buttons = pad_map_button_bits(buttons, pad_analog_button_bit_map, 16);
    pad_buttons_update(button_state, mapped_buttons | pad_map_level_thresholds(raw_levels, pad_level_threshold_map, 3));
    pad->flags |= 15;
    pad->axis[0] = pad_calibrate_centered_axis(port, 0, raw_levels[0]);
    pad->axis[1] = pad_calibrate_level(port, 1, raw_levels[1]);
    pad->axis[2] = pad_calibrate_level(port, 2, raw_levels[2]);
    pad->axis[3] = pad_calibrate_level(port, 3, raw_levels[3]);
}
