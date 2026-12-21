#include "race_block.h"
#include "race_context.h"
#include "race_session.h"

void race_set_course_index_from_second_block_id(struct RaceContext *owner)
{
    struct RaceContextPayload *sub = &owner->payload;
    int blockIndex = 1;

    sub->id = find_course_index(((struct RaceBlock *)&g_race_block_base)[blockIndex].id);
}
