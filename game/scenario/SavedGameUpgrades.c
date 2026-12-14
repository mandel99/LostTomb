#include "scenario/SavedGameUpgrades.h"
#include "ui/CityMessageText.h"
#include "ui/CityMessageRecord.h"

/* These adapters carry context only; the native algorithms have one owner. */
#define STEP(name, expression) static void name(void *data) { \
    SavedGameUpgradeBindings *c = data; expression; }
STEP(stepEmpireObjectStates, GameFileUpgradeEmpireObjectStates(c->empireObjects))
STEP(stepFormationRequests, FormationsClearRequestEvents(c->formations + 1))
STEP(stepMessagePhrases, CityMessagesClearPhrases(c->messages))
STEP(stepGranaryTotals, NativePlayerGranaryTotalsMove(c->read->players, 2))
STEP(stepPlayerCounts, GameFileUpgradeWidenPlayerCounts((UpgradePlayerRecord *)(void *)c->read->players))
STEP(stepEmpireCities, GameFileRelayoutEmpireCities(c->empireCities))
STEP(stepPlayers, GameFileRelayoutPlayers((UpgradePlayerRecord *)(void *)c->read->players))
STEP(stepBuildings, BuildingsMigrateRecordLayout(c->read->buildings))
STEP(stepStorages, GameFileRelayoutStorages(c->storages))
STEP(stepWalkerFields, GameFileUpgradeClearWalkerFields((UpgradeWalkerRecord *)(void *)((uint8_t *)(c->walkers + 1) + 2)))
STEP(stepMessageTexts, GameFileUpgradeMessageTextIds(c->messages))
static void stepWalkerNames(void *data)
{
    SavedGameUpgradeBindings *c = data;
    WalkerNameCounters counters;
    for (int32_t i = 0; i < WalkerNameCounterCount; ++i)
        counters.bySlot[i] = *c->nameCounters[i];
    SavedWalkerNamesRepair(c->walkers, c->read->buildings, c->formations, &counters);
    for (int32_t i = 0; i < WalkerNameCounterCount; ++i)
        *c->nameCounters[i] = counters.bySlot[i];
}
STEP(stepWarshipSources, WalkerSaveWarshipSources(c->walkers))
STEP(stepSavedPairs, NativeSavedPairsReset(c->savedPairs))
STEP(stepEventFields, GameFileUpgradeEventFields((UpgradeEventRecord *)(void *)c->events->reason))
STEP(stepMonumentFields, MonumentsResetRuntimeFields(c->read->buildings,
    *c->pyramidStyle, c->pyramidParts, c->mastabaParts, c->sphinxCompleted))
STEP(stepFormationTargets, FormationsClearTicksWithoutTarget(c->formations + 1))
STEP(stepShipWalkerIds, GameFileRebuildShipWalkerIds(c->formations, c->walkers))
STEP(stepBuildingFields, BuildingsResetRuntimeFields(c->read->buildings))
STEP(stepKnownResources, NativePlayerKnownResourcesClear(&c->read->players[*c->read->currentPlayer]))
STEP(stepEventResources, SavedEventsUpgradeResources(c->eventCount, c->events,
    c->resourcePrices, c->defaultResourcePrices))
STEP(stepEmpireObjectFlags, GameFileUpgradeEmpireObjectFlags(c->empireObjects))
STEP(stepZooAccess, BuildingsClearZooAccess(c->read->buildings))
STEP(stepSquareShows, NativePlayerSquareShowsClear(c->read->players))
STEP(stepWorkshopTables, NativePlayerWorkshopTablesWiden(c->read->players))
STEP(stepBuildingOrientation, GameFileUpgradeBuildingOrientation((UpgradeBuildingRecord *)(void *)c->read->buildings))
#undef STEP

/* Native004D3C20; complete children004E59C0 and004E5B90 execute here. */
void GameFileUpgradeObeliskWorkSpots(SavedGameUpgradeBindings *c)
{
    const int32_t id = ObeliskFirstUnfinished(c->read->buildings,
        c->read->players, c->read->currentPlayer);
    if (id != 0)
        ObeliskResetWorkSpots(c->read->buildings[id].buildingType,
            c->smallObeliskSpots, c->largeObeliskSpots,
            c->monumentScripts, MonumentAnimationScriptCount,
            c->crtRandom);
}

static void stepObeliskWorkSpots(void *data)
{
    GameFileUpgradeObeliskWorkSpots(data);
}

static void Histories(void *data, int32_t mode)
{
    SavedGameUpgradeBindings *const c = data;
    SavedHistoriesTransfer(c->histories, c->historySnapshots,
        (uint8_t)mode, c->historyMemory);
}

static void Records(void *data)
{
    SavedGameUpgradeBindings *const c = data;
    MissionRecordsReset(c->missionRecords);
}

void SavedGameBindUpgradeSteps(SavedGameReadOperations *ops,
    SavedGameUpgradeBindings *bindings)
{
    static const struct { enum SavedGameUpgrade step;
        SavedGameStep apply; } steps[] = {
        {SaveStepEmpireObjectStates,stepEmpireObjectStates},{SaveStepFormationRequests,stepFormationRequests},{SaveStepMessagePhrases,stepMessagePhrases},
        {SaveStepGranaryTotals,stepGranaryTotals},{SaveStepPlayerCounts,stepPlayerCounts},
        {SaveStepEmpireCities,stepEmpireCities},{SaveStepBuildings,stepBuildings},
        {SaveStepPlayers,stepPlayers},{SaveStepObeliskWorkSpots,stepObeliskWorkSpots},
        {SaveStepStorages,stepStorages},{SaveStepWalkerFields,stepWalkerFields},
        {SaveStepMessageTexts,stepMessageTexts},{SaveStepWalkerNames,stepWalkerNames},
        {SaveStepWarshipSources,stepWarshipSources},{SaveStepSavedPairs,stepSavedPairs},{SaveStepEventFields,stepEventFields},
        {SaveStepMonumentFields,stepMonumentFields},{SaveStepFormationTargets,stepFormationTargets},
        {SaveStepShipWalkerIds,stepShipWalkerIds},{SaveStepBuildingFields,stepBuildingFields},{SaveStepKnownResources,stepKnownResources},
        {SaveStepEventResources,stepEventResources},{SaveStepEmpireObjectFlags,stepEmpireObjectFlags},
        {SaveStepZooAccess,stepZooAccess},{SaveStepSquareShows,stepSquareShows},
        {SaveStepWorkshopTables,stepWorkshopTables},{SaveStepBuildingOrientation,stepBuildingOrientation}
    };
    for (uint32_t i = 0; i < sizeof(steps)/sizeof(steps[0]); ++i) {
        ops->upgrade[steps[i].step] = steps[i].apply;
        ops->upgradeUserData[steps[i].step] = bindings;
    }
    ops->applyLoadedSettings = Histories;
    ops->settingsUserData = bindings;
    ops->resetMissionRecords = Records;
    ops->resetRecordsUserData = bindings;
}

#define SPOT_STEP(name, function, member) static void name(void *data) { \
    SavedGameSpotBindings *c = data; \
    function(c->member, c->scripts, MonumentAnimationScriptCount, c->random); }
SPOT_STEP(caesareum, CaesareumResetWorkSpots, caesareum)
SPOT_STEP(lighthouse, LighthouseResetWorkSpots, lighthouse)
SPOT_STEP(library, LibraryResetWorkSpots, library)
SPOT_STEP(abuSimbel, AbuSimbelResetWorkSpots, abuSimbel)
SPOT_STEP(royalTombs, RoyalTombResetWorkSpots, royalTombs)
#undef SPOT_STEP

void SavedGameBindWorkSpotSteps(SavedGameReadOperations *ops,
    SavedGameSpotBindings *bindings)
{
    static const SavedGameStep methods[5] = {
        caesareum, lighthouse, library, abuSimbel, royalTombs
    };
    for (uint32_t i = 0; i < 5; ++i) {
        ops->resetWorkSpots[i] = methods[i];
        ops->resetSpotsUserData[i] = bindings;
    }
}
