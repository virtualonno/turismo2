#include "race_course_objects.h"
#include "race_state_hooks.h"

struct Offsets { int base; int slots[8]; int a; int b; };

struct RaceTransformOrigin { int pad[11]; int radius, x, y, z; };
struct RaceTransformState {
    int sourceMatrix[8];
    int x, y, z;
    int reserved[19];
    int translation[3];
    char reserved2[22];
    short shift;
    int rotation[5];
};
extern void matrix3x3_shift_left(int *, struct RaceTransformState *, int);
void race_setup_sector_gte_transform(struct RaceTransformOrigin *origin, struct RaceTransformState *state)
{
    void *matrix = state->sourceMatrix;
    int stateX = state->x, originX = origin->x, stateY = state->y, originY = origin->y, stateZ = state->z, originZ = origin->z;
    int x = originX + stateX, y = originY + stateY, z = originZ + stateZ;
    int sectorRadius = origin->radius;
    long long distanceAndRadiusSquared = (long long)x*x;
    long long shiftThresholdSquared = (long long)1 << 50;
    int shift;
    int *rotationWords = state->rotation;
    
    int originAlignmentMask = -4194304;
    distanceAndRadiusSquared += (long long)y*y;
    distanceAndRadiusSquared += (long long)z*z;
    distanceAndRadiusSquared += (long long)sectorRadius*sectorRadius;

    for (shift = 0; distanceAndRadiusSquared < shiftThresholdSquared; shift++)
        shiftThresholdSquared >>= 2;
    if (shift) --shift;
    if (shift >= 2) shift = 2;
    state->shift = shift;
    matrix3x3_shift_left(rotationWords, matrix, shift);
    /* Load the GTE rotation matrix and rotate the offset in X,Z,Y order. */
    {
        volatile int *rotationSource = rotationWords;
        int evenRotationWord, oddRotationWord;
        evenRotationWord = rotationSource[0];
        oddRotationWord = rotationSource[1];
        __asm__ volatile ("ctc2 %0,$0" : : "r"(evenRotationWord));
        evenRotationWord = rotationSource[2];
        __asm__ volatile ("ctc2 %0,$1" : : "r"(oddRotationWord));
        oddRotationWord = rotationSource[3];
        __asm__ volatile ("ctc2 %0,$2" : : "r"(evenRotationWord));
        evenRotationWord = rotationSource[4];
        __asm__ volatile ("ctc2 %0,$3" : : "r"(oddRotationWord));
        __asm__ volatile ("ctc2 %0,$4" : : "r"(evenRotationWord));
    }
    x = (stateX + (originX & originAlignmentMask)) >> 10;
    y = (stateY + (originY & originAlignmentMask)) >> 10;
    z = (stateZ + (originZ & originAlignmentMask)) >> 10;
    __asm__ volatile (".set noreorder\n\tmtc2 %0,$9\n\t.set reorder" : : "r"(x));
    __asm__ volatile (".set noreorder\n\tmtc2 %0,$10\n\t.set reorder" : : "r"(z));
    __asm__ volatile (".set noreorder\n\tmtc2 %0,$11\n\t.set reorder" : : "r"(y));
    __asm__ volatile ("nop\n\tcop2 0x49e012");
    __asm__ volatile ("mfc2 %0,$25" : "=r"(x));
    __asm__ volatile ("mfc2 %0,$26" : "=r"(y));
    __asm__ volatile ("mfc2 %0,$27" : "=r"(z));
    __asm__ volatile ("ctc2 %0,$5" : : "r"(x));
    __asm__ volatile ("ctc2 %0,$6" : : "r"(y));
    __asm__ volatile ("ctc2 %0,$7" : : "r"(z));
    {
        int *translationOut = state->translation;
        translationOut[0] = x; translationOut[1] = y; translationOut[2] = z;
    }
}

static void race_relocate_node_offsets(struct Offsets *nodeOffsets, int relocationBase)
{
    int slotIndex = 0;
    int *slotOffsetPtr;

    nodeOffsets->base += relocationBase;
loop:
    if (slotIndex < 8) {
        slotOffsetPtr = (int *)(slotIndex * 4 + (int)nodeOffsets);
        slotOffsetPtr++;
        *slotOffsetPtr += relocationBase;
        slotIndex++;
        goto loop;
    }
    nodeOffsets->a += relocationBase;
    nodeOffsets->b += relocationBase;
}

static void race_node_ref98_relocation_noop(unsigned int referenceAddress, unsigned int relocationBase)
{
}

struct RaceNodeGrid {
    short pad[4];
    unsigned short counts[16];
    unsigned int cells[16];
};

static void race_relocate_node_grid(struct RaceNodeGrid *grid, unsigned int relocationBase)
{
    int cellIndex = 0;

    while (1) {
        int entryIndex, cellEntryCount;
        unsigned int *cellAddressPtr;
        if (cellIndex >= 16)
            break;
        cellAddressPtr = (unsigned int *)(cellIndex * 4 + (unsigned int)grid);
        cellAddressPtr += 10;
        cellEntryCount = grid->counts[cellIndex];
        entryIndex = 0;
        *cellAddressPtr += relocationBase;
        while (1) {
            if (entryIndex >= cellEntryCount)
                break;
            ((unsigned int *)grid->cells[cellIndex])[entryIndex] += relocationBase;
            entryIndex++;
        }
        cellIndex++;
    }
}

static void race_node_refa0_relocation_noop(unsigned int referenceAddress, unsigned int relocationBase)
{
}

static void race_relocate_node_refs(unsigned int nodeAddress, unsigned int relocationBase)
{
    struct RaceNodeRefs {
        char pad[148];
        unsigned int offsets;
        unsigned int dataRef98;
        unsigned int grid;
        unsigned int dataRefA0;
        struct Offsets inlineOffsets;
    } *node = (struct RaceNodeRefs *)nodeAddress;

    node->offsets += relocationBase;
    race_relocate_node_offsets((struct Offsets *)node->offsets, relocationBase);
    node->dataRef98 += relocationBase;
    race_node_ref98_relocation_noop(node->dataRef98, relocationBase);
    node->grid += relocationBase;
    race_relocate_node_grid((struct RaceNodeGrid *)node->grid, relocationBase);
    node->dataRefA0 += relocationBase;
    race_node_refa0_relocation_noop(node->dataRefA0, relocationBase);
    race_relocate_node_offsets(&node->inlineOffsets, relocationBase);
}

void race_relocate_course_node_table(unsigned int tableAddress, unsigned int relocationBase)
{
    struct RaceNodeLink {
        unsigned short linkedNodeIndices[2];
        unsigned int linkedNodeAddresses[2];
    };
    struct RaceNodeTable {
        int pad0;
        unsigned short count;
        short pad6;
        unsigned int dataRef;
        unsigned int nodes[1];
    };
    unsigned int *nodeAddressPtr;
    int nodeIndex = 0;

    ((struct RaceNodeTable *)tableAddress)->dataRef += relocationBase;
    while (1) {
        if (nodeIndex >= ((struct RaceNodeTable *)tableAddress)->count)
            break;
        nodeAddressPtr = (unsigned int *)(nodeIndex * 4 + tableAddress);
        nodeAddressPtr += 3;
        *nodeAddressPtr += relocationBase;
        nodeIndex++;
    }
    for (nodeIndex = 0; nodeIndex < ((struct RaceNodeTable *)tableAddress)->count; nodeIndex++) {
        struct RaceNodeTable *nodeTable = (struct RaceNodeTable *)tableAddress;
        ((struct RaceNodeLink *)nodeTable->nodes[nodeIndex])->linkedNodeAddresses[0] = nodeTable->nodes[((struct RaceNodeLink *)nodeTable->nodes[nodeIndex])->linkedNodeIndices[0]];
        ((struct RaceNodeLink *)nodeTable->nodes[nodeIndex])->linkedNodeAddresses[1] = nodeTable->nodes[((struct RaceNodeLink *)nodeTable->nodes[nodeIndex])->linkedNodeIndices[1]];
        race_relocate_node_refs(nodeTable->nodes[nodeIndex], relocationBase);
    }
}

void race_course_section_relocation_noop(unsigned int sectionAddress, unsigned int relocationBase)
{
}

extern void model_lod_square_distance_thresholds(void *data);
struct RaceModelLodEntry { unsigned int squaredThreshold, offset; };
struct RaceModelLodTable { unsigned int count; struct RaceModelLodEntry entries[1]; };

static void race_relocate_model_lod_table(struct RaceModelLodTable *lodTable, unsigned int relocationBase)
{
    unsigned int entryIndex;
    model_lod_square_distance_thresholds(lodTable);
    entryIndex = 0;
loop:
    if (entryIndex < lodTable->count) {
        unsigned int *modelOffsetPtr = (unsigned int *)(entryIndex * 8 + (unsigned long)lodTable);
        modelOffsetPtr += 2;
        *modelOffsetPtr += relocationBase;
        ++entryIndex;
        goto loop;
    }
}

void race_relocate_model_lod_directory(unsigned int *directory, unsigned int relocationBase)
{
    unsigned int tableIndex = 0;
    unsigned int *directoryCursor = directory;
loop:
    if (tableIndex < *directory) {
        unsigned int *lodTableAddressPtr = (unsigned int *)(tableIndex * 4 + (unsigned long)directory);
        ++lodTableAddressPtr;
        *lodTableAddressPtr += relocationBase;
        race_relocate_model_lod_table((struct RaceModelLodTable *)directoryCursor[1], relocationBase);
        ++directoryCursor;
        ++tableIndex;
        goto loop;
    }
}

void race_relocate_course_offset_directory(unsigned int *directory, unsigned int relocationBase)
{
    unsigned int tableIndex = 0;
    unsigned int *directoryCursor = directory;

    for (;;) {
        unsigned int *courseOffsetTableAddressPtr;

        if (tableIndex >= *directory)
            break;
        courseOffsetTableAddressPtr = (unsigned int *)(tableIndex * 4 + (unsigned long)directory);
        ++courseOffsetTableAddressPtr;
        *courseOffsetTableAddressPtr += relocationBase;
        race_relocate_course_offsets((void *)directoryCursor[1], relocationBase);
        ++directoryCursor;
        ++tableIndex;
    }
}
