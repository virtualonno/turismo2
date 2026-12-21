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
    unsigned char busy;
    unsigned char streaming;
};

typedef struct CdStreamWindowRequest { unsigned char state, flags; unsigned char _unk_0x02[2]; int first, last; unsigned int (*callback)(unsigned int); unsigned char *window; int sectors; unsigned char _unk_0x18[2]; short sectorCount, readIndex, writeIndex; } CdStreamWindowRequest;

#endif
