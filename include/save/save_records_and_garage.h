#ifndef SAVE_RECORDS_AND_GARAGE_H
#define SAVE_RECORDS_AND_GARAGE_H

struct BitRecord;
struct NameSlots;
struct SlotSet;
extern unsigned int compute_name_key(const unsigned char *s);
extern int find_course_index(int course_id);
extern unsigned short *get_course_entry(int course_index);
extern unsigned int clear_adjusted_values_record(unsigned int record_addr);
extern void reset_name_slots(struct NameSlots *table);
extern void reset_rank_table(char *table);
extern void reset_slot_set(struct SlotSet *set);
extern unsigned int set_bitmap_bit_and_get_byte(int bitIndex, unsigned int bitmap);
extern int set_record_bit_and_add_to_total(struct BitRecord *rec, int index, int amount);

#endif
