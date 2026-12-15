#ifndef CD_STREAM_H
#define CD_STREAM_H

typedef int (*CdSectorCallback)(unsigned int sector, unsigned int *header);

typedef struct {
    signed char loop;
    unsigned char mode, file, channel;
    unsigned int start_sector, end_sector;
    CdSectorCallback callback;
    void *buffer;
    unsigned int size;
    unsigned short offset, count, read_index, write_index;
} CdStreamRequest;

typedef struct {
    unsigned char minute, second;
} CdTrackTime;

typedef struct {
    unsigned int status, value;
} CdCommandResult;

/* The VSync hook heads the context. A sequence promotes the entire queued
 * request to active, saving its sector callback until the read starts. */
typedef struct StreamDriver {
    void *prev, *next;
    unsigned int (*vsync)(void);
    unsigned int priority;
    short delay, step;
    void (*complete)(void);
    unsigned short master, cd_l, cd_r, scale;
    CdStreamRequest queued, active;
    unsigned int sector;
    unsigned char file, channel, repeats, reserved;
    CdSectorCallback saved;
    unsigned char location[4], filter[4], mode[4], track[4];
    unsigned int continuation, retry, pending, command;
    CdCommandResult result;
    CdTrackTime times[100];
    unsigned char first, last, sequence_flag, recovering;
    unsigned char changed, mode_flags, opcode, playback_mode;
    unsigned char branch_skipped, playing;
    unsigned char busy;
    unsigned char streaming;
    unsigned char error, ready, paused, padding;
} CdStreamDriverContext;

/* Stream callbacks can change the busy flag between polls. */
static inline unsigned char cd_stream_is_busy(const volatile CdStreamDriverContext *driver)
{
    return driver->busy;
}

#ifdef __cplusplus
extern "C" {
#endif

extern CdStreamDriverContext g_cd_stream_state;
void cd_stream_stop(void);
int cd_stream_wait_until_idle(void (*idle)(void));
void cd_stream_prepare_buffer_read(int file, int sector, int size, int flags);
int cd_stream_request_sequence(CdStreamDriverContext *driver, int index);
unsigned int cd_stream_clear_request_state(CdStreamDriverContext *driver);
unsigned int cd_stream_get_track_start_lba(const CdStreamDriverContext *driver, unsigned int track);

#ifdef __cplusplus
}
#endif

#endif
