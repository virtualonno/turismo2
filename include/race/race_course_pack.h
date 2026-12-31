#ifndef RACE_COURSE_PACK_H
#define RACE_COURSE_PACK_H

#include "race/race.h"
#include "cd/volume_directory.h"
#include <sys/types.h>
#include <libgte.h>
#include <libgpu.h>

struct CourseOffsetTable {
    unsigned short count;
    int offsets[1];
};

struct CoursePack {
    unsigned int header[4];
    unsigned int courseNodeTableAddress;
    unsigned int squareTableDirectoryAddress;
    unsigned int courseOffsetDirectoryAddress;
    unsigned int offsetTableAddress;
    unsigned int section_table_address;
    unsigned int section_offsets[61];
    unsigned int table[33];
};

struct CourseEntryRecord {
    unsigned int id;
    unsigned int code;
    unsigned short flags;
    unsigned short auxiliary_pack_index;
    unsigned short palette_scale_input_0;
    unsigned short palette_value_0;
    unsigned short palette_scale_input_2;
    unsigned short palette_value_2;
    unsigned short palette_scale_input_1;
    unsigned short palette_value_1;
};

struct RaceTimBlock {
    unsigned int length;
    RECT rect;
};

struct RaceTim {
    unsigned int id;
    unsigned int flags;
    unsigned int clut_length;
    RECT clut;
};

struct RaceTextureProfileSettings {
    RaceTag tag;
    unsigned char frame_interval;
    unsigned char use_custom_profile;
    unsigned char race_type;
    unsigned char car_maker;
    unsigned char car_number;
    unsigned char has_countdown;
    unsigned char race_submode;
    unsigned char lap_count;
    char course_name[52];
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

extern RECT race_course_code_clut_rect;
extern RECT race_course_code_image_rect;
extern unsigned short race_auxiliary_course_pack_base_entry_index;
extern unsigned short race_course_pack_base_entry_index;
extern struct RaceTextureGroup race_texture_groups[5];

unsigned int find_asset_file_index_by_code(unsigned int code);
void volume_read_file(unsigned int file_id, void *dest);
struct TimBlock *upload_tim_to_vram(struct TimHeader *tim, RECT *clut, RECT *image);
unsigned int crt_strcmp(const char *lhs, const char *rhs);
unsigned next_seeded_random(unsigned *state);
int disp_wait_vsync(int frames);

void race_relocate_course_pack(struct CoursePack *pack);
int *race_load_tim_pack(int *pack);
void race_load_course_assets_once(char *state);

#endif
