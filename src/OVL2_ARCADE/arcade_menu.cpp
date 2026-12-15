#include "arcade_menu.h"

ArcadeMenu::~ArcadeMenu()
{
}

#include "arcade_menu_support.h"
#include "gt2_timing.h"

extern "C" {
extern int g_arcade_racing_prim_buffer;
extern struct ArcadeFlags g_arcade_movie_player_state;
int get_asset_pack_size(int);
void arcade_clear_state_halfword(unsigned int);
int arcade_update_menu_asset_pack_read(short *, char *);
void arcade_draw_menu_page(int, int, int, int);
int arcade_poll_menu_loader_completion(char *);
void arcade_draw_flags(void *, unsigned int);
extern unsigned char g_arcade_car_load_buffer_2_p1[0x8000];
extern char *g_license_test_table_directory;
extern signed char g_arcade_menu_exit_action;
extern unsigned char g_race_block_base;

extern char g_arcade_menu_prim_buffer[], g_arcade_menu_ot_pool_buffer[], g_arcade_table_dir_buffer[], g_arcade_regional_car_table_buffer[];
extern unsigned short g_arcade_car_load_parameters[], g_arcade_car_load_parameter_1;
extern short g_arcade_page6_pack_by_language[], g_arcade_page28_pack_by_language[], g_arcade_asset_pack_read_state[];
extern char g_arcade_car_shadow_model_buffer[], g_arcade_car_shadow_texture_buffer[], g_arcade_movie_stream_buffer[], g_arcade_car_load_buffers_0[];
extern char g_arcade_car_load_buffers_1[], g_arcade_car_load_buffers_3[], g_arcade_car_load_buffers_4[], g_arcade_car_load_buffer_5[];
extern char g_arcade_player_load_states[], g_arcade_image_pair_buffers[], g_arcade_car_load_buffer_2_p2[], g_arcade_menu_text_state[];
extern char g_arcade_title_context_buffer[], g_movie_pad_table[];
extern int g_title_ctx_ptr, g_arcade_title_ctx_ptr;
typedef struct { long vx, vy, vz; } Vec3;
extern Vec3 g_arcade_caption_font_table, g_arcade_ui_font_table;
extern int g_arcade_title_font_table, g_arcade_small_font_table;
extern int arcade_load_asset_pack(void *, int), encode_five_character_code(const char *);
extern void arcade_upload_pack_to_texture_page(void *, int), initialize_regional_car_table(void *, int), volume_read_entry_alt(int, void *);
extern struct VolumeKey *volume_find_pair_by_key(unsigned int);
extern char *load_mode1_combined_table_directory(void *, int);
extern void arcade_init_menu_loader(void *), arcade_init_flags(void *, void *);
extern void arcade_init_car_load_state(unsigned int, void *, int, unsigned short, unsigned int);
extern void arcade_init_image_pair(void *, int, void *, void *);
extern void arcade_init_list_images(void *, short, void *, void *, void *), title_text_init(void *, int), arcade_load_sequence_assets(void), movie_pad_init(void *, int, void *);
extern void pad_source_reset_buttons(void *), title_ctx_init(void *), title_ctx_setup(int, int, int, int, int, int, int);
extern void pad_buttons_consume_events(void *, void *), update_input_slot_codes(void *);
struct ArcadeLoadState;
struct ArcadeLoadOwner;
struct ArcadeListState;
struct ArcadeMovieFlags;
extern void arcade_update_pair_image_read(void *, signed char *);
extern void arcade_update_car_load(struct ArcadeLoadState *, struct ArcadeLoadOwner *);
extern void arcade_update_list_image_load(struct ArcadeListState *, struct ArcadeLoadOwner *);
extern void arcade_update_flags(struct ArcadeMovieFlags *, signed char *);
extern int arcade_pop_stack_entry(unsigned int);

void arcade_menu_set_root_page(ArcadeMenuPageSetup *arg1, unsigned int arg2)
{
    arg1->page_index = 0;
    arg1->pages = arg2;
}
}

void ArcadeMenu::on_start()
{
    typedef struct { char *a, *b; char count, index; } Table;
#if GT2_US_ARCADE
    enum {
        pack_a = 18,
        pack_b = 13,
        pack_c = 19,
        pack_d = 12,
        pack_e = 29,
        pack_f = 14
    };
#elif GT2_EARLY_JP_ARCADE_LAYOUT
    enum {
        pack_a = 13,
        pack_b = 9,
        pack_c = 14,
        pack_d = 8,
        pack_e = 24,
        pack_f = 10
    };
#else
    enum {
        pack_a = 23,
        pack_b = 13,
        pack_c = 24,
        pack_d = 12,
        pack_e = 34,
        pack_f = 14
    };
#endif
    char *buffers[6];
    int lang = g_race_block_base;

    char *data, *list, *font_data;
    unsigned int offset;
    unsigned short *file;
    int i;

    psxViewLoop::on_start();
    psxViewLoopDoubleBuffer::setup_display(100);
#if GT2_VIDEO_PAL
    m_disp_rect.y = 16;
    m_disp_rect.h = 480;
#endif
    prim_buf_init(&m_prim_buf, g_arcade_menu_prim_buffer, 0x20000);
    ot_pool_init(&m_ot_pool, g_arcade_menu_ot_pool_buffer, 0x1260);
    layers[0].min_ot = 0;
    layers[0].max_ot = 2;
    layers[1].min_ot = 1;
    layers[1].max_ot = 12;
    layers[2].min_ot = 2;
    layers[2].max_ot = 12;
    layers[4].min_ot = 3;
    layers[4].max_ot = 280;
    layers[5].min_ot = 4;
    layers[5].max_ot = 280;
    layers[3].min_ot = 5;
    layers[3].max_ot = 2;
    ot_pool_reset(&m_ot_pool);
    ot_pool_add_layer(&m_ot_pool, layers);
    ot_pool_add_layer(&m_ot_pool, layers + 1);
    ot_pool_add_layer(&m_ot_pool, layers + 2);
    ot_pool_add_layer(&m_ot_pool, layers + 4);
    ot_pool_add_layer(&m_ot_pool, layers + 5);
    ot_pool_add_layer(&m_ot_pool, layers + 3);
    arcade_load_asset_pack(((char *)&g_arcade_racing_prim_buffer), g_arcade_page6_pack_by_language[lang]);
    arcade_upload_pack_to_texture_page(((char *)&g_arcade_racing_prim_buffer), 6);
    arcade_load_asset_pack(((char *)&g_arcade_racing_prim_buffer), pack_a);
    arcade_upload_pack_to_texture_page(((char *)&g_arcade_racing_prim_buffer), 11);
    arcade_load_asset_pack(((char *)&g_arcade_racing_prim_buffer), pack_b);
    arcade_upload_pack_to_texture_page(((char *)&g_arcade_racing_prim_buffer), 30);
    arcade_load_asset_pack(((char *)&g_arcade_racing_prim_buffer), pack_c);
    arcade_upload_pack_to_texture_page(((char *)&g_arcade_racing_prim_buffer), 15);
    arcade_load_asset_pack(((char *)&g_arcade_racing_prim_buffer), g_arcade_page28_pack_by_language[lang]);
    arcade_upload_pack_to_texture_page(((char *)&g_arcade_racing_prim_buffer), 28);
    offset = (get_asset_pack_size(pack_d) + 3) & ~3;
    list = ((char *)&g_arcade_racing_prim_buffer) + offset;
    offset = (offset + arcade_load_asset_pack(list, pack_e) + 3) & ~3;
    data = ((char *)&g_arcade_racing_prim_buffer) + offset;
    arcade_load_asset_pack(data, pack_f);
    g_license_test_table_directory = load_mode1_combined_table_directory(g_arcade_table_dir_buffer, 0xb000);
    initialize_regional_car_table(g_arcade_regional_car_table_buffer, 0x10000);
    file = (unsigned short *)volume_find_pair_by_key(encode_five_character_code("t002n"));
    volume_read_entry_alt(file[2], g_arcade_car_shadow_model_buffer);
    volume_read_entry_alt(file[2] + 1, g_arcade_car_shadow_texture_buffer);
    busy = 0;
    arcade_init_menu_loader(loader);
    loader[2] = 0;
    arcade_init_flags(&g_arcade_movie_player_state, g_arcade_movie_stream_buffer);
    for (i = 0; i < 2; i++) {
        buffers[0] = g_arcade_car_load_buffers_0 + i * 0x6000;
        buffers[1] = g_arcade_car_load_buffers_1 + i * 0xb3a0;
        buffers[2] = (char *)g_arcade_car_load_buffer_2_p1 + i * 0x8000;
        buffers[3] = g_arcade_car_load_buffers_3 + i * 0x8000;
        buffers[4] = g_arcade_car_load_buffers_4 + i * 4096;
        buffers[5] = g_arcade_car_load_buffer_5;
        players[i] = (ArcadeLoadState *)(g_arcade_player_load_states + i * 1096);
        arcade_init_car_load_state((unsigned int)players[i], buffers, i + 24, g_arcade_car_load_parameter_1, g_arcade_car_load_parameters[4]);
    }
    for (i = 0; i < 2; i++)
        arcade_init_image_pair(&pairs[i], i + 22, ((char *)&g_arcade_racing_prim_buffer), g_arcade_image_pair_buffers + i * 0x6000);
    arcade_init_list_images(list_storage, 22, list, g_arcade_car_load_buffer_2_p1, g_arcade_car_load_buffer_2_p2);
    text = g_arcade_menu_text_state;
    title_text_init(text, 30);
    text[28] = 1;
    font_data = data + ((int *)data)[1];
    ((Table *)&g_arcade_title_font_table)->a = font_data;
    ((Table *)&g_arcade_title_font_table)->b = data + ((int *)data)[2];
    ((Table *)&g_arcade_title_font_table)->count = 12;
    ((Table *)&g_arcade_title_font_table)->index = 0;
    font_data = data + ((int *)data)[3];
    ((Table *)&g_arcade_caption_font_table)->a = font_data;
    ((Table *)&g_arcade_caption_font_table)->b = data + ((int *)data)[4];
    ((Table *)&g_arcade_caption_font_table)->count = 7;
    ((Table *)&g_arcade_caption_font_table)->index = 0;
    font_data = data + ((int *)data)[5];
    ((Table *)&g_arcade_ui_font_table)->a = font_data;
    ((Table *)&g_arcade_ui_font_table)->b = data + ((int *)data)[6];
    ((Table *)&g_arcade_ui_font_table)->count = 5;
    ((Table *)&g_arcade_ui_font_table)->index = 0;
    font_data = data + ((int *)data)[7];
    ((Table *)&g_arcade_small_font_table)->a = font_data;
    ((Table *)&g_arcade_small_font_table)->b = data + ((int *)data)[8];
    ((Table *)&g_arcade_small_font_table)->count = 3;
    ((Table *)&g_arcade_small_font_table)->index = 0;
    arcade_load_sequence_assets();
    movie_pad_init(&pads[0], 0, g_movie_pad_table);
    movie_pad_init(&pads[1], 1, g_movie_pad_table);
    pad_source_reset_buttons(&pads[0]);
    pad_source_reset_buttons(&pads[1]);
    title_ctx_init(&g_title_ctx_ptr);
    g_arcade_title_ctx_ptr = (int)g_arcade_title_context_buffer;
    title_ctx_setup(g_arcade_title_ctx_ptr, 352, 0, 128, 480, 352, 481);
    field568 = 0;
    arcade_clear_state_halfword((unsigned int)g_arcade_asset_pack_read_state);
    previous = 0;
    timer = 0;
    current = pages[index];
    if (pages[index]->init)
        pages[index]->init(this, 0);
    page_frames = 0;
}

int ArcadeMenu::on_update()
{
    enum { transition_frames = GT2_FADE_OUT_FRAMES };
    int running = 1, i, result;
    psxViewLoop::on_update();
    update_count++;
    pad_buttons_consume_events(pads[0].state, input[0]);
    pad_buttons_consume_events(pads[1].state, input[1]);
    update_input_slot_codes(&g_title_ctx_ptr);
    field568 = arcade_update_menu_asset_pack_read(g_arcade_asset_pack_read_state, (char *)this);
    page_frames++;
    if (busy)
        busy = callback(callback_arg, 1, 1);
    if (timer > 0 && --timer > 0) {
        current = previous;
        if (current && current->update)
            current->update(this, 0);
    }
    current = pages[index];
    result = 0;
    if (pages[index]->update)
        result = pages[index]->update(this, 1);
    switch (result) {
    case 0: break;
    case 1:
        current = pages[index];
        if (pages[index]->init)
            pages[index]->init(this, 0);
        timer = transition_frames;
        reverse = 0;
        break;
    case 2:
        if (arcade_pop_stack_entry((unsigned int)this) >= 0) {
            current = pages[index];
            if (pages[index]->init)
                pages[index]->init(this, 1);
            timer = transition_frames;
            reverse = 1;
        }
        break;
    case 4: g_arcade_menu_exit_action = 0; running = 0; break;
    case 3: g_arcade_menu_exit_action = 1; running = 0; break;
    case 5: g_arcade_menu_exit_action = 2; running = 0; break;
    case 6: g_arcade_menu_exit_action = 3; running = 0; break;
    }
    for (i = 0; i < 2; i++)
        arcade_update_pair_image_read(&pairs[i], (signed char *)this);
    for (i = 0; i < 2; i++)
        arcade_update_car_load(players[i], (ArcadeLoadOwner *)this);
    arcade_update_list_image_load((ArcadeListState *)(list_storage), (ArcadeLoadOwner *)this);
    arcade_update_flags((ArcadeMovieFlags *)&g_arcade_movie_player_state, (signed char *)this);
    return running;
}

extern "C" {
typedef struct {
    unsigned short field_0x0;
    unsigned short field_0x2;
    unsigned short field_0x4;
    unsigned short field_0x6;
} ArcadeCurrentPageClip;
typedef struct {
    unsigned short field_0x0;
    unsigned short field_0x2;
    unsigned short field_0x4;
    unsigned short field_0x6;
} ArcadePreviousPageClip;

static void arcade_menu_calc_page_rects(void *state, ArcadeCurrentPageClip *first, ArcadePreviousPageClip *second)
{
    struct Transition {
        char pad[530];
        short step;
        signed char reverse;
    };
    Transition *transition = (Transition *)state;

    first->field_0x4 = second->field_0x4 = 352;
    first->field_0x6 = second->field_0x6 = 480;
    if (!transition->reverse) {
        first->field_0x0 = second->field_0x0 = 0;
#if GT2_VIDEO_PAL
        first->field_0x2 = transition->step * 200 / 13;
        second->field_0x2 = (transition->step - 13) * 80 / 13;
#else
        first->field_0x2 = transition->step * 200 / 16;
        second->field_0x2 = (transition->step - 16) * 5;
#endif
    } else {
        first->field_0x0 = second->field_0x0 = 0;
#if GT2_VIDEO_PAL
        second->field_0x2 = (13 - transition->step) * 80 / 13;
        first->field_0x2 = -transition->step * 200 / 13;
#else
        second->field_0x2 = (16 - transition->step) * 5;
        first->field_0x2 = -transition->step * 200 / 16;
#endif
    }
}

typedef struct {
    unsigned short field_0x0;
    unsigned short field_0x2;
    unsigned short field_0x4;
    unsigned short field_0x6;
} ArcadeScreenClip;
extern int g_arcade_frame_counter;
int ot_layer_set_clip(unsigned int, void *);
extern void *menu_alloc_clip(void *, unsigned int);
}

void ArcadeMenu::on_draw()
{
    int step;
    int fade;
    ArcadeScreenClip *rect;
    ArcadeCurrentPageClip first;
    ArcadePreviousPageClip second;

    psxViewLoop::on_draw();
    arcade_menu_calc_page_rects(this, &first, &second);
    step = timer;
    fade = (step << 7) / GT2_FADE_OUT_FRAMES;
    if (step > 0) {
        arcade_draw_menu_page((unsigned int)this, (int)previous, (unsigned int)&layers[2], fade);
        ot_layer_set_clip((unsigned int)&layers[2], &second);
    }
    arcade_draw_menu_page((unsigned int)this, (int)pages[index], (unsigned int)&layers[1], 128 - fade);
    ot_layer_set_clip((unsigned int)&layers[1], &first);
    rect = (ArcadeScreenClip *)menu_alloc_clip((unsigned long *)layers[3].ot, 0);
    rect->field_0x4 = 352;
    rect->field_0x0 = 0;
    rect->field_0x2 = 0;
    rect->field_0x6 = 480;
    arcade_draw_flags(&g_arcade_movie_player_state, (unsigned int)this);
    frame = *(unsigned int *)&g_arcade_frame_counter;
}

extern "C" void pad_port_pop_source(void *layer);

void ArcadeMenu::on_end()
{
    psxViewLoopDoubleBuffer::on_end();
    pad_port_pop_source(&pads[0]);
    pad_port_pop_source(&pads[1]);
    while (!arcade_poll_menu_loader_completion(loader))
        ;
}

extern "C" void arcade_menu_noop(void)
{
}

/* Round the section after deferred jump tables and type information. */
