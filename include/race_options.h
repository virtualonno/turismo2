#ifndef RACE_OPTIONS_H
#define RACE_OPTIONS_H

struct RaceOptions {
    unsigned char _unk_0x00[1];
    unsigned char lap_count;
    unsigned char mode;
    unsigned char _unk_0x03[1];
    unsigned char front_grip_percent[4];
    unsigned char rear_grip_percent[4];
    unsigned char scale[4];
    unsigned char rate[4];
    unsigned char _unk_0x14[6];
    unsigned char max_catchup_percent;
    unsigned char catchup_start_gap;
    unsigned char catchup_full_gap_tens;
    unsigned char wear_limit;
    unsigned char max_grip_loss_percent;
    unsigned char force_reduction_percent;
    unsigned char initial_condition;
    unsigned char reset_grip_loss_percent;
    unsigned char wear_breakpoint;
    unsigned char breakpoint_grip_loss_percent;
    unsigned char target;
    unsigned char length;
};

#endif
