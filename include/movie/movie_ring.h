#ifndef MOVIE_RING_H
#define MOVIE_RING_H

#include "movie/movie_loop.h"

void movie_ring_init(MovieRing *ring);
int movie_ring_start(MovieRing *ring);
void movie_ring_stop(MovieRing *ring);
int movie_ring_read_sector(MovieRing *s);
int movie_ring_dequeue(MovieRing *ring);
void movie_ring_release(MovieRing *ring);

#endif
