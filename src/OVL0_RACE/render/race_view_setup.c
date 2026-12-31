#include "race/race_block.h"
#include "menu/menu_draw.h"
#include "gt2_config.h"
#include "gt2_volume_ids.h"
#include "gt2_text_layout.h"
#include "gt2_timing.h"
#include "gt2_hud_layout.h"
#include "car/race_car_data.h"
#include "race/race_context.h"
#include "race/race_session.h"
#include "car/race_car_dimensions.h"
#include "race/race_course_objects.h"
#include "race_ui/race_hud_display.h"
#include "race/race_entries.h"
#include "race/race_flag_reset.h"
#include "race/race_hooks.h"
#include "race/race_view_setup.h"
#include <sys/types.h>
#include <memory.h>
#include "movie/movie_loop.h"
#include "audio/sound_driver.h"
#include "race/race_game_state.h"
#include "render/matrix.h"
#include "race/race_course_render.h"

static void race_view_draw_hud(struct RaceSplitCamView *view);
static void race_view_render_camera_and_mirror(char *view, int camera_index);
static void race_view_render_single_screen(struct RaceSplitCamView *view);
static void race_view_render_split_screen(struct SplitRaceView *view, int skip_mask);
static void race_view_render_scene_pass(struct RaceScenePassSources *view, struct RaceMirrorCamera *camera, unsigned int mirror_pass);
static void race_view_setup_camera_pass(struct RaceViewSources *view_sources, char *camera, int mirror_pass);

struct RaceRecord g_selected_race_text_record;

/* Read the race text records from the volume and retain the record selected by the race block. */
void race_load_selected_record(void)
{
    struct RaceRecord records[8];
    volume_read_file(GT2_VOL_RACE_TEXT, (unsigned char *)records);
    g_selected_race_text_record = records[g_race_block_base[0]];
}

/* Load each entrant's car model and textures, apply optional wheel graphics, and upload the course-adjusted palette banks. */
void race_prepare_car_render_resources(char *race)
{
    struct RaceCarPaletteConfig *palette_config;
    unsigned int palette_scales[4], palette_values[4];
    int car_index, palette_index, texture_slot, car_resource_index;
    char *car_render_buffer, *palette_entry, *palette_workspace, *resource_bank;
    struct RaceContextPayload *race_entries_base;
    unsigned int *car_resource_ids;
    unsigned int palette_id;

    car_index = 0;
    palette_config = (struct RaceCarPaletteConfig *)get_course_entry((unsigned char)race[0x5d2c]);
    palette_scales[0] = rgb555_to_rgb888(palette_config->palette_scale_input_0);
    palette_scales[1] = rgb555_to_rgb888(palette_config->palette_scale_input_1);
    palette_scales[2] = rgb555_to_rgb888(palette_config->palette_scale_input_2);
    palette_scales[3] = 0;
    palette_values[0] = palette_config->palette_value_0;
    palette_values[1] = palette_config->palette_value_1;
    palette_values[2] = palette_config->palette_value_2;
    palette_values[3] = 4096;

    texture_slot = 26;
    race_entries_base = (struct RaceContextPayload *)g_race_context.entries;
    for (; ; car_index++) {
        int car_resource_offset = car_index * 208 + 92;
        int offset = car_index * 0x5000;
        if (car_index >= race_entries_base->car_count)
            break;
        car_resource_ids = (unsigned int *)(g_race_car_resource_table + car_resource_offset);
        palette_id = car_resource_ids[1];
        car_resource_index = ((unsigned short *)volume_find_pair_by_key(car_resource_ids[0]))[2];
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
            palette_entry = offset + (char *)resource_bank;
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

/* Draw the 96-pixel course map and outlined markers for active cars, distinguishing the player's car by color. */
void race_draw_minimap(char *simulation_state, unsigned int *ordering_table, int x, int y, int player_car_index)
{
    struct RaceMapPoint car_map_points[6];
    struct RaceMapSprite *map_sprite;
    int car_index;

    if (!(g_race_block_base)[0xb1])
        return;
    car_index = 0;
    {
        struct RaceContextPayload *entries = (struct RaceContextPayload *)g_race_context.entries;
        for (; ; car_index++) {
            struct RaceSimulationCarEntry *car;
            int car_state_offset = car_index * 2880 + 388;
            if (car_index >= entries->car_count)
                break;
            car = (struct RaceSimulationCarEntry *)(simulation_state + car_state_offset);
            car_map_points[car_index].x = -1;
            car_map_points[car_index].y = -1;
            if (car->active) {
                int map_offset_x, map_offset_y;
                map_offset_x = (((short *)car->motion.render_matrix[0].t)[1] * 163 >> 12) + 48;
                car_map_points[car_index].x = x + map_offset_x;
                map_offset_y = (((short *)car->motion.render_matrix[0].t)[5] * 163 >> 12) + 48;
                car_map_points[car_index].y = y + map_offset_y;
            }
        }
    }
    car_index = 0;
    {
        struct RaceContextPayload *entries = (struct RaceContextPayload *)g_race_context.entries;
        for (; ; car_index++) {
            int px, py;
            if (car_index >= entries->car_count)
                break;
            px = car_map_points[car_index].x;
            py = car_map_points[car_index].y;
            if (px >= 0) {
                struct RaceViewRect *r = menu_alloc_clip(ordering_table, car_index == player_car_index ? 0xff : 0xff00);
                r->x = px - 1;
                r->y = py - 1;
                r->w = 2;
                r->h = 2;
            }
        }
    }
    car_index = 0;
    {
        struct RaceContextPayload *entries = (struct RaceContextPayload *)g_race_context.entries;
        for (; ; car_index++) {
            int px, py;
            if (car_index >= entries->car_count)
                break;
            px = car_map_points[car_index].x;
            py = car_map_points[car_index].y;
            if (px >= 0) {
                struct RaceViewRect *r = menu_alloc_clip(ordering_table, 0);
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

static __inline__ void cam_enable(struct RaceViewCam *cam, unsigned char index)
{
    cam->index = index;
    cam->active = 1;
    cam->mode = 0;
}
static __inline__ void cam_disable(struct RaceViewCam *cam)
{
    cam->active = 0;
    cam->mode = 2;
}

/* Update the split-screen layout from camera activity and dispatch the frame's required view passes. */
void race_render_frame(struct RaceSplitCamView *view)
{
    int was_split = view->split != 0;
    int switch_layout;
    int split;

    if (!was_split) {
        if (!race_active_block(g_race_block_base)->race_type) {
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
static __inline__ struct RaceSimulationCarEntry *race_view_get_car_hud_data(struct RaceEntries *base, int car_index)
{
    return (struct RaceSimulationCarEntry *)((char *)base + car_index * 2880 + 392);
}
static void race_view_draw_hud(struct RaceSplitCamView *view)
{
    if (view->paused)
        race_pause_menu_draw((struct RaceChoicePage *)view);
    if (race_active_block(g_race_block_base)->race_type) {
        struct RaceViewCam *cam = &view->cam[0];
        race_hud_draw_replay_car_name((struct RaceHudView *)view, cam->index);
        if (cam->index == 0)
            race_hud_draw_single_view((struct RaceHudView *)view, race_view_get_car_hud_data(&g_race_context, 0), (struct RaceHudCamera *)cam);
    } else if (view->split) {
        race_hud_draw_split_view((struct RaceHudView *)view, race_view_get_car_hud_data(&g_race_context, 0), (struct RaceHudCamera *)&view->cam[0]);
        race_hud_draw_split_view((struct RaceHudView *)view, race_view_get_car_hud_data(&g_race_context, 1), (struct RaceHudCamera *)&view->cam[1]);
    } else {
        struct RaceViewCam *cam = &view->cam[0];
        char *race_context_base;
        int i = cam->index;
        race_context_base = (char *)&g_race_context;
        race_hud_draw_single_view((struct RaceHudView *)view, (struct RaceSimulationCarEntry *)(race_context_base - i * -2880 + 392), (struct RaceHudCamera *)cam);
    }
}

static __inline__ void race_render_view_cars(struct RaceEntries *entries, struct RaceMirrorCamera *cam, int mode)
{
    race_render_cars_and_sprites((char *)entries->entries, (struct RaceRenderView *)cam, mode);
}

static void race_view_render_camera_and_mirror(char *view, int camera_index)
{
    struct RaceMirrorCamera copy, *cam = (struct RaceMirrorCamera *)(view + (196 + camera_index * 272));
    union {
        int v[4];
        struct RaceViewRect rect;
    } work;
    int show_mirror = 0;
    struct RaceMirrorCamera *mirror;
    int mirror_width, count;
    int *mirror_translation;
    if (!cam->active && cam->mirror) {
        struct RaceBlock *state = race_active_block(g_race_block_base);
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
        matrix_translate_local((MATRIX *)&copy.matrix, (long *)mirror_translation);
        matrix_rotate_local_euler(&copy.matrix, 0, -32, 0);
        matrix_scale_local_axes(&copy.matrix, 4096, 4096, -4096);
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
        ot_layer_set_clip((struct ViewOtLayer *)(view + 148), &work.rect);
        work.rect.x = work.rect.y = 0;
        DrawColoredBox(((struct RaceViewSources *)view)->mirror_ot, 0, &work.rect);
        work.rect.x = work.rect.y = 1;
        work.rect.w -= 2;
        work.rect.h -= 2;
        DrawColoredBox(((struct RaceViewSources *)view)->mirror_ot, 0, &work.rect);
        race_view_setup_camera_pass((struct RaceViewSources *)view, (char *)mirror, 1);
        race_render_view_cars(&g_race_context, mirror, 1);
        race_view_render_scene_pass((struct RaceScenePassSources *)view, mirror, 1);
    }
    race_view_setup_camera_pass((struct RaceViewSources *)view, (char *)cam, 0);
    race_render_view_cars(&g_race_context, cam, 0);
    race_view_render_scene_pass((struct RaceScenePassSources *)view, cam, 0);
}

static void race_view_render_single_screen(struct RaceSplitCamView *view)
{
    race_view_draw_hud(view);
    race_view_render_camera_and_mirror((char *)view, 0);
}

#define HALF_HEIGHT GT2_SCREEN_HALF_HEIGHT

static __inline__ void race_view_apply_split_clip(char *view, struct RaceViewRect *clip)
{
    ot_layer_set_clip((struct ViewOtLayer *)(view + 164), clip);
    ot_layer_set_clip((struct ViewOtLayer *)(view + 180), clip);
}

/* Clip both scene ordering-table layers to the selected screen half. */
static void race_view_set_split_clip(char *view, int screen_half)
{
    struct RaceViewRect bounds[2] = {
        {0, 0, 320, HALF_HEIGHT}, {0, HALF_HEIGHT, 320, HALF_HEIGHT}
    };
    race_view_apply_split_clip(view, &screen_half[bounds]);
}

/* Render the lower viewport and restore the first car's saved view values and state word. */
static __inline__ void race_view_render_second_split_camera(struct SplitRaceView *view, struct RaceEntries *base, struct RaceSimulationCarEntry *car)
{
    int saved_car_word = car->motion.voice_volume;
    struct RaceViewValues saved_view_values = base->entries[0].view_state.values;
    race_view_set_split_clip((char *)view, 1);
    race_view_render_camera_and_mirror((char *)view, 1);
    base->entries[0].view_state.values = saved_view_values;
    car->motion.voice_volume = saved_car_word;
}
/* Render the requested screen halves, synchronizing GPU transfers after the first pass. Mask bits zero and one skip the upper and lower halves respectively. */
static void race_view_render_split_screen(struct SplitRaceView *view, int skip_mask)
{
    if (!(skip_mask & 1)) {
        race_view_draw_hud((struct RaceSplitCamView *)view);
        race_view_set_split_clip((char *)view, 0);
        race_view_render_camera_and_mirror((char *)view, 0);
        view->methods[12](view);
        gpu_dma_sync();
        view->second_pass = 0;
        view->methods[10](view);
        view->second_pass = 1;
    }
    if (!(skip_mask & 2)) {
        race_view_render_second_split_camera(view, &g_race_context, (struct RaceSimulationCarEntry *)((char *)&g_race_context + 392));
    }
}

/* Bind the camera transform and the main or mirror ordering table to the render target. */
static void race_view_setup_camera_pass(struct RaceViewSources *view_sources, char *camera, int mirror_pass)
{
    camera_setup_render_target(camera, camera + 164, !mirror_pass ? view_sources->main_ot : view_sources->mirror_ot, 16);
}

static void race_view_render_scene_pass(struct RaceScenePassSources *view, struct RaceMirrorCamera *camera, unsigned int mirror_pass)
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
    race_draw_sky((unsigned int *)scene_source, (RaceSkyView *)camera, (RaceSkyMeshHeader *)sky_data, mirror_pass);
    course = (char *)&g_race_context;
    course_data_offset = 0xb534;
    sector_render_result = race_render_course_sectors((unsigned int)camera, (unsigned int)(course + course_data_offset), mirror_pass);
    if (!mirror_pass)
        race_render_visible_course_objects((unsigned int)camera, (unsigned int)(course + course_data_offset), sector_render_result);
}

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
    enum {
        RACE_STREAM_VIEW_MODE_INITIAL = 0,
        RACE_STREAM_REQUEST_NONE = -1,
        RACE_SESSION_TYPE_ARCADE = 3,
        RACE_SESSION_TYPE_SIMULATION = 7,
        RACE_STREAM_VIEW_MODE_ARCADE = 2,
        RACE_STREAM_VIEW_MODE_SIMULATION = 1,
        RACE_STREAM_VIEW_MODE_GTW = 4,
        RACE_STREAM_REQUEST_GTW = 11,
        RACE_STREAM_REQUEST_EVENT = 12,
        RACE_STREAM_REQUEST_ONE_MAKE = 10,
        RACE_CONFIG_MODE_ONE_MAKE = 1
    };
    int no_track_id = -1;

    state->current = no_track_id;
    do {
        struct RaceEntries *race_entries;
        struct RaceEntry *countdown;
        int intro_duration_frames;

        state->requested = RACE_STREAM_REQUEST_NONE;
        state->loop = 0;
        race_entries = &g_race_context;
        countdown = &race_entries->entries[0];
        state->default_track = next_seeded_random(&state->seed) % 6;
        state->queued = no_track_id;
        state->mode = RACE_STREAM_VIEW_MODE_INITIAL;

        switch (race_session_type()) {
        case RACE_SESSION_TYPE_ARCADE:
            state->mode = RACE_STREAM_VIEW_MODE_ARCADE;
            break;
        case RACE_SESSION_TYPE_SIMULATION:
            state->mode = RACE_STREAM_VIEW_MODE_SIMULATION;
            break;
        default:
            if (countdown->countdown_current) {
                struct RaceGameState *game = &g_game_state;
                struct RaceSessionConfig *cfg = &game->config;
                if (cfg->is_gtw_event) {
                    state->mode = RACE_STREAM_VIEW_MODE_GTW;
                    state->requested = RACE_STREAM_REQUEST_GTW;
                } else {
                    int is_one_make_event = cfg->mode_dispatch == RACE_CONFIG_MODE_ONE_MAKE &&
                                   !crt_strcmp(cfg->car_name, "One-Make");
                    if (!is_one_make_event)
                        state->requested = RACE_STREAM_REQUEST_EVENT;
                    else
                        state->requested = RACE_STREAM_REQUEST_ONE_MAKE;
                }
            }
            break;
        }

        if (state->requested < 0)
            break;
        intro_duration_frames = cd_stream_get_track_duration_seconds(state->requested) * GT2_REFRESH_HZ;
        if (countdown->countdown_current < intro_duration_frames) {
            countdown->countdown_current = intro_duration_frames;
            countdown->countdown_total = intro_duration_frames;
        }
    } while (0);

    /* Replays keep the countdown length but skip the intro stream. */
    if (g_race_context.entries[0].flag)
        state->requested = RACE_STREAM_REQUEST_NONE;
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

/* For non-replay entries, request the mode-specific track and optionally queue a follow-up loop according to race settings. */
void race_music_request_mode_track(struct RaceStreamView *state)
{
    enum { RACE_MUSIC_MODE_TRACK = 1, RACE_MUSIC_MODE_RACE = 3, RACE_MUSIC_MODE_DEFAULT = 4 };
    struct RaceEntries *race_entries = &g_race_context;
    struct RaceEntry *music_entry = &race_entries->entries[0];
    int requested_track;
    int loop;
    unsigned char *race_settings_bytes;
    int music_settings_offset;

    if (music_entry->music) return;
    race_settings_bytes = g_race_block_base;
    music_settings_offset = RACE_SETUP_OFFSET;
    music_entry->music = race_settings_bytes[music_settings_offset + 8];
    requested_track = -1;
    loop = 0;
    if (!music_entry->flag) {
        switch (state->mode) {
        case RACE_MUSIC_MODE_TRACK: requested_track = 16; break;
        case RACE_MUSIC_MODE_RACE: requested_track = 13; break;
        case RACE_MUSIC_MODE_DEFAULT: default: requested_track = 14; break;
        }
        race_settings_bytes = g_race_block_base;
        music_settings_offset = RACE_SETUP_OFFSET;
        if (race_settings_bytes[music_settings_offset + 10] != 0 && race_settings_bytes[music_settings_offset + 10] != RACE_MUSIC_MODE_RACE) state->queued = 8;
    }
    if (requested_track >= 0 || loop) race_music_request_track(state, requested_track, 0);
}
