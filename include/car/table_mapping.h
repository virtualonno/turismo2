#ifndef TABLE_MAPPING_H
#define TABLE_MAPPING_H

/* One packed filter stream and its source offset in CarPartRows. */
struct CarSpecTableMapping {
    unsigned short table_type;
    unsigned short source_offset;
    void *filter_operations;
};

#endif
