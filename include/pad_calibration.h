#ifndef PAD_CALIBRATION_H
#define PAD_CALIBRATION_H

#include "level_range.h"

#ifdef __cplusplus
extern "C" {
#endif

struct LevelCalibration {
    char header[8];
    struct LevelRange range[3];
};

extern struct LevelCalibration pad_level_calibrations[2];

#ifdef __cplusplus
}
#endif

#endif
