#pragma once

#include <stdint.h>
#include <stddef.h>

typedef uint32_t (*PkReadFunction)(
    uint8_t *buffer, uint32_t *size, void *userData);
typedef void (*PkWriteFunction)(
    uint8_t *buffer, uint32_t *size, void *userData);

typedef struct PkImplodeState {
    uint32_t distance;
    uint32_t outputBytes;
    uint32_t outputBits;
    uint32_t dictionaryBits;
    uint32_t dictionaryMask;
    uint32_t compressionType;
    uint32_t dictionaryBytes;
    uint8_t distanceBits[64];
    uint8_t distanceCodes[64];
    uint8_t characterBits[774];
    uint16_t characterCodes[774];
    uint16_t reserved09ae;
    void *userData;
    PkReadFunction read;
    PkWriteFunction write;
    int16_t matchNext[516];
    uint32_t reserved0dc4;
    uint16_t hashToIndex[2304];
    uint16_t hashToIndexEnd;
    uint8_t output[2050];
    uint8_t work[0x2204];
    uint16_t hashOffsets[0x2204];
} PkImplodeState;

uint32_t CompressionCrcUpdate(
    const uint8_t *input, const uint32_t *length, const uint32_t *state,
    const uint32_t table[256]);
void DecompressionBuildDecodeTable(
    int32_t count, const uint8_t *lengths, const uint8_t *starts,
    uint8_t table[256]);

void CompressionFillBytes(
    uint32_t *destination, uint8_t value, uint32_t byteCount);
void CompressionBuildPairIndex(
    PkImplodeState *state, const uint8_t *begin, const uint8_t *end);
int32_t CompressionFindLongestMatch(
    PkImplodeState *state, const uint8_t *current);
void CompressionFlushFullOutput(PkImplodeState *state);

/* Native32-bit compression state. Pair indexing borrows a nonempty range
 * inside work with a readable lookahead byte at end. Matching requires the
 * genuine sorted offsets, dictionary size and Native lookahead capacity.
 * The write procedure is an actual relocated C callback. */
_Static_assert(sizeof(void *)!=4 ||
    offsetof(PkImplodeState,userData)==0x9b0,"Native PK user");
_Static_assert(sizeof(void *)!=4 ||
    offsetof(PkImplodeState,write)==0x9b8,"Native PK writer");
_Static_assert(sizeof(void *)!=4 ||
    offsetof(PkImplodeState,matchNext)==0x9bc,"Native PK prefix");
_Static_assert(sizeof(void *)!=4 ||
    offsetof(PkImplodeState,hashToIndex)==0xdc8,"Native PK buckets");
_Static_assert(sizeof(void *)!=4 ||
    offsetof(PkImplodeState,output)==0x1fca,"Native PK output");
_Static_assert(sizeof(void *)!=4 ||
    offsetof(PkImplodeState,work)==0x27cc,"Native PK work");
_Static_assert(sizeof(void *)!=4 ||
    offsetof(PkImplodeState,hashOffsets)==0x49d0,"Native PK offsets");
_Static_assert(sizeof(void *)!=4 || sizeof(PkImplodeState)==0x8dd8,
    "Native PK allocation");
