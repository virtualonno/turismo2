#ifndef PACKED_LOOKUP_API_H
#define PACKED_LOOKUP_API_H

#ifdef __cplusplus
extern "C" {
#endif

struct PackedTableDirectory;
char *packed_directory_find_row_by_name(struct PackedTableDirectory *group, const char *name);

#ifdef __cplusplus
}
#endif

#endif
