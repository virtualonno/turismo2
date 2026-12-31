#ifndef INCLUDE_SAVE_RECORDS_H
#define INCLUDE_SAVE_RECORDS_H

typedef struct LapTimingRecord { int id; union { int slots[4]; struct { int reserved_slots[3]; short count; } tail; } u; } LapTimingRecord;

typedef struct MachineTestRankRecord { int id; unsigned int value; int rest[3]; } MachineTestRankRecord;

#endif /* INCLUDE_SAVE_RECORDS_H */
