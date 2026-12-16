#ifndef CD_STREAM_STATE_H
#define CD_STREAM_STATE_H

struct CdStreamState {
    unsigned char _unk_0x00[32];
    unsigned char flag;
    unsigned char mode;
    unsigned char _unk_0x22[2];
    int start;
    int end;
    unsigned int (*callback)(unsigned int);
    int file;
    int size;
    short status;
    unsigned char _unk_0x3a[300];
    unsigned char field_166;
    unsigned char field_167;
};

typedef struct CdStreamWindowRequest { unsigned char state, flags; short field_2; int first, last; unsigned int (*callback)(unsigned int); unsigned char *window; int sectors; short field_18, sectorCount, readIndex, writeIndex; } CdStreamWindowRequest;

#endif
