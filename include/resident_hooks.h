#ifndef RESIDENT_HOOKS_H
#define RESIDENT_HOOKS_H

struct ReplayDirectory;

extern const unsigned short seq_velocity_table[128];

int stream_volume_sound_bank(int id, void *dst, unsigned int length, int mode);
int countFreeSectors(unsigned int arg1);
void FormatReplayEntryDisplayText(void *arg1, char *arg2);
unsigned int ReplayEntryTypeIsNotOne(unsigned int arg1, unsigned int arg2);
unsigned int CheckReplayDirectorySpace(unsigned int arg1, int arg2, unsigned int arg3);
void RemoveReplayDirectoryEntry(struct ReplayDirectory *dir, int index);
unsigned int unpack_single_car_replay(unsigned int arg1);
void card_pack_game_save(void *header, void *buffer, int size);


struct ReplayDirectory;

extern int g_crt_saved_sp;

unsigned int CopyCardEntryName(char *dst, const char *src);
void SetReplayEntryDisplayText(void *entry_info, const char *text);
unsigned int pack_race_replay(unsigned int dst);
unsigned int pack_single_car_replay(unsigned int dst);
int card_start_game_save_creation(void *arg0, int arg1);
unsigned int card_start_block_write(void *unused, int port, void *buffer);
#endif
