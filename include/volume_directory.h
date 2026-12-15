#ifndef VOLUME_DIRECTORY_H
#define VOLUME_DIRECTORY_H

unsigned int volume_entry_sector(int index);
unsigned int volume_entry_size(int index);
unsigned int volume_file_sector(int id);

#endif
