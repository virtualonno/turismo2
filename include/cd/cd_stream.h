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
extern const unsigned int cd_stream_init_sequence_entry;
extern const unsigned int cd_stream_read_toc_sequence[7];
extern const unsigned int cd_stream_failure_sequence_entry;
extern const unsigned int cd_stream_pause_sequence[3];
extern const unsigned int cd_stream_empty_sequence[1];
extern const unsigned int cd_stream_play_sequence[16];
extern const unsigned int cd_stream_filtered_read_s_sequence[21];
extern const unsigned int cd_stream_read_n_sequence[20];
extern const unsigned int cd_stream_seek_l_sequence[11];
extern const unsigned int *const cd_stream_sequence_table[10];
unsigned int cd_stream_vsync_update(void);
unsigned int cd_stream_default_sector_hook(void);
void cd_stream_default_callback(void);
void cd_stream_sync_callback(unsigned char, unsigned char *);
void cd_stream_ready_callback(unsigned char, unsigned int *);
unsigned int cd_stream_buffer_sector_callback(unsigned int arg1);
void cd_stream_stop(void);
void cd_stream_wait_idle(void);
int cd_stream_poll_completion(void);
int cd_get_sector(void *dst, int size);
int cd_stream_wait_until_idle(void (*idle)(void));

int cd_stream_seek_bytes(int file, int offset, int mode);

void cd_stream_prepare_buffer_read(int file, int sector, int size, int flags);
int cd_stream_request_sequence(CdStreamDriverContext *driver, int index);
unsigned int cd_stream_clear_request_state(CdStreamDriverContext *driver);
unsigned int cd_stream_get_track_start_lba(const CdStreamDriverContext *driver, unsigned int track);

#ifdef __cplusplus
}
#endif

#endif
