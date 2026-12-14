#pragma once

#include "monuments/ProgressReports.h"
#include "scenario/SavedGameInitialize.h"
#include "events/EventQueries.h"

typedef struct MonumentResourceDemand {
    ComplexProgressContext *complex;
    PyramidSummaryContext *pyramid;
    ScenarioPlayerRuntime *players;      /* 0x00EA1870 */
    const int32_t *currentPlayer;              /* 0x00EAAC28 */
    const int16_t *plannedKinds;               /* 0x00784DE0, three WORDs */
} MonumentResourceDemand;

typedef struct ExportKeepContext {
    SavedGameInitializeContext *initialize;
    MonumentResourceDemand *monuments;
    ScenarioEvent *events; /* 0x00785D74 */
    const int32_t *eventCount, *highestBuilding; /* 0x00785D70, 0x0078D790 */
    const uint32_t *produced, *consumed; /* 0x00784DE8, 0x00784E78; 36 DWORDs by resource */
    const uint32_t *categories; /* 0x005D2E8C, six native categories */
    const uint32_t (*populationLimits)[6]; /* 0x007758A0, four population bands */
    int32_t *exportKeep; /* 0x00775810, 36 DWORDs */
} ExportKeepContext;

int32_t MonumentResourcesNeeded(MonumentResourceDemand *c,
    int32_t resource);
void EmpireUpdateExportKeep(ExportKeepContext *c);
void SavedGameBindExportKeep(
    SavedGameInitializeOperations *ops, ExportKeepContext *c);
