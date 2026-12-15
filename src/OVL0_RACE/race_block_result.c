#include "race_block.h"

extern unsigned char g_race_block_base;

int find_course_index(int arg0);

struct RaceSub {
    char pad[23852];
    unsigned char course_index;
};

struct RaceOwner {
    int head;
    struct RaceSub sub;
};

void race_set_course_index_from_second_block_id(struct RaceOwner *owner)
{
    struct RaceSub *sub = &owner->sub;
    int blockIndex = 1;

    sub->course_index = find_course_index(((struct RaceBlock *)&g_race_block_base)[blockIndex].id);
}
