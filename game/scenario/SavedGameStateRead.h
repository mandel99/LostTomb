#pragma once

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
    SaveV76,       /* 004D17E0 */
    SaveV78,       /* 004D1840 */
    SaveV79,       /* 004D1860 */
    SaveV7a,       /* 004D1880 */
    SaveV7b,       /* 004D18B0 */
    SaveV7cCities, /* 004D18F0 */
    SaveV7cPlayers,  /* 004D1AD0 */
    SaveV7cBuildings, /* 004D2FA0 */
    SaveV7cStorages,  /* 004D3200 */
    SaveV7f,       /* 004D32D0 */
    SaveV81,       /* 004D32A0 */
    SaveAlways32f0, /* 004D32F0 */
    SaveV88,       /* 004D3C20 */
    SaveV8b,       /* 004D3CC0 */
    SaveV8f,       /* 004DE140 */
    SaveV90,       /* 004D3D80 */
    SaveV92Monuments, /* 004D3DA0 */
    SaveV92Formations, /* 004D3F40 */
    SaveV94,       /* 004D3D00 */
    SaveV95,       /* 004D3F60 */
    SaveV96,       /* 004D4040 */
    SaveV98,       /* 004D40C0 */
    SaveV99,       /* 004D19E0 */
    SaveV9bBuildings, /* 004D4080 */
    SaveV9bWords, /* 004D40A0 */
    SaveV9c,       /* 004D1A70 */
    SaveVa0,       /* 004D4180 */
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
    EditorRoute *routes; /* 0x00776FB0, 50 native records */
    BuildingTypeRecord *buildings; /* 0x007999D8, 4000 native records */
    MonumentSpotAnimation *workSpots[4]; /* 0x005E45B0 0x005E46A0 0x005C1140 0x005C1350: 10,18,22,13 records */
    SettingsFile *settings; /* 0x00E38E58 */
    ScenarioPlayerRuntime *players; /* 0x00EA1870 */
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
