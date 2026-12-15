#include "gt2_config.h"
#include <sys/types.h>
#include <libgte.h>
#include <libgpu.h>
#include <memory.h>

#include "race_course_pack.h"
#include "race_hud_display.h"

extern RECT race_course_code_clut_rect, race_course_code_image_rect;
unsigned int *get_course_entry(int index);
unsigned int find_asset_file_index_by_code(unsigned int arg1);
void volume_read_entry_alt(int index, void *arg);
u_long *upload_tim_to_vram(void *tim, RECT *clut, RECT *image);

extern unsigned short race_auxiliary_course_pack_base_entry_index;

static void race_load_auxiliary_course_pack(char *state, int auxiliary_pack_index)
{
    int data_file_index = race_auxiliary_course_pack_base_entry_index + auxiliary_pack_index * 2;
    void *tim_pack_buffer = state + 0xe5700;
    volume_read_entry_alt(data_file_index + 1, tim_pack_buffer);
    race_load_tim_pack(tim_pack_buffer);
    volume_read_entry_alt(data_file_index, state + 0x5d34);
}

static void race_load_course_code_texture(char *state, int course_index)
{
    int texture_file_index = find_asset_file_index_by_code(get_course_entry(course_index)[1]);
    void *course_code_tim = state + 0xe5700;
    volume_read_entry_alt(texture_file_index, course_code_tim);
    upload_tim_to_vram(course_code_tim, &race_course_code_clut_rect, &race_course_code_image_rect);
}

void volume_read_file(int index, void *data);

typedef struct {
    unsigned int length;
    RECT rect;
} RaceTimBlock;

extern u_long *upload_tim_to_vram(void *tim, RECT *clut, RECT *image);
extern unsigned short race_course_pack_base_entry_index;

static void race_load_course_assets(char *state, int course_index)
{
    unsigned int course_entry_addr;
    unsigned int course_pack_addr;
    unsigned int course_file_index;
    unsigned int auxiliary_pack_index;

    race_load_course_code_texture(state, course_index);
    course_entry_addr = get_course_entry(course_index);
    course_pack_addr = (unsigned int)state + 0xb534;
    course_file_index = (unsigned int)race_course_pack_base_entry_index + ((unsigned int)course_index << 1);
    volume_read_entry_alt(course_file_index + 1, course_pack_addr);
    race_load_tim_pack(course_pack_addr);
    volume_read_entry_alt(course_file_index, course_pack_addr);
    race_relocate_course_pack(course_pack_addr);
    auxiliary_pack_index = *(unsigned short *)(void *)(10 + course_entry_addr);
    race_load_auxiliary_course_pack(state, auxiliary_pack_index);
}

static void race_load_course_sprite_textures(char *state)
{
    char *race_data = state + 4;
    unsigned int *sprite_pack = (unsigned int *)(state + 0xe5700);
    unsigned int tim_offset;
    char *tim;
    RaceTimBlock *tim_block;
    int course_flags, sprite_entry_index, sprite_entry_offset;
#if GT2_US_ARCADE
    volume_read_file(94, sprite_pack);
#elif GT2_EARLY_JP_ARCADE_LAYOUT
    volume_read_file(52, sprite_pack);
#else
    volume_read_file(109, sprite_pack);
#endif
    race_load_sprite_texture_pair(state + 0x450c, sprite_pack);
    tim_offset = sprite_pack[4];
    tim = (char *)sprite_pack + tim_offset;
    tim_block = (RaceTimBlock *)(tim + 8);
    tim_block->rect.x = 368;
    tim_block->rect.y = 509;
    tim_block = (RaceTimBlock *)((char *)tim_block + tim_block->length);
    tim_block->rect.x = 608;
    tim_block->rect.y = 64;
    upload_tim_to_vram(tim, 0, 0);
    course_flags = *(unsigned short *)(get_course_entry((unsigned char)race_data[0x5d2c]) + 2);
    sprite_entry_index = 3;
    if (course_flags & 1) sprite_entry_index = 5;
    if (course_flags & 2) sprite_entry_index = 4;
    do {
        sprite_entry_offset = sprite_entry_index * 12;
    } while (0);
    tim_offset = ((unsigned int *)(sprite_entry_offset + (unsigned int)sprite_pack))[4];
    tim = (char *)sprite_pack + tim_offset;
    tim_block = (RaceTimBlock *)(tim + 8);
    tim_block->rect.x = 368;
    tim_block->rect.y = 511;
    tim_block = (RaceTimBlock *)((char *)tim_block + tim_block->length);
    tim_block->rect.x = 576;
    tim_block->rect.y = 0;
    upload_tim_to_vram(tim, 0, 0);
}

struct RaceTextureProfileSettings {
    char pad[9];
    unsigned char use_custom_profile;
    char pad2[58];
    char profile_name[16];
    unsigned int random_seed;
};

struct RaceTextureGroup {
    unsigned short (*image_slot_coords)[2];
    unsigned short clut_x;
    unsigned short clut_base_y;
    unsigned short tim_stride;
    unsigned char slot_count;
};

typedef struct {
    unsigned int id;
    unsigned int flags;
    unsigned int clut_length;
    RECT clut;
} RaceTim;

extern unsigned char g_race_block_base, g_split_recording_disabled;
const char race_default_texture_profile_name[12] = "General01";
extern struct RaceTextureGroup race_texture_groups[5];
void volume_read_file_alt(int index, void *data);
int crt_strcmp(const char *, const char *);
unsigned int next_seeded_random(unsigned int *seed);
int disp_wait_vsync(int frames);

static void race_load_randomized_course_textures(char *state, int course_index)
{
    struct RaceTextureProfileSettings *profile_settings;
    char *profile_name;
    unsigned short *texture_pack_header;
    char *profile_cursor, *matched_profile;
    RaceTim *fallback_tim, *candidate_tim;
    RaceTimBlock *fallback_image, *fallback_clut;
    unsigned int seed;
    signed char slot_order[8];
    int candidates_per_profile;
    char *texture_pack_buffer;
    int i, texture_group_index, group_slot_count, candidate_index, tim_stride, slot;

    if (*(unsigned short *)(get_course_entry(course_index) + 2) & 0x40)
        return;
    {
        unsigned char *base = &g_race_block_base;
        int offset = 0xbf7c;
        profile_settings = (struct RaceTextureProfileSettings *)(base + offset);
    }
    profile_name = profile_settings->profile_name;
    if (!profile_settings->use_custom_profile)
        profile_name = race_default_texture_profile_name;
    if (!*profile_name)
        return;
    texture_pack_buffer = state + 0xe5700;
#if GT2_EARLY_JP_ARCADE_LAYOUT
    volume_read_file_alt(5, texture_pack_buffer);
#else
    volume_read_file_alt(7, texture_pack_buffer);
#endif
    texture_pack_header = (unsigned short *)texture_pack_buffer;
    profile_cursor = (char *)texture_pack_header + 16;
    matched_profile = 0;
    candidates_per_profile = texture_pack_header[0];
    for (i = 0; i < texture_pack_header[1]; i++) {
        if (!crt_strcmp(profile_cursor, profile_name))
            matched_profile = profile_cursor;
        profile_cursor += candidates_per_profile * 4 + 16;
    }
    if (!matched_profile)
        return;
    if (!g_split_recording_disabled) {
        unsigned char *base = &g_race_block_base;
        int offset = 0xbf7c;
        struct RaceTextureProfileSettings *seed_settings = (struct RaceTextureProfileSettings *)(base + offset);
        seed_settings->random_seed = disp_wait_vsync(-1);
    }
    fallback_tim = (RaceTim *)profile_cursor;
    candidate_tim = (RaceTim *)(profile_cursor + 8032);
    candidate_index = 0;
    {
        unsigned char *base = &g_race_block_base;
        int offset = 0xbf7c;
        seed = ((struct RaceTextureProfileSettings *)(base + offset))->random_seed;
    }
    for (texture_group_index = 0; ; texture_group_index++) {
        int filled_slot_count;
        if (texture_group_index >= 5)
            break;
        filled_slot_count = 0;
        tim_stride = race_texture_groups[texture_group_index].tim_stride;
        group_slot_count = race_texture_groups[texture_group_index].slot_count;
        memset(slot_order, -1, 8);
        for (i = 0; ; i++) {
            signed char *shuffle_slot;
            if (i >= group_slot_count)
                break;
            do {
                shuffle_slot = &slot_order[next_seeded_random(&seed) % group_slot_count];
            } while (*shuffle_slot != -1);
            *shuffle_slot = i;
        }
        for (i = 0; ; i++, candidate_index++) {
            unsigned short *profile_candidate_base;
            if (i >= texture_pack_header[texture_group_index + 2])
                break;
            if (filled_slot_count < group_slot_count) {
                int selection_roll, selection_threshold, candidate_id;
                profile_candidate_base = (unsigned short *)(matched_profile + candidate_index * 4);
                selection_roll = next_seeded_random(&seed) & 0xfff;
                selection_threshold = profile_candidate_base[8];
                candidate_id = profile_candidate_base[9];
                switch (candidate_id) {
#if GT2_LOCALE_JP
                case 0:
                case 30:
                case 33:
                case 76:
#elif GT2_LOCALE_EU
                case 20:
#else
                case 19:
#endif
                    break;
                default:
                    if (selection_threshold >= selection_roll) {
                        RaceTimBlock *candidate_clut, *candidate_image;
                        slot = slot_order[filled_slot_count++];
                        candidate_clut = (RaceTimBlock *)&candidate_tim->clut_length;
                        candidate_image = (RaceTimBlock *)((char *)candidate_clut + candidate_clut->length);
                        candidate_clut->rect.x = race_texture_groups[texture_group_index].clut_x;
                        candidate_clut->rect.y = race_texture_groups[texture_group_index].clut_base_y + slot;
                        candidate_image->rect.x = race_texture_groups[texture_group_index].image_slot_coords[slot][0];
                        candidate_image->rect.y = race_texture_groups[texture_group_index].image_slot_coords[slot][1];
                        upload_tim_to_vram(candidate_tim, 0, 0);
                    }
                    break;
                }
            }
            candidate_tim = (RaceTim *)((char *)candidate_tim + tim_stride);
        }
        for (;;) {
            int slot;
            if (filled_slot_count >= group_slot_count)
                break;
            slot = slot_order[filled_slot_count];
            fallback_clut = (RaceTimBlock *)&fallback_tim->clut_length;
            fallback_image = (RaceTimBlock *)((char *)fallback_clut + fallback_clut->length);
            fallback_clut->rect.x = race_texture_groups[texture_group_index].clut_x;
            fallback_clut->rect.y = race_texture_groups[texture_group_index].clut_base_y + slot;
            fallback_image->rect.x = race_texture_groups[texture_group_index].image_slot_coords[slot][0];
            fallback_image->rect.y = race_texture_groups[texture_group_index].image_slot_coords[slot][1];
            upload_tim_to_vram(fallback_tim, 0, 0);
            filled_slot_count++;
        }
        fallback_tim = (RaceTim *)((char *)fallback_tim + tim_stride);
    }
}

static void race_load_course_assets(char *state, int course_index);
void race_load_course_assets_once(char *state)
{
    unsigned char *race_data;
    if (!((unsigned char *)state)[0x11d700]) {
        ((unsigned char *)state)[0x11d700] = 1;
        race_data = (unsigned char *)state + 4;
        race_load_course_assets(state, race_data[0x5d2c]);
        race_load_course_sprite_textures(state);
        race_load_randomized_course_textures(state, race_data[0x5d2c]);
    }
}

RECT race_course_code_clut_rect = { 368, 508, 16, 1 };
RECT race_course_code_image_rect = { 576, 144, 24, 96 };

static unsigned short race_texture_slots[][2] = {
    {640, 64}, {664, 0}, {640, 0}, {664, 32}, {664, 64}, {640, 96}, {640, 32},
    {688, 64}, {688, 0}, {688, 128},
    {658, 176}, {640, 216}, {640, 176}, {658, 216},
    {686, 192}, {686, 224},
    {640, 128}, {664, 128}, {664, 96}
};

struct RaceTextureGroup race_texture_groups[5] = {
    { race_texture_slots,      384, 496, 1600, 7 },
    { race_texture_slots + 7,  384, 503, 2112, 3 },
    { race_texture_slots + 10, 384, 506, 1504, 4 },
    { race_texture_slots + 14, 384, 510, 1216, 2 },
    { race_texture_slots + 16, 400, 496, 1600, 3 }
};
