#include "race_block.h"
#include "menu_draw.h"
#include "gt2_config.h"
#include "gt2_volume_ids.h"
#include "gt2_text_layout.h"
#include "gt2_timing.h"
#include "gt2_hud_layout.h"
#include "race_car_dimensions.h"
#include "race_course_objects.h"
#include "race_hud_display.h"
#include "race_entries.h"
#include "race_flag_reset.h"
#include "race_hooks.h"
#include "race_view_setup.h"
#include <sys/types.h>
#include <memory.h>
#include "movie_loop.h"
#include "race_game_state.h"

struct RaceViewSources {
    char pad[156];
    void *mirror_ot;
    char gap[12];
    void *main_ot;
};
void camera_setup_render_target(void *, void *, void *, int);
static void race_view_draw_hud(void *);
static void race_view_render_camera_and_mirror(void *, int);
struct RaceRecord {
    unsigned char data[GT2_RACE_TEXT_RECORD_BYTES];
};
struct RaceRecord g_selected_race_text_record;
extern unsigned char g_race_block_base;
extern void volume_read_file(int, void *);
/* Read the race text records from the volume and retain the record selected by the race block. */
void race_load_selected_record(void)
{
    struct RaceRecord records[8];
    volume_read_file(GT2_VOL_RACE_TEXT, records);
    g_selected_race_text_record = records[g_race_block_base];
}

typedef struct {
    unsigned char pad_0x0[8];
    unsigned short variant_flags;
    unsigned char pad_0xa[2];
    unsigned short palette_scale_input_0;
    unsigned short palette_value_0;
    unsigned short palette_scale_input_2;
    unsigned short palette_value_2;
    unsigned short palette_scale_input_1;
    unsigned short palette_value_1;
} RaceCarPaletteConfig;
extern char g_car_resource_workspace[];
extern char g_race_car_resource_table[];
void *volume_find_pair_by_key(unsigned int);
extern void *get_course_entry(int);
unsigned int set_palette_entry_from_rgb555(void *, int, unsigned int);
void load_and_relocate_car_model(unsigned int, void *, unsigned int);
void load_car_model_companion_file(unsigned int, void *);
unsigned int load_wheel_file_by_code(unsigned int, void *);
unsigned int find_character_index_with_modulo_fallback(void *, unsigned int);
void transfer_texture_page_clut_bank(void *, unsigned int, unsigned int);
void transfer_texture_page_pixels(void *, unsigned int);
unsigned int place_tim_on_texture_page(void *, unsigned int, unsigned int);
void blend_masked_clut_256(void *, void *, unsigned int, unsigned int);
unsigned int rgb555_to_rgb888(unsigned int);
unsigned int crt_memcpy(void *, void *, unsigned int);

/* Load each entrant's car model and textures, apply optional wheel graphics, and upload the course-adjusted palette banks. */
void race_prepare_car_render_resources(char *race)
{
    RaceCarPaletteConfig *palette_config;
    unsigned int palette_scales[4], palette_values[4];
    int car_index, palette_index, texture_slot, car_resource_index;
    char *car_render_buffer, *palette_entry, *palette_workspace, *resource_bank;
    char *race_entries_base;
    unsigned int *car_resource_ids;
    unsigned int palette_id;

    car_index = 0;
    palette_config = (RaceCarPaletteConfig *)get_course_entry((unsigned char)race[0x5d2c]);
    palette_scales[0] = rgb555_to_rgb888(palette_config->palette_scale_input_0);
    palette_scales[1] = rgb555_to_rgb888(palette_config->palette_scale_input_1);
    palette_scales[2] = rgb555_to_rgb888(palette_config->palette_scale_input_2);
    palette_scales[3] = 0;
    palette_values[0] = palette_config->palette_value_0;
    palette_values[1] = palette_config->palette_value_1;
    palette_values[2] = palette_config->palette_value_2;
    palette_values[3] = 4096;

    texture_slot = 26;
    race_entries_base = (char *)&g_race_context.entries;
    for (; ; car_index++) {
        int car_resource_offset = car_index * 208 + 92;
        int offset = car_index * 0x5000;
        if (car_index >= ((unsigned char *)race_entries_base)[23853])
            break;
        car_resource_ids = (unsigned int *)(g_race_car_resource_table + car_resource_offset);
        palette_id = car_resource_ids[1];
        car_resource_index = *(unsigned short *)(volume_find_pair_by_key(car_resource_ids[0]) + 4);
        offset += 0xb6394;
        car_render_buffer = (char *)&g_race_context + offset;
        offset = palette_config->variant_flags;
        offset &= 1;
        offset <<= 1;
        car_resource_index += offset;
        ((unsigned int **)race)[car_index] = (unsigned int *)car_render_buffer;
        load_and_relocate_car_model(car_resource_index, car_render_buffer, texture_slot);
        resource_bank = g_car_resource_workspace;
        palette_workspace = resource_bank + 0xb3a0;
        load_car_model_companion_file(car_resource_index, resource_bank);
        transfer_texture_page_pixels(resource_bank + 0x43a0, texture_slot);
        {
            int offset = find_character_index_with_modulo_fallback(resource_bank, palette_id) * 576 + 0x20;
            palette_entry = (char *)(offset + (unsigned int)resource_bank);
        }
        if (load_wheel_file_by_code(car_resource_ids[2], palette_workspace + 0x200)) {
            crt_memcpy(palette_entry, palette_workspace + 0x214, 32);
            place_tim_on_texture_page(palette_workspace + 0x200, texture_slot, 0);
        }
        for (palette_index = 0; palette_index < 4; palette_index++) {
            if (palette_index < 3)
                blend_masked_clut_256(palette_workspace, palette_entry, palette_scales[palette_index], palette_values[palette_index]);
            else
                memset(palette_workspace, 0, 512);
            transfer_texture_page_clut_bank(palette_workspace, texture_slot, palette_index);
            set_palette_entry_from_rgb555(car_render_buffer, palette_index, *(unsigned short *)palette_workspace);
        }
        texture_slot--;
    }
}

struct MapPoint {
    int x, y;
};
struct MapRect {
    short x, y, w, h;
};
struct MapSprite {
    unsigned short tpage;
    char pad[6];
    short x, y;
    unsigned char u, v;
    unsigned short clut;
    short w, h;
};
struct MapSprite *menu_alloc_textured_sprite(void *ot, unsigned int color);

/* Draw the 96-pixel course map and outlined markers for active cars, distinguishing the player's car by color. */
void race_draw_minimap(char *simulation_state, unsigned int *ordering_table, int x, int y, int player_car_index)
{
    struct MapPoint car_map_points[6];
    struct MapSprite *map_sprite;
    int car_index;

    if (!(&g_race_block_base)[0xb1])
        return;
    car_index = 0;
    {
        char *entries = (char *)&g_race_context.entries;
        for (; ; car_index++) {
            char *car;
            int car_state_offset = car_index * 2880 + 388;
            if (car_index >= ((unsigned char *)entries)[23853])
                break;
            car = simulation_state + car_state_offset;
            car_map_points[car_index].x = -1;
            car_map_points[car_index].y = -1;
            if (((unsigned char *)car)[14]) {
                int map_offset_x, map_offset_y;
                map_offset_x = (*(short *)(2098 + car) * 163 >> 12) + 48;
                car_map_points[car_index].x = x + map_offset_x;
                map_offset_y = (*(short *)(car + 2106) * 163 >> 12) + 48;
                car_map_points[car_index].y = y + map_offset_y;
            }
        }
    }
    car_index = 0;
    {
        char *entries = (char *)&g_race_context.entries;
        for (; ; car_index++) {
            int px, py;
            if (car_index >= ((unsigned char *)entries)[23853])
                break;
            px = car_map_points[car_index].x;
            py = car_map_points[car_index].y;
            if (px >= 0) {
                struct MapRect *r = menu_alloc_clip(ordering_table, car_index == player_car_index ? 0xff : 0xff00);
                r->x = px - 1;
                r->y = py - 1;
                r->w = 2;
                r->h = 2;
            }
        }
    }
    car_index = 0;
    {
        char *entries = (char *)&g_race_context.entries;
        for (; ; car_index++) {
            int px, py;
            if (car_index >= ((unsigned char *)entries)[23853])
                break;
            px = car_map_points[car_index].x;
            py = car_map_points[car_index].y;
            if (px >= 0) {
                struct MapRect *r = menu_alloc_clip(ordering_table, 0);
                r->x = px - 2;
                r->y = py - 2;
                r->w = 4;
                r->h = 4;
            }
        }
    }
    map_sprite = menu_alloc_textured_sprite(ordering_table, 0x808080);
    map_sprite->tpage = 9;
    map_sprite->x = x;
    map_sprite->y = y;
    map_sprite->u = 0;
    map_sprite->v = 144;
    map_sprite->clut = 0x7f17;
    map_sprite->w = 96;
    map_sprite->h = 96;
}

struct ViewCam {
    char pad[259];
    unsigned char active;
    char gap;
    unsigned char mode;
    char gap2[6];
    unsigned char index;
    char tail[3];
};
struct SplitCamView {
    char pad[196];
    struct ViewCam cam[2];
    char gap[5];
    unsigned char paused;
    unsigned char split;
    unsigned char second_pass;
};
static void race_view_render_single_screen(void *);
struct SplitRaceView;
static void race_view_render_split_screen(struct SplitRaceView *, int);

static __inline__ void cam_enable(struct ViewCam *cam, unsigned char index)
{
    cam->index = index;
    cam->active = 1;
    cam->mode = 0;
}
static __inline__ void cam_disable(struct ViewCam *cam)
{
    cam->active = 0;
    cam->mode = 2;
}

/* Update the split-screen layout from camera activity and dispatch the frame's required view passes. */
void race_render_frame(struct SplitCamView *view)
{
    int was_split = view->split != 0;
    int switch_layout;
    int split;

    if (!was_split) {
        if (!race_active_block(&g_race_block_base)->race_type) {
            switch_layout = 0;
            if (view->cam[0].active || view->cam[1].active)
                switch_layout = 1;
            if (switch_layout) {
                cam_enable(&view->cam[0], 0);
                cam_enable(&view->cam[1], 1);
                view->split = 1;
            }
        }
    } else {
        switch_layout = 0;
        if (!view->cam[0].active || !view->cam[1].active)
            switch_layout = 1;
        if (switch_layout) {
            cam_disable(&view->cam[0]);
            cam_disable(&view->cam[1]);
            view->split = 0;
        }
    }
    split = view->split != 0;
    if (was_split)
        race_view_render_split_screen((struct SplitRaceView *)view, (split == 0) << 1);
    if (!split)
        race_view_render_single_screen(view);
    view->second_pass = split;
}

/* Return the HUD data for the indexed car in the race context. */
static __inline__ void *race_view_get_car_hud_data(struct RaceEntries *base, int car_index)
{
    return (char *)base + car_index * 2880 + 392;
}
static void race_view_draw_hud(void *view_state)
{
    struct SplitCamView *view = view_state;

    if (view->paused)
        race_pause_menu_draw(view);
    if (race_active_block(&g_race_block_base)->race_type) {
        struct ViewCam *cam = &view->cam[0];
        race_hud_draw_replay_car_name(view, cam->index);
        if (cam->index == 0)
            race_hud_draw_single_view(view, race_view_get_car_hud_data(&g_race_context, 0), cam);
    } else if (view->split) {
        race_hud_draw_split_view(view, race_view_get_car_hud_data(&g_race_context, 0), &view->cam[0]);
        race_hud_draw_split_view(view, race_view_get_car_hud_data(&g_race_context, 1), &view->cam[1]);
    } else {
        struct ViewCam *cam = &view->cam[0];
        char *race_context_base;
        int i = cam->index;
        race_context_base = (char *)&g_race_context;
        race_hud_draw_single_view(view_state, race_context_base - i * -2880 + 392, cam);
    }
}

struct ViewRect {
    short x, y, w, h;
};
struct ViewOtLayer;
void ot_layer_set_clip(struct ViewOtLayer *, struct ViewRect *);
typedef struct {
    unsigned char pad_0x0[156];
    unsigned int mirror_scene_base;
    unsigned char pad_0xa0[28];
    unsigned int main_scene_source;
} RaceScenePassSources;
static void race_view_render_scene_pass(RaceScenePassSources *, void *, unsigned int);
extern void matrix_translate_local(void *, void *);
extern void matrix_rotate_local_euler(void *, int, int, int);
extern void matrix_scale_local_axes(void *, int, int, int);
extern void projection_set_bounds(void *, int, int, int, int, int, int);
extern void DrawColoredBox(void *ot, int color, void *rect);
static void race_view_setup_camera_pass(struct RaceViewSources *, char *, int);
static __inline__ void race_render_view_cars(struct RaceEntries *entries, void *cam, int mode)
{
    race_render_cars_and_sprites((char *)entries->entries, cam, mode);
}

static void race_view_render_camera_and_mirror(void *view, int camera_index)
{
    struct Camera {
        short x, y, w, h;
        int pad[39];
        int matrix[23];
        char gap[3];
        unsigned char active;
        char gap2[5];
        unsigned char mirror;
        char tail[6];
    } copy, *cam = (struct Camera *)((char *)view + (196 + camera_index * 272));
    union {
        int v[4];
        struct ViewRect rect;
    } work;
    int show_mirror = 0;
    struct Camera *mirror;
    int mirror_width, count;
    int *mirror_translation;
    if (!cam->active && cam->mirror) {
        struct RaceBlock *state = race_active_block(&g_race_block_base);
        if (state->race_type) {
            count = state->frame_interval;
            show_mirror = count >= 2;
        }
    }
    if (show_mirror) {
        copy = *cam;
        mirror_translation = work.v;
        mirror_translation[0] = 0;
        mirror_translation[1] = 0x3333;
        mirror_translation[2] = 0x8000;
        matrix_translate_local(copy.matrix, mirror_translation);
        matrix_rotate_local_euler(copy.matrix, 0, -32, 0);
        matrix_scale_local_axes(copy.matrix, 4096, 4096, -4096);
        mirror = &copy;
        mirror_width = 120;
        mirror->x = 0;
        mirror->y = 0;
        mirror->w = mirror_width;
        mirror->h = 32;
        projection_set_bounds(mirror, -60, 60, 16, -16, mirror_width, 32767);
        work.rect.x = 100;
        work.rect.y = GT2_RACE_VIEW_TOP_Y;
        work.rect.w = mirror_width;
        work.rect.h = 32;
        ot_layer_set_clip((struct ViewOtLayer *)((char *)view + 148), &work.rect);
        work.rect.x = work.rect.y = 0;
        DrawColoredBox(((struct RaceViewSources *)view)->mirror_ot, 0, &work.rect);
        work.rect.x = work.rect.y = 1;
        work.rect.w -= 2;
        work.rect.h -= 2;
        DrawColoredBox(((struct RaceViewSources *)view)->mirror_ot, 0, &work.rect);
        race_view_setup_camera_pass(view, (char *)mirror, 1);
        race_render_view_cars(&g_race_context, mirror, 1);
        race_view_render_scene_pass(view, mirror, 1);
    }
    race_view_setup_camera_pass(view, (char *)cam, 0);
    race_render_view_cars(&g_race_context, cam, 0);
    race_view_render_scene_pass(view, cam, 0);
}

static void race_view_render_single_screen(void *view)
{
    race_view_draw_hud(view);
    race_view_render_camera_and_mirror(view, 0);
}

void gpu_dma_sync(void);

#define HALF_HEIGHT GT2_SCREEN_HALF_HEIGHT

/* Clip both scene ordering-table layers to the selected screen half. */
static void race_view_set_split_clip(char *view, int screen_half)
{
    struct ViewRect bounds[2] = {
        {0, 0, 320, HALF_HEIGHT}, {0, HALF_HEIGHT, 320, HALF_HEIGHT}
    };
    struct ViewRect *clip = (struct ViewRect *)(screen_half * sizeof(*clip) + (unsigned long)bounds);
    ot_layer_set_clip((struct ViewOtLayer *)(view + 164), clip);
    ot_layer_set_clip((struct ViewOtLayer *)(view + 180), clip);
}

struct SplitRaceView {
    void (**methods)(struct SplitRaceView *);
    char pad[747 - sizeof(void *)];
    unsigned char second_pass;
};

/* Render the lower viewport and restore the first car's saved view values and state word. */
static __inline__ void race_view_render_second_split_camera(struct SplitRaceView *view, struct RaceEntries *base, char *car)
{
    int saved_car_word = *(int *)(car + 2056);
    struct RaceViewValues saved_view_values = base->entries[0].view_state.values;
    race_view_set_split_clip((char *)view, 1);
    race_view_render_camera_and_mirror(view, 1);
    base->entries[0].view_state.values = saved_view_values;
    *(int *)(car + 2056) = saved_car_word;
}
/* Render the requested screen halves, synchronizing GPU transfers after the first pass. Mask bits zero and one skip the upper and lower halves respectively. */
static void race_view_render_split_screen(struct SplitRaceView *view, int skip_mask)
{
    if (!(skip_mask & 1)) {
        race_view_draw_hud(view);
        race_view_set_split_clip((char *)view, 0);
        race_view_render_camera_and_mirror(view, 0);
        view->methods[12](view);
        gpu_dma_sync();
        view->second_pass = 0;
        view->methods[10](view);
        view->second_pass = 1;
    }
    if (!(skip_mask & 2)) {
        race_view_render_second_split_camera(view, &g_race_context, (char *)&g_race_context + 392);
    }
}

/* Bind the camera transform and the main or mirror ordering table to the render target. */
static void race_view_setup_camera_pass(struct RaceViewSources *view_sources, char *camera, int mirror_pass)
{
    camera_setup_render_target(camera, camera + 164, !mirror_pass ? view_sources->main_ot : view_sources->mirror_ot, 16);
}


int cd_stream_play_track(int index, int loop);

struct RaceStreamView {
    char pad[112];
    unsigned int seed;
    char pad_74[745 - 116];
    unsigned char paused;
    char gap[2];
    signed char current;
    unsigned char loop;
    signed char requested;
    unsigned char default_track;
    signed char queued;
    unsigned char mode;
};

extern unsigned int race_render_course_sectors(unsigned int, unsigned int, unsigned int);

static void race_view_render_scene_pass(RaceScenePassSources *view, void *camera, unsigned int mirror_pass)
{
    char *race_context_base = (char *)&g_race_context;
    int sky_data_offset = 0x5d34;
    char *sky_data = race_context_base + sky_data_offset;
    unsigned int scene_source, sector_render_result;
    char *course;
    int course_data_offset;

    if (!mirror_pass)
        scene_source = view->main_scene_source;
    else
        scene_source = view->mirror_scene_base + 0x4178;
    race_draw_sky(scene_source, camera, sky_data, mirror_pass);
    course = (char *)&g_race_context;
    course_data_offset = 0xb534;
    sector_render_result = race_render_course_sectors((unsigned int)camera, (unsigned int)(course + course_data_offset), mirror_pass);
    if (!mirror_pass)
        race_render_visible_course_objects((unsigned int)camera, (unsigned int)(course + course_data_offset), sector_render_result);
}


struct RaceCountdown {
    char pad[26];
    unsigned short total;
    unsigned short current;
};

unsigned int next_seeded_random(unsigned int *seed);
int crt_strcmp(const char *, const char *);
unsigned int cd_stream_get_track_duration_seconds(int index);

/* Return the race type selected in the current session configuration. */
static __inline__ int race_session_type(void)
{
    struct RaceGameState *game = &g_game_state;
    struct RaceSessionConfig *cfg = &game->config;
    return cfg->race_type;
}

/* Select the default music and session intro, extending the countdown to fit the intro even when replay playback suppresses it. */
void race_cd_stream_init_and_adjust_countdown(struct RaceStreamView *state)
{
    int no_track_id = -1;

    state->current = no_track_id;
    do {
        struct RaceEntries *race_entries;
        struct RaceCountdown *countdown;
        int intro_duration_frames;

        state->requested = -1;
        state->loop = 0;
        race_entries = &g_race_context;
        countdown = (struct RaceCountdown *)&race_entries->entries[0];
        state->default_track = next_seeded_random(&state->seed) % 6;
        state->queued = no_track_id;
        state->mode = 0;

        switch (race_session_type()) {
        case 3:
            state->mode = 2;
            break;
        case 7:
            state->mode = 1;
            break;
        default:
            if (countdown->current) {
                struct RaceGameState *game = &g_game_state;
                struct RaceSessionConfig *cfg = &game->config;
                if (cfg->field_580) {
                    state->mode = 4;
                    state->requested = 11;
                } else {
                    int is_one_make_event = cfg->mode_dispatch == 1 &&
                                   !crt_strcmp(cfg->car_name, "One-Make");
                    if (!is_one_make_event)
                        state->requested = 12;
                    else
                        state->requested = 10;
                }
            }
            break;
        }

        if (state->requested < 0)
            break;
        intro_duration_frames = cd_stream_get_track_duration_seconds(state->requested) * GT2_REFRESH_HZ;
        if (countdown->current < intro_duration_frames) {
            countdown->current = intro_duration_frames;
            countdown->total = intro_duration_frames;
        }
    } while (0);

    /* Replays keep the countdown length but skip the intro stream. */
    if (g_race_context.entries[0].flag)
        state->requested = -1;
}

/* Apply pending CD track changes, service playback while unpaused, and promote queued tracks to looping requests. */
void race_music_update_stream(struct RaceStreamView *state)
{
    int current = state->current;
    int requested = state->requested;
    int queued = state->queued;
    int can_advance_queue;

    if (!state->paused) {
        if (current != requested) {
            state->current = requested;
            if (requested >= 0)
                cd_stream_play_track(requested, state->loop != 0);
            else
                cd_stream_stop();
        } else {
            can_advance_queue = 1;
            if (current >= 0 && !g_cd_stream_state.branch_skipped) {
                if (!g_cd_stream_state.busy)
                    cd_stream_cmd(6);
                can_advance_queue = 0;
            }
            if (can_advance_queue && queued >= 0) {
                state->queued = -1;
                state->requested = queued;
                state->loop = 1;
            }
        }
    } else {
        volatile CdStreamDriverContext *stream_state = &g_cd_stream_state;
        if (stream_state->playback_mode)
            cd_stream_cmd(2);
    }
}

/* Store the requested track and loop flag for the next stream update. */
static void race_music_request_track(struct RaceStreamView *state, int requested, int loop)
{
    state->requested = requested;
    state->loop = loop;
}

/* Request looping playback of the default track selected during race initialization. */
void race_music_request_default_loop(struct RaceStreamView *state)
{
    race_music_request_track(state, state->default_track, 1);
}

struct RaceMusicEntry {
    char pad_00[24];
    unsigned char replay_flag;
    char pad[5];
    unsigned short music;
};
/* For non-replay entries, request the mode-specific track and optionally queue a follow-up loop according to race settings. */
void race_music_request_mode_track(struct RaceStreamView *state)
{
    struct RaceEntries *race_entries = &g_race_context;
    struct RaceMusicEntry *music_entry = (struct RaceMusicEntry *)&race_entries->entries[0];
    int requested_track;
    int loop;
    unsigned char *race_settings_bytes;
    int music_settings_offset;

    if (music_entry->music) return;
    race_settings_bytes = &g_race_block_base;
    music_settings_offset = RACE_SETUP_OFFSET;
    music_entry->music = race_settings_bytes[music_settings_offset + 8];
    requested_track = -1;
    loop = 0;
    if (!music_entry->replay_flag) {
        switch (state->mode) {
        case 1: requested_track = 16; break;
        case 3: requested_track = 13; break;
        case 4: default: requested_track = 14; break;
        }
        race_settings_bytes = &g_race_block_base;
        music_settings_offset = RACE_SETUP_OFFSET;
        if (race_settings_bytes[music_settings_offset + 10] != 0 && race_settings_bytes[music_settings_offset + 10] != 3) state->queued = 8;
    }
    if (requested_track >= 0 || loop) race_music_request_track(state, requested_track, 0);
}
