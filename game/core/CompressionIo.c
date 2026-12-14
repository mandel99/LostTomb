#include "core/CompressionIo.h"
#include "core/CompressionTables.h"

#include <string.h>

static const char OUT_OF_BUFFER[] = "ERR:COMP2 Out of buffer space.";
static const char CORRUPT_BUFFER[] = "ERR:COMP1 Corrupt.";

/* Complete typed callback translation of Pharaoh.exe 0x0055BDB0. */
uint32_t CodecRead(void *output, const uint32_t *requested,
    void *userData)
{
    CodecContext *context = userData;
    CodecBuffer *source;
    uint32_t copied;
    if (context->error == 1) return 0;
    source = context->mode == 1 ? &context->encodeInput : &context->encoded;
    copied = source->position >= source->capacity ? 0 :
        source->capacity - source->position;
    if (copied > *requested) copied = *requested;
    if (copied != 0)
        memcpy(output, source->data + source->position, copied);
    source->position += copied;
    if (context->mode == 1)
        context->crc = CompressionCrcUpdate(output, &copied,
            &context->crc, context->crcTable);
    return copied;
}

/* Complete typed callback translation of Pharaoh.exe 0x0055BE50. */
void CodecWrite(const void *data, const uint32_t *length,
    void *userData)
{
    CodecContext *context = userData;
    CodecBuffer *target;
    if (context->error == 1) return;
    if (context->mode == 1) {
        context->encodedSize += *length;
        target = &context->encoded;
    } else {
        target = &context->decoded;
    }
    if (target->position >= target->capacity) {
        context->reportError(context->errorUserData, OUT_OF_BUFFER);
        context->error = 1;
        return;
    }
    if (target->capacity - target->position < *length) {
        context->reportError(context->errorUserData, CORRUPT_BUFFER);
        context->error = 1;
        return;
    }
    memcpy(target->data + target->position, data, *length);
    target->position += *length;
    if (context->mode == 2)
        context->crc = CompressionCrcUpdate(data, length,
            &context->crc, context->crcTable);
}

/* Complete typed translation of Pharaoh.exe 0x0055BCF0. The native globals
 * holding the scratch pointer, header, requested size and CRC are explicit
 * state. As in the executable, any nonzero low-level read result is accepted. */
uint32_t CompressedChunkRead(CompressedChunkState *state,
    uint32_t file, void *output, uint32_t byteCount)
{
    int32_t result;

    state->scratch = state->scratchInput;
    if ((int32_t)byteCount > 1200000) return 0;
    state->requestedBytes = byteCount;

    result = state->read(state->readUserData, file,
        &state->chunkHeader, sizeof(state->chunkHeader));
    if (result == 0) return 0;

    if ((uint32_t)state->chunkHeader == UINT32_C(0x80000000)) {
        result = state->read(state->readUserData, file, output, byteCount);
        if (result == 0) return 0;
    } else if (state->chunkHeader == 0) {
        memset(output, 0, byteCount);
    } else {
        result = state->read(state->readUserData, file, state->scratch,
            (uint32_t)state->chunkHeader);
        if (result == 0) return 0;
        if (PkDecompress(&state->checksum, state->scratch,
                (uint32_t)state->chunkHeader, output, byteCount,
                state->explodeTables, state->crcTable,
                state->reportError, state->errorUserData) == 0)
            return 0;
    }
    return 1;
}

/* Whole0055BC50, reused from src/Unit02639.c and the old mixed/src unit. */
uint32_t CompressedChunkWrite(CompressedChunkState *state,
    uint32_t file, const void *input, int32_t byteCount)
{
    state->scratch = state->scratchInput;
    if (byteCount > 1200000) return 0;
    state->requestedBytes = (uint32_t)byteCount;
    if (PkCompress(&state->checksum,
            (uint32_t *)(void *)&state->chunkHeader, input,
            state->scratchInput, (uint32_t)byteCount,
            state->compressionMode, state->compressionDictionary,
            state->crcTable, state->reportError, state->errorUserData)) {
        (void)state->write(state->writeUserData, file,
            &state->chunkHeader, sizeof(state->chunkHeader));
        (void)state->write(state->writeUserData, file, state->scratch,
            (uint32_t)state->chunkHeader);
    } else {
        state->chunkHeader = INT32_MIN;
        (void)state->write(state->writeUserData, file,
            &state->chunkHeader, sizeof(state->chunkHeader));
        (void)state->write(state->writeUserData, file, input,
            (uint32_t)byteCount);
    }
    return 1;
}
