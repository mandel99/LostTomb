#pragma once

#include <stdint.h>

#include "core/RingQueue.h"
#include "building/TypeQueries.h"
#include "walker/RecordQueries.h"
#include "walker/TileChain.h"

typedef struct FerryBoardingContext {
    WalkerQueryRecord *walkers;
    const BuildingTypeRecord *buildings;
    FerryQueueRecord *queues;      /* 0x00EAAF68, index building +0xCA */
    FerryPathRecord *paths;        /* 0x009784D8, index walker +0x11C */
    int16_t *slotWalkers;                /* 0x004B3250 */
    WalkerTileChainContext *tileChain;
} FerryBoardingContext;

/* Complete typed C translation of Pharaoh.exe 0x004A36E0: the ferry walker takes
   up to `count` waiting passengers (action 7) from the building's queue. */
void FerryBoardPassengers(FerryBoardingContext *c, int32_t ferryWalkerId,
    int32_t buildingId, int32_t count);
