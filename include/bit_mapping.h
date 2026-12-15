#ifndef BIT_MAPPING_H
#define BIT_MAPPING_H

struct BitMapping { unsigned char from, to; };

struct PadButtons {
    unsigned mask, current, held, pressed, released, repeat;
    unsigned char delay, limit, timer[32];
};

#endif
