#ifndef PHARAOH_MAP_TERRAIN_FLAGS_H
#define PHARAOH_MAP_TERRAIN_FLAGS_H

#include <stdint.h>

/* Bits of the terrain grid word (0x00AF598C, one DWORD per tile) whose
   meaning the native code that sets or consumes them fixes: rock tiles
   that monument clearing restores, water the ships require, the bit the
   construction publishes with every building, the road, canal, wall and
   gatehouse bits of their placement and image tables, and the floodplain,
   marshland and deep-water bits whose image updaters read them, the tree
   and meadow bits the vegetation image setters toggle, the rubble bit a
   burnt-down tile keeps, the groundwater bit the moisture rebuild sets
   (overlay help 66:1 "groundwater supply for wells") and the well access
   bit a well marks within two tiles (66:3 "basic drinking water access"). Other bits stay raw until their native owner is
   identified. */
typedef enum PharaohTerrainFlag {
    TerrainFlagTree = 0x1,
    TerrainFlagRock = 0x2,
    TerrainFlagWater = 0x4,
    TerrainFlagBuilding = 0x8,
    TerrainFlagRoad = 0x40,
    TerrainFlagGroundwater = 0x80,
    TerrainFlagCanal = 0x100,
    TerrainFlagMeadow = 0x800,
    TerrainFlagRubble = 0x1000,
    TerrainFlagWellAccess = 0x2000,
    TerrainFlagWall = 0x4000,
    TerrainFlagGatehouse = 0x8000,
    TerrainFlagFloodplain = 0x10000,
    TerrainFlagMarshland = 0x40000,
    TerrainFlagDeepWater = 0x4000000
} PharaohTerrainFlag;

/* Masks the native code tests as one constant, as unsigned words like the
   native immediates. The combinations of named bits: */
#define TerrainMaskTreeRock ((uint32_t)(TerrainFlagTree|TerrainFlagRock))
#define TerrainMaskWaterBuilding ((uint32_t)(TerrainFlagWater|TerrainFlagBuilding))
#define TerrainMaskBuildingRoad ((uint32_t)(TerrainFlagBuilding|TerrainFlagRoad))
#define TerrainMaskWaterRoad ((uint32_t)(TerrainFlagWater|TerrainFlagRoad))
#define TerrainMaskRoadCanal ((uint32_t)(TerrainFlagRoad|TerrainFlagCanal))
#define TerrainMaskCanalWall ((uint32_t)(TerrainFlagCanal|TerrainFlagWall))
#define TerrainMaskRoadCanalWall ((uint32_t)(TerrainFlagRoad|TerrainFlagCanal|TerrainFlagWall))
#define TerrainMaskWallGatehouse ((uint32_t)(TerrainFlagWall|TerrainFlagGatehouse))
#define TerrainMaskTreeWallGatehouse ((uint32_t)(TerrainFlagTree|TerrainFlagWall|TerrainFlagGatehouse))
#define TerrainMaskBuildingCanalWallGatehouse     ((uint32_t)(TerrainFlagBuilding|TerrainFlagCanal|TerrainFlagWall|TerrainFlagGatehouse))
#define TerrainMaskWaterFloodplain ((uint32_t)(TerrainFlagWater|TerrainFlagFloodplain))
#define TerrainMaskWaterMarshland ((uint32_t)(TerrainFlagWater|TerrainFlagMarshland))
#define TerrainMaskRoadDeepWater ((uint32_t)(TerrainFlagRoad|TerrainFlagDeepWater))
#define TerrainMaskGroundwaterWellAccess ((uint32_t)(TerrainFlagGroundwater|TerrainFlagWellAccess))
/* Masks named by their native consumers. NotClear is every bit except the
   floodplain, the meadow, the groundwater, the well access and the still
   unnamed 0x1000000 and 0x10000000: a tile with none of them takes a building (construction
   footprint, building ghost, tile adjacency). KeptOnClear holds the bits a
   tile keeps when its building burns down or is removed. */
#define TerrainMaskNotClear 0xeefed77fu
#define TerrainMaskNotClearOrFloodplain (TerrainMaskNotClear|(uint32_t)TerrainFlagFloodplain)
#define TerrainMaskPlacementBlocked 0xfeffd76fu
#define TerrainMaskKeptOnClear 0x03052e80u

#endif
