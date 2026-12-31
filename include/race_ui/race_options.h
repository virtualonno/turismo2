#ifndef RACE_OPTIONS_H
#define RACE_OPTIONS_H

enum RaceOptionsTestMode {
    RACE_OPTIONS_TEST_STOP_ZONE = 2,
    RACE_OPTIONS_TEST_LAP_COUNT = 5
};

struct RaceOptions {
    unsigned char rolling_start_speed_kmh;
    unsigned char lap_count;
    unsigned char mode;
    unsigned char mode_flags;
    unsigned char front_grip_percent[4];
    unsigned char rear_grip_percent[4];
    unsigned char scale[4];
    unsigned char rate[4];
    unsigned char base_time_scale_percent;
    unsigned char catchup_flags[2];
    unsigned char max_leader_slowdown_percent;
    unsigned char leader_slowdown_start_gap;
    unsigned char leader_slowdown_full_gap_tens;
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
