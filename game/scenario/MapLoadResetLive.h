#pragma once
#include "map/SceneGrid.h"
#include "map/Moisture.h"
#include "simulation/FloodSettings.h"
#include "simulation/FloodBuild.h"
#include "events/EventQueries.h"
#include "scenario/SceneAssets.h"
#include "commerce/EmpireImages.h"
#include "ui/EmpireHitTesting.h"
#include "runtime/CityView.h"
#include "building/TypeQueries.h"
#include "scenario/PlayerRecord.h"
#include "commerce/EmpireQueries.h"
typedef struct MapLoadResetContext {
    uint32_t *images;  /* 0x00B7482C */
    uint32_t *terrain; /* terrain owner */
    uint32_t *scratch; /* 0x00A43EAC */
    const int32_t *rowCount,*rowXStart,*rowXEnd,*rowStartOffset;
    FloodplainSettings *floodSettings;
    int32_t *version; /* 0x00E945C0 */
    uint8_t *pending; /* 0x00BCA30C */
    MapSurfaceContext *surface;
    const int32_t *width;  /* 0x00BCA2D0 */
    const int32_t *height; /* 0x00BCA2D4 */
    FloodBuildContext *floodBuild;
    const int32_t *eventCount; /* 0x00785D70 */
    ScenarioEvent *events; /* 0x00785D74 */
    const RandomGeneratorContext *eventRandom; /* 0x00D3B364 */
    const int16_t *entryX,*entryY;
    const SceneMonumentAssets *assets;
    CityRecord *players; /* 0x00EA1870 */
    const int32_t *player; /* 0x00EAAC28 */
    const EmpireImagesContext *empire;
    EmpireObjectRecord *hitObjects; /* 0x0077F748 */
    EmpireCityRecord *cities; /* 0x0077DE00 */
    CityViewContext *view;
    const BuildingRecord *buildings;
    const int32_t *highestId;
    int32_t *warshipWharfCount; /* 0x00BCB9B0 */
    void *user;
    void (*updateMap)(void *); /* 0x004860D0 */
} MapLoadResetContext;
void MapLoadResetLive(MapLoadResetContext *c);
