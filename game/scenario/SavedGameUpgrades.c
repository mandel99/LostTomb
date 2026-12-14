#include "scenario/SavedGameUpgrades.h"
#include "ui/CityMessageText.h"

/* These adapters carry context only; the native algorithms have one owner. */
#define STEP(name, expression) static void name(void *data) { \
    SavedGameUpgradeBindings *c = data; expression; }
STEP(v76, GameFileUpgradeEmpireObjectStates(c->empireObjects))
STEP(v78, NativeRecord90SetWordMinusOne004d1840(
    (NativeRecord90 *)(void *)(c->formations + 1), 0x82))
STEP(v79, NativeRecord30SetThreeWordsMinusOne004d1860(c->messages, 0x12))
STEP(v7a, NativePlayerCopySevenDwords004d1880(c->read->players, 2))
STEP(v7b, GameFileUpgradeWidenPlayerCounts((UpgradePlayerRecord *)(void *)c->read->players))
STEP(v7cCities, GameFileRelayoutEmpireCities(c->empireCities))
STEP(v7cPlayers, GameFileRelayoutPlayers((UpgradePlayerRecord *)(void *)c->read->players))
STEP(v7cBuildings, BuildingsMigrateRecordLayout(c->read->buildings))
STEP(v7cStorages, GameFileRelayoutStorages(c->storages))
STEP(v7f, GameFileUpgradeClearWalkerFields((UpgradeWalkerRecord *)(void *)((uint8_t *)(c->walkers + 1) + 2)))
STEP(v81, GameFileUpgradeMessageTextIds((MenuMessageRecord *)(void *)c->messages))
STEP(names, SavedWalkerNamesRepair(c->walkers, c->read->buildings, c->formations, c->nameCounters))
STEP(v8b, WalkerSaveType78Sources(c->walkers))
STEP(v8f, NativePairsSetMinusOne004de140(c->savedPairs))
STEP(v90, GameFileUpgradeEventFields((UpgradeEventRecord *)(void *)c->events->reason))
STEP(v92Monuments, MonumentsResetRuntimeFields(c->read->buildings,
    *c->pyramidStyle, c->pyramidParts, c->mastabaParts, c->sphinxCompleted))
STEP(v92Formations, NativeRecord90ClearByte004d3f40(
    (NativeRecord90 *)(void *)(c->formations + 1), 0x68))
STEP(v94, GameFileRebuildShipWalkerIds((UpgradeFormationRecord *)(void *)c->formations, c->walkers))
STEP(v95, BuildingsResetRuntimeFields(c->read->buildings))
STEP(v96, NativeCurrentPlayerBlockClear004d4040(&c->read->players[*c->read->currentPlayer]))
STEP(v98, SavedEventsUpgradeResources(c->eventCount, c->events,
    c->resourcePrices, c->defaultResourcePrices))
STEP(v99, GameFileUpgradeEmpireObjectFlags(c->empireObjects))
STEP(v9bBuildings, NativeBuildingFieldClear004d4080(
    (uint8_t *)c->read->buildings, 4000, 264, 0x86))
STEP(v9bWords, NativeTwoWordsClear004d40a0((uint8_t *)c->read->players))
STEP(v9c, NativePlayerExpandWordTables004d1a70(c->read->players))
STEP(va0, GameFileUpgradeBuildingOrientation((UpgradeBuildingRecord *)(void *)c->read->buildings))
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

static void V88(void *data)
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
        {SaveV76,v76},{SaveV78,v78},{SaveV79,v79},
        {SaveV7a,v7a},{SaveV7b,v7b},
        {SaveV7cCities,v7cCities},{SaveV7cBuildings,v7cBuildings},
        {SaveV7c1ad0,v7cPlayers},{SaveV88,V88},
        {SaveV7cStorages,v7cStorages},{SaveV7f,v7f},
        {SaveV81,v81},{SaveAlways32f0,names},
        {SaveV8b,v8b},{SaveV8f,v8f},{SaveV90,v90},
        {SaveV92Monuments,v92Monuments},{SaveV92Formations,v92Formations},
        {SaveV94,v94},{SaveV95,v95},{SaveV96,v96},
        {SaveV98,v98},{SaveV99,v99},
        {SaveV9bBuildings,v9bBuildings},{SaveV9bWords,v9bWords},
        {SaveV9c,v9c},{SaveVa0,va0}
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
