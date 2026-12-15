#ifndef ARCADE_RECORD_FLAGS_H
#define ARCADE_RECORD_FLAGS_H

struct ArcadeMovieFlags;

typedef struct ArcadeRecord {
    short selectedIndex;
    short count;
    short entries[64];
    short swatchTimer;
} ArcadeRecord;

typedef struct ArcadeFlags {
    unsigned char phase;
    signed char active;
    unsigned char stopRequested;
} ArcadeFlags;

void arcade_request_movie_stop(ArcadeFlags *flags, int unused);
void arcade_step_movie_frame(struct ArcadeMovieFlags *flags);
void arcade_draw_movie_sprite(unsigned int arg1, unsigned int arg2, unsigned short arg3, unsigned int arg4);
void arcade_record_reset_swatches(ArcadeRecord *rec);
void arcade_record_set_swatch_exit_timer(ArcadeRecord *rec);
void arcade_record_update_swatch_timer(ArcadeRecord *rec);
void arcade_record_set_selected_swatch(ArcadeRecord *rec, int value);

#endif
