#include "arcade/arcade_entry.h"
#include "arcade/arcade_car_menu_api.h"



void arcade_set_long_timer_preset(struct ArcadeCarSelection *unused_loader)
{
    arcade_car_model_inflate_chunk_size = 0x17d0;
    arcade_car_texture_inflate_chunk_size = 0x2328;
}

void arcade_set_short_timer_preset(struct ArcadeCarSelection *unused_loader)
{
    arcade_car_model_inflate_chunk_size = 3000;
    arcade_car_texture_inflate_chunk_size = 0x1388;
}
