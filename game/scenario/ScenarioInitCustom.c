#include "scenario/ScenarioInitCustom.h"
#include "core/PercentageAdjust.h"

_Static_assert(sizeof(void *) != 4 ||
    sizeof(ScenarioPlayerRuntime) == 0x49d8,
    "native city-player stride changed");
_Static_assert(offsetof(ScenarioPlayerRuntime, exitX) == 0x2778 &&
    offsetof(ScenarioPlayerRuntime, landExitX) == 0x2780 &&
    offsetof(ScenarioPlayerRuntime, treasuryCopy) == 0x2cbc,
    "native city-player field offsets changed");

static int32_t AddWrapped(int32_t left, int32_t right)
{
    return (int32_t)((uint32_t)left + (uint32_t)right);
}

/* Complete typed translation of Pharaoh.exe 0x004DE820. */
void ScenarioInitCustom(ScenarioInitCustomContext *context)
{
    ScenarioPlayerRuntime *player;
    uint16_t exitX;
    uint16_t exitY;
    int32_t funds;
    int32_t year;
    uint32_t index;

    *context->currentPlayer = 1;
    context->loadMap(context->userData);
    context->normalizeScenarioData(context->userData,
        context->scenarioData, context->scenarioData, 0x638);

    if (*context->editorMode == 0) {
        int32_t enabled = context->riverEntryExit[0] != -1 &&
            context->riverEntryExit[1] != -1 &&
            context->riverEntryExit[2] != -1 &&
            context->riverEntryExit[3] != -1;
        context->setRiverEntry(context->userData,
            context->riverEntryExit[0], context->riverEntryExit[1],
            enabled);
    }
    for (index = 0; index < 4; ++index)
        context->postLoadSteps[index](context->userData);

    exitX = context->exitCoordinates[0];
    exitY = context->exitCoordinates[1];
    if (exitX == UINT16_C(0xffff) || exitY == UINT16_C(0xffff)) {
        exitX = (uint16_t)(*context->mapWidth - 1u);
        exitY = (uint16_t)((int32_t)*context->mapHeight / 2);
        context->exitCoordinates[0] = exitX;
        context->exitCoordinates[1] = exitY;
    }

    player = &context->players[*context->currentPlayer];
    player->exitX = (uint8_t)exitX;
    player->exitY = (uint8_t)exitY;
    player->exitGridOffset = (int32_t)(*context->mapGridStart +
        (uint32_t)(int32_t)(int16_t)player->exitX +
        (uint32_t)((int32_t)(int16_t)player->exitY * 228));

    if (context->quakeCoordinates[0] == UINT16_C(0xffff) ||
        context->quakeCoordinates[1] == UINT16_C(0xffff)) {
        context->quakeCoordinates[0] = exitX;
        context->quakeCoordinates[1] = exitY;
    }
    player->landExitX = (uint8_t)context->quakeCoordinates[0];
    player->landExitY = (uint8_t)context->quakeCoordinates[1];
    player->quakeGridOffset = (int32_t)(*context->mapGridStart +
        (uint32_t)(int32_t)(int16_t)player->landExitX +
        (uint32_t)((int32_t)(int16_t)player->landExitY * 228));

    funds = AdjustByPercentage(*context->initialFunds,
        context->difficultyPercentages[*context->difficultyIndex]);
    player = &context->players[*context->currentPlayer];
    player->treasury = funds;
    player->treasuryCopy = funds;

    year = *context->scenarioStartYear;
    *context->currentYear = year;
    if (*context->housingGoalEnabled != 0)
        year = AddWrapped(year, *context->housingGoalYears);
    else if (*context->monumentGoalEnabled != 0)
        year = AddWrapped(year, *context->monumentGoalYears);
    else
        year = AddWrapped(year, 1000000);
    *context->maximumYear = year;
    *context->currentClimate = *context->scenarioClimate;

    EmpireObjectsInitCities(context->empireCityInit);
    context->resetScenarioRecords(context->userData);
    {
        const uint8_t *entry = (const uint8_t *)context->scrollByClimate +
            (uint32_t)*context->currentClimate *
                context->scrollClimateStride;
        *context->scrollX = *(const int16_t *)(const void *)entry;
        *context->scrollY = *(const int16_t *)(const void *)(entry + 2);
    }
    for (index = 0; index < 3; ++index)
        context->finalSteps[index](context->userData);
}
