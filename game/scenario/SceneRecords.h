#pragma once

#include "building/BuildingTypeProperties.h"
#include "scenario/SavedGameInitialize.h"
#include "map/SceneGrid.h"
#include "map/TileAdjacency.h"
#include "building/TypeQueries.h"
#include "runtime/CityView.h"
#include "ui/CityMessageText.h"

typedef struct SceneRecords {
    SavedGameInitializeContext *initialize;
    MapGridGeometry *grid;
    int32_t *rowXStart, *rowXEnd, *rowStartOffset;
    uint32_t *terrain;
    uint8_t *propertyFlags, *overlayValues;
    const int32_t *firstGardenImage;
    uint32_t *derivedFlag, *statePairFirst, *statePairSecond;
    int32_t *routeResetValues; /* 12996 DWORDs */
    int16_t *routeWalkerIds; /* 1000 WORDs */
    BuildingRecord *buildings;
    WalkerRecord *walkers;
    const struct BuildingStorageRecord *storages; /* 0x007900B8, 200 records */
    const FerryPathRecord *ferryPaths; /* 50 records */
    int32_t *highestBuilding, *highestBuildingEver, *highestStorage;
    int32_t *anchorX, *anchorY, *activeTransportCount;
    const BuildingTypeProperties *buildingProperties;
    int32_t *constructionSize;
    BuildingConstructionAddToMapContext addBuildingToMap;
    void *constructionUserData;
    CityMessageProblemState *messageProblems;
    CityMessageGetTime getTick; /* native timeGetTime */
    void *clockUserData;
    CityViewContext *view;
    /* Native 0x004D52A0 writes the map width, height and grid start as
       globals that both the grid step 0x004DE1C0 and the surface refresh
       0x004DEA50 read, so a load that changes the scenario geometry moves
       both. This reconstruction keeps the surface copy in its own record,
       so the grid step refreshes it from the live geometry. */
    MapTerrainView *surfaceMap;
    const int32_t *extraCameraBoundsEnabled;
} SceneRecords;

/* Contexts and buffers remain caller-owned. Grid, invasion and city bounds
 * share the same derived values; required child callbacks have no fallback. */
void SavedGameBindRecordSteps(
    SavedGameInitializeOperations *ops, SceneRecords *c);
