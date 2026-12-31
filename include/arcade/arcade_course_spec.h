#ifndef ARCADE_COURSE_SPEC_H
#define ARCADE_COURSE_SPEC_H

struct CourseSpec {
    short fields[4];
};

struct ArcadeEntry {
    const unsigned char *name;
    char *present;
    struct CourseSpec *spec;
    int extra;
    unsigned int hash;
    short kind;
    int index;
    signed char active;
};

struct ArcadeCourseRecord {
    char *name;
    short flags, mode;
    int kind, index;
};

extern struct ArcadeEntry gArcadeEntryTable0[];
extern struct ArcadeEntry gArcadeEntryTable1[];
extern struct ArcadeEntry gArcadeEntryTable2[];
extern struct ArcadeEntry gArcadeEntryTable3[];
extern struct ArcadeEntry gArcadeEntryTable4[];
extern struct ArcadeEntry gArcadeEntryTable5[];
extern struct ArcadeEntry gArcadeEntryTable6[];
extern struct ArcadeCourseRecord gArcadeCourseRecords[];
extern char *g_arcade_car_menu_items_by_kind[];

extern short gArcadeCarCountsByMode[8];
extern const char *gArcadeCarCodes0[10];
extern char gArcadeCarAvailability0[12];
extern char gArcadeCarAvailabilityIndices0[12];
extern const char *gArcadeCarCodes1[8];
extern unsigned char gArcadeCarIndices1[16];
extern const char *gArcadeCarCodes2[9];
extern unsigned char gArcadeCarIndices2[20];
extern const char *gArcadeCarCodes3[9];
extern unsigned char gArcadeCarIndices3[20];
extern const char *gArcadeCarCodes4[24];
extern char gArcadeCarAvailability4[24];
extern char gArcadeCarAvailabilityIndices4[24];

void arcade_init_entry_tables(void);
int arcade_get_car_image_index(int row, int column);
int arcade_get_car_code(int row, int column);
int arcade_get_car_icon_index(int row, int column);
int arcade_get_initial_car_index(int mode);

#endif
