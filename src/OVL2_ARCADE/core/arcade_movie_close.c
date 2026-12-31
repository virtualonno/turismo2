#include "arcade/arcade_movie_close.h"
#include "movie/movie_loop.h"
#include "movie/movie_player.h"

enum {
    ARCADE_MOVIE_STATUS_IDLE = 0,
    ARCADE_MOVIE_STATUS_FRAME_READY = 2,
    ARCADE_MOVIE_STATUS_COMPLETE = 3
};

static unsigned short arcade_movie_tracks[] = {
    0, 0, 1, 2, 2, 3, 4, 5, 6, 7,
    8, 9, 10, 11, 12, 13, 14, 15, 16, 17,
    18, 19, 19, 20, 20, 16, 21, 22, 23
};

void arcade_movie_init(ArcadeMovie *m, int index, ArcadeMovieWork *work)
{
    ArcadeMovieWork *buffers;
    m->work = work;
    m->track = arcade_movie_tracks[index];
    m->track_started = 0;
    m->movie_idle = 0;
    m->decode_pending = 0;
    m->frame_ready = 0;
    buffers = m->work;
    buffers->frames[0] = (unsigned long *)buffers->frame[0];
    buffers->frames[1] = (unsigned long *)buffers->frame[1];
    movie_player_init(&m->player, 0);
    movie_player_set_ring(&m->player, 2, buffers->frames);
    movie_player_set_rl_buffers(&m->player, buffers->rl, buffers->rl);
    movie_player_set_slice_buffers(&m->player, (int)buffers->slice[0], (int)buffers->slice[1]);
}

void arcade_movie_process_frame(ArcadeMovie *m)
{
    int status;

    if (m->track_started == 0) {
        movie_player_set_track(&m->player, m->track);
        movie_player_start(&m->player);
        m->track_started = 1;
    }
    status = movie_player_poll_status(&m->player);
    switch (status) {
    case ARCADE_MOVIE_STATUS_IDLE:
        m->movie_idle = 1;
        break;
    case ARCADE_MOVIE_STATUS_FRAME_READY:
    case ARCADE_MOVIE_STATUS_COMPLETE:
        m->track_started = 0;
        break;
    }
    if (m->decode_pending) {
        m->decode_pending = 0;
        movie_player_start_decode(&m->player);
        do {
        } while (movie_player_slice_state(&m->player) != 2);
        m->frame_ready = 1;
    } else if (m->movie_idle) {
        m->movie_idle = 0;
        m->decode_pending = 1;
        movie_player_vlc_frame(&m->player, 640, 256);
    }
}

void arcade_movie_close(MoviePlayer *m)
{
    movie_player_stop(m);
    movie_player_shutdown(m);
}

/* One image workspace per player, indexed by the menu loader. */
char g_arcade_car_load_buffers_1[2 * 0xb3a0] __attribute__((section(".bss")));
