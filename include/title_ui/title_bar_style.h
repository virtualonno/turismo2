#ifndef TITLE_BAR_STYLE_H
#define TITLE_BAR_STYLE_H

extern const char g_title_bar_number_format[];
extern unsigned char g_title_bar_base_color[4];
extern unsigned char g_title_marker_base_color[4];
extern unsigned char g_title_bar_background_color[4];
extern unsigned char g_title_bar_frame_color[4];
extern unsigned char g_title_bar_inner_color[4];
extern unsigned char g_title_bar_outer_color[4];
extern unsigned char g_title_bar_outside_limits_color[4];
extern unsigned char g_title_bar_center_tick_color[4];
extern unsigned char g_title_bar_marker_color[4];
extern unsigned char g_title_bar_label_color[4];
extern unsigned char g_title_bar_value_color[4];
extern unsigned char g_title_bar_caption_color[4];

void title_set_range_inner_radius(int *values, int value);
void title_set_range_outer_radius(int *values, int value);
void title_set_range_center(int *values, int value);
void title_set_range_limits(int *range, int high, int low);
void title_draw_labeled_selection(int *context, unsigned long *draw, int x, int y, int alpha, char *label, int selection);
void title_draw_marked_value_bar(int *values, unsigned long *draw, char *label, int x, int y, int alpha, int cursor, int selection, int mode, int mark1, int mark2);
void title_clamp_pair_values(int *values);
void title_set_pair_split(int *values, int value);
void title_set_pair_endpoint(int *values, int value);


extern char g_title_choice_text_color[4];
#endif
