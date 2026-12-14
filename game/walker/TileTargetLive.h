#pragma once
#include "walker/RecordQueries.h"

/* Ring-search predicate of the walker target search (Pharaoh.exe 0x004EAE20). */
typedef struct TileTargetLive {
    void *userData;
    uint8_t (*isBoat)(void *,int32_t); /* 0x004EADA0 */
    const int16_t *walkerGrid; /* 0x00B350DC */
    const int32_t *walkerTypeStats; /* 0x007090D0, 56-byte entries */
    WalkerQueryRecord *walkers; /* 0x00BCD5F8 */
} TileTargetLive;
int32_t WalkerTileTargetLive(const TileTargetLive *c,int32_t gridOffset,int32_t selfId); /* 0x004EAE20 */
