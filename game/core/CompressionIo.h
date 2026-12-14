#pragma once

#include <stdint.h>

#include "core/PkExplode.h"

typedef struct CodecBuffer {
    uint8_t *data;
    uint32_t position;
    uint32_t capacity;
} CodecBuffer;

typedef void (*CodecError)(void *userData, const char *message);

typedef struct CodecContext {
    CodecBuffer encodeInput;
    CodecBuffer encoded;
    CodecBuffer decoded;
    uint32_t mode;
    uint32_t crc;
    uint32_t encodedSize;
    uint32_t error;
    const uint32_t *crcTable;
    CodecError reportError;
    void *errorUserData;
} CodecContext;

uint32_t CodecRead(void *output, const uint32_t *requested,
    void *userData);
void CodecWrite(const void *data, const uint32_t *length,
    void *userData);

typedef int32_t (*CompressedChunkReadContext)(void *userData,
    uint32_t file, void *destination, uint32_t byteCount);

typedef int32_t (*CompressedChunkWriteContext)(void *userData,
    uint32_t file, const void *source, uint32_t byteCount);

typedef struct CompressedChunkState {
    uint8_t *scratchInput;
    uint8_t *scratch;
    int32_t chunkHeader;
    uint32_t requestedBytes;
    uint32_t checksum;
    CompressedChunkReadContext read;
    void *readUserData;
    const PkExplodeTables *explodeTables;
    const uint32_t *crcTable;
    PkExplodeError reportError;
    void *errorUserData;
    CompressedChunkWriteContext write;
    void *writeUserData;
    const uint32_t *compressionMode;
    const uint32_t *compressionDictionary;
} CompressedChunkState;

uint32_t CompressedChunkRead(CompressedChunkState *state,
    uint32_t file, void *output, uint32_t byteCount);

/* Whole0055BF10. Output capacity equals input size, as in Native.
 * Mode/dictionary are the live0126519C/00603650 inputs; CRC and logger
 * are the same real C dependencies used by the decoder callbacks. */
uint32_t PkCompress(uint32_t *checksum, uint32_t *encodedSize,
    const void *input, void *output, uint32_t size,
    const uint32_t *mode, const uint32_t *dictionary,
    const uint32_t crcTable[256], CodecError reportError,
    void *errorUserData);

/* Whole0055BC50. Signed upper limit, raw fallback and ignored write results
 * are intentional. Scratch/header/checksum retain the shared Native state. */
uint32_t CompressedChunkWrite(CompressedChunkState *state,
    uint32_t file, const void *input, int32_t byteCount);
