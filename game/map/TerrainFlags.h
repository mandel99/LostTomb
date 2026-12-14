#pragma once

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
   bit a well marks within two tiles (66:3 "basic drinking water access").
   The editor tools fix the shrub, garden, rock variant and dune bits, the
   elevation tool the cliff and ramp bits, the minimap draws the tiles outside
   the map black, the brick and stone bits raise a mud wall, the water lift
   marks what it irrigates, and the flood turns a road into a submerged road
   and back. A monument marks its site and the floor walkers use as a road. */
typedef enum TerrainFlag {
    TerrainFlagTree = 0x1,
    TerrainFlagRock = 0x2,
    TerrainFlagWater = 0x4,
    TerrainFlagBuilding = 0x8,
    TerrainFlagShrub = 0x10,
    TerrainFlagGarden = 0x20,
    TerrainFlagRoad = 0x40,
    TerrainFlagGroundwater = 0x80,
    TerrainFlagCanal = 0x100,
    TerrainFlagElevation = 0x200,
    TerrainFlagAccessRamp = 0x400,
    TerrainFlagMeadow = 0x800,
    TerrainFlagRubble = 0x1000,
    TerrainFlagWellAccess = 0x2000,
    TerrainFlagWall = 0x4000,
    TerrainFlagGatehouse = 0x8000,
    TerrainFlagFloodplain = 0x10000,
    TerrainFlagMarshland = 0x40000,
    TerrainFlagOutsideMap = 0x80000,
    TerrainFlagOreRock = 0x100000,
    TerrainFlagSecondOreRock = 0x200000,
    TerrainFlagBrickWall = 0x400000,
    TerrainFlagStoneWall = 0x800000,
    TerrainFlagIrrigated = 0x1000000,
    TerrainFlagDune = 0x2000000,
    TerrainFlagDeepWater = 0x4000000,
    TerrainFlagSubmergedRoad = 0x8000000,
    TerrainFlagMonumentSite = 0x10000000,
    TerrainFlagMonumentRock = 0x20000000,
    TerrainFlagMonumentFloor = 0x40000000
} TerrainFlag;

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
#define TerrainMaskElevated ((uint32_t)(TerrainFlagElevation|TerrainFlagAccessRamp))
#define TerrainMaskOreRock ((uint32_t)(TerrainFlagRock|TerrainFlagOreRock))
#define TerrainMaskSecondOreRock ((uint32_t)(TerrainFlagRock|TerrainFlagSecondOreRock))
#define TerrainMaskThirdOreRock ((uint32_t)(TerrainFlagRock|TerrainFlagOreRock|TerrainFlagSecondOreRock))
#define TerrainMaskMonumentRock ((uint32_t)(TerrainFlagRock|TerrainFlagMonumentRock))
#define TerrainMaskAnyRock (TerrainMaskThirdOreRock|TerrainMaskMonumentRock)
#define TerrainMaskBrickWall ((uint32_t)(TerrainFlagWall|TerrainFlagBrickWall))
#define TerrainMaskStoneWall ((uint32_t)(TerrainFlagWall|TerrainFlagStoneWall))
#define TerrainMaskAnyWall (TerrainMaskBrickWall|TerrainMaskStoneWall)
/* Masks named by their native consumers. NotClear is every bit except the
   ones that leave a tile free: a tile with none of them takes a building
   (construction footprint, building ghost, tile adjacency). PlacementBlocked
   also refuses the floodplain and a monument site; a monument may stand where
   trees grow. KeptOnClear holds the bits a tile keeps when its building burns
   down or is removed. */
#define TerrainMaskNotClear (~(uint32_t)(TerrainFlagGroundwater|TerrainFlagMeadow| \
    TerrainFlagWellAccess|TerrainFlagFloodplain|TerrainFlagIrrigated|TerrainFlagMonumentSite))
#define TerrainMaskNotClearOrFloodplain (TerrainMaskNotClear|(uint32_t)TerrainFlagFloodplain)
#define TerrainMaskPlacementBlocked (~(uint32_t)(TerrainFlagShrub|TerrainFlagGroundwater| \
    TerrainFlagMeadow|TerrainFlagWellAccess|TerrainFlagIrrigated))
#define TerrainMaskMonumentBlocked (TerrainMaskPlacementBlocked&~(uint32_t)TerrainFlagTree)
#define TerrainMaskKeptOnClear (TerrainMaskElevated|(uint32_t)(TerrainFlagGroundwater| \
    TerrainFlagMeadow|TerrainFlagWellAccess|TerrainFlagFloodplain|TerrainFlagMarshland| \
    TerrainFlagIrrigated|TerrainFlagDune))
/* What a road or canal has to go around, what keeps a floodplain from
   spreading, and what no land route crosses. */
#define TerrainMaskObstacle (TerrainMaskAnyRock|(uint32_t)(TerrainFlagTree|TerrainFlagWater| \
    TerrainFlagShrub|TerrainFlagGarden|TerrainFlagElevation|TerrainFlagRubble| \
    TerrainFlagMarshland|TerrainFlagDune|TerrainFlagDeepWater))
#define TerrainMaskFloodplainObstacle (TerrainMaskAnyRock|(uint32_t)(TerrainFlagTree| \
    TerrainFlagShrub|TerrainFlagGarden|TerrainFlagElevation|TerrainFlagMeadow| \
    TerrainFlagRubble|TerrainFlagMarshland|TerrainFlagDune))
#define TerrainMaskLandRouteBlocked ((uint32_t)(TerrainFlagTree|TerrainFlagShrub| \
    TerrainFlagMarshland|TerrainFlagDune|TerrainFlagMonumentSite))
/* The bits that painting one surface over another removes. */
#define TerrainMaskSurfaceKinds (TerrainMaskAnyRock|(uint32_t)(TerrainFlagTree| \
    TerrainFlagWater|TerrainFlagBuilding|TerrainFlagShrub|TerrainFlagGarden| \
    TerrainFlagRoad|TerrainFlagCanal|TerrainFlagMeadow|TerrainFlagFloodplain| \
    TerrainFlagMarshland|TerrainFlagDune|TerrainFlagDeepWater|TerrainFlagMonumentFloor))

_Static_assert(TerrainMaskNotClear == 0xeefed77fu && TerrainMaskPlacementBlocked == 0xfeffd76fu &&
    TerrainMaskKeptOnClear == 0x03052e80u && TerrainMaskObstacle == 0x26341237u &&
    TerrainMaskFloodplainObstacle == 0x22341a33u && TerrainMaskLandRouteBlocked == 0x12040011u &&
    TerrainMaskSurfaceKinds == 0x6635097fu, "native terrain masks");
