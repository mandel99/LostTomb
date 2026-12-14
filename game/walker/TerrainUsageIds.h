#pragma once

/* The ground a walker may use, which picks the distance fill of its route
   (0x0049CA70 family). Attack serves soldiers and natives that attack, Walls
   the wall sentries and the ballistas, Legion the route without a ferry.
   RoadsOrSite accepts roads and routing class 5, Soldier routing cost 6. */
typedef enum TerrainUsage {
    TerrainUsageAny = 0,
    TerrainUsageRoads = 1,
    TerrainUsageAttack = 2,
    TerrainUsagePreferRoads = 3,
    TerrainUsageWalls = 4,
    TerrainUsageAnimal = 5,
    TerrainUsageOpenTerrain = 6,
    TerrainUsageRoadsOrSite = 7,
    TerrainUsageLegion = 9,
    TerrainUsageSoldier = 10,
    TerrainUsageUnrestricted = 11
} TerrainUsage;
