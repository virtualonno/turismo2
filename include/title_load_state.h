#ifndef TITLE_LOAD_STATE_H
#define TITLE_LOAD_STATE_H

#include "title_state.h"

typedef struct TitleMenuBox {
    unsigned char pad0[125];
    unsigned char flag;
    unsigned char pad7e[22];
    short selection;
    unsigned char _unk_0x96[2];
} TitleMenuBox;

typedef struct TitleLoadToggle {
    unsigned char _unk_0x00[4];
    short cur;
    unsigned char _unk_0x06[18];
    short mask;
    unsigned char _unk_0x1a[2];
} TitleLoadToggle;

typedef struct TitleSaveBuffer {
    unsigned char data[27556];
    unsigned int checksum;
} TitleSaveBuffer;

typedef struct TitleLoadState {
    short mode;
    char pad2[10];
    short *status;
    short slot;
    char pad12[18];
    char *error_text;
    unsigned char *header_text;
    void *sub_text;
    short font_id;
    short timer;
    TitleLoadToggle toggle;
    TitleMenuBox menus[6];
    TitleProgressMeter meter;
    void *block;
    unsigned char header[512];
    TitleSaveBuffer save;
} TitleLoadState;

#endif
