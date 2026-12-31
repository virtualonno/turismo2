#ifndef MOVIE_PLAYER_H
#define MOVIE_PLAYER_H

#include "movie/movie_loop.h"

#ifdef __cplusplus
extern "C" {
#endif

void movie_player_init(MoviePlayer *m, int is24);
void movie_player_shutdown(MoviePlayer *m);
void movie_player_set_ring(MoviePlayer *m, int capacity, unsigned long **frames);
void movie_player_set_rl_buffers(MoviePlayer *m, unsigned long *buf0, unsigned long *buf1);
void movie_player_set_slice_buffers(MoviePlayer *m, int buf0, int buf1);
void movie_player_set_track(MoviePlayer *m, int track);
void movie_player_set_sectors(MoviePlayer *m, int first, int count);
void movie_player_start(MoviePlayer *m);
int movie_player_poll_status(MoviePlayer *m);
void movie_player_stop(MoviePlayer *m);
void movie_player_pause(MoviePlayer *m);
int movie_player_start_decode(MoviePlayer *m);
unsigned long *movie_player_vlc_frame(MoviePlayer *m, int x, int y);
void movie_player_decode_then_vlc(MoviePlayer *m, int x, int y);
void movie_player_vlc_then_decode(MoviePlayer *m, int x, int y);
int movie_sector_trampoline(int a, int b);
int movie_sector_cb(MoviePlayer *m, int a, int b);
void movie_dct_out_trampoline(void);
void movie_dct_out_cb(MoviePlayer *m);
void movie_gpu_sync_trampoline(void);
void movie_gpu_sync_cb(MoviePlayer *m);

#ifdef __cplusplus
}
#endif

#endif
