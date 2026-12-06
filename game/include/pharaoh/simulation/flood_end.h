#ifndef PHARAOH_SIMULATION_FLOOD_END_H
#define PHARAOH_SIMULATION_FLOOD_END_H

#include <stdint.h>

#include "pharaoh/map/terrain_queries.h"
#include "pharaoh/simulation/flood_build.h"
#include "pharaoh/simulation/flood_settings.h"
#include "pharaoh/walker/tile_chain.h"

typedef struct PharaohFloodEndContext {
    PharaohFloodWorld *world;                  /* 0x00D05720, thiscall receiver */
    PharaohWalkerQueryRecord *walkers;         /* 0x00BCD5F8 */
    const int8_t *flood_depth;                 /* 0x00ED4140, negative = flooded */
    const PharaohMapWaterSearch *water;        /* 0x004467A0 */
    PharaohWalkerTileChainContext *tile_chain; /* 0x004B5420/0x004B52F0 */
} PharaohFloodEndContext;

/* Complete typed C translations of Pharaoh.exe entries. */
void pharaoh_flood_move_walker_to_dry_tile(PharaohFloodEndContext *c, int32_t walker_id); /* 0x004BE4A0 */
void pharaoh_floods_end(PharaohFloodEndContext *c);                                          /* 0x004BE580 */

#endif
