#ifndef BOOT_COURSE_TABLE_H
#define BOOT_COURSE_TABLE_H

struct BootCourseResourceEntry {
    union {
        unsigned int name_offset;
        const char *name;
    } name;
    int id;
    unsigned short flags;
    unsigned char metadata[14];
};

/* The loaded course table is 8 header bytes followed by 213 24-byte entries.
 * Only the count and each entry's first three fields are consumed by the game. */
struct BootCourseTable {
    unsigned char file_header[6];
    unsigned short count;
    struct BootCourseResourceEntry entries[213];
};

#endif
