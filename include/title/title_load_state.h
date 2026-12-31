#ifndef TITLE_LOAD_STATE_H
#define TITLE_LOAD_STATE_H

#include "title/title_state.h"

typedef struct TitleMenuBox {
    unsigned char slot_header[125];
    unsigned char flag;
    unsigned char slot_tail[22];
    short selection;
    short item_reserved;
} TitleMenuBox;

typedef struct TitleLoadToggle {
    short width, height;
    short cur;
    short toggle_flags;
    unsigned int colors[4];
    short mask;
    short toggle_reserved;
} TitleLoadToggle;

typedef struct TitleSaveBuffer {
    /* opaque-witness: GT1 memory card save import payload checksummed as a
     * contiguous byte span by title_save_verify_checksum. */
    unsigned char data[27556];
    unsigned int checksum;
} TitleSaveBuffer;

typedef struct TitleLoadState {
    short mode;
    short handler_index;
    unsigned int (*handler)();
    struct TextureState *texture_state;
    short *status;
    short slot;
    unsigned char timer_reserved[2];
    unsigned int buttons_pressed;
    unsigned int buttons_held;
    unsigned int buttons_repeat;
    unsigned char key_chord_active;
    unsigned char key_chord_align[3];
    char *error_text;
    unsigned char *header_text;
    void *sub_text;
    short font_id;
    short timer;
    TitleLoadToggle toggle;
    TitleMenuBox menus[6];
    TitleProgressMeter meter;
    unsigned char *block;
    unsigned char header[512];
    TitleSaveBuffer save;
} TitleLoadState;

#endif
