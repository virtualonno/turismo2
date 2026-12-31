#ifndef ARCADE_MOVIE_CLOSE_H
#define ARCADE_MOVIE_CLOSE_H

#include "movie/movie_loop.h"

typedef struct ArcadeMovieWork {
    unsigned long *frames[2];
    unsigned char frame[2][10080];
    unsigned long rl[8192];
    unsigned char slice[2][4608];
} ArcadeMovieWork;

typedef struct ArcadeMovie {
    MoviePlayer player;
    ArcadeMovieWork *work;
    short track;
    unsigned char track_started;
    unsigned char movie_idle;
    unsigned char decode_pending;
    unsigned char frame_ready;
} ArcadeMovie;

void arcade_movie_init(ArcadeMovie *m, int index, ArcadeMovieWork *work);
void arcade_movie_process_frame(ArcadeMovie *m);
void arcade_movie_close(MoviePlayer *m);

#endif
