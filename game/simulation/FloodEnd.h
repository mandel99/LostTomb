#pragma once

#include <stdint.h>

#include "map/TerrainQueries.h"
#include "simulation/FloodBuild.h"
#include "simulation/FloodSettings.h"
#include "walker/TileChain.h"

typedef struct FloodEndContext {
    FloodWorld *world;                  /* 0x00D05720, thiscall receiver */
    WalkerQueryRecord *walkers;         /* 0x00BCD5F8 */
    const int8_t *floodDepth;                 /* 0x00ED4140, negative = flooded */
    const MapWaterSearch *water;        /* 0x004467A0 */
    WalkerTileChainContext *tileChain; /* 0x004B5420/0x004B52F0 */
} FloodEndContext;

/* Complete typed C translations of Pharaoh.exe entries. */
void FloodMoveWalkerToDryTile(FloodEndContext *c, int32_t walkerId); /* 0x004BE4A0 */
void FloodsEnd(FloodEndContext *c);                                          /* 0x004BE580 */
