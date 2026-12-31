#ifndef RESIDENT_HOOKS_H
#define RESIDENT_HOOKS_H

struct ReplayDirectory;
struct ReplayEntry;
struct model_hdr;

extern const unsigned short seq_velocity_table[128];

int stream_volume_sound_bank(int id, unsigned char *dst, unsigned int length, int mode);
int countFreeSectors(unsigned int arg1);
void FormatReplayEntryDisplayText(struct ReplayEntry *arg1, char *arg2);
unsigned int ReplayEntryTypeIsNotOne(unsigned int arg1, unsigned int arg2);
unsigned int CheckReplayDirectorySpace(struct ReplayDirectory *directory_address, int arg2, unsigned int arg3);
void RemoveReplayDirectoryEntry(struct ReplayDirectory *dir, int index);
unsigned int unpack_single_car_replay(unsigned int arg1);
void card_pack_game_save(const unsigned char *header, unsigned char *buffer, int size);


struct ReplayDirectory;

extern char _end[];
extern int g_crt_saved_sp;

unsigned int CopyCardEntryName(char *dst, const char *src);
void SetReplayEntryDisplayText(struct ReplayEntry *entry_info, const char *text);
unsigned int pack_race_replay(unsigned int dst);
unsigned int pack_single_car_replay(unsigned int dst);
int card_start_game_save_creation(const unsigned char *save_header, int port);
unsigned int card_start_block_write(unsigned char *unused, int port, unsigned char *buffer);

extern unsigned int card_get_saved_record_list_a(unsigned int unused, unsigned int save_base);
extern unsigned int card_get_saved_record_list_b(unsigned int unused, unsigned int save_base);
extern unsigned int card_get_saved_record_list_c(unsigned int unused, unsigned int save_base);
extern unsigned int card_get_saved_record_table(unsigned int unused, unsigned int base);
extern unsigned int card_get_saved_records(unsigned int unused, unsigned int base);
extern void formatUnsignedNumber(char *dst, unsigned int val);
extern unsigned g_overlay_archive_size;
extern void render_transformed_vehicle_model(unsigned char *view, unsigned char *vehicle, struct model_hdr **vehicle_model_data);

extern void format_lap_time_difference(char *out, unsigned int reference_time, unsigned int comparison_time);

#endif
