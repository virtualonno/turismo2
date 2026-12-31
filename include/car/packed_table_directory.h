#ifndef PACKED_TABLE_DIRECTORY_H
#define PACKED_TABLE_DIRECTORY_H

struct StrideTable {
    char *base;
    unsigned short stride;
};

struct TableDirectory {
    char header[6];
    unsigned short selector;
    struct StrideTable tables[1];
};

struct PackedTableDirectory {
    char header[6];
    unsigned short selector;
    char reserved[240];
    struct StrideTable tables[1];
};

extern struct PackedTableDirectory *g_license_test_table_directory;

#endif
