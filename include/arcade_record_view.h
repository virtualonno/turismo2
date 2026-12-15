#ifndef ARCADE_RECORD_VIEW_H
#define ARCADE_RECORD_VIEW_H

typedef struct {
    signed char active;
    short frame;
    void *record;
} ArcadeRecordView;

extern unsigned char arcade_record_fade_base_color[4];
extern unsigned char arcade_lap_record_split_color[4];
extern unsigned char arcade_lap_record_total_time_color[4];
extern unsigned char arcade_lap_record_label_color[4];
extern unsigned char arcade_record_pair_value_color[4];

void arcade_record_pair_view_reset(ArcadeRecordView *view);
void arcade_record_pair_view_show(ArcadeRecordView *view, void *record);
void arcade_record_pair_view_fade_out(ArcadeRecordView *view);
void arcade_lap_record_view_reset(ArcadeRecordView *view);
void arcade_lap_record_view_show(ArcadeRecordView *view, void *record);
void arcade_lap_record_view_fade_out(ArcadeRecordView *view);
void arcade_record_pair_view_update(ArcadeRecordView *view);
void arcade_lap_record_view_update(ArcadeRecordView *view);

#endif
