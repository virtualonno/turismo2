#ifndef RACE_RESULT_STATE_H
#define RACE_RESULT_STATE_H

#include "arcade/arcade_ring.h"
#include "race/race_mid_hooks.h"
#include "race/race_late_hooks.h"

struct RaceResultState {
    short dual;
    short entry_count;
    int result_header_flags;
    int total[2];
    int best[2];
    int left[10];
    int right[10];
    short labels[10];
    short secondary_labels[10];
    short shown_count;
    short delay;
    short prize_icon_kind;
    short prize_icon_count;
    unsigned int prize_icon_value;
    unsigned char prize_icon_flag;
    unsigned char prize_icon_mode;
    ArcadeRing prize_ring;
    RacePreviewViewState view;
    RaceCenteredLabelPanel top_panel;
    RaceValuePanel first_panel;
    char result_label[20];
    int result_label_color;
    unsigned int result_label_tail[4];
    RaceTransitionGauge left_panel;
    RaceValuePanel second_panel;
    RaceTransitionGauge right_panel;
    RaceValuePanel third_panel;
    RaceTransitionGauge middle_panel;
    RaceValuePanel fourth_panel;
    RaceTransitionGauge bottom_gauge;
    char bottom_label_prefix[8];
    unsigned char *main;
    unsigned char *label[8];
    short count;
    short license_panel_flags;
    RaceTransitionGauge license_panel;
    char license_header_label[32];
    char rows[5][32];
    short license_row_count;
    short index;
    unsigned char prize_slot_menu[148];
    char prize_confirm_prefix[20];
    int active;
    short timer;
};

#endif
