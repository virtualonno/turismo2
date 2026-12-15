#ifndef PACKED_TABLE_DIRECTORY_H
#define PACKED_TABLE_DIRECTORY_H

struct PackedTableDirectory {
    char header[6];
    unsigned short selector;
    char reserved[240];
    struct StrideTable tables[1];
};

#endif
