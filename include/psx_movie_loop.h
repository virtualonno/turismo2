#ifndef PSX_MOVIE_LOOP_H
#define PSX_MOVIE_LOOP_H
#include "gt2_config.h"

#include "psx_view_loop.h"

extern "C" {
#include "movie_loop.h"
#include "movie_player.h"
}

struct MovieFbCoord {
    short x;
    short y;
};

struct MoviePadBuffer {
    unsigned char raw0[12];
    unsigned char state[88];
    unsigned int pad_result;
    unsigned int buttons;
    unsigned char raw1[8];
};

class psxMovieLoop : public psxViewLoop {
public:
    psxMovieLoop(int track, int is24);
    virtual ~psxMovieLoop();
    virtual void on_start();
    virtual void on_step();
    virtual void on_end();
    virtual int on_update();
    virtual void begin_draw();
    virtual void on_draw();
    virtual void end_draw();
    virtual void on_vsync();
    virtual void on_movie_idle();
    virtual bool on_movie_error();
    virtual void on_frame_done();

    MoviePadBuffer m_pad;
    int m_unskippable;
    int m_is24;
    MoviePlayer m_player;
    int m_track;
    int m_prebuf;
    int m_ready_frames;
    int m_decode_buf;
    int m_vsync_tick;
    MovieFbCoord *m_fb_table;
    int m_off_x;
    int m_off_y;
};

extern "C" {
void movie_init_ring_ptrs(void);
void movie_disp_blank(void);
void movie_clear_vram(void);
void psx_movie_frame_done_cb(void);
void play_opening_movie(void);
void play_ending_movie_0(void);
void play_ending_movie_1(void);
void movie_entry_opening(void);
#if GT2_LOCALE_EU
void movie_entry_ending(void);
#else
void movie_entry_ending(int which);
#endif

void movie_pad_init(void *pad, int port, void *table);
void movie_pad_close(void *pad);
void movie_pad_poll(void *state, void *out);
void overlay_return(int mode);
}

#endif
