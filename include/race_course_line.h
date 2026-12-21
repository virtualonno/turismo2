#ifndef INCLUDE_RACE_COURSE_LINE_H
#define INCLUDE_RACE_COURSE_LINE_H

typedef struct CourseLineSetupPoint {
    int type;
    int x;
    int z;
    int height;
    short sector;
    unsigned char surface0;
    unsigned char surface1;
    int distance;
    int radius;
    int pitch;
    int bank;
    int angle;
} CourseLineSetupPoint;

typedef struct CourseLineSetupRecord {
    int count;
    struct CourseLineSetupPoint points[1];
} CourseLineSetupRecord;

typedef struct CourseLineSection {
    int size;
    unsigned char _unk_0x04[4];
    struct CourseLineSetupRecord *lines[7];
} CourseLineSection;

#endif /* INCLUDE_RACE_COURSE_LINE_H */
