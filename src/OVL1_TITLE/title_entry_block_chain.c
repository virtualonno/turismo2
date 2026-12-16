#include "title_replay_unpack.h"

extern void unpack_race_replay(unsigned int src, int player);

void title_unpack_replay_from_entry_blocks(signed char *base, signed char *out, int n)
{
    struct Block { char data[128]; };
    struct Entry { char rowMode[80]; short first, count; char rest[8]; };
    struct Block *dst = (struct Block *)out;
    struct Links { short head, next[1]; } *links = (struct Links *)(516 + base);
    struct Block *blocks = (struct Block *)(5504 + base);
    struct Entry *entry = (struct Entry *)(base + 2440 + n * 92);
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
    unpack_race_replay(out, 0);
}
