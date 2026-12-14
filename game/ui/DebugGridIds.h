#pragma once

/* The values the debug grid can print on every tile. */
typedef enum DebugGridMode {
    DebugGridNone = 0,
    DebugGridTerrain = 1,
    DebugGridBitfields = 2,
    DebugGridImages = 3,
    DebugGridEdges = 4,
    DebugGridCanals = 5,
    DebugGridRandom = 6,
    DebugGridWalkers = 7,
    DebugGridSprites = 8,
    DebugGridLandCitizen = 9,
    DebugGridRoutingDistance = 10,
    DebugGridFarmWaterAccess = 11,
    DebugGridHousesCovered = 12,
    DebugGridDistanceFromEntry = 13,
    DebugGridDamageRisk = 14,
    DebugGridHousePopulation = 15,
    DebugGridDesirability = 16,
    DebugGridElevation = 17,
    DebugGridWater = 18,
    DebugGridLandNoncitizen = 19,
    DebugGridBuildingDamage = 20,
    DebugGridWalkersOnTile = 21,
    DebugGridOldTypes = 22,
    DebugGridSoldierStrength = 23,
    DebugGridWalls = 24,
    DebugGridRoadNetwork = 25,
    DebugGridRoadSegment = 26,
    DebugGridServiceVisits = 27
} DebugGridMode;
