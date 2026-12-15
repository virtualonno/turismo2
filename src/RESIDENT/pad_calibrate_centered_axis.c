#include "pad_calibrate_centered_axis.h"
#include "level_range.h"
struct LevelCalibration { char header[8]; struct LevelRange range[3]; };
extern struct LevelCalibration pad_level_calibrations[2];

int pad_calibrate_centered_axis(int port, int channel, int value)
{
    unsigned short *p = (unsigned short *)pad_level_calibrations[port].header;
    int lower_limit = p[0], dead_zone_start = p[1], dead_zone_end = p[2], upper_limit = p[3];
    int raw_axis = (unsigned char)value;
    int base, delta, range;

    if (raw_axis < lower_limit)
        return 0;
    if (raw_axis < dead_zone_start) {
        base = 0;
        delta = raw_axis - lower_limit;
        range = dead_zone_start - lower_limit;
    } else {
        if (raw_axis < dead_zone_end)
            return 128;
        if (raw_axis >= upper_limit)
            return 255;
        base = 128;
        delta = raw_axis - dead_zone_end;
        range = upper_limit - dead_zone_end;
    }
    return (delta << 7) / range + base;
}
