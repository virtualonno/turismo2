#ifndef VOLUME_DIRECTORY_H
#define VOLUME_DIRECTORY_H

unsigned int volume_entry_sector(int index);
unsigned int volume_entry_size(int index);
unsigned int volume_file_sector(int id);

extern unsigned int g_volume_base_lba;
extern short g_volume_range_table_count;
extern int volume_read_at_offset_alt(unsigned char *dest, int offset, unsigned int size);
extern void volume_read_entry(int index, void *destination);
extern void volume_read_entry_alt(int index, void *destination);
unsigned int compute_name_key(const unsigned char *s);

#endif
