#ifndef BIT_MAPPING_H
#define BIT_MAPPING_H

struct BitMapping { unsigned char from, to; };

struct PadButtons {
    unsigned mask, current, held, pressed, released, repeat;
    unsigned char delay, limit, timer[32];
};

struct LevelMapping;
extern void pad_buttons_init(struct PadButtons *pad);
extern unsigned pad_map_level_thresholds(const unsigned short *levels, const struct LevelMapping *map, int count);

#endif
