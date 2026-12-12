#ifndef PHARAOH_MAP_TERRAIN_FLAGS_H
#define PHARAOH_MAP_TERRAIN_FLAGS_H

/* Bits of the terrain grid word (0x00AF598C, one DWORD per tile) whose
   meaning the native code that sets or consumes them fixes: rock tiles
   that monument clearing restores, water the ships require, the bit the
   construction publishes with every building, the road, canal, wall and
   gatehouse bits of their placement and image tables, and the floodplain,
   marshland and deep-water bits whose image updaters read them. Other bits
   stay raw until their native owner is identified. */
typedef enum PharaohTerrainFlag {
    TerrainFlagRock = 0x2,
    TerrainFlagWater = 0x4,
    TerrainFlagBuilding = 0x8,
    TerrainFlagRoad = 0x40,
    TerrainFlagCanal = 0x100,
    TerrainFlagWall = 0x4000,
    TerrainFlagGatehouse = 0x8000,
    TerrainFlagFloodplain = 0x10000,
    TerrainFlagMarshland = 0x40000,
    TerrainFlagDeepWater = 0x4000000
} PharaohTerrainFlag;

#endif
