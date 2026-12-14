#pragma once
#include "scenario/SavedChunks.h"
#include "runtime/ChunkIo.h"

/* Exact 181 native chunk shapes. Version/count destinations must bind the
 * corresponding ChunkIoContext members; chunk6 is 300 stored records.
 * Caller supplies both real migration tables, terminated by version zero. */
void SavedGameSchemaBind(ChunkDescriptor descriptors[SavedSceneChunks],
    void *const destinations[SavedSceneChunks],
    const ChunkMigrationRecord *messageMigrations,
    const ChunkMigrationRecord *eventMigrations);

/* The same 181 shapes as the native write table 0x005E09A0, whose records
 * carry the codec, the live chunk address and the element size and count.
 * The destinations are the loaded scene's, which is where the native data
 * pointers of that table live. */
struct ScenarioWriteChunkLive;
void SavedGameSchemaBindWrite(
    struct ScenarioWriteChunkLive *chunks,
    void *const destinations[SavedSceneChunks]);
