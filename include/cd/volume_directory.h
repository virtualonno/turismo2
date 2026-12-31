#ifndef VOLUME_DIRECTORY_H
#define VOLUME_DIRECTORY_H

#ifdef __cplusplus
extern "C" {
#endif

unsigned int volume_entry_sector(int index);
unsigned int volume_entry_size(int index);
unsigned int volume_file_sector(int id);

extern unsigned int g_volume_base_lba;
extern short g_volume_range_table_count;
extern int volume_inflate_at_offset(void *dest, unsigned int byte_offset, unsigned int size);
extern void volume_read_entry(int index, void *dest);
extern void volume_inflate_entry(int index, void *dest);
extern void volume_inflate_file(unsigned int file_id, void *dest);

unsigned int compute_name_key(const unsigned char *s);

#ifdef __cplusplus
}
#endif

#endif
