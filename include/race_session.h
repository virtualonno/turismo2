#ifndef RACE_SESSION_H
#define RACE_SESSION_H

#include "camera_path.h"

struct RaceSettings {
    unsigned char _unk_0x00[10];
    unsigned char state;
    unsigned char _unk_0x0b[163];
    unsigned char mode, option;
    unsigned char _unk_0xb0[0xbf7c - 176];
};

struct CameraMatrix {
    short m[3][3];
    Vec3i pos;
};

/* Returns the second race settings record in the session buffer. */
static __inline__ struct RaceSettings *race_settings_1(unsigned char *base)
{
    return (struct RaceSettings *)base + 1;
}

void matrix_translate_local(struct CameraMatrix *m, Vec3i *local_translation);
void matrix_rotate_local_y(struct CameraMatrix *m, int angle);
long *matrix_set_identity(long *m);
short *BuildRotationMatrixXYZ(short *m, int y, int x, int z);

extern short gt_sin_tbl[];
extern unsigned short *get_course_entry(int course_index);
extern int find_course_index(int course_id);
extern unsigned char g_race_block_base;
extern unsigned char g_split_recording_disabled;
extern unsigned char g_arcade_tt_choice_4_enabled;

#endif
