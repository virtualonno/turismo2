#ifndef RACE_BLOCK_H
#define RACE_BLOCK_H

/* The save profile precedes the active setup. The resident course lookup
 * and race overlay both index the setup using a 0xbf7c-byte stride. */
enum { RACE_SETUP_OFFSET = 0xbf7c, RACE_RESULT_OFFSET = 0xc508, RACE_LAP_LOG_OFFSET = 0xc5a8 };

enum { RACE_TIME_UNSET_SENTINEL = 0x157529ff };

enum RaceType {
    RACE_TYPE_SPLIT_SCREEN = 0,
    RACE_TYPE_FREE_RUN = 1,
    RACE_TYPE_EVENT_RACE = 2,
    RACE_TYPE_LICENSE_TEST = 3,
    RACE_TYPE_ARCADE_RACE = 4,
    RACE_TYPE_TIME_TRIAL = 6,
    RACE_TYPE_MACHINE_TEST_400M = 7,
    RACE_TYPE_MACHINE_TEST_1000M = 8,
    RACE_TYPE_MACHINE_TEST_MAX_SPEED = 9,
    RACE_TYPE_PRACTICE = 10,
    RACE_TYPE_SPECIAL_EVENT = 11,
    RACE_TYPE_DEMO = 12
};

enum RaceTimingMode {
    RACE_TIMING_MODE_AUTO_LEAD = 1,
    RACE_TIMING_MODE_SECTOR_TEST = 3,
    RACE_TIMING_MODE_LAP_TEST = 5
};

enum RaceModeRuleClass {
    RACE_RULE_CLASS_NONE = 0,
    RACE_RULE_CLASS_LICENSE_TEST = 1,
    RACE_RULE_CLASS_EVENT_PENALTY = 2
};

enum CourseEntryFlags {
    COURSE_FLAG_DIRT = 0x04,
    COURSE_FLAG_POINT_TO_POINT = 0x20
};

struct RaceBlockCar {
    int body, color;
    unsigned int wheel_flags;
    unsigned char appearance[126 - 12];
    unsigned short car_id;
    unsigned char sound_variant_index;
    unsigned char tuning[11];
    unsigned char active;
    unsigned char driver_index;
    unsigned char control_mode;
    unsigned char control_options;
    unsigned char setup[64];
};

struct RaceTimingEvent {
    int finish_status, mode, value;
};

struct RaceEventLog {
    struct RaceTimingEvent event;
    unsigned char grid[RACE_LAP_LOG_OFFSET - RACE_RESULT_OFFSET - sizeof(struct RaceTimingEvent)];
    short lap_control;
};

struct RaceBlock {
    unsigned char seed_prefix;
    unsigned char event_rule;
    unsigned char seed_options;
    unsigned char extended_setup;
    unsigned char split_screen_rule;
    unsigned char setup_options[2];
    signed char setup_preset;
    unsigned char frame_interval;
    unsigned char mode_dispatch;
    unsigned char race_type;
    unsigned char license_class_index;
    unsigned char license_test_index;
    unsigned char has_countdown;
    unsigned char start_options;
    unsigned char lap_limit;
    char event_name[16];
    char course_name[16];
    char event_options[16];
    int id; /* Course ID used by find_course_index. */
    char course_options[22];
    unsigned char car_count;
    unsigned char grid_options;
    struct RaceBlockCar cars[6];
    unsigned char entry_options[0x582 - 0x53c];
    short garage_slots[2];
    short grid_selection;
    unsigned int flags;
    struct RaceEventLog result;
    unsigned char session_records[RACE_SETUP_OFFSET - 0x58c - sizeof(struct RaceEventLog)];
};

struct RacePlayerOptions {
    unsigned char input_settings[54];
    unsigned char suppress_lights;
    unsigned char display_settings[27];
};

struct RaceLicenseRecord {
    unsigned char status;
    signed char rank;
    unsigned char attempts;
    unsigned char result_flags;
    unsigned char times[160];
};

struct RaceProfile {
    struct RacePlayerOptions players[2];
    unsigned char records[0x1418 - 2 * sizeof(struct RacePlayerOptions)];
    struct RaceLicenseRecord licenses[6][10];
    unsigned char garage_and_settings[RACE_SETUP_OFFSET - 0x1418 - 60 * sizeof(struct RaceLicenseRecord)];
};

static __inline__ struct RaceBlock *race_active_block(unsigned char *base)
{
    return (struct RaceBlock *)(base + RACE_SETUP_OFFSET);
}

#endif
