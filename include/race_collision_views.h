#ifndef INCLUDE_RACE_COLLISION_VIEWS_H
#define INCLUDE_RACE_COLLISION_VIEWS_H

typedef struct WallImpactCourse { unsigned char _unk_0x00[0x5d2c]; unsigned char id; } WallImpactCourse;

typedef struct WallImpactParameters { unsigned char _unk_0x00[2]; unsigned char limit, percent; unsigned char alt_limit, alt_percent; } WallImpactParameters;

typedef struct CarMotionDeltaScratch { unsigned char _unk_0x00[180]; char slots[6][16]; } CarMotionDeltaScratch;

#endif /* INCLUDE_RACE_COLLISION_VIEWS_H */
