#pragma once
#include "scenario/PlayerRecord.h"

#include <stdint.h>
#include "events/EventQueries.h"
#include "core/CrtRandom.h"
#include "walker/Create.h"
#include "commerce/EmpireCityInit.h"

typedef void (*ScenarioSetupStep)(void *userData);

typedef struct ScenarioPlayerInitContext {
    CityRecord *players; /* 0x00EA1870 */
    uint16_t *playerBankHeader; /* 0x00EA186C, the WORD store at 0x004E7D30 */
    uint32_t *derivedFlag; /* 0x00EA1820 */
} ScenarioPlayerInitContext;

void ScenarioPlayerCustomInit(
    ScenarioPlayerInitContext *context);

/* Native 0x004E9EE0 resets the god state of player record 1 (0x00EA6248),
 * a fixed address; the C takes that record. */
void ScenarioPlayerGodsInit(CityRecord *player);

typedef struct ScenarioInvasionResetContext {
    ScenarioEvent *events; /* 0x00785D74 */
    const int32_t *eventCount; /* 0x00785D70 */
    uint8_t *invasionSearchFlag; /* 0x0078A634 */
    int32_t *currentEventIndex; /* 0x005D9A40 */
    /* The original keeps them contiguous; this reconstruction stores each in
       its own saved chunk, so each cell is held on its own. */
    uint32_t *invasionAmounts[5]; /* 0x00D0562C, 0x00D05630, 0x00D05634, 0x00D05638, 0x00D0563C */
} ScenarioInvasionResetContext;

void ScenarioInvasionAmountsClear(
    ScenarioInvasionResetContext *context);

typedef struct ScenarioWalkerNameInitContext {
    /* Native DWORD range 0x00D05640–0x00D056E0, written high to low. Each
       DWORD is its own saved chunk here, and the chunks run in the opposite
       order to the native addresses, so the cells are held one by one and
       index 0 is 0x00D05640. */
    uint32_t *nameIds[41];
    /* Native CRT seed at 0x00604950. */
    CrtRandom *random; /* 0x00604950 */
} ScenarioWalkerNameInitContext;

void ScenarioWalkerNameInit(
    ScenarioWalkerNameInitContext *context);

typedef struct ScenarioRuntimeStateResetContext {
    /* 0x0078D7A0 and 0x0078D5C0 are native address ranges that this
       reconstruction splits over separate saved chunks - 0x0078D7BC, the
       current year, is one of them - so every cell the reset writes is held
       on its own. A NULL cell is one the storage does not carry. */
    uint32_t *clockCells[17];   /* 0x0078D7A0+4x17 */
    uint32_t *tickCounters[12];   /* 0x0078D5C0+4x12 */
    uint32_t *buildingsEver;        /* 0x0078D78C */
    uint32_t *unusedTimers[51];   /* 0x0078D3EC+4x51 */
    uint32_t *unusedTimerFlags[51];   /* 0x0078D4B8+4x51 */
} ScenarioRuntimeStateResetContext;

void ScenarioRuntimeStateReset(
    const ScenarioRuntimeStateResetContext *state);

typedef struct ScenarioNewGameSetupContext {
    void *userData;
    uint8_t *victoryState;
    uint8_t *victoryForced;
    uint8_t *victoryCheated;
    uint32_t *editorConstructionTool;
    ScenarioPlayerInitContext *playerInit;
    int32_t *currentPlayer;
    uint8_t *playerActive;
    uint8_t *unusedOwnerFlag;
    ScenarioSetupStep resetStepsBeforeInvasion[12];
    ScenarioInvasionResetContext *invasionReset;
    ScenarioWalkerNameInitContext *walkerNameInit;
    ScenarioSetupStep resetStepsAfterWalkerNames[2];
    ScenarioRuntimeStateResetContext *runtimeReset;
    const uint32_t *editorMode;
    int32_t *currentClimate;
    ScenarioSetupStep editorStepsBeforeCityInit[2];
    EmpireCityInitContext *empireCityInit;
    ScenarioSetupStep editorStepAfterCityInit;
    WalkerReservedInitContext *walkerReservedInit;
    ScenarioSetupStep initializeCustomScenario;
    const char *currentPlayerName;
    char *playerName;
    uint8_t *playerNameInitialized;
    const uint32_t *difficultyIndex;
    const int32_t *difficultyPercentages;
    int32_t *playerTreasury;
} ScenarioNewGameSetupContext;


void ScenarioNewGameSetup(
    ScenarioNewGameSetupContext *context);
