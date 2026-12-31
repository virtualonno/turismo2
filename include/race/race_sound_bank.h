#ifndef INCLUDE_RACE_SOUND_BANK_H
#define INCLUDE_RACE_SOUND_BANK_H

#include "race/camera_path.h"

struct RaceSoundBankSlot {
    unsigned char data[12];
};

typedef struct RaceSoundBankStartState {
    RaceState race_state;
    /* opaque-witness: dynamically relocated course pack geometry and texture arena loaded at g_race_context + 0xb534. */
    unsigned char course_pack_arena[0xb6394 - 0xb534 - sizeof(CourseState)];
    /* opaque-witness: four 20 KiB vehicle model relocation buffers populated by load_and_relocate_car_model. */
    unsigned char car_model_slots[4][0x5000];
    /* opaque-witness: extra car resource staging and rally intro binary archive buffer. */
    unsigned char car_resource_tail_arena[0xa000];
    unsigned char sound_bank[12];
    /* opaque-witness: streamed sequence/bank DMA buffer for race audio. */
    unsigned char sound_bank_buffer[1280];
    struct RaceSoundBankSlot slots[4];
    /* opaque-witness: race audio bank relocation workspace. */
    unsigned char workspace[1024];
    /* opaque-witness: PlayStation GPU ordering-table memory pool passed to ot_pool_init. */
    unsigned char ot_pool_arena[0x10a30];
    /* opaque-witness: PlayStation GPU primitive packet arena passed to prim_buf_init. */
    unsigned char prim_pool_arena[0x38000];
    unsigned char course_assets_loaded;
    unsigned char retry_reset_flag;
    unsigned char sound_bank_started;
} RaceSoundBankStartState;

#endif /* INCLUDE_RACE_SOUND_BANK_H */
