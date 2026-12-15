#ifndef CAR_PREP_ENTRY_H
#define CAR_PREP_ENTRY_H

typedef struct {
    int id;
    unsigned short fields[64];
} CarRecord;

typedef struct {
    int car_id;
    int value;
    CarRecord rec;
    unsigned char active, type, group, flags;
    char name[64];
} CarPrepEntry;

static inline void set_entry_flags(CarPrepEntry *e, int f)
{
    e->flags = f;
}

static inline void set_active(CarPrepEntry *e, int a)
{
    e->active = a;
}

#endif
