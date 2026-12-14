#pragma once

#include <stddef.h>
#include <stdint.h>

#include "city/LaborTypes.h"
#include "scenario/PlayerRecord.h"
#include "commerce/EmpireCityInit.h"
#include "map/RoadNetworkTypes.h"

typedef void (*ScenarioInitStep)(void *userData);

typedef struct ScenarioInitCustomContext {
    void *userData;
    int32_t *currentPlayer; /* 0x00EAAC28 */
    ScenarioInitStep loadMap; /* 0x004DE600 */
    void (*normalizeScenarioData)(void *userData, const void *source,
        void *destination, uint32_t byteCount); /* 0x0040F860 */
    void *scenarioData; /* 0x007848D8 */
    const uint32_t *editorMode; /* 0x00605A3C */
    int16_t *riverEntryExit; /* 0x00784C8C */
    void (*setRiverEntry)(void *userData, int16_t x, int16_t y,
        int32_t enabled); /* 0x004BBD40 */
    ScenarioInitStep postLoadSteps[4]; /* 0x005178B0 0x00517370 0x00517660 0x005178E0 */
    uint16_t *exitCoordinates; /* 0x00784C64 */
    uint16_t *quakeCoordinates; /* 0x00784C68 */
    const uint32_t *mapWidth; /* 0x00BCA2D0 */
    const uint32_t *mapHeight; /* 0x00BCA2D4 */
    const uint32_t *mapGridStart; /* 0x00BCA2D8 */
    ScenarioPlayerRuntime *players; /* 0x00EA1870 */
    EmpireCityInitContext *empireCityInit;
    const uint32_t *difficultyIndex; /* 0x00E39080 */
    const int32_t *difficultyPercentages; /* 0x005D1960 */
    const int32_t *initialFunds; /* 0x007848F8 */
    const int16_t *scenarioStartYear; /* 0x007848D8 */
    const int16_t *scenarioClimate; /* 0x007848DC */
    const uint32_t *housingGoalEnabled; /* 0x00784C48 */
    const int32_t *housingGoalYears; /* 0x00784C4C */
    const uint32_t *monumentGoalEnabled; /* 0x00784C50 */
    const int32_t *monumentGoalYears; /* 0x00784C54 */
    int32_t *currentYear; /* 0x0078D7BC */
    int32_t *maximumYear; /* 0x0078D7B8 */
    int32_t *currentClimate; /* 0x00784F10 */
    ScenarioInitStep resetScenarioRecords; /* 0x00444B10 */
    const int16_t *scrollByClimate; /* 0x007843D8 */
    uint32_t scrollClimateStride;
    int32_t *scrollX; /* 0x00775910 */
    int32_t *scrollY; /* 0x0077590C */
    ScenarioInitStep finalSteps[3]; /* 0x00442800 0x00404350 0x004051A0 */
} ScenarioInitCustomContext;

void ScenarioInitCustom(ScenarioInitCustomContext *context);
