#ifndef RACE_MENU_IO_H
#define RACE_MENU_IO_H

#include "race_ui/arcade_race_loop.h"
#include <SYS/TYPES.H>
#include <libgte.h>
#include <libgpu.h>
#include "render/tim_upload.h"

#ifdef __cplusplus
extern "C" {
#endif

extern unsigned char g_quick_menu_ot_pool_buffer[];
extern u_long g_car_resource_workspace[];
extern unsigned char g_race_title_ctx_buffer[];
extern unsigned int g_volume_base_lba;
extern unsigned char g_pre_quick_menu_prim_buffer[];
extern unsigned char g_race_menu_asset_buffer[];
struct RacePrizeState;
extern struct RacePrizeState *g_race_result_state;

unsigned int get_asset_pack_size(int id);
unsigned int volume_file_sector(int id);
void race_request_reset(struct RaceRequest *req);
void race_request_issue(struct RaceRequest *req, void *buf, unsigned int sector, unsigned int size);
int race_request_poll_cd_stream(struct RaceRequest *);
void gpu_submit_vram_move(void *);

#ifdef __cplusplus
}
#endif

#endif
