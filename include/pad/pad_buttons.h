#ifndef PAD_BUTTONS_H
#define PAD_BUTTONS_H

#include "bit_mapping.h"

void pad_buttons_update(struct PadButtons *pad, unsigned buttons);
unsigned pad_map_button_bits(unsigned bits, const struct BitMapping *map, int count);

#endif
