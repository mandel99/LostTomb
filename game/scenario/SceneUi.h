#pragma once

#include "scenario/SceneCounts.h"
#include "ui/BuildMenu.h"
#include "population/HealthCoverage.h"
#include "building/BuildingRecord.h"

typedef struct CityServiceCoverage {
    int32_t entertainment[5];
    int32_t school, academy, religion;
    int32_t dentistCoverage, apothecaryCoverage, physicianCoverage, mortuaryCoverage;
    int32_t gods[5];
} CityServiceCoverage;

typedef struct SceneUi {
    BuildMenuContext *buildMenu;
    CityRecord *players; /* 0x00EA1870 */
    const int32_t *currentPlayer; /* 0x00EAAC28 */
    const uint32_t *activeBuildings; /* 0x0070573C, 237 building kinds */
    const int16_t *godStatus; /* 0x007848E2, five gods */
    const int16_t *peopleAtAge;
    const BuildingRecord *healthBuildings;
    CityServiceCoverage *coverage; /* 0x0078D5F0 */
} SceneUi;

void CityUpdateServiceCoverage(SceneUi *c);
void SavedGameBindUiSteps(
    SavedGameInitializeOperations *ops, SceneUi *c);
