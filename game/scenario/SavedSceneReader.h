#pragma once

#include "scenario/SavedSceneStorage.h"
#include "scenario/SavedRoutes.h"

typedef struct SavedSceneReaderInputs {
    ChunkIoContext io;
    CompressedChunkState compressed;
    /* Live graphics/style providers, established before scene initialization. */
    const SpriteImageRecordContext *routeImages;
    int32_t routeImageCount;
    const int32_t *pyramidStyle, *pyramidParts, *mastabaParts;
    const int32_t (*defaultResourcePrices)[2]; /* five pairs */
    CrtRandom *random; /* 0x00604950 */
    /* The route samples' heap: the game's operator new 0x00561A1D and free
       0x00561A2B, shared with the save path and the empire editor. NULL
       takes the chunk allocator of `io`. */
    void *routeUserData;
    ChunkAllocate routeAllocate;
    ChunkFree routeFree;
} SavedSceneReaderInputs;

/* One owner for the real 004D41E0 child graph. Scene payloads and external
 * file/heap/graphics providers remain borrowed. No original process pointers
 * or executable image are needed by this owner. */
typedef struct SavedSceneReader {
    SavedSceneStorage *scene;
    SavedGameIo io;
    SavedGameReadContext read;
    SavedGameReadOperations operations;
    SavedGameUpgradeBindings upgrades;
    SavedGameSpotBindings spots;
    SavedRouteBindings routes;
    HistoryMemory historyMemory;
    DynamicQueueSlot histories[10];
} SavedSceneReader;

/* Bind once to a freshly opened scene. Close this reader's child allocations
 * before closing/reusing that scene. Scratch and all input pointers must stay
 * live. The native decoder permits chunks up to 1,200,000 bytes; its scratch
 * buffer must accommodate the input supplied by the file provider. */
void SavedSceneReaderBind(SavedSceneReader *reader,
    SavedSceneStorage *scene,
    const SavedSceneReaderInputs *inputs);

/* Release route samples and histories through the same allocator that created
 * them. Does not release the borrowed scene, IO or codec scratch. */
void SavedSceneReaderClose(SavedSceneReader *reader);

/* Chunk record migrations of old saved games (ChunkMigration). */
void CityMessageUpgradeRecord(void *record, int32_t existed);  /* 0x004D0D40 */
void EventManagerUpgradeRecord(void *record, int32_t existed); /* 0x004D0C60 */
/* The walker record migration chain of descriptor table 0x005E0910, which
   no saved-game reader references: 0x80-byte records up to the 0x184-byte
   current layout. Each step calls the next one. */
void WalkerUpgradeRecordV6f(void *record, int32_t existed); /* 0x004D0A90 */
void WalkerUpgradeRecordV6d(void *record, int32_t existed); /* 0x004D0AB0 */
void WalkerUpgradeRecordV6a(void *record, int32_t existed); /* 0x004D0C10 */
void WalkerUpgradeRecordV66(void *record, int32_t existed); /* 0x004D0DE0 */
