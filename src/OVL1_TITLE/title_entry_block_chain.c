#include "title_replay_unpack.h"
#include "title_internal.h"

void title_unpack_replay_from_entry_blocks(signed char *base, signed char *out, int n)
{
    struct TitleReplayBlock *dst = (struct TitleReplayBlock *)out;
    struct TitleReplayLinks *links = (struct TitleReplayLinks *)(516 + base);
    struct TitleReplayBlock *blocks = (struct TitleReplayBlock *)(5504 + base);
    struct TitleReplayEntry *entry = (struct TitleReplayEntry *)(base + 2440 + n * 92);
    int count = entry->count;
    int index = entry->first;
    int i;

    i = 0;
loop:
    if (i < count) {
        *dst++ = blocks[index];
        index = links->next[index];
        i++;
        goto loop;
    }
    unpack_race_replay((unsigned int)out, 0);
}
