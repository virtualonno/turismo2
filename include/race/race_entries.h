#ifndef RACE_ENTRIES_H
#define RACE_ENTRIES_H

#include "race/camera_path.h"
#include "car/race_car_data.h"

struct RaceViewValues {
    int words[3];
};

struct RaceViewState {
    int word;
    struct RaceViewValues values;
};

struct RaceEntry {
    int sim_header[3];
    int *course_length;
    int sim_reserved[2];
    unsigned char flag;
    unsigned short countdown_total;
    unsigned short countdown_current;
    unsigned short music;
    struct CourseRecord *course_entry;
    unsigned char pads[2][176];
    unsigned char car_entry_prefix[28];
    struct InputStream *stream;
    signed char replay_record_index;
    signed char replay_index_delta;
    int value;
    unsigned char car_motion_head[2444 - 428];
    struct RaceViewState view_state;
    unsigned char car_motion_tail[2880 - 2460];
};
struct RaceEntries {
    int header;
    struct RaceEntry entries[6];
    unsigned char last_car_tail[17672 - 4 - 6 * sizeof(struct RaceEntry)];
    struct RaceSimulationCarEntry *sorted;
    /* opaque-witness: race fade sprite pool and replay frame staging buffer. */
    unsigned char fade_pool_bytes[23846 - 17676];
    short field;
    short finish_banner_frames;
    short banner_reserved;
    int doppler_reference_speed;
    unsigned char course_id;
    unsigned char car_count;
    unsigned char enabled;
    unsigned char sim_flags;
    /* opaque-witness: inflated sky mesh and horizon binary archive loaded at g_race_context + 0x5d34. */
    unsigned char sky_data_buffer[0x5800];
    CourseState course;
    /* opaque-witness: dynamically relocated course pack geometry and texture arena loaded at g_race_context + 0xb534. */
    unsigned char course_pack_arena[0xb6394 - 0xb534 - sizeof(CourseState)];
    /* opaque-witness: four 20 KiB vehicle model relocation buffers populated by load_and_relocate_car_model. */
    unsigned char car_model_slots[4][0x5000];
    /* opaque-witness: extra car resource staging and rally intro binary archive buffer. */
    unsigned char car_resource_tail_arena[0xa000];
    unsigned char sound_bank[12];
    /* opaque-witness: streamed sequence/bank DMA buffer for race audio. */
    unsigned char sound_bank_buffer[1280];
    unsigned char sound_bank_slots[4][12];
    /* opaque-witness: race audio bank relocation workspace. */
    unsigned char sound_bank_workspace[1024];
    /* opaque-witness: PlayStation GPU ordering-table memory pool passed to ot_pool_init. */
    unsigned char ot_pool_arena[0x10a30];
    /* opaque-witness: PlayStation GPU primitive packet arena passed to prim_buf_init. */
    unsigned char prim_pool_arena[0x38000];
    unsigned char course_assets_loaded;
    unsigned char retry_reset_flag;
    unsigned char sound_bank_started;
};
extern struct RaceEntries g_race_context;

#endif
