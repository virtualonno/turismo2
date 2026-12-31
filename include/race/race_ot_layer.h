#ifndef RACE_OT_LAYER_H
#define RACE_OT_LAYER_H

struct RaceOtLayer {
    unsigned short id;
    unsigned short count;
    unsigned int words[3];
#ifdef __cplusplus
    void set(int i, int c)
    {
        id = i;
        count = c;
    }
#endif
};

#endif
