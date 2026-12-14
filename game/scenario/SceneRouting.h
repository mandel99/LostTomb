#pragma once

#include "scenario/SavedGameInitialize.h"
#include "building/TypeQueries.h"
#include "simulation/FloodSimulation.h"

typedef struct SceneRouting {
    const SavedGameGeometry *geometry;  /* 0x00BCA2D0: width, height, start, border */
    uint32_t *terrain;                         /* 0x00AF598C */
    const int16_t *buildingIds;               /* 0x00B4E6FC */
    const BuildingTypeRecord *buildings; /* 0x007999D8 */
    const uint8_t *tileDirection, *random;    /* 0x00ADC36C 0x00ACF85C */
    uint32_t *images;                          /* 0x00B7482C */
    uint8_t *edges, *footprints;               /* 0x00B67D1C 0x00B285CC */
    /* Routing cost grids, as 0x00516F90, 0x005173A0, 0x00517690 and the
       walls init 0x005178E0 write them. */
    uint8_t *citizen, *noncitizen, *water, *walls; /* 0x00EE0C50 0x00EC7630 0x00ED4140 0x00EBAB20 */
    FloodTile *const *floodTiles;      /* 0x00D05720 */
    /* First image of the cleared-building and floodplain image groups. */
    const uint32_t *clearedBuildingImage, *floodImageBase; /* 0x00F56B8C 0x00F56C34 */
    const int32_t *mapOrientation, *cityOrientation; /* 0x00BCA2E0 0x00E94E04 */
    uint32_t *buildingsWithoutIdCleared;    /* 0x00F535BC */
    void *ferryUserData;
    void (*updateFerryTiles)(void *userData, int32_t building,
        uint8_t enabled, int32_t marker); /* 0x0043F060 */
    void (*detachFerry)(void *userData, int32_t building); /* 0x004A36B0 */
} SceneRouting;

/* The native geometry has width+gridBorder=228. Arrays include the native
 * border cells, and all referenced building/flood records must be live. */
void MapRoutingUpdateWaterRect(const SceneRouting *c,
    int32_t x1, int32_t y1, int32_t x2, int32_t y2);
void MapRoutingUpdateLandNoncitizenRect(
    const SceneRouting *c, int32_t x1, int32_t y1, int32_t x2,
    int32_t y2);
void MapRoutingUpdateCitizenRect(SceneRouting *c,
    int32_t x1, int32_t y1, int32_t x2, int32_t y2, uint8_t updateLinks);
void MapRoutingInitializeCitizen(SceneRouting *c);
void MapRoutingInitializeNoncitizen(SceneRouting *c);
void MapRoutingInitializeWater(SceneRouting *c);
void MapRoutingInitializeWalls(SceneRouting *c);
void SavedGameBindRouteSteps(
    SavedGameInitializeOperations *operations, SceneRouting *c);
