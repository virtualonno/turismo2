#ifndef CARD_SECTOR_INFO_H
#define CARD_SECTOR_INFO_H

#include "render/texture_state.h"

typedef struct {
    unsigned int sectorNumber;
    unsigned char pad_0x4[123];
    unsigned char checksum;
} CardBadSectorRecord;

unsigned char *texture_pixel_address_4bpp(struct TextureState *state, int x, int y);
void card_init_bad_sector_record(CardBadSectorRecord *arg1, unsigned int arg2);

#endif
