#ifndef MENU_ASSETS_H
#define MENU_ASSETS_H

#include <SYS/TYPES.H>
#include <libgte.h>
#include <libgpu.h>
#include "render/tim_upload.h"

#ifdef __cplusplus
extern "C" {
#endif

void volume_read_file(unsigned int file_id, void *dest);
unsigned int get_asset_pack_size(int index);

void gpu_dma_sync(void);
int arcade_load_asset_pack(void *data, int index);
void arcade_upload_pack_to_texture_page(u_long *tim, int tpage);

#ifdef __cplusplus
}
#endif

#endif
