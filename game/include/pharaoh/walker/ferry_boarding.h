#ifndef PHARAOH_WALKER_FERRY_BOARDING_H
#define PHARAOH_WALKER_FERRY_BOARDING_H

#include <stdint.h>

#include "pharaoh/core/ring_queue.h"
#include "pharaoh/building/type_queries.h"
#include "pharaoh/walker/record_queries.h"
#include "pharaoh/walker/tile_chain.h"

typedef struct PharaohFerryBoardingContext {
    PharaohWalkerQueryRecord *walkers;
    const PharaohBuildingTypeRecord *buildings;
    PharaohFerryQueueRecord *queues;      /* 0x00EAAF68, index building +0xCA */
    PharaohFerryPathRecord *paths;        /* 0x009784D8, index walker +0x11C */
    int16_t *slot_walkers;                /* 0x004B3250 */
    PharaohWalkerTileChainContext *tile_chain;
} PharaohFerryBoardingContext;

/* Complete typed C translation of Pharaoh.exe 0x004A36E0: the ferry walker takes
   up to `count` waiting passengers (action 7) from the building's queue. */
void pharaoh_ferry_board_passengers(PharaohFerryBoardingContext *c, int32_t ferry_walker_id,
    int32_t building_id, int32_t count);

#endif
