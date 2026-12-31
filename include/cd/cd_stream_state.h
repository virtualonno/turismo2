#ifndef CD_STREAM_STATE_H
#define CD_STREAM_STATE_H

#include "cd/cd_stream.h"

struct CdStreamState {
    void *prev, *next;
    unsigned int (*vsync)(void);
    unsigned int priority;
    short delay, step;
    void (*complete)(void);
    unsigned short master, cd_l, cd_r, scale;
    unsigned char flag;
    unsigned char mode;
    unsigned char file_id;
    unsigned char channel;
    int start;
    int end;
    unsigned int (*callback)(unsigned int);
    int file;
    int size;
    short status;
    unsigned short count, read_index, write_index;
    CdStreamRequest active;
    unsigned int sector;
    unsigned char active_file, active_channel, repeats, repeat_flags;
    CdSectorCallback saved;
    unsigned char location[4], filter[4], cd_mode[4], track[4];
    unsigned int continuation, retry, pending, command;
    CdCommandResult result;
    CdTrackTime times[100];
    unsigned char first, last, sequence_flag, recovering;
    unsigned char changed, mode_flags, opcode, playback_mode;
    unsigned char branch_skipped, playing;
    unsigned char busy;
    unsigned char streaming;
};

typedef struct CdStreamWindowRequest {
    unsigned char state, flags;
    int first, last;
    unsigned int (*callback)(unsigned int);
    unsigned char *window;
    int sectors;
    unsigned short offset;
    short sectorCount, readIndex, writeIndex;
} CdStreamWindowRequest;

#endif
