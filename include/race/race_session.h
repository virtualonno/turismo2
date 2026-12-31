#ifndef RACE_SESSION_H
#define RACE_SESSION_H

#include "race/camera_path.h"
#include "game_state.h"
#include "gtmenu/gtmenu_hooks.h"
#include "render/resident_render_api.h"

struct RaceSettings {
    unsigned char language_id;
    unsigned char seed_options[9];
    unsigned char state;
    unsigned char primary_controller_tail[81];
    unsigned char secondary_controller[82];
    unsigned char mode, option;
    unsigned char chase_view_type;
    unsigned char show_course_map;
    unsigned char view_angle;
    unsigned char music_volume;
    unsigned char sfx_volume;
    unsigned char default_race_type;
    unsigned char options_align[2];
    unsigned char career[352];
    unsigned char course_records[128][36];
    unsigned char license_records[6][10][164];
    unsigned char machine_tests[3][164];
    GarageSlot garages[2];
    unsigned char selection[8];
    GTMenuEventPrizes event_prizes;
};

struct CameraMatrix {
    short m[3][3];
    Vec3i pos;
};

/* Returns the second race settings record in the session buffer. */
static __inline__ struct RaceSettings *race_settings_1(struct RaceSettings *base)
{
    return (struct RaceSettings *)base + 1;
}

MATRIX *matrix_translate_local(MATRIX *m, long *local_translation);
MATRIX *matrix_rotate_local_y(MATRIX *m, int angle);
long *matrix_set_identity(long *m);
short *BuildRotationMatrixXYZ(short *m, int y, int x, int z);

extern short gt_sin_tbl[];
extern unsigned short *get_course_entry(int course_index);
extern int find_course_index(int course_id);
struct InputStream;
extern struct InputStream *g_race_recorded_car_input_stream;
extern int g_race_session_records_initialized;
extern unsigned char g_race_best_lap_updated;
extern unsigned char g_race_block_base[88672];
extern unsigned char g_split_recording_disabled;
extern unsigned char g_arcade_tt_choice_4_enabled;

#endif
