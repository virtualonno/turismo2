#ifndef PAD_BUTTONS_H
#define PAD_BUTTONS_H

struct BitMapping { unsigned char from, to; };

struct PadButtons {
    unsigned mask, current, held, pressed, released, repeat;
    unsigned char delay, limit, timer[32];
};

struct LevelMapping { unsigned short level; unsigned char index, bit; };

void pad_buttons_init(struct PadButtons *pad);
unsigned pad_map_level_thresholds(const unsigned short *levels, const struct LevelMapping *map, int count);
void pad_buttons_update(struct PadButtons *pad, unsigned buttons);
unsigned pad_map_button_bits(unsigned bits, const struct BitMapping *map, int count);

#endif
