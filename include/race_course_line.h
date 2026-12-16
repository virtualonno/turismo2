#ifndef INCLUDE_RACE_COURSE_LINE_H
#define INCLUDE_RACE_COURSE_LINE_H

typedef struct RaceCourseLengthView { char reserved_before_length[16]; int *length; char rest[0xb534 - 20]; } RaceCourseLengthView;

typedef struct RaceAiPitDistanceEntry { char reserved_before_dist[20]; int dist; char rest[16]; } RaceAiPitDistanceEntry;

typedef struct RaceAiPitDistanceTable { int count; struct RaceAiPitDistanceEntry entries[1]; } RaceAiPitDistanceTable;

typedef struct RaceCornerGripWheel { char reserved_before_value[56]; unsigned short value; char reserved_after_value[46]; } RaceCornerGripWheel;

typedef struct LineWheel { char reserved_before_value[56]; unsigned short value; char reserved_after_value[46]; } LineWheel;

#endif /* INCLUDE_RACE_COURSE_LINE_H */
