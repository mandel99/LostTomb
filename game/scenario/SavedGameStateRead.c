#include "scenario/SavedGameStateRead.h"
#include "building/BuildingTypeIds.h"

#include <stddef.h>
#include <string.h>
#include "map/GridGeometry.h"
#include "building/BuildingStateIds.h"

_Static_assert(sizeof(MonumentSpotAnimation) == 24,
    "saved work-spot record stride");
_Static_assert(sizeof(BuildingRecord) == 0x108 &&
    offsetof(BuildingRecord, buildingType) == 0x10,
    "saved building scan layout");

static void Upgrade(SavedGameReadContext *context,
    enum SavedGameUpgrade step)
{
    const SavedGameReadOperations *const ops = context->operations;
    ops->upgrade[step](ops->upgradeUserData[step] != NULL ?
        ops->upgradeUserData[step] : ops->userData);
}

void SavedGameStateRead(SavedGameReadContext *c,
    int32_t file)
{
    static const uint32_t spotCounts[4] = {10, 18, 22, 13};
    int32_t savedScripts[63];
    MonumentSpotAnimation *const spots[4] = {
        c->workSpots[0], c->workSpots[1],
        c->workSpots[2], c->workSpots[3]
    };
    const SavedGameReadOperations *const ops = c->operations;
    void *const routeData=c->operations->routeUserData!=NULL ?
        c->operations->routeUserData:c->operations->userData;
    uint32_t saved = 0;
    c->chunkIo->fileVersion = 0xa0;
    /* Native copies complete records to the stack, then restores only their
     * first DWORD at stride24. None of the other snapshot bytes is consumed. */
    for (uint32_t group = 0; group < 4; ++group) {
        if (group == 1) c->chunkIo->storedSchemaPresent = 0;
        for (uint32_t i = 0; i < spotCounts[group]; ++i)
            savedScripts[saved++] = spots[group][i].script;
    }
    ScenarioRouteSamplesFree(c->routes, 50, routeData,
        ops->freeRouteSamples);
    for (int32_t i = 0; i < 0xb5; ++i) {
        if (c->chunkIo->fileVersion < 0x9a && i == 0xaf) {
            ops->resetMissionRecords(ops->resetRecordsUserData != NULL ?
                ops->resetRecordsUserData : ops->userData);
            break;
        }
        if (ChunkReadMigrate(c->chunkIo, i,
                c->descriptors, file) == 0) return;
    }
    c->routes[0].pointCount = 0;
    c->routes[0].pathLength = 0;
    ScenarioRoutesRebuild(c->routes, 50, routeData,
        ops->rebuildRoute);
    int32_t version = c->chunkIo->fileVersion;
    if (c->chunkIo->fileVersion < 0x75)
        for (uint32_t i = 0; i < 100; ++i)
            c->allowedBuildings[i] = (uint16_t)(i < 50);
    if (version < 0x97) *c->predatorVariant = 0;

#define UPGRADE_BEFORE(limit, step) \
    if (version < (limit)) { \
        Upgrade(c, (step)); version = c->chunkIo->fileVersion; \
    }
    UPGRADE_BEFORE(0x76, SaveStepEmpireObjectStates)
    UPGRADE_BEFORE(0x78, SaveStepFormationRequests)
    UPGRADE_BEFORE(0x79, SaveStepMessagePhrases)
    UPGRADE_BEFORE(0x7a, SaveStepGranaryTotals)
    UPGRADE_BEFORE(0x7b, SaveStepPlayerCounts)
    if (version < 0x7c) {
        Upgrade(c, SaveStepEmpireCities);
        Upgrade(c, SaveStepPlayers);
        Upgrade(c, SaveStepBuildings);
        Upgrade(c, SaveStepStorages);
        version = c->chunkIo->fileVersion;
    }
    if (version < 0x7d) {
        FloodplainSettingsSetDefaults(c->floodplainSettings);
        version = c->chunkIo->fileVersion;
    }
    if (version < 0x84)
        FloodplainSettingsResetNextQuality(c->floodplainSettings);
    ops->applyLoadedSettings(ops->settingsUserData != NULL ?
        ops->settingsUserData : ops->userData, 1);
    if (c->chunkIo->fileVersion < 0x7f) Upgrade(c, SaveStepWalkerFields);
    version = c->chunkIo->fileVersion;
    if (c->chunkIo->fileVersion < 0x80)
        memset(c->serviceVisitGrid, 0, (size_t)MapGridWidth * MapGridWidth * sizeof(uint32_t));
    if (version < 0x81) Upgrade(c, SaveStepMessageTexts);
    Upgrade(c, SaveStepWalkerNames);
    version = c->chunkIo->fileVersion;
    if (c->chunkIo->fileVersion < 0x85) *c->gameIsReplay = 0;
    if (c->chunkIo->fileVersion < 0x86)
        c->players[*c->currentPlayer].difficulty = c->settings->difficulty;
    UPGRADE_BEFORE(0x88, SaveStepObeliskWorkSpots)
    UPGRADE_BEFORE(0x8b, SaveStepWarshipSources)
    UPGRADE_BEFORE(0x8f, SaveStepSavedPairs)
    UPGRADE_BEFORE(0x90, SaveStepEventFields)
    if (version < 0x92) {
        Upgrade(c, SaveStepMonumentFields);
        Upgrade(c, SaveStepFormationTargets);
        version = c->chunkIo->fileVersion;
    }
    if (version < 0x93)
        c->floodplainSettings->lastQuality = c->floodplainSettings->quality;
    UPGRADE_BEFORE(0x94, SaveStepShipWalkerIds)
    UPGRADE_BEFORE(0x95, SaveStepBuildingFields)
    UPGRADE_BEFORE(0x96, SaveStepKnownResources)
    UPGRADE_BEFORE(0x98, SaveStepEventResources)
    UPGRADE_BEFORE(0x99, SaveStepEmpireObjectFlags)
    if (version < 0x9b) {
        Upgrade(c, SaveStepZooAccess);
        Upgrade(c, SaveStepSquareShows);
        memset(c->allowedBuildingsTail, 0, 110);
        version = c->chunkIo->fileVersion;
    }
    UPGRADE_BEFORE(0x9c, SaveStepWorkshopTables)
#undef UPGRADE_BEFORE
    if (version < 0x9d) {
        *c->mapSweepCountdown = 0;
        *c->frogsCountdown = 0;
        *c->pyramidSpeedupCountdown = 0;
        c->animationSetBytes[0] = 1;
    }
    if (version < 0x9e) *c->mapSweepTotal = 0;
    if (version < 0x9f) c->animationSetBytes[1] = 0;
    if (version < 0xa0) {
        *c->locustsCountdown = 0;
        Upgrade(c, SaveStepBuildingOrientation);
        *c->mummiesMax = 10;
        *c->hailstormCountdown = 0;
    }
    uint8_t present[5] = {0};
    for (uint32_t id = 1; id < 4000; ++id) {
        const BuildingRecord *const b = &c->buildings[id];
        if (b->state != BuildingStateInUse) continue;
        switch (b->buildingType) {
        case Caesareum: present[0] = 1; break;
        case Lighthouse: present[1] = 1; break;
        case AlexandriaLibrary: present[2] = 1; break;
        case AbuSimbel: present[3] = 1; break;
        case SmallRoyalTomb: case MediumRoyalTomb: case LargeRoyalTomb: case GrandRoyalTomb:
            present[4] = 1; break;
        default: break;
        }
    }
    for (uint32_t i = 0; i < 5; ++i)
        if (present[i] == 0)
            ops->resetWorkSpots[i](ops->resetSpotsUserData[i] != NULL ?
                ops->resetSpotsUserData[i] : ops->userData);
    saved = 0;
    for (uint32_t group = 0; group < 4; ++group)
        for (uint32_t i = 0; i < spotCounts[group]; ++i)
            spots[group][i].script = savedScripts[saved++];
    *c->pyramidSpeedupActive = (uint8_t)(*c->pyramidSpeedupCountdown > 0);
}
