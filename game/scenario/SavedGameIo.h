#pragma once
#include "scenario/SavedChunks.h"
#include "scenario/SavedGameStateRead.h"
#include "scenario/SavedGameSchema.h"
#include "core/CompressionIo.h"

typedef struct SavedGameIo {
    ChunkIoContext chunks;
    ChunkIoContext external;
    ChunkDescriptor schema[SavedSceneChunks], stored[300];
    CompressedChunkState compressed;
} SavedGameIo;

/* The181 destinations are live scene buffers. Header chunks4/5/6 are bound
 * to the reader's own version, schema flag and stored descriptor table.
 * Serialized destination pointers are never used as scene buffer addresses. */
void SavedGameIoBind(SavedGameIo *io,
    SavedGameReadContext *read,void *const destinations[SavedSceneChunks],
    const ChunkMigrationRecord *messages,
    const ChunkMigrationRecord *events,
    const ChunkIoContext *external,
    const CompressedChunkState *compressed);
