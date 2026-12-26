#ifndef RACE_MENU_IO_H
#define RACE_MENU_IO_H

#include "arcade_race_loop.h"
#include <sys/types.h>
#include <libgte.h>
#include <libgpu.h>

#ifdef __cplusplus
extern "C" {
#endif

extern unsigned char g_quick_menu_ot_pool_buffer[];
extern u_long g_car_resource_workspace[];
extern unsigned char g_race_title_ctx_buffer[];
extern unsigned int g_volume_base_lba;
extern unsigned char g_pre_quick_menu_prim_buffer[];
extern unsigned char g_race_menu_asset_buffer[];
extern unsigned char *g_race_result_state;
void gpu_upload_tim_block_to_rect(u_long *p, RECT *r);
unsigned int get_asset_pack_size(int id);
unsigned int volume_file_sector(int id);
void race_request_reset(PreQuickMenuReq *req);
void race_request_issue(PreQuickMenuReq *req, void *buf, unsigned int sector, unsigned int size);
int race_request_poll_cd_stream(PreQuickMenuReq *);
void gpu_submit_vram_move(void *);

#ifdef __cplusplus
}
#endif

#endif
