#ifndef VOLUME_DIRECTORY_H
#define VOLUME_DIRECTORY_H

unsigned int volume_entry_sector(int index);
unsigned int volume_entry_size(int index);
unsigned int volume_file_sector(int id);

extern short g_volume_range_table_count;
extern int volume_read_at_offset_alt(unsigned char *dest, int offset, unsigned int size);

#endif
