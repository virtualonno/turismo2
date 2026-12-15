#ifndef GT2_HUD_LAYOUT_H
#define GT2_HUD_LAYOUT_H

#include "gt2_config.h"

/*
 * NTSC (240p) vs PAL (256p) vertical UI/HUD layout metrics.
 */

#if GT2_VIDEO_PAL
#define GT2_HUD_ROW_HEIGHT 20
#define GT2_HUD_ROW_STRIDE 26
#define GT2_HUD_STANDING_ROW_TOP_Y 86
#define GT2_SCREEN_HEIGHT 256
#define GT2_SCREEN_HALF_HEIGHT 128
#define GT2_OPENING_MOVIE_OFF_Y 12
#define GT2_ENDING_MOVIE_0_OFF_Y 0
#define GT2_ENDING_MOVIE_1_OFF_Y 0
#else
#define GT2_HUD_ROW_HEIGHT 24
#define GT2_HUD_ROW_STRIDE 32
#define GT2_HUD_STANDING_ROW_TOP_Y 74
#define GT2_SCREEN_HEIGHT 240
#define GT2_SCREEN_HALF_HEIGHT 120
#define GT2_OPENING_MOVIE_OFF_Y 24
#define GT2_ENDING_MOVIE_0_OFF_Y 8
#define GT2_ENDING_MOVIE_1_OFF_Y 12
#endif

/* Title-screen slot entry index width: 16-bit on early JP Arcade, 8-bit elsewhere. */
#if GT2_EARLY_JP_ARCADE_LAYOUT
#define GT2_TITLE_SLOT_INDEX_PTR(base, idx) ((short *)((char *)(base) + (idx) * 100 + 222))
#else
#define GT2_TITLE_SLOT_INDEX_PTR(base, idx) ((unsigned char *)(base) + (idx) * 100 + 222)
#endif

#endif /* GT2_HUD_LAYOUT_H */
