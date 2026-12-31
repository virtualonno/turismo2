#include "arcade/arcade_slot_data.h"


void arcade_init_flags(ArcadeSlot* slot, void* data)
{
    slot->data = data;
    slot->bytes[0] = 0;
    slot->bytes[1] = 0;
    slot->bytes[2] = 0;
    slot->value = -1;
    slot->active = 0;
}

void arcade_send_movie_command(ArcadeSlot *slot, int unused, int value)
{
    slot->value = value;
    slot->active = 1;
}
