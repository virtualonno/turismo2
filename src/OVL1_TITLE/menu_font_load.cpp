extern "C" void volume_read_file(int, void *);
extern "C" void get_asset_pack_size(int);

extern "C" void arcade_load_asset_pack(void *data, int index)
{
    volume_read_file(index, data);
    get_asset_pack_size(index);
}
