#include "arcade_entry.h"


void arcade_set_long_timer_preset(void);
void arcade_set_short_timer_preset(void);

void arcade_set_long_timer_preset(void)
{
    arcade_car_model_inflate_chunk_size = 0x17d0;
    arcade_car_texture_inflate_chunk_size = 0x2328;
}

void arcade_set_short_timer_preset(void)
{
    arcade_car_model_inflate_chunk_size = 3000;
    arcade_car_texture_inflate_chunk_size = 0x1388;
}
