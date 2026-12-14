#include "scenario/ScenarioNewGameSetup.h"
#include "ui/MenuModeIds.h"
#include "core/PercentageAdjust.h"
#include "core/StaticObjects.h"
#include "core/MemoryFill.h"
#include "editor/EventList.h"
#include "scenario/PlayerRecord.h"

#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include "building/BuildingTypeIds.h"
#include "religion/GodIds.h"

/* Complete typed translation of Pharaoh.exe 0x004E9EE0. */
void ScenarioPlayerGodsInit(uint8_t *player)
{
    ScenarioPlayerRuntime *const record = (ScenarioPlayerRuntime *)(void *)player;
    uint32_t god;

    for (god = Osiris; god < GodCount; ++god) {
        record->godMoods[god] = 50;
        record->godDisplayedMoods[god] = 50;
        record->godWrathBolts[god] = 0;
        record->godHappyAnkhs[god] = 0;
        record->godState43c2[god] = 0;
        record->godState43cc[god] = 0;
        record->godState43d6[god] = 0;
        record->godMonthsSinceFestival[god] = 0;
    }

    record->raTradeBonusMonths = -1;
    record->raTradePenaltyMonths = -1;
    record->raTradeMinorPenaltyMonths = -1;
    record->effectTimer45cc = -1;
    record->effectTimer47b4 = -1;
    record->godLowMoodDelay = 0;
}

/* Complete typed translation of Pharaoh.exe 0x004E7D10. */
void ScenarioPlayerCustomInit(
    ScenarioPlayerInitContext *context)
{
    ScenarioPlayerRuntime *const player =
        (ScenarioPlayerRuntime *)(void *)context->playerRecords + 1;

    MemoryFillBytes((uint32_t *)(void *)context->playerRecords,
        0x93b0, 0);
    NativeFlagFromByte004e7e20(context->flag00ea1820,
        player->nativeValue0003);
    *context->word00ea186c = 0;

    player->rating0014 = 50;
    player->healthRating = 50;
    player->happiness = 60;
    player->wageRateKingdom = 30;
    player->wageRate = 30;
    player->nativeValue0020 = 3;
    player->taxRate = 9;
    player->caravanImportResource = Grain;
    player->caravanBackupImportResource = Grain;
    player->populationHistory.writeIndex = 0;
    player->populationHistory.recordedCount = 0;
    player->monthsSinceFestival = 1;
    player->festivalSizeChoice = 1;
    player->giftCost[0] = 0;
    player->giftCost[1] = 0;
    player->giftCost[2] = 0;
    ScenarioPlayerGodsInit((uint8_t *)(void *)player);
}

/* Complete typed translation of Pharaoh.exe 0x004B8C90. */
void ScenarioInvasionAmountsClear(
    ScenarioInvasionResetContext *context)
{
    ScenarioEvent *event = NULL;
    uint32_t index;

    do {
        event = ScenarioInvasionNext(context->events,
            *context->eventCount, event, true,
            context->invasionSearchFlag, context->currentEventIndex);
        if (event != NULL)
            EditorEventResetInvasionData(event);
    } while (event != NULL);

    for (index = 0; index < 5; ++index)
        if (context->invasionAmounts[index] != NULL)
            *context->invasionAmounts[index] = 0;
}

/* Complete typed translation of Pharaoh.exe 0x004B58D0. */
void ScenarioWalkerNameInit(
    ScenarioWalkerNameInitContext *context)
{
    uint32_t index;

    for (index = 0; index < 41; ++index) {
        const uint32_t value =
            CrtRandomNext(context->random) & UINT32_C(0x0f);
        if (context->nameIds[40 - index] != NULL)
            *context->nameIds[40 - index] = value;
    }
}

static uint32_t TerminatedSize(const char *text)
{
    uint32_t size = 0;
    do {
        ++size;
    } while (text[size - 1] != '\0');
    return size;
}

static void Store(uint32_t *cell, uint32_t value)
{
    if (cell != NULL) *cell = value;
}

/* Complete typed C translation of Pharaoh.exe 0x00451BE0.
 * Global dword widths and array bounds are taken from the native stores. */
void ScenarioRuntimeStateReset(
    const ScenarioRuntimeStateResetContext *state)
{
    uint32_t index;

    Store(state->words78d7a0[16], 0); /* 0x0078d7e0 */
    Store(state->words78d7a0[11], 0); /* 0x0078d7cc: gameTimeTick */
    Store(state->words78d7a0[10], 0); /* 0x0078d7c8 */
    Store(state->words78d7a0[9], 0);  /* 0x0078d7c4: gameTimeDay */
    Store(state->words78d7a0[8], 0);  /* 0x0078d7c0: currentMonth */
    Store(state->words78d7a0[7], UINT32_C(0x832)); /* currentYear */
    Store(state->words78d7a0[4], 0);  /* 0x0078d7b0: mapSweepCountdown */
    Store(state->words78d7a0[2], 0);  /* 0x0078d7a8 */
    Store(state->words78d7a0[1], 0);  /* 0x0078d7a4 */
    Store(state->words78d7a0[0], 0);  /* 0x0078d7a0 */
    Store(state->words78d5c0[1], 0);  /* 0x0078d5c4 */
    Store(state->words78d5c0[0], 0);  /* 0x0078d5c0 */
    Store(state->word78d78c, 0);
    /* 0x0046A080 clears the ten DWORDs from 0x0078D5C8; each is its own cell
       here, so the loop stands in for the native block clear. */
    for (index = 2; index < 12; ++index)
        Store(state->words78d5c0[index], 0);

    for (index = 0; index < 0x33; ++index)
        Store(state->words78d3ec[index], 0);
    for (index = 0; index < 0x33; ++index)
        Store(state->words78d4b8[index], 0);
}

/* Complete typed translation of Pharaoh.exe 0x00540A10. */
void ScenarioNewGameSetup(
    ScenarioNewGameSetupContext *context)
{
    uint32_t index;
    uint32_t nameSize;
    uint32_t nameOffset;
    int32_t treasury;

    *context->victoryState = 0;
    *context->victoryForced = 0;
    *context->victoryCheated = 0;
    *context->editorConstructionTool = BuildingNone;
    ScenarioPlayerCustomInit(context->playerInit);
    NativeFlagZero004e7e10(context->playerInit->flag00ea1820);

    *context->currentPlayer = 1;
    *context->playerFlag3 = 1;
    *context->playerFlag2 = 1;
    for (index = 0; index < 12; ++index)
        context->resetStepsBeforeInvasion[index](context->userData);
    ScenarioInvasionAmountsClear(context->invasionReset);
    ScenarioWalkerNameInit(context->walkerNameInit);
    for (index = 0; index < 2; ++index)
        context->resetStepsAfterWalkerNames[index](context->userData);
    ScenarioRuntimeStateReset(context->runtimeReset);

    if (*context->editorMode == EditorModeMapEditor) {
        *context->currentClimate = 0;
        for (index = 0; index < 2; ++index)
            context->editorStepsBeforeCityInit[index](context->userData);
        EmpireObjectsInitCities(context->empireCityInit);
        context->editorStepAfterCityInit(context->userData);
        WalkerReservedInitialize(context->walkerReservedInit);
    }

    context->initializeCustomScenario(context->userData);
    *context->currentPlayer = 1;
    nameSize = TerminatedSize(context->currentPlayerName);
    *context->playerFlag3 = 1;
    nameOffset = 0;
    while (nameSize - nameOffset >= 4) {
        const uint8_t *source = (const uint8_t *)(const void *)(
            context->currentPlayerName + nameOffset);
        context->playerName[nameOffset + 0] = (char)source[0];
        context->playerName[nameOffset + 1] = (char)source[1];
        context->playerName[nameOffset + 2] = (char)source[2];
        context->playerName[nameOffset + 3] = (char)source[3];
        nameOffset += 4;
    }
    treasury = *context->playerTreasury;
    *context->playerFlag2 = 1;
    while (nameOffset < nameSize) {
        context->playerName[nameOffset] =
            context->currentPlayerName[nameOffset];
        ++nameOffset;
    }
    *context->playerNameInitialized = 1;
    *context->playerTreasury = AdjustByPercentage(treasury,
        context->difficultyPercentages[*context->difficultyIndex]);
}
