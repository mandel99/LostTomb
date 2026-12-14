#pragma once
#include "building/TempleImages.h"
#include "monuments/Placement.h"
#include "monuments/MausoleumProjection.h"
#include "monuments/ProgressReports.h"
#include "events/EventQueries.h"
#include "map/TerrainQueries.h"
#include "runtime/CityWarning.h"

typedef struct TempleComplexSiteContext {
    const MapTerrainView *map;
    const int16_t *walkerIds;
    const ConstructionEntryPoints *entryPoints;
    const int32_t *orientation;              /* 0x00BCA2E0 */
    const int32_t *constructionOrientation; /* 0x00BC9714 */
} TempleComplexSiteContext;

typedef struct ConstructionMilitaryWarnings {
    const uint32_t *editorActive,*invasionWarningShown; /* 0x00605A3C, 0x00BCB9B4 */
    ScenarioEvent *events;                          /* 0x00785D74 */
    const int32_t *eventCount,*currentPlayer;            /* 0x00785D70, 0x00EAAC28 */
    uint8_t *invasionSearchFlag;                         /* 0x0078A634 */
    int32_t *currentEventIndex;                          /* 0x005D9A40 */
    const EventCalendarView *calendar;
    const ScenarioPlayerRuntime *players;
    CityWarningContext *warnings;
} ConstructionMilitaryWarnings;

/* Native 004BFF60 reads parts from 0x005DF810 and returns a BYTE (AL). */
uint8_t GatehouseSiteFits(MapSurfaceContext *surface,
    const GatehouseImagePart parts[4],int32_t x,int32_t y,int32_t mode);
int32_t TempleComplexCanPlace(const TempleComplexSiteContext *c,
    int32_t x,int32_t y);
uint8_t MausoleumCanPlace(const MonumentPlacementContext *c,
    const MausoleumProjectionContext *projection,
    const int32_t *orientation,uint32_t cell);
uint8_t SunTempleCanPlace(const MonumentPlacementContext *c,
    const MonumentImagePart parts[100],uint32_t cell);
uint8_t SunTempleHasCompleted(ComplexProgressContext *c);
void ConstructionWarningMilitary(const ConstructionMilitaryWarnings *c,
    int32_t tool);
