#include "menu/menu_assets.h"

int arcade_load_asset_pack(void *data, int index)
{
    volume_read_file(index, data);
    return get_asset_pack_size(index);
}
