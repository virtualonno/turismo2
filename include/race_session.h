#ifndef RACE_SESSION_H
#define RACE_SESSION_H

#include "camera_path.h"

struct RaceSettings {
    char pad[10];
    unsigned char state;
    char pad_b[163];
    unsigned char mode, option;
    char rest[0xbf7c - 176];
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

void matrix_translate_local(void *m, void *local_translation);
void matrix_rotate_local_y(void *m, int angle);
long *matrix_set_identity(long *m);

extern unsigned char g_arcade_tt_choice_4_enabled;

#endif
