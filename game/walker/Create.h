#pragma once

#include <stdint.h>

#include "commerce/TraderRecords.h"
#include "core/CrtRandom.h"
#include "core/RingQueue.h"
#include "walker/RecordQueries.h"
#include "walker/TileChain.h"
#include "military/FormationRecord.h"

struct ScenarioInvasionResetContext;

typedef struct WalkerCreateContext {
    WalkerRecord *walkers; /* 0x00BCD5F8 */
    const FerryQueueRecord *ferryQueues; /* 0x00EAAF68 */
    const GroupChildrenRecord *groupChildren; /* 0x009784D8 */
    const FormationRecord *formations; /* 0x00BCB9C8 */
    WalkerNameCounters *nameCounters; /* 0x00D05640 */
    CrtRandom *random; /* 0x00604950 */
    WalkerTileChainContext *tileChain;
    TraderRecord *traderRecords; /* 0x0077AF00 */
    int32_t *nextTraderRecord; /* 0x0077AEFC */
    int32_t *createdSequence; /* 0x00D056FC */
    int32_t *highestWalkerId; /* 0x00BCD5F0 */
    /* Native additive grid value read from DAT_00BCA2D8. */
    int32_t tileGridBaseOffset; /* 0x00BCA2D8 */
} WalkerCreateContext;

typedef struct WalkerReservedInitContext {
    WalkerCreateContext *walkerCreate;
    struct ScenarioInvasionResetContext *invasionReset;
    /* Cleared with the walker records; the original never reads it. */
    int32_t *clearedCounter; /* 0x00BCD5F4 */
} WalkerReservedInitContext;

/* Complete typed C translation of Pharaoh.exe 0x004B4800. */
int32_t WalkerCreate(WalkerCreateContext *context,
    uint8_t owner, int32_t type, int32_t x, int32_t y, int8_t direction);

/* Complete typed C translation of Pharaoh.exe 0x004BB090. */
void WalkerReservedInitialize(
    WalkerReservedInitContext *context);
