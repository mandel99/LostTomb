#pragma once

#include "scenario/SavedGameStateRead.h"
#include "scenario/SavedHistory.h"
#include "scenario/SavedWalkerNames.h"
#include "scenario/SavedEventUpgrade.h"
#include "runtime/GameFileUpgrade.h"
#include "core/StaticObjects.h"
#include "scenario/PlayerRelayout.h"
#include "monuments/ObeliskQueries.h"
#include "scenario/MissionRecords.h"
#include "military/FormationRecord.h"

typedef struct SavedGameUpgradeBindings {
    SavedGameReadContext *read;
    WalkerRecord *walkers;
    FormationRecord *formations;
    int32_t *nameCounters[WalkerNameCounterCount]; /* each is a saved chunk of its own */
    UpgradeEmpireCityRecord *empireCities;
    UpgradeEmpireObjectRecord *empireObjects;
    UpgradeStorageRecord *storages;
    CityMessageRecord *messages;
    ScenarioEvent *events;
    const int16_t *eventCount;
    int32_t (*resourcePrices)[2]; /* resources31..35 */
    const int32_t (*defaultResourcePrices)[2];
    const int32_t *pyramidStyle, *pyramidParts, *mastabaParts;
    int32_t *sphinxCompleted;
    int32_t (*savedPairs)[2]; /* four native pairs */
    DynamicQueueSlot *histories;
    SavedHistory *historySnapshots;
    const HistoryMemory *historyMemory;
    const MonumentWorkSpotBinding *smallObeliskSpots, *largeObeliskSpots;
    const MonumentAnimScript *monumentScripts; /*253 native records */
    CrtRandom *crtRandom; /* 0x00604950 */
    MissionRecordsState *missionRecords;
} SavedGameUpgradeBindings;

/* Binds all27 upgrade children of004D41E0 without replacing the route/work-spot
 * contexts. The caller owns the buffers, scripts, spot bindings and CRT seed. */
void SavedGameBindUpgradeSteps(SavedGameReadOperations *ops,
    SavedGameUpgradeBindings *bindings);
void GameFileUpgradeObeliskWorkSpots(SavedGameUpgradeBindings *bindings);

typedef struct SavedGameSpotBindings {
    const MonumentWorkSpotBinding *caesareum, *lighthouse, *library, *abuSimbel;
    const MonumentWorkSpotGroup *royalTombs; /*25 groups of3 */
    const MonumentAnimScript *scripts; /*253 records */
    CrtRandom *random; /* 0x00604950 */
} SavedGameSpotBindings;

/* The five absence repairs at the end of004D41E0. */
void SavedGameBindWorkSpotSteps(SavedGameReadOperations *ops,
    SavedGameSpotBindings *bindings);
