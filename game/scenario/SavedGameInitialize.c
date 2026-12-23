#include "scenario/SavedGameInitialize.h"

#include <string.h>
#include "map/GridGeometry.h"
#include "map/OrientationIds.h"

static void RunStep(SavedGameInitializeContext *c,
    enum SavedGameInitializeStep step)
{
    const SavedGameStepBinding *const binding =
        &c->operations->step[step];
    binding->apply(binding->userData);
}

static void RunRange(SavedGameInitializeContext *c,
    enum SavedGameInitializeStep first,
    enum SavedGameInitializeStep last)
{
    for (int32_t i = first; i <= last; ++i)
        RunStep(c, (enum SavedGameInitializeStep)i);
}

void SavedGameInitialize(SavedGameInitializeContext *c)
{
    const SavedGameInitializeOperations *const ops = c->operations;
    memset(c->mapImageGrid, 0, (size_t)MapGridWidth * MapGridWidth * sizeof(uint32_t));
    *c->currentClimate = *c->scenarioClimate;
    c->geometry->width = c->scenarioGeometry->width;
    c->geometry->height = c->scenarioGeometry->height;
    c->geometry->gridStart = c->scenarioGeometry->gridStart;
    c->geometry->gridBorder = c->scenarioGeometry->gridBorder;
    RunRange(c, InitMapGrid, InitShrubs);
    for (uint32_t i = 0; i < 16; ++i) {
        /* Native checks each pair twice, including the pair set to -1 by
         * the first check. Preserve both queries and their ordering. */
        for (uint32_t pass = 0; pass < 2; ++pass) {
            const int32_t x = (int32_t)((uint32_t)*c->diamondXMin +
                (uint32_t)(int32_t)c->invasionX[i]);
            const int32_t y = (int32_t)((uint32_t)*c->diamondYMin +
                (uint32_t)(int32_t)c->invasionY[i]);
            if (ops->mapInside(ops->userData, x, y) == 0) {
                c->invasionX[i] = -1;
                c->invasionY[i] = -1;
            }
        }
    }
    RunRange(c, InitFlag, InitCultureCoverage);
    if (*c->cityViewOrientation < 0 || *c->cityViewOrientation > 6)
        *c->cityViewOrientation = OrientationTop;
    *c->mapViewOrientation = *c->cityViewOrientation;
    RunRange(c, InitObeliskScripts, InitBuildingTiles);
    if (*c->fileVersion < 0x8d) {
        *c->floodRevalidationPending = 1;
        RunStep(c, InitFloodRevalidation);
    }
    if (*c->fileVersion < 0x8e) RunStep(c, InitLegacyFarms);
    RunStep(c, InitMapTiles);
    ops->buildFloods(ops->userData, 0, 0,
        (int32_t)((uint32_t)c->geometry->width - 1u),
        (int32_t)((uint32_t)c->geometry->height - 1u));
    ops->calculateLookup(ops->userData, *c->cityViewOrientation, 1);
    RunRange(c, InitMapBounds, InitStatePair);
    *c->removalUndo = 0;
    *c->cityOverlay = 0;
    *c->previousCityOverlay = 0;
    MissionBriefingSetStarted(c->briefing);
    const int32_t player = *c->currentPlayer;
    c->players[player].tutorialActiveB = 1;
    c->players[player].tutorialActiveA = 1;
    RunRange(c, InitGardens, InitRotatedBuildings);
    *c->messageScrollPosition = 0;
    *c->messageListScroll = 0;
    *c->uiFlag = 0;
    RunRange(c, InitDestinations, InitTransportCounts);
    *c->healthRecomputeDistances = 1;
    RunRange(c, InitEmpireImages, InitEmpireCityImages);
    *c->warshipWharfCount = ops->countWarshipWharves(ops->userData);
    RunRange(c, InitRepairGranaries, InitFindFestivalSquareAnchor);
    if (*c->scenarioMode != 0) *c->tutorialCounter = 0;
    *c->fileVersion = 0xa0;
    RunRange(c, InitExportKeep, InitFerryPassengers);
}
