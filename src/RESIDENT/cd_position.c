#include <sys/types.h>
#include <libcd.h>

#include "cd_position.h"

extern unsigned char cd_bcd_to_binary_table[];

int cd_position_to_lba(CdlLOC *pos)
{
    int minutes = cd_bcd_to_binary_table[pos->minute], seconds = cd_bcd_to_binary_table[pos->second], frames = cd_bcd_to_binary_table[pos->sector];
    return (minutes * 60 + seconds) * 75 + frames - 150;
}

extern unsigned char cd_binary_to_bcd_table[];

CdlLOC *cd_lba_to_position(int lba, CdlLOC *pos)
{
    int minutes, seconds, frames;
    lba += 150;
    __asm__ volatile ("div $0,%2,%3\n\tmflo %1\n\tmfhi %0" : "=r"(frames), "=r"(lba) : "r"(lba), "r"(75) : "hi", "lo", "memory");
    __asm__ volatile ("div $0,%2,%3\n\tmflo %1\n\tmfhi %0" : "=r"(seconds), "=r"(minutes) : "0"(lba), "r"(60) : "hi", "lo", "memory");
    pos->sector = cd_binary_to_bcd_table[(unsigned char)frames];
    pos->second = cd_binary_to_bcd_table[(unsigned char)seconds];
    pos->minute = cd_binary_to_bcd_table[(unsigned char)minutes];
    return pos;
}
