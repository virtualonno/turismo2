#include "gt2_config.h"
#include "gt2_volume_ids.h"
#include <sys/types.h>
#include "cd/volume_directory.h"
#include <libgte.h>
#include <libgpu.h>
#include <memory.h>

#include "race/race_course_pack.h"
#include "race_ui/race_hud_display.h"
#include "race/race_session.h"

enum {
    RACE_TEXTURE_CANDIDATE_US_DEFAULT = 19,
    RACE_TEXTURE_CANDIDATE_JP_ALT_1 = 0,
    RACE_TEXTURE_CANDIDATE_JP_ALT_2 = 30,
    RACE_TEXTURE_CANDIDATE_JP_ALT_3 = 33,
    RACE_TEXTURE_CANDIDATE_JP_ALT_4 = 76,
    RACE_TEXTURE_CANDIDATE_EU_ALT = 20
};

static void race_load_auxiliary_course_pack(char *state, int auxiliary_pack_index)
{
    int data_file_index = race_auxiliary_course_pack_base_entry_index + auxiliary_pack_index * 2;
    unsigned char *tim_pack_buffer = (unsigned char *)(state + 0xe5700);
    volume_inflate_entry(data_file_index + 1, tim_pack_buffer);
    race_load_tim_pack((int *)tim_pack_buffer);
    volume_inflate_entry(data_file_index, (unsigned char *)(state + 0x5d34));
}

static void race_load_course_code_texture(char *state, int course_index)
{
    int texture_file_index = find_asset_file_index_by_code(((struct CourseEntryRecord *)get_course_entry(course_index))->code);
    unsigned char *course_code_tim = (unsigned char *)(state + 0xe5700);
    volume_inflate_entry(texture_file_index, course_code_tim);
    upload_tim_to_vram(course_code_tim, &race_course_code_clut_rect, &race_course_code_image_rect);
}

static void race_load_course_assets(char *state, int course_index)
{
    struct CourseEntryRecord *course_entry;
    unsigned char *course_pack_addr;
    unsigned int course_file_index;
    unsigned int auxiliary_pack_index;

    race_load_course_code_texture(state, course_index);
    course_entry = (struct CourseEntryRecord *)get_course_entry(course_index);
    course_pack_addr = (unsigned char *)(state + 0xb534);
    course_file_index = (unsigned int)race_course_pack_base_entry_index + ((unsigned int)course_index << 1);
    volume_inflate_entry(course_file_index + 1, course_pack_addr);
    race_load_tim_pack((int *)course_pack_addr);
    volume_inflate_entry(course_file_index, course_pack_addr);
    race_relocate_course_pack((struct CoursePack *)course_pack_addr);
    auxiliary_pack_index = course_entry->auxiliary_pack_index;
    race_load_auxiliary_course_pack(state, auxiliary_pack_index);
}

struct RaceSpritePackEntry {
    unsigned int tim_offset;
    unsigned int reserved[2];
};

struct RaceSpritePack {
    unsigned int header[4];
    struct RaceSpritePackEntry entries[6];
};

static __inline__ unsigned int read_tim_offset(unsigned int *p)
{
    return *p;
}

static void race_load_course_sprite_textures(char *state)
{
    char *race_data = state + 4;
    struct RaceSpritePack *sprite_pack = (struct RaceSpritePack *)(state + 0xe5700);
    unsigned int tim_offset;
    unsigned char *tim;
    struct RaceTimBlock *tim_block;
    int course_flags, sprite_entry_index;
    volume_read_file(GT2_VOL_RACE_SPRITES, (unsigned char *)sprite_pack);
    race_load_sprite_texture_pair((struct SpriteList *)(state + 0x450c), (unsigned int *)sprite_pack);
    tim_offset = sprite_pack->entries[0].tim_offset;
    tim = (unsigned char *)sprite_pack + tim_offset;
    tim_block = (struct RaceTimBlock *)(tim + 8);
    tim_block->rect.x = 368;
    tim_block->rect.y = 509;
    tim_block = (struct RaceTimBlock *)((char *)tim_block + tim_block->length);
    tim_block->rect.x = 608;
    tim_block->rect.y = 64;
    upload_tim_to_vram(tim, 0, 0);
    course_flags = ((struct CourseEntryRecord *)get_course_entry((unsigned char)race_data[0x5d2c]))->flags;
    sprite_entry_index = 3;
    if (course_flags & 1) sprite_entry_index = 5;
    if (course_flags & 2) sprite_entry_index = 4;
    tim_offset = read_tim_offset(&sprite_entry_index[sprite_pack->entries].tim_offset);
    tim = (unsigned char *)sprite_pack + tim_offset;
    tim_block = (struct RaceTimBlock *)(tim + 8);
    tim_block->rect.x = 368;
    tim_block->rect.y = 511;
    tim_block = (struct RaceTimBlock *)((char *)tim_block + tim_block->length);
    tim_block->rect.x = 576;
    tim_block->rect.y = 0;
    upload_tim_to_vram(tim, 0, 0);
}

static const char race_default_texture_profile_name[12] = "General01";

/* Selects a seeded randomized billboard/texture profile for eligible courses,
 * reads the packed TIM set from volume storage, and uploads it to VRAM. */
static void race_load_randomized_course_textures(char *state, int course_index)
{
    struct RaceTextureProfileSettings *profile_settings;
    char *profile_name;
    unsigned short *texture_pack_header;
    char *profile_cursor, *matched_profile;
    struct RaceTim *fallback_tim, *candidate_tim;
    struct RaceTimBlock *fallback_image, *fallback_clut;
    unsigned int seed;
    signed char slot_order[8];
    int candidates_per_profile;
    char *texture_pack_buffer;
    int i, texture_group_index, group_slot_count, candidate_index, tim_stride, slot;

    if (((struct CourseEntryRecord *)get_course_entry(course_index))->flags & 0x40)
        return;
    {
        unsigned char *base = g_race_block_base;
        int offset = 0xbf7c;
        profile_settings = (struct RaceTextureProfileSettings *)(base + offset);
    }
    profile_name = profile_settings->profile_name;
    if (!profile_settings->use_custom_profile)
        profile_name = (char *)race_default_texture_profile_name;
    if (!*profile_name)
        return;
    texture_pack_buffer = state + 0xe5700;
    volume_inflate_file(GT2_VOL_RACE_TEXTURES, (unsigned char *)texture_pack_buffer);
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
        unsigned char *base = g_race_block_base;
        int offset = 0xbf7c;
        struct RaceTextureProfileSettings *seed_settings = (struct RaceTextureProfileSettings *)(base + offset);
        seed_settings->random_seed = disp_wait_vsync(-1);
    }
    fallback_tim = (struct RaceTim *)profile_cursor;
    candidate_tim = (struct RaceTim *)(profile_cursor + 8032);
    candidate_index = 0;
    {
        unsigned char *base = g_race_block_base;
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
                case RACE_TEXTURE_CANDIDATE_JP_ALT_1:
                case RACE_TEXTURE_CANDIDATE_JP_ALT_2:
                case RACE_TEXTURE_CANDIDATE_JP_ALT_3:
                case RACE_TEXTURE_CANDIDATE_JP_ALT_4:
#elif GT2_LOCALE_EU
                case RACE_TEXTURE_CANDIDATE_EU_ALT:
#else
                case RACE_TEXTURE_CANDIDATE_US_DEFAULT:
#endif
                    break;
                default:
                    if (selection_threshold >= selection_roll) {
                        struct RaceTimBlock *candidate_clut, *candidate_image;
                        slot = slot_order[filled_slot_count++];
                        candidate_clut = (struct RaceTimBlock *)&candidate_tim->clut_length;
                        candidate_image = (struct RaceTimBlock *)((char *)candidate_clut + candidate_clut->length);
                        candidate_clut->rect.x = race_texture_groups[texture_group_index].clut_x;
                        candidate_clut->rect.y = race_texture_groups[texture_group_index].clut_base_y + slot;
                        candidate_image->rect.x = race_texture_groups[texture_group_index].image_slot_coords[slot][0];
                        candidate_image->rect.y = race_texture_groups[texture_group_index].image_slot_coords[slot][1];
                        upload_tim_to_vram((unsigned char *)candidate_tim, 0, 0);
                    }
                    break;
                }
            }
            candidate_tim = (struct RaceTim *)((char *)candidate_tim + tim_stride);
        }
        for (;;) {
            int slot;
            if (filled_slot_count >= group_slot_count)
                break;
            slot = slot_order[filled_slot_count];
            fallback_clut = (struct RaceTimBlock *)&fallback_tim->clut_length;
            fallback_image = (struct RaceTimBlock *)((char *)fallback_clut + fallback_clut->length);
            fallback_clut->rect.x = race_texture_groups[texture_group_index].clut_x;
            fallback_clut->rect.y = race_texture_groups[texture_group_index].clut_base_y + slot;
            fallback_image->rect.x = race_texture_groups[texture_group_index].image_slot_coords[slot][0];
            fallback_image->rect.y = race_texture_groups[texture_group_index].image_slot_coords[slot][1];
            upload_tim_to_vram((unsigned char *)fallback_tim, 0, 0);
            filled_slot_count++;
        }
        fallback_tim = (struct RaceTim *)((char *)fallback_tim + tim_stride);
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
