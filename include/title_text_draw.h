#ifndef TITLE_TEXT_DRAW_H
#define TITLE_TEXT_DRAW_H

#include "input_stream.h"

extern const char g_title_empty_message;

void title_draw_centered_wtext(int ot, unsigned char *text, int x, int y, int color);
void title_prepare_message_pair_glyphs(void);
void title_prepare_error_glyphs(void);
int title_count_selected_saves(void);
int title_can_toggle_save_selection(int index, int *status);
void title_toggle_save_selection(int index);
void title_snapshot_save_capacity_and_usage(void);
void title_draw_save_capacity_summary(int ot, int mode);
void title_draw_selected_save_count(int ot);
unsigned int title_save_entry_list_callback(int phase, struct InputStream *arg2, unsigned int arg3, unsigned int arg4);
int title_are_replay_transfer_cards_ready(int arg1);
int title_replay_transfer_delay(int phase);
int title_confirm_replay_destination_setup(int phase);

#endif
