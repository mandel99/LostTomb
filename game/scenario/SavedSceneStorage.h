#pragma once

#include "scenario/SavedChunks.h"
#include "scenario/SavedGameIo.h"
#include "scenario/SavedHistory.h"
#include "scenario/ScenarioMetadata.h"
#include "scenario/MissionRecords.h"
#include "scenario/SavedGameUpgrades.h"
#include "runtime/GameFileUpgrade.h"
#include "rendering/MonumentSceneData.h"
#include "commerce/EmpireQueries.h"

typedef struct SavedSceneMemory {
    void *userData;
    void *(*allocate)(void *userData, uint32_t bytes);
    void (*release)(void *userData, void *allocation);
} SavedSceneMemory;

/* Views of established native chunk layouts. Other payloads remain opaque
 * serialized bytes until their consumers provide a qualified type. */
typedef struct SavedSceneViews {
    uint32_t *images, *terrain, *serviceVisits;
    uint8_t *buildingTypeGrid, *buildingDamageGrid, *elevationGrid;
    uint16_t *heatGrid; /* Lifecycle views the same cells as signed WORDs. */
    uint8_t *edges, *properties, *canalWater, *random;
    uint8_t *variationTag, *meadowValue, *fertility;
    int8_t *heightValues;
    int16_t *buildingIds, *walkerIds;
    WalkerRecord *walkers;
    BuildingRecord *buildings;
    CityRecord *players;
    int32_t *currentPlayer, *cityOrientation;
    int32_t *cameraX, *cameraY; /* 0x00BCA2BC/0x00BCA2C0, the city view's camera tile */
    EmpireRoute *routes;
    BuildingStorageRecord *storages;
    EmpireCityRecord *empireCities;
    EmpireObjectRecord *empireObjects;
    SavedHistory *historySnapshots;
    FloodplainSettings *floodplainSettings;
    MonumentSpotAnimation *workSpots[4];
    ScenarioMetadata *metadata;
    uint8_t *gameIsReplay;
} SavedSceneViews;

typedef struct SavedSceneStorage {
    SavedSceneMemory memory;
    void *allocation;
    uint32_t allocationBytes;
    void *destinations[SavedSceneChunks];
    SettingsFile *settings;
    SavedSceneViews view;
    /* ChunkMissionRecords is the first 12 bytes of started, inside this live owner. */
    MissionRecordsState missionRecords;
    /* Derived native global not serialized in the 181 payload slots. */
    uint8_t pyramidSpeedupActive;
    /* 0x00D05640: the 41 walker name counters, slot i at +4 i, saved as 41
       separate chunks that all point here. */
    int32_t walkerNames[41];
    MonumentSceneData monumentData;
} SavedSceneStorage;

/* Open a fresh owner once, with native initial work-spot scripts; close it
 * before reuse. NULL memory selects the
 * CRT heap. The allocator must provide normal C allocation alignment.
 * Chunks 0..3 and 174 alias live settings. Headers 4..6 belong to the IO context
 * and are NULL until bind_reader. No serialized process pointer is followed. */
/* The counter of the next name of a walker kind; slots count down from the
   Egyptians (40) to the Bedouins (4) and the extra enemies (3 to 0). */
int32_t *SavedSceneNameCounter(const SavedSceneStorage *s, uint32_t slot);

int32_t SavedSceneStorageOpen(SavedSceneStorage *storage,
    SettingsFile *settings, const SavedSceneMemory *memory);

/* Release route samples, histories and other child allocations with their
 * own C owners first. This releases only the payload arena, not those children
 * or the borrowed settings/IO contexts. */
void SavedSceneStorageClose(SavedSceneStorage *storage);

/* Connect the real 181-chunk IO reader to these live buffers. Required read
 * operations (upgrades, routes, work spots) remain caller-owned and intact. */
void SavedSceneBindReader(SavedSceneStorage *storage,
    SavedGameIo *io, SavedGameReadContext *read,
    const ChunkMigrationRecord *messageMigrations,
    const ChunkMigrationRecord *eventMigrations,
    const ChunkIoContext *external,
    const CompressedChunkState *compressed);

/* Bind the upgrade buffers owned by this scene, including chunk 175's parent.
 * Other inputs (scripts, dynamic histories, constants and current-player
 * dependent state) remain caller-owned. The read context must be bound too. */
void SavedSceneBindUpgrades(SavedSceneStorage *storage,
    SavedGameUpgradeBindings *bindings);

/* Bind the five work-spot absence repairs to this scene and C program data.
 * The caller retains ownership of the random generator. */
void SavedSceneBindWorkSpots(SavedSceneStorage *storage,
    SavedGameSpotBindings *bindings);
