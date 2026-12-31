#ifndef LEVEL_METER_H
#define LEVEL_METER_H

#ifdef __cplusplus
extern "C" {
#endif

struct LevelMeter {
    short x, y, w, h;
    short step;
    unsigned char meter_step_reserved[2];
    unsigned char base[4];
    int max;
    signed char bar[32];
    short hidden;
};

void level_meter_draw(struct LevelMeter *meter, unsigned int *ot);

#ifdef __cplusplus
}
#endif

#endif
