#ifndef PAD_BUTTONS_H
#define PAD_BUTTONS_H

struct BitMapping { unsigned char from, to; };
struct PadButtons {
    unsigned mask, current, held, pressed, released, repeat;
    unsigned char delay, limit, timer[32];
};

void pad_buttons_update(struct PadButtons *pad, unsigned buttons);
unsigned pad_map_button_bits(unsigned bits, const struct BitMapping *map, int count);

#endif
