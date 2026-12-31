#ifndef PAD_CALIBRATION_H
#define PAD_CALIBRATION_H

struct LevelRange {
    unsigned char low;
    unsigned char low_flags;
    unsigned char high;
    unsigned char high_flags;
};

#ifdef __cplusplus
extern "C" {
#endif

struct LevelCalibration {
    char header[8];
    struct LevelRange range[3];
};

struct PadCalibrationSaveView {
    unsigned char lead_options[72];
    struct LevelCalibration port0;
    unsigned char port1_bindings[62];
    struct LevelCalibration port1;
};

extern struct LevelCalibration pad_level_calibrations[2];

void loadPadLevelCalibrations(unsigned char *src);
int pad_calibrate_centered_axis(int port, int channel, int value);

#ifdef __cplusplus
}
#endif

#endif
