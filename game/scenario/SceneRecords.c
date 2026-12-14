#include "scenario/SceneRecords.h"

#include "core/StaticObjects.h"

static void Grid(void *userData)
{
    SceneRecords *c = userData;
    c->grid->width = c->initialize->geometry->width;
    c->grid->height = c->initialize->geometry->height;
    /* The surface copy of the same native globals. A saved-game load reaches
       0x004D52A0 with a different scenario geometry, and 0x004DEA50 must
       rebuild the whole loaded map, not the previous mission's rectangle. */
    if (c->surfaceMap != NULL) {
        c->surfaceMap->origin = c->initialize->geometry->gridStart;
        c->surfaceMap->width = c->initialize->geometry->width;
        c->surfaceMap->height = c->initialize->geometry->height;
    }
    {
        const MapGridInitializeContext rows = {
            &c->grid->width, &c->grid->height, &c->grid->bounds,
            c->rowXStart, c->rowXEnd, c->rowStartOffset
        };
        MapGridInitialize(&rows);
    }
}

static void Shrubs(void *userData)
{
    SceneRecords *c = userData;
    const MapTerrainRowsContext rows = {
        c->terrain, &c->grid->height, c->rowXStart, c->rowXEnd,
        c->rowStartOffset
    };
    MapTerrainShrubToTree(&rows);
}

static void ResetGardens(void *userData)
{
    SceneRecords *c = userData;
    const MapGardenMarkContext marks = {
        c->terrain, c->propertyFlags, c->overlayValues,
        c->initialize->mapImageGrid, c->firstGardenImage,
        &c->grid->height, c->rowXStart, c->rowXEnd, c->rowStartOffset
    };
    MapTerrainMarkGardens(&marks);
}

static void Flag(void *userData)
{
    SceneRecords *c = userData;
    NativeFlagFromByte(c->derivedFlag,
        c->initialize->players[1].unusedOwnerFlag);
}

static void ResetRoutes(void *userData)
{
    SceneRecords *c = userData;
    NativeRouteDestinationsReset(c->routeResetValues);
}

static void CleanRoutes(void *userData)
{
    SceneRecords *c = userData;
    WalkerRouteClean(c->routeWalkerIds, c->walkers);
}

static void ResetPair(void *userData)
{
    SceneRecords *c = userData;
    NativeStatePairReset(
        c->statePairFirst, c->statePairSecond);
}

static void MessageAreas(void *userData)
{
    SceneRecords *c = userData;
    CityMessageInitializeProblemAreas(
        c->messageProblems, c->getTick, c->clockUserData);
}

static void BuildingTiles(void *userData)
{
    SceneRecords *c = userData;
    CityRebuildBuildingTilesAndWalkerChains(c->buildings,
        c->walkers, c->buildingProperties, c->initialize->currentPlayer,
        c->constructionSize, c->addBuildingToMap, c->constructionUserData);
}

static void Destinations(void *userData)
{
    SceneRecords *c = userData;
    BuildingDestinationCountersRebuild(c->buildings, c->walkers);
}

static void TransportCounts(void *userData)
{
    SceneRecords *c = userData;
    WalkerCountActiveTransportTypes(c->walkers, c->activeTransportCount);
}

static void Anchor(void *userData)
{
    SceneRecords *c = userData;
    CityFindFestivalSquareAnchor(c->buildings, c->anchorX, c->anchorY);
}

static void HighestBuilding(void *userData)
{
    SceneRecords *c = userData;
    BuildingUpdateHighestIds(c->buildings, c->storages,
        c->highestBuilding, c->highestBuildingEver, c->highestStorage);
}

static void FerryPassengers(void *userData)
{
    SceneRecords *c = userData;
    FerryCheckPassengers(c->walkers, c->ferryPaths);
}

static void MapBounds(void *userData)
{
    SceneRecords *c = userData;
    CityViewCalculateMapBounds(c->view);
}

static void CameraBounds(void *userData)
{
    SceneRecords *c = userData;
    c->view->debugExtraCameraBoundsEnabled = *c->extraCameraBoundsEnabled;
    CityViewCheckCameraBoundaries(c->view);
}

void SavedGameBindRecordSteps(
    SavedGameInitializeOperations *ops, SceneRecords *c)
{
    static const enum SavedGameInitializeStep steps[16] = {
        InitMapGrid, InitShrubs, InitGardens,
        InitFlag, InitRouteReset, InitCleanRoutes,
        InitStatePair, InitMessageAreas,
        InitBuildingTiles, InitDestinations,
        InitTransportCounts, InitFindFestivalSquareAnchor,
        InitHighestBuilding, InitFerryPassengers,
        InitMapBounds, InitCameraBounds
    };
    static const SavedGameStep functions[16] = {
        Grid, Shrubs, ResetGardens, Flag, ResetRoutes, CleanRoutes,
        ResetPair, MessageAreas, BuildingTiles, Destinations,
        TransportCounts, Anchor, HighestBuilding, FerryPassengers,
        MapBounds, CameraBounds
    };
    c->initialize->operations = ops;
    c->initialize->diamondXMin = &c->grid->diamondXMin;
    c->initialize->diamondYMin = &c->grid->diamondYMin;
    c->view->mapBounds = &c->grid->bounds;
    c->view->mapImageGrid = c->initialize->mapImageGrid;
    for (uint32_t i = 0; i < 16; ++i)
        ops->step[steps[i]] = (SavedGameStepBinding){c, functions[i]};
}
