#ifndef ARCADE_MENU_IO_H
#define ARCADE_MENU_IO_H


#include "arcade/arcade_list.h"
#include "arcade/arcade_buffers.h"
#include "render/vector_copy.h"
#include "car/packed_table_directory.h"
#include "arcade/arcade_pair_state.h"

#ifdef __cplusplus
extern "C" {
#endif

extern struct ArcadeFlags g_arcade_movie_player_state;
void arcade_clear_state_halfword(unsigned int);
int arcade_update_menu_asset_pack_read(short *, char *);
void arcade_draw_menu_page(const int ownerAddress, int pageAddress, int drawContextAddress, int titleAnimationProgress);
int arcade_poll_menu_loader_completion(char *);
struct ArcadeMovieFlags;
void arcade_step_movie_frame(struct ArcadeMovieFlags *, unsigned int);
extern unsigned char g_arcade_car_load_buffer_2_p1[0x8000];
extern signed char g_arcade_menu_exit_action;
extern unsigned char g_race_block_base[88672];

extern char g_arcade_menu_prim_buffer[], g_arcade_menu_ot_pool_buffer[], g_arcade_regional_car_table_buffer[];
extern unsigned short g_arcade_car_load_parameters[], g_arcade_car_load_parameter_1;
extern short g_arcade_page6_pack_by_language[], g_arcade_page28_pack_by_language[], g_arcade_asset_pack_read_state[];
extern char g_arcade_car_shadow_texture_buffer[], g_arcade_movie_stream_buffer[];
extern char g_arcade_car_load_buffers_1[], g_arcade_car_load_buffers_3[], g_arcade_car_load_buffers_4[], g_arcade_car_load_buffer_5[];
extern char g_arcade_player_load_states[], g_arcade_image_pair_buffers[], g_arcade_car_load_buffer_2_p2[], g_arcade_menu_text_state[];
extern char g_arcade_title_context_buffer[];
extern int g_title_ctx_ptr, g_arcade_title_ctx_ptr;
extern Vec3 g_arcade_caption_font_table, g_arcade_ui_font_table;
extern int g_arcade_title_font_table, g_arcade_small_font_table;
unsigned int encode_five_character_code(const char *characters);
void initialize_regional_car_table(char *, int);
void volume_inflate_entry(int, void *);
unsigned int *volume_find_pair_by_key(unsigned int);
struct PackedTableDirectory *load_mode1_combined_table_directory(void *, int);
struct ArcadeMenuLoaderState;
struct ArcadeSlot;
struct ArcadeCarLoadBuffers;
struct TitleTextCtx;
struct PadMappingSource;
void arcade_init_menu_loader(struct ArcadeMenuLoaderState *);
void arcade_init_flags(struct ArcadeSlot *, void *);
void arcade_init_car_load_state(unsigned int, struct ArcadeCarLoadBuffers *, int, unsigned short, unsigned int);
void arcade_init_image_pair(ArcadePairState *, int, char *, char *);
void arcade_init_list_images(struct ArcadeListState *, short, ArcadeListData *, unsigned char *, unsigned char *);
void title_text_init(struct TitleTextCtx *, int);
void arcade_load_sequence_assets(void);
void movie_pad_init(void *, int, void *);
unsigned int pad_source_reset_buttons(unsigned int pad_source_addr);
void title_ctx_init(void *);
void title_ctx_setup(void *, int, int, int, int, int, int);
void pad_buttons_consume_events(void *, void *);
void update_input_slot_codes(short *);
struct ArcadeLoadState;
struct ArcadeLoadOwner;
struct ArcadeListState;
struct ArcadeMovieFlags;
void arcade_update_pair_image_read(ArcadePairState *, signed char *);
void arcade_update_car_load(struct ArcadeLoadState *, struct ArcadeLoadOwner *);
void arcade_update_list_image_load(struct ArcadeListState *, struct ArcadeLoadOwner *);
void arcade_update_flags(struct ArcadeMovieFlags *, signed char *);
int arcade_pop_stack_entry(unsigned int);
extern int g_arcade_frame_counter;
void pad_port_pop_source(struct PadMappingSource *layer);

#ifdef __cplusplus
}
#endif

#endif
