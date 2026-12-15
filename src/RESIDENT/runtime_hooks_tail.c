#include "gt2_config.h"
#include <sys/types.h>
#include <libetc.h>
#include <memory.h>
#include <strings.h>
#include <libgte.h>

#include "card_sector_info.h"
#include "debug_text_and_gpu_utils.h"
#include "crt_format.h"
#include "font_glyph.h"
#include "runtime_hooks.h"
#include "resident_hooks.h"

int cd_get_sector(void *dst, int size);

void ot_set_draw_area_and_offset(unsigned long *ot, void *drawRect)
{
    struct { short x, y, w, h; } *rect = drawRect;
    int right = rect->w;
    int x = rect->x;
    int bottom = rect->h;
    int y = rect->y;
    right = x + right - 1;
    bottom = y + bottom - 1;

    ot_add_gpu_commands(ot, ((y & 1023) << 10 | (x & 1023)) | 0xe3000000,
                  ((bottom & 1023) << 10 | (right & 1023)) | 0xe4000000,
                  ((y & 2047) << 11 | (x & 2047)) | 0xe5000000);
}

short *matrix3x3_shift_right(short *dst, short *src, int shift)
{
    short *out = dst;
    short *end = src + 9;
next_row:
    {
        int x = src[0], y = src[1], z = src[2];
        out[0] = x >> shift;
        do { out[1] = y >> shift; } while (0);
        do { out[2] = z >> shift; } while (0);
        src += 3;
        out += 3;
    }
    if (src != end)
        goto next_row;
    return dst;
}

struct SectorState {
    char pad[68];
    unsigned int expectedSector;
    char gap[8];
    char *dst;
    unsigned int remainingBytes;
    unsigned short skipBytes;
    char gap2[6];
    unsigned int currentSector;
    char gap3[259];
    unsigned char active;
};

__asm__(".text\n"
        ".align 2\n"
        ".globl cd_stream_buffer_sector_callback\n"
        "cd_stream_buffer_sector_callback:\n"
        "\tmove $6, $5\n"
        "\tmove $5, $4\n"
        "\tlui $4, %hi(g_cd_stream_state)\n"
        "\taddiu $4, $4, %lo(g_cd_stream_state)\n");
static unsigned int cd_read_sector_callback_body(struct SectorState *driver, unsigned int sector, unsigned int unused)
    __asm__(".L_cd_read_sector_callback_body_body");
static unsigned int cd_read_sector_callback_body(struct SectorState *driver, unsigned int sector, unsigned int unused)
{
    unsigned int discardBuffer[512];
    unsigned int callbackStatus;
    unsigned int expectedSector = driver->expectedSector;
    int skipBytes;
    unsigned int next_sector;
    do { callbackStatus = 8; } while (0);
    skipBytes = driver->skipBytes;
    next_sector = sector + 1;
    driver->currentSector = expectedSector;
    if (sector == expectedSector) {
        char *dst = driver->dst;
        unsigned int remainingBytes;
        unsigned int transferBytes;
        char *dst_next;
        do {
            remainingBytes = driver->remainingBytes;
        } while (0);
        transferBytes = 2048 - skipBytes;
        dst_next = dst + 2048;
        if (remainingBytes < transferBytes)
            transferBytes = remainingBytes;
        remainingBytes -= transferBytes;
        callbackStatus = 0;
        driver->dst = dst_next;
        driver->expectedSector = next_sector;
        driver->skipBytes = 0;
        driver->remainingBytes = remainingBytes;
        if (skipBytes >> 2)
            cd_get_sector(discardBuffer, skipBytes >> 2);
        if (transferBytes) {
            unsigned int transferWords = (transferBytes + 3) >> 2;
            if (!remainingBytes) {
                driver->active = 0;
                callbackStatus = 2;
            }
            cd_get_sector(dst, transferWords);
        }
    }
    return callbackStatus;
}

int card_resolve_sector(void *slot, int sector)
{
    int *badSectorEntry = (int *)slot + 123;
    int replacementSector = 36;
    int badSector, *end;

    goto check;
    do {
        ++replacementSector;
    check:
        badSector = *badSectorEntry;
        end = (int *)slot + 143;
        do {
            ++badSectorEntry;
        } while (0);
        if (badSector == sector)
            return replacementSector;
    } while (badSectorEntry != end);
    return sector;
}

int card_register_bad_sector(unsigned int *slot, unsigned int sector)
{
    unsigned int *badSectorEntry = slot + 123;
    unsigned int zero = 0;
    int tableIndex = zero;
    int replacementIndex = -1;
    unsigned int *end;
loop:
    {
        unsigned int entryPlusOne;
        unsigned int entry = *badSectorEntry;
        end = slot + 143;
        do {
            entryPlusOne = entry + 1;
            if (entry == sector)
                *badSectorEntry = zero;
            ++badSectorEntry;
            if (!(entryPlusOne | (replacementIndex + 1))) {
                badSectorEntry[-1] = sector;
                replacementIndex = tableIndex;
            }
            ++tableIndex;
        } while (0);
    }
    if (badSectorEntry != end)
        goto loop;
    return replacementIndex;
}

struct DebugTextContext;
extern struct DebugTextContext g_debug_text_context;
void applyTextStyle(void *arg1, int arg2);

struct CardDirEntry {
    unsigned int size;
    unsigned char block, sectorFlag, type;
    signed char nextBlockIndex;
    char name[24];
};

struct CardDirSector {
    unsigned char entryType;
    unsigned char allocFlags[3];
    unsigned int fileSize;
    short nextBlock;
    char filename[116];
    unsigned char sectorFlag;
    unsigned char checksum;
};

void card_validate_directory_and_rebuild_free_list(void *slotData)
{
    struct CardDirectory {
        char pad[12];
        unsigned char entries[15][32];
        int badSectors[20];
        char blockState[15], freeBlocks[15], freeCount;
    } *slot = slotData;
    unsigned char (*entry)[32];
    char *stateCursor, *freeBlockCursor;
    int entryIndex;
    unsigned char (*end)[32];
    char *stateStart, *stateLimit;

    memset(slot->blockState, 0, 15);
    entry = slot->entries;
    end = entry + 15;
    entryIndex = 0;
    do {
        int type = (*entry)[6];
        int block = entryIndex;
        entry++;
        if (type == 0x51) {
            char *stop;
            int pendingState = 2;
            int chainValid = 1;
            do {
                struct CardDirEntry *chainEntry = (struct CardDirEntry *)(slot->entries[block]);
                char *chainBlockState = &slot->blockState[block];
                type = chainEntry->type;
                block = (char)chainEntry->nextBlockIndex;
                if ((type & 0xf0) != 0x50) {
                    chainValid = 0;
                    break;
                }
                *chainBlockState = pendingState;
            } while (block != -1);
            stateCursor = slot->blockState;
        markBlocks:
            {
                int value = *stateCursor;
                stop = slot->blockState + 15;
                do {
                    ++stateCursor;
                    if (value == pendingState)
                        stateCursor[-1] = chainValid;
                } while (0);
            }
            if (stateCursor != stop)
                goto markBlocks;
        }
        entryIndex++;
    } while (entry != end);
    stateCursor = slot->blockState;
    stateStart = stateCursor;
    stateLimit = stateCursor + 15;
    freeBlockCursor = slot->freeBlocks;
    do {
        int value = *stateCursor;
        int index = stateCursor++ - stateStart;
        if (!value)
            *freeBlockCursor++ = index;
    } while (stateCursor != stateLimit);
    slot->freeCount = (unsigned)freeBlockCursor - sizeof(slot->blockState) - (unsigned)slot->blockState;
    {
        unsigned char (*checkedEntry)[32] = slot->entries;
        unsigned char (*last)[32] = checkedEntry + 15;
        char *state = slot->blockState;
        int unusedEntryType = 0xa0;
    check:
        {
            int value = *state;
            int type, invalidState;
            do {
                type = (*checkedEntry)[6];
                invalidState = -1;
                if (!value && type != unusedEntryType) {
                    *state = invalidState;
                    card_clear_directory_entry(*checkedEntry);
                }
                checkedEntry++;
                state++;
            } while (0);
        }
        if (checkedEntry != last)
            goto check;
    }
}

extern unsigned int crt_strcmp(const char *a, const char *b);

unsigned char *card_find_directory_entry(void *slot, const char *name)
{
    unsigned char *entry = (unsigned char *)slot + 12;
    char *filename;
    unsigned char *end;
again:
    filename = (char *)entry + 8;
    /* kept: explicit goto preserves the loop-exit branch layout in GCC 2.8.1 */
    if (entry[6] == 0x51 && !crt_strcmp(name, filename))
        goto found;
    end = (unsigned char *)slot + 492;
    /* kept: keeps the entry-stride increment scheduled after computing the end pointer */
    do {
        entry += 32;
    } while (0);
    if (entry != end)
        goto again;
    return 0;
found:
    return entry;
}

void *card_get_file_block_chain(void *slot, const char *name, signed char *chain)
{
    unsigned char *first = card_find_directory_entry(slot, name);
    if (first) {
        unsigned char *entry = first;
        int nextBlockIndex;
        do {
            unsigned char block = entry[4];
            nextBlockIndex = (signed char)entry[7];
            *chain++ = block;
            entry = (unsigned char *)slot + (12 + nextBlockIndex * 32);
        } while (nextBlockIndex >= 0);
    }
    return first;
}

void card_reset_directory(struct InputSlot *input)
{
    unsigned char *slot = (unsigned char *)input;
    unsigned char *entry = slot + 12, *end;
    unsigned char *dir;

    for (;;) {
        dir = slot;
        card_clear_directory_entry(entry);
        end = slot + 492;
        do {
            entry += 32;
        } while (0);
        if (entry == end)
            break;
        slot = dir;
    }
    memset(slot + 492, -1, 80);
}

void *card_allocate_file_chain(void *slotData, int blockCount)
{
    struct Slot {
        int header[3];
        struct CardDirEntry entries[15];
        int badSectors[20];
        signed char blockState[15], freeBlocks[15];
    } *slot = slotData;
    struct CardDirEntry *first = 0, *previousEntry = 0;
    signed char *freeBlockCursor = slot->freeBlocks;
    signed char *end = freeBlockCursor + blockCount;

    for (;;) {
        int blockIndex = *freeBlockCursor++;
        struct CardDirEntry *entry;
        int type;
        slot->blockState[blockIndex] = 0;
        entry = &slot->entries[blockIndex];
        entry->block = blockIndex + 1;
        if (previousEntry)
            previousEntry->nextBlockIndex = blockIndex;
        entry->nextBlockIndex = -1;
        type = freeBlockCursor < end;
        type ^= 0x53;
        if (!first) {
            first = entry;
            type = 0x51;
        }
        entry->type = type;
        previousEntry = entry;
        if (freeBlockCursor == end)
            return first;
    }
}

void card_clear_directory_entry(unsigned char *entry)
{
    memset(entry, 0, 32);
    entry[6] = 160;
    ((signed char *)entry)[7] = -1;
}

void card_decode_directory_sector(unsigned char *entry, int blockNumber, unsigned int *sectorBuffer)
{
    struct CardDirSector *data = (struct CardDirSector *)((unsigned char *)sectorBuffer);
    unsigned int fileSize = sectorBuffer[1];
    int nextBlockIndex = data->nextBlock;

    unsigned char entryType;

    *(unsigned int *)entry = fileSize;
    entryType = data->entryType;
    entry[4] = blockNumber;
    entry[6] = entryType;
    entry[5] = data->sectorFlag;
    entry[7] = nextBlockIndex;
    strcpy((char *)entry + 8, data->filename);
}

void card_encode_directory_sector(unsigned char *entry, void *sectorBuffer)
{
    extern int card_sector_checksum(void *);
    struct CardDirSector *data = (struct CardDirSector *)(sectorBuffer);
    int nextBlockIndex;
    unsigned char flag;

    memset(data, 0, 128);
    nextBlockIndex = (signed char)entry[7];
    data->fileSize = *(unsigned int *)entry;
    *(unsigned int *)data = entry[6];
    flag = entry[5];
    data->nextBlock = nextBlockIndex;
    data->sectorFlag = flag;
    strcpy(data->filename, (char *)entry + 8);
    data->checksum = card_sector_checksum(data);
}

void text_set_page(unsigned int page)
{
    applyTextStyle(&g_debug_text_context, page);
}

extern void applyFontStyle(void *, void *);

void text_set_font(void *font)
{
    applyFontStyle(&g_debug_text_context, font);
}

void text_noop(void)
{
}
