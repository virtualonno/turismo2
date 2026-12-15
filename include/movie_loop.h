#ifndef MOVIE_LOOP_H
#define MOVIE_LOOP_H

typedef struct MovieRing {
    int flags;
    short read_index;
    short write_index;
    short count;
    short capacity;
    unsigned long **frames;
    unsigned long *write_ptr;
    unsigned int frame;
    int sector;
} MovieRing;

typedef struct MdecSlice {
    unsigned short x;
    unsigned short y;
    unsigned short w;
    unsigned short h;
    unsigned char state;
    unsigned char is24;
    unsigned short slice_words;
    unsigned short slices;
    unsigned short slices_left;
    int slice_buf[2];
} MdecSlice;

typedef struct MoviePlayer {
    void (*prev_gpu_cb)(void);
    void (*frame_done_cb)(void);
    MovieRing ring;
    MdecSlice slice;
    short x;
    short y;
    short w;
    short h;
    unsigned long *rl_buf[2];
    unsigned long *rl;
} MoviePlayer;

typedef struct CdStreamFilter {
    unsigned char loop;
    unsigned char mode;
    unsigned char file;
    unsigned char channel;
    int start_sector;
    int end_sector;
    int (*sector_cb)(int, int);
} CdStreamFilter;

typedef struct StreamDriver {
    unsigned char pad0[24];
    unsigned short flags;
    unsigned char pad1a[6];
    CdStreamFilter filter;
    unsigned char pad2[310];
    volatile unsigned char active;
} CdStreamState;

typedef struct GpuSyncState {
    unsigned char pad0[12];
    void (*sync_cb)(void);
} GpuSyncState;

extern GpuSyncState g_gpu_sync_state;
extern struct StreamDriver g_cd_stream_state;
extern int g_movie_sector_offsets[];
extern int g_movie_base_lba;

void *memset(void *, int, unsigned int);
int irq_critical_lock(int state);
int cd_stream_cmd(int cmd);
void cd_stream_stop(void);
void cd_stream_reset(void);
int cd_get_sector(void *dst, int size);
void gpu_dma_sync(void);
void gpu_load_image(void *rect, void *data, int flags);
void DecDCTReset(int mode);
void DecDCTin(unsigned long *buf, int mode);
void DecDCTout(unsigned long *buf, int size);
void DecDCToutCallback(void (*cb)(void));
void *gtzip_decompress(void *dst, const void *src, int dst_size);

void mdec_slice_init(MdecSlice *slice, int is24);
void mdec_slice_set_size(MdecSlice *m, int width, int height);
void movie_decode_start(MdecSlice *slice, int x, int y, unsigned long *bs);
void mdec_slice_stop(MdecSlice *m);
void mdec_decode_bitstream(unsigned short *in_hdr, unsigned short *out);

void movie_loop_hook_noop(void);

#endif
