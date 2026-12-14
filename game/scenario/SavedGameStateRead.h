#pragma once

#include "commerce/EmpireQueries.h"
#include "scenario/ScenarioStateRead.h"
#include "scenario/ScenarioInitCustom.h"
#include "runtime/SettingsIni.h"
#include "building/TypeQueries.h"
#include "rendering/MonumentSpotAnimation.h"
#include "simulation/FloodSettings.h"

typedef void (*SavedGameStep)(void *userData);

/* Ordered legacy calls in native 0x004D41E0. Slots own typed C adapters,
 * never native-address calls or a fallback to an IL interpreter. */
enum SavedGameUpgrade {
    SaveStepEmpireObjectStates,       /* 004D17E0 */
    SaveStepFormationRequests,       /* 004D1840 */
    SaveStepMessagePhrases,       /* 004D1860 */
    SaveStepGranaryTotals,       /* 004D1880 */
    SaveStepPlayerCounts,       /* 004D18B0 */
    SaveStepEmpireCities, /* 004D18F0 */
    SaveStepPlayers,  /* 004D1AD0 */
    SaveStepBuildings, /* 004D2FA0 */
    SaveStepStorages,  /* 004D3200 */
    SaveStepWalkerFields,       /* 004D32D0 */
    SaveStepMessageTexts,       /* 004D32A0 */
    SaveStepWalkerNames, /* 004D32F0 */
    SaveStepObeliskWorkSpots,       /* 004D3C20 */
    SaveStepWarshipSources,       /* 004D3CC0 */
    SaveStepSavedPairs,       /* 004DE140 */
    SaveStepEventFields,       /* 004D3D80 */
    SaveStepMonumentFields, /* 004D3DA0 */
    SaveStepFormationTargets, /* 004D3F40 */
    SaveStepShipWalkerIds,       /* 004D3D00 */
    SaveStepBuildingFields,       /* 004D3F60 */
    SaveStepKnownResources,       /* 004D4040 */
    SaveStepEventResources,       /* 004D40C0 */
    SaveStepEmpireObjectFlags,       /* 004D19E0 */
    SaveStepZooAccess, /* 004D4080 */
    SaveStepSquareShows, /* 004D40A0 */
    SaveStepWorkshopTables,       /* 004D1A70 */
    SaveStepBuildingOrientation,       /* 004D4180 */
    SaveUpgradeCount
};

typedef struct SavedGameReadOperations {
    void *userData;
    ScenarioRouteFree freeRouteSamples; /* 0x00561A2B */
    ScenarioRouteRebuild rebuildRoute; /* 0x004D4720 */
    SavedGameStep resetMissionRecords; /* 0x004D3C40 */
    void (*applyLoadedSettings)(void *userData, int32_t mode); /* 0x004D0A40 */
    SavedGameStep upgrade[SaveUpgradeCount];
    /* Caesareum, lighthouse, library, Abu Simbel, royal tombs. */
    SavedGameStep resetWorkSpots[5]; /* 0x00420D10 0x00421010 0x004206A0 0x004209E0 0x004212F0 */
    /* C integration contexts; a null override retains the shared userData. */
    void *upgradeUserData[SaveUpgradeCount];
    void *settingsUserData;
    void *resetRecordsUserData;
    void *resetSpotsUserData[5];
    void *routeUserData;
} SavedGameReadOperations;

typedef struct SavedGameReadContext {
    ChunkIoContext *chunkIo;
    ChunkDescriptor *descriptors; /* 0x005E09A0 */
    EmpireRoute *routes; /* 0x00776FB0, 50 native records */
    BuildingRecord *buildings; /* 0x007999D8, 4000 native records */
    MonumentSpotAnimation *workSpots[4]; /* 0x005E45B0 0x005E46A0 0x005C1140 0x005C1350: 10,18,22,13 records */
    SettingsFile *settings; /* 0x00E38E58 */
    CityRecord *players; /* 0x00EA1870 */
    const int32_t *currentPlayer; /* 0x00EAAC28 */
    uint16_t *allowedBuildings; /* 0x00784CE0, 100 words; first50 default to1 */
    uint16_t *predatorVariant; /* 0x00784B94 */
    void *serviceVisitGrid; /* 0x00978D9C, 0x32c40 bytes */
    uint8_t *gameIsReplay; /* 0x007027B4 */
    FloodplainSettings *floodplainSettings; /* 0x00D38360 */
    void *allowedBuildingsTail; /* 0x00784D3A, 110 bytes */
    int32_t *mapSweepCountdown; /* 0x0078D7B0 */
    int32_t *frogsCountdown; /* 0x0078D7A8 */
    int32_t *pyramidSpeedupCountdown; /* 0x0078D7A4 */
    int32_t *mapSweepTotal; /* 0x0078D7AC */
    int32_t *locustsCountdown; /* 0x0078D79C */
    int32_t *mummiesMax; /* 0x0078D798 */
    int32_t *hailstormCountdown; /* 0x0078D7A0 */
    uint8_t *animationSetBytes; /* 0x00784CBC, two separately written bytes */
    uint8_t *pyramidSpeedupActive; /* 0x00EAAF5C */
    const SavedGameReadOperations *operations;
} SavedGameReadContext;

/* Complete typed C reuse of Unit01821.c, native 0x004D41E0.
 * Full saved-state reader; distinct from map-only 0x004D4AE0. */
void SavedGameStateRead(SavedGameReadContext *context,
    int32_t file);
