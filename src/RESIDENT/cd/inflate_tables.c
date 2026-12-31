#include "inflate.h"

static int inflateBuildHuffmanTable(struct InflateState *state, unsigned *codeLengths, unsigned symbolCount, unsigned simpleSymbolCount,
                  unsigned short *baseValues, unsigned short *extraBits, struct InflateEntry **table,
                  int *rootBitsOut, int requestedRootBits)
{
    unsigned lengthCounts[17], offset[17], sortedSymbols[288]; /* past: pre-increment zeroing cursor starts one word before lengthCounts */
    struct InflateEntry *levelTables[16];
    struct InflateEntry entry;
    unsigned *p, *maxLengthCount, *end, *nextOffset, *symbolCursor;
    int scanLength;
    unsigned codeLength, maxCodeLength, symbolIndex, j, cumulativeCount, codesLeft, reversedCode, size, step, missingCodes;
    int minCodeLength, tableLevel, prefixBits, rootBits;
    int y;
    struct InflateEntry *currentTable;

    *rootBitsOut = requestedRootBits;
    p = lengthCounts - 1; /* past: original pre-increment zeroing loop writes *++p starting at lengthCounts[0] */
    end = lengthCounts + 16;
    do { *++p = 0; } while (p != end);

    p = codeLengths; end = codeLengths + symbolCount; do { ++lengthCounts[*p++]; } while (p != end);
    if (lengthCounts[0] == symbolCount) { *table = 0; *rootBitsOut = 0; return 0; }
    rootBits = *rootBitsOut;
    for (scanLength = 1, p = lengthCounts + 1; scanLength <= 16; ++scanLength, ++p) if (*p) { minCodeLength = scanLength; break; }
    minCodeLength = scanLength;
    if (rootBits < minCodeLength) rootBits = minCodeLength;
    for (scanLength = 16, p = lengthCounts + 16; scanLength; --scanLength, --p) if (*p) break;
    maxCodeLength = scanLength;
    if (rootBits > (int)maxCodeLength) rootBits = maxCodeLength;
    *rootBitsOut = rootBits;
    maxLengthCount = lengthCounts + maxCodeLength;
    for (p = lengthCounts + minCodeLength, y = 1 << minCodeLength; p != maxLengthCount; ++p, y <<= 1) y -= *p;
    y -= *p;
    *p += y;
    missingCodes = y;

    offset[0] = 0; offset[1] = 0;
    nextOffset = offset + 2;
    {
        unsigned *countCursor = lengthCounts + 1; unsigned *countLimit = lengthCounts + maxCodeLength;
        for (cumulativeCount = 0; countCursor != countLimit;) *nextOffset++ = cumulativeCount += *countCursor++;
    }
    {
        unsigned *lengthsEnd = codeLengths + symbolCount;
        for (symbolIndex = 0; codeLengths != lengthsEnd; ++symbolIndex) { j = *codeLengths++; if (j) sortedSymbols[offset[j]++] = symbolIndex; }
    }
    tableLevel = -1;
    offset[0] = reversedCode = 0;
    symbolCursor = sortedSymbols;
    levelTables[0] = currentTable = 0;
    prefixBits = -rootBits;
    size = 0;
    for (codeLength = minCodeLength; codeLength <= maxCodeLength; ++codeLength) {
        codesLeft = lengthCounts[codeLength];
        while (codesLeft--) {
            while (codeLength > prefixBits + rootBits) {
                ++tableLevel; prefixBits += rootBits;
                size = maxCodeLength - prefixBits;
                if (size > rootBits) size = rootBits;
                j = codeLength - prefixBits;
                step = 1 << j;
                if (step > codesLeft + 1) {
                    unsigned *longerLengthCounts = lengthCounts + codeLength;
                    step -= codesLeft + 1;
                    while (++j < size) {
                        if ((step <<= 1) <= *++longerLengthCounts) break;
                        step -= *longerLengthCounts;
                    }
                }
                size = 1 << j;
                currentTable = state->pool; state->pool = currentTable + size + 1;
                *table = currentTable + 1; table = &currentTable->next; *table = 0;
                levelTables[tableLevel] = ++currentTable;
                if (tableLevel) {
                    offset[tableLevel] = reversedCode;
                    entry.bits = rootBits; entry.op = 16 + j; entry.value = 0; entry.next = currentTable;
                    j = reversedCode >> (prefixBits - rootBits);
                    levelTables[tableLevel - 1][j] = entry;
                }
            }
            entry.bits = codeLength - prefixBits;
            if (symbolCursor >= sortedSymbols + symbolCount) entry.op = 99;
            else if (*symbolCursor < simpleSymbolCount) {
                entry.op = *symbolCursor < 256 ? 16 : 15; entry.value = *symbolCursor++;
            } else {
                entry.op = extraBits[*symbolCursor - simpleSymbolCount]; entry.value = baseValues[*symbolCursor++ - simpleSymbolCount];
            }
            step = 1 << (codeLength - prefixBits);
            for (j = reversedCode >> prefixBits; j < size; j += step) currentTable[j] = entry;
            for (j = 1 << (codeLength - 1); reversedCode & j; j >>= 1) reversedCode ^= j;
            reversedCode ^= j;
            while ((reversedCode & ((1U << prefixBits) - 1)) != offset[tableLevel]) { --tableLevel; prefixBits -= rootBits; }
        }
    }
    return missingCodes && maxCodeLength != 1;
}

static void inflateDecodeHuffmanBlock(struct InflateState *state)
{
    unsigned char *out = state->output, *out_end = state->output_end;
    unsigned short *in = state->input, *in_end = state->input_end;
    unsigned bits = state->bits, extra;
    int remainingBits = state->remaining;
    unsigned literalMask = state->lit_mask, distanceMask = state->dist_mask;
    struct InflateEntry *literalTable = state->literal, *distanceTable = state->distance, *decodeEntry;
    unsigned i, lookupBits, matchDistance, matchByte;
    unsigned op, literalOrLength;
    unsigned char *p, *matchEnd;
    unsigned one, endOfBlockOp, literalOp, firstSubtableOp;
    literalMask = (1U << literalMask) - 1;
    distanceMask = (1U << distanceMask) - 1;
    state->lit_mask = literalMask;
    state->dist_mask = distanceMask;
    one = 1; endOfBlockOp = 15; literalOp = 16; firstSubtableOp = 17;
#define SYNC(call) { \
    state->input = in; state->input_end = in_end; state->bits = bits; state->remaining = remainingBits; \
    state->output = out; state->output_end = out_end; state->extra = extra; state = state->call(state); one = 1; endOfBlockOp = 15; literalOp = 16; firstSubtableOp = 17; \
    in = state->input; in_end = state->input_end; bits = state->bits; remainingBits = state->remaining; \
    out = state->output; out_end = state->output_end; extra = state->extra; \
    literalTable = state->literal; distanceTable = state->distance; literalMask = state->lit_mask; distanceMask = state->dist_mask; }
#define DROP(k) { remainingBits -= (k); bits >>= (k); if (remainingBits < 0) { remainingBits += 16; \
    if (in == in_end) SYNC(refill); bits |= (unsigned)*in++ << remainingBits; } }
#define LOOKUP(table, mask) { i = mask & bits; decodeEntry = table; for (;;) { \
    decodeEntry += i; lookupBits = decodeEntry->bits; op = decodeEntry->op; DROP(lookupBits); lookupBits = op - 16; if (op < firstSubtableOp) break; \
    decodeEntry = decodeEntry->next; i = ((one << lookupBits) - 1) & bits; } }
    for (;;) {
        LOOKUP(literalTable, literalMask);
        literalOrLength = decodeEntry->value;
        i = one << op;
        if (op == literalOp) {
            if (out == out_end) SYNC(flush);
            *out++ = literalOrLength;
        } else {
            if (op == endOfBlockOp) break;
            literalOrLength += (i - 1) & bits; DROP(op);
            LOOKUP(distanceTable, distanceMask);
            matchDistance = decodeEntry->value;
            extra = bits & ((one << op) - 1); DROP(op);
            matchDistance += extra;
            p = out - matchDistance;
            matchEnd = p + literalOrLength;
            do { matchByte = *p++; if (out == out_end) SYNC(flush); *out++ = matchByte; } while (p != matchEnd);
        }
    }
    state->output = out; state->output_end = out_end;
    state->input = in; state->input_end = in_end; state->bits = bits; state->remaining = remainingBits;
#undef LOOKUP
#undef DROP
#undef SYNC
}

static unsigned short inflateLengthBases[], inflateLengthExtraBits[], inflateDistanceBases[], inflateDistanceExtraBits[];
static unsigned char inflateCodeLengthOrder[20];
void inflateGzipStream(struct InflateState *state)
{
    unsigned char *out = state->output, *outputEnd = state->output_end;
    unsigned short *in = state->input, *inputEnd = state->input_end;
    unsigned bits = 0, extra;
    int remainingBits = -16, i, gzipFlags;
    unsigned dynamicCodeLengths[316], fixedLiteralLengths[288], fixedDistanceLengths[30];
    struct InflateEntry *table;
    int finalBlock;
    unsigned codeLengthMask;
    int total, distanceCodeCount, literalLengthCodeCount, codeLengthCodeCount, previousCodeLength, repeatCount, value;
    struct InflateEntry *codeLengthEntry;
#define SAVE() { state->input=in; state->input_end=inputEnd; state->bits=bits; state->remaining=remainingBits; state->output=out; state->output_end=outputEnd; }
#define LOAD() { in=state->input; inputEnd=state->input_end; bits=state->bits; remainingBits=state->remaining; out=state->output; outputEnd=state->output_end; }
#define SYNC(cb) do { SAVE(); state->extra=extra; state=state->cb(state); LOAD(); extra=state->extra; } while (0)
#define REFILL() { if (remainingBits < 0) { remainingBits += 16; if (in == inputEnd) SYNC(refill); bits |= (unsigned)*in++ << remainingBits; } }
#define DROP(n) { unsigned k=(n); remainingBits -= k; bits >>= k; REFILL(); }
#define GET(n) { extra=bits & ((1U << (n))-1); DROP(n); }
    if ((unsigned long)in & 1) {
        bits = *(unsigned char *)in;
        remainingBits = -8;
        in = (unsigned short *)((unsigned char *)in + 1);
    }
    REFILL();
    GET(8); GET(8); GET(8); GET(8); gzipFlags=extra;
    for (i=6;i--;) GET(8);
    if (gzipFlags & 8) do { GET(8); } while (extra);
    do {
        GET(1); finalBlock=extra;
        GET(2); i=extra;
        if (state->poll) SYNC(poll);
        if (i == 2) {
            int lengthIndex;
            GET(5); literalLengthCodeCount=extra+257;
            GET(5); distanceCodeCount=extra+1;
            GET(4); codeLengthCodeCount=extra+4;
            state->pool=state->pool_start;
            for (lengthIndex=0;lengthIndex<codeLengthCodeCount;++lengthIndex) { unsigned *codeLengthSlot = &dynamicCodeLengths[inflateCodeLengthOrder[lengthIndex]]; GET(3); *codeLengthSlot=extra; }
            for (;lengthIndex<19;++lengthIndex) dynamicCodeLengths[inflateCodeLengthOrder[lengthIndex]]=0;
            inflateBuildHuffmanTable(state,dynamicCodeLengths,19,19,0,0,&state->literal,&state->lit_mask,7);
            if (state->poll) SYNC(poll);
            total=literalLengthCodeCount+distanceCodeCount; codeLengthMask=(1U << state->lit_mask)-1; table=state->literal;
            previousCodeLength=0;
            for (lengthIndex=0;lengthIndex<total;) {
                codeLengthEntry=table+(bits & codeLengthMask); value=codeLengthEntry->bits; DROP(value); value=codeLengthEntry->value;
                if (value<16) dynamicCodeLengths[lengthIndex++]=previousCodeLength=value;
                else if (value==16) { GET(2); repeatCount=extra+3; while (repeatCount--) dynamicCodeLengths[lengthIndex++]=previousCodeLength; }
                else if (value==17) { GET(3); repeatCount=extra+3; while (repeatCount--) dynamicCodeLengths[lengthIndex++]=0; previousCodeLength=0; }
                else { GET(7); repeatCount=extra+11; while (repeatCount--) dynamicCodeLengths[lengthIndex++]=0; previousCodeLength=0; }
            }
            if (state->poll) SYNC(poll);
            state->pool=state->pool_start;
            inflateBuildHuffmanTable(state,dynamicCodeLengths,literalLengthCodeCount,257,inflateLengthBases,inflateLengthExtraBits,&state->literal,&state->lit_mask,9);
            if (state->poll) SYNC(poll);
            inflateBuildHuffmanTable(state,dynamicCodeLengths+literalLengthCodeCount,distanceCodeCount,0,inflateDistanceBases,inflateDistanceExtraBits,&state->distance,&state->dist_mask,6);
        } else if (i==0) {
            DROP(remainingBits & 7); GET(16); total=extra; GET(16);
            while (total--) { if (out==outputEnd) SYNC(flush); GET(8); *out++=extra; }
            continue;
        } else if (i==1) {
            state->pool=state->pool_start;
            for (i=143;i>=0;--i) fixedLiteralLengths[i]=8;
            for (i=144;i<256;++i) fixedLiteralLengths[i]=9;
            for (;i<280;++i) fixedLiteralLengths[i]=7;
            for (;i<288;++i) fixedLiteralLengths[i]=8;
            for (i=0;i<30;++i) fixedDistanceLengths[i]=5;
            inflateBuildHuffmanTable(state,fixedLiteralLengths,288,257,inflateLengthBases,inflateLengthExtraBits,&state->literal,&state->lit_mask,7);
            inflateBuildHuffmanTable(state,fixedDistanceLengths,30,0,inflateDistanceBases,inflateDistanceExtraBits,&state->distance,&state->dist_mask,5);
        } else continue;
        if (state->poll) SYNC(poll);
        state->output = out; state->output_end = outputEnd;
        state->input = in; state->input_end = inputEnd; state->bits = bits; state->remaining = remainingBits;
        inflateDecodeHuffmanBlock(state);
        out = state->output; outputEnd = state->output_end;
        in = state->input; inputEnd = state->input_end; bits = state->bits; remainingBits = state->remaining;
    } while (!finalBlock);
#undef GET
#undef DROP
#undef REFILL
#undef SYNC
#undef LOAD
#undef SAVE
}
static unsigned short inflateLengthBases[32] = {
    3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23, 27, 31, 35, 43, 51,
    59, 67, 83, 99, 115, 131, 163, 195, 227, 258, 0, 0, 0,
};
static unsigned short inflateLengthExtraBits[32] = {
    0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4,
    5, 5, 5, 5, 0, 99, 99, 0,
};
static unsigned short inflateDistanceBases[30] = {
    1, 2, 3, 4, 5, 7, 9, 13, 17, 25, 33, 49, 65,
    97, 129, 193, 257, 385, 513, 769, 1025, 1537, 2049, 3073, 4097, 6145,
    8193, 12289, 16385, 24577,
};
static unsigned short inflateDistanceExtraBits[30] = {
    0, 0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8, 9, 9, 10, 10,
    11, 11, 12, 12, 13, 13,
};
static unsigned char inflateCodeLengthOrder[20] = {
    0x10, 0x11, 0x12, 0x00, 0x08, 0x07, 0x09, 0x06, 0x0a, 0x05, 0x0b, 0x04, 0x0c, 0x03, 0x0d, 0x02,
    0x0e, 0x01, 0x0f, 0x00,
};
