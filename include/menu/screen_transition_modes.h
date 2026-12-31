#ifndef SCREEN_TRANSITION_MODES_H
#define SCREEN_TRANSITION_MODES_H

#include "render/vector_copy.h"
#include "menu/transition_triple.h"

extern int isScreenTransitionMode3FlagSet(void);
extern void startScreenTransitionMode5WithBuffer(unsigned char *buffer);
extern char g_single_car_replay_loaded __attribute__((section(".bss")));
extern struct TransitionTriple g_screen_transition_first_triple __attribute__((section(".bss"), aligned(8)));
extern struct TransitionTriple g_screen_transition_second_triple __attribute__((section(".bss"), aligned(8)));
extern Vec3 g_screen_transition_third_vec __attribute__((section(".bss"), aligned(8)));

#endif
