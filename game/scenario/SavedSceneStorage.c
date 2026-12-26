#include "scenario/SavedSceneStorage.h"

#include <stddef.h>
#include <stdlib.h>
#include <string.h>

#include "scenario/SavedSceneNative.h"
#include "scenario/ScenarioMetadata.h"

_Static_assert(sizeof(BuildingRecord) == 264 &&
    sizeof(WalkerRecord) == 388 &&
    sizeof(CityRecord) == 18904 &&
    sizeof(SavedHistory) == 820 &&
    sizeof(FloodplainSettings) == 36,
    "saved scene record shapes changed");

static void *Allocate(void *userData, uint32_t bytes)
{ (void)userData; return malloc(bytes); }
static void Release(void *userData, void *allocation)
{ (void)userData; free(allocation); }

static uint32_t AlignPayload(uint32_t offset)
{
    union PayloadAlignment { long double real; uint64_t integer; void *pointer; };
    const uint32_t alignment = _Alignof(union PayloadAlignment);
    return (offset + alignment - 1u) / alignment * alignment;
}

/* 0x00E38EBC lies in the settings block, yet every saved game carries it. */
static int ArenaChunk(uint32_t index)
{ return index > ChunkSchema && index != ChunkIsCustomScenario &&
    index != ChunkDifficulty && index != ChunkMissionRecords; }

/* Native keeps the building-id grid 0x00B4E6FC directly after the walker
   grid 0x00B350DC. The editor's map flags of unset points (bytes 255, 255)
   index past the walker grid (0x00494800), so the arena keeps that
   neighbour: the building ids follow the walker ids, not the chunk order. */
/* The walker update cycle 0x00489B70 leaves 0x00D056F8 at 2000, so the
   writes through walkers[current] outside it (0x004BBE5C, 0x00497B90)
   land on the route steps 0x00C8AD38 that follow the walker table; the
   route walker ids 0x00D04E58 come after the steps. */
static uint32_t ArenaOrder(uint32_t position)
{
    if (position >= ChunkBuildingIds && position < ChunkWalkerIds)
        return position + 1u;
    if (position == ChunkRouteWalkerIds) return ChunkRouteSteps;
    if (position == ChunkRouteSteps) return ChunkRouteWalkerIds;
    return position == ChunkWalkerIds ? ChunkBuildingIds : position;
}

/* The empire file read 0x00443EA0 fills the routes 0x00776FB0 with 0x4C90
   bytes, 0xD48 more than the 50 routes: native memory continues with a
   DWORD, the chunk 0x0077AEFC and the chunk 0x0077AF00, which take that
   tail. The arena keeps those two chunks at their native distance after
   the routes, inside the routes' span. */
static int RouteTailChunk(uint32_t index)
{ return index == ChunkNextTradeBoat || index == ChunkTradeBoats; }
static uint32_t NativeDistance(uint32_t index, uint32_t base)
{ return savedSceneNativeAddresses[index] - savedSceneNativeAddresses[base]; }
static uint32_t ArenaBytes(const ChunkDescriptor *shape, uint32_t index)
{
    if (index == ChunkEmpireRoutes)
        return NativeDistance(ChunkTradeBoats, ChunkEmpireRoutes) +
            (uint32_t)shape[ChunkTradeBoats].elementSize *
            (uint32_t)shape[ChunkTradeBoats].elementCount;
    return (uint32_t)shape[index].elementSize * (uint32_t)shape[index].elementCount;
}

static void BindViews(SavedSceneStorage *s)
{
    void **const d = s->destinations;
    s->view = (SavedSceneViews){
        .images=d[ChunkImages], .edges=d[ChunkEdges], .buildingIds=d[ChunkBuildingIds], .terrain=d[ChunkTerrain],
        .buildingDamageGrid=d[ChunkBuildingDamage],
        .elevationGrid=d[ChunkElevation],
        .heatGrid=d[ChunkHeat],
        .canalWater=d[ChunkCanalWater], .walkerIds=d[ChunkWalkerIds], .properties=d[ChunkFootprints],
        .buildingTypeGrid=d[ChunkBuildingTypes],
        .random=d[ChunkRandom], .heightValues=d[ChunkDesirability], .walkers=d[ChunkWalkers],
        .players=d[ChunkCities], .currentPlayer=d[ChunkCurrentCity], .buildings=d[ChunkBuildings],
        .cityOrientation=d[ChunkCityOrientation], .cameraX=d[ChunkCameraX], .cameraY=d[ChunkCameraY], .empireCities=d[ChunkEmpireCities], .metadata=d[ChunkScenario],
        .storages=d[ChunkStorages], .historySnapshots=d[ChunkHistory], .empireObjects=d[ChunkEmpireObjects],
        .routes=d[ChunkEmpireRoutes], .meadowValue=d[ChunkMeadow], .variationTag=d[ChunkVariation],
        .floodplainSettings=d[ChunkFloodplain], .serviceVisits=d[ChunkServiceVisits],
        .gameIsReplay=d[ChunkGameIsReplay], .fertility=d[ChunkFertility],
        .workSpots={d[ChunkSmallObeliskSpots],d[ChunkLargeObeliskSpots],d[ChunkSphinxSpots],d[ChunkSunTempleSpots]}
    };
}

static uint32_t NameChunk(uint32_t slot)
{
    return slot >= 20u ? ChunkCitizenNames + (40u - slot) :
        slot >= 4u ? ChunkArchitectNames + (19u - slot) :
        ChunkFirstEnemyExtraNames + (3u - slot);
}

int32_t *SavedSceneNameCounter(const SavedSceneStorage *s, uint32_t slot)
{
    return s->destinations[NameChunk(slot)];
}

int32_t SavedSceneStorageOpen(SavedSceneStorage *s,
    SettingsFile *settings, const SavedSceneMemory *memory)
{
    ChunkDescriptor shape[SavedSceneChunks];
    uint32_t bytes = 0;
    memset(s, 0, sizeof(*s));
    s->memory = memory != NULL ? *memory :
        (SavedSceneMemory){NULL,Allocate,Release};
    s->settings = settings;
    SavedGameSchemaBind(shape, s->destinations, NULL, NULL);
    for (uint32_t position=0; position<SavedSceneChunks; ++position) {
        const uint32_t i = ArenaOrder(position);
        if (ArenaChunk(i) && !RouteTailChunk(i)) {
            bytes = AlignPayload(bytes);
            bytes += ArenaBytes(shape, i);
        }
    }
    s->allocation = s->memory.allocate(s->memory.userData, bytes);
    if (s->allocation == NULL) return 0;
    s->allocationBytes = bytes;
    memset(s->allocation, 0, bytes);
    bytes = 0;
    for (uint32_t position=0; position<SavedSceneChunks; ++position) {
        const uint32_t i = ArenaOrder(position);
        if (ArenaChunk(i) && !RouteTailChunk(i)) {
            bytes = AlignPayload(bytes);
            s->destinations[i] = (uint8_t *)s->allocation + bytes;
            bytes += ArenaBytes(shape, i);
        }
    }
    s->destinations[ChunkNextTradeBoat] =
        (uint8_t *)s->destinations[ChunkEmpireRoutes] +
        NativeDistance(ChunkNextTradeBoat, ChunkEmpireRoutes);
    s->destinations[ChunkTradeBoats] =
        (uint8_t *)s->destinations[ChunkEmpireRoutes] +
        NativeDistance(ChunkTradeBoats, ChunkEmpireRoutes);
    s->destinations[ChunkMissionId] = &settings->missionId;
    s->destinations[ChunkCampaign] = &settings->campaign;
    s->destinations[ChunkPreviousCampaignLink] = &settings->previousCampaignLink;
    s->destinations[ChunkCampaignLink] = &settings->campaignLink;
    s->destinations[ChunkIsCustomScenario] = &settings->isCustomScenario;
    s->destinations[ChunkDifficulty] = &settings->difficulty;
    s->destinations[ChunkMissionRecords] = &s->missionRecords.started;
    for (uint32_t slot = 0; slot < 41u; ++slot)
        s->destinations[NameChunk(slot)] = &s->walkerNames[slot];
    BindViews(s);
    MonumentSpotAnimation *const spots[9] = {
        s->destinations[ChunkSmallObeliskSpots], s->destinations[ChunkLargeObeliskSpots], s->destinations[ChunkSphinxSpots],
        s->destinations[ChunkSunTempleSpots], s->destinations[ChunkLibrarySpots], s->destinations[ChunkAbuSimbelSpots],
        s->destinations[ChunkCaesareumSpots], s->destinations[ChunkLighthouseSpots], s->destinations[ChunkRoyalTombSpots]
    };
    MonumentSceneDataInitialize(&s->monumentData, spots);
    return 1;
}

void SavedSceneStorageClose(SavedSceneStorage *s)
{
    if (s->allocation != NULL)
        s->memory.release(s->memory.userData, s->allocation);
    memset(s, 0, sizeof(*s));
}

void SavedSceneBindReader(SavedSceneStorage *s,
    SavedGameIo *io, SavedGameReadContext *read,
    const ChunkMigrationRecord *messages,
    const ChunkMigrationRecord *events,
    const ChunkIoContext *external,
    const CompressedChunkState *compressed)
{
    SavedGameIoBind(io, read, s->destinations,
        messages, events, external, compressed);
    s->destinations[ChunkFileVersion] = &io->chunks.fileVersion;
    s->destinations[ChunkSchemaPresent] = &io->chunks.storedSchemaPresent;
    s->destinations[ChunkSchema] = io->stored;
    read->settings = s->settings;
    read->buildings = s->view.buildings;
    read->players = s->view.players;
    read->currentPlayer = s->view.currentPlayer;
    read->routes = s->view.routes;
    for (uint32_t i=0; i<4; ++i) read->workSpots[i] = s->view.workSpots[i];
    ScenarioMetadata *const metadata =
        s->view.metadata;
    read->allowedBuildings = metadata->allowedBuildings;
    read->predatorVariant = (uint16_t *)(void *)&metadata->predatorVariant;
    /* 0x00784D3A: entries 45..99 of the allowed buildings. */
    read->allowedBuildingsTail = &metadata->allowedBuildings[45];
    read->animationSetBytes = &metadata->monumentEra;
    read->floodplainSettings = s->view.floodplainSettings;
    read->serviceVisitGrid = s->view.serviceVisits;
    read->gameIsReplay = s->view.gameIsReplay;
    read->frogsCountdown = s->destinations[ChunkFrogsCountdown];
    read->pyramidSpeedupCountdown = s->destinations[ChunkPyramidSpeedupCountdown];
    read->mapSweepTotal = s->destinations[ChunkSweepTotal];
    read->locustsCountdown = s->destinations[ChunkLocustCountdown];
    read->mummiesMax = s->destinations[ChunkMummyLimit];
    read->hailstormCountdown = s->destinations[ChunkHailstormCountdown];
    read->mapSweepCountdown = s->destinations[ChunkSweepCountdown];
    read->pyramidSpeedupActive = &s->pyramidSpeedupActive;
}

void SavedSceneBindUpgrades(SavedSceneStorage *s,
    SavedGameUpgradeBindings *b)
{
    b->walkers = s->view.walkers;
    b->formations = s->destinations[ChunkFormations];
    for (uint32_t i = 0; i < WalkerNameCounterCount; ++i)
        b->nameCounters[i] = SavedSceneNameCounter(s, i);
    b->empireCities = (UpgradeEmpireCityRecord *)(void *)s->view.empireCities;
    b->empireObjects = (UpgradeEmpireObjectRecord *)(void *)s->view.empireObjects;
    b->storages = (UpgradeStorageRecord *)(void *)s->view.storages;
    b->messages = s->destinations[ChunkMessages];
    b->eventCount = s->destinations[ChunkEvents];
    b->events = (void *)((uint8_t *)s->destinations[ChunkEvents] + 4);
    b->resourcePrices = (int32_t (*)[2])s->destinations[ChunkResourcePrices] + 31;
    b->savedPairs = s->destinations[ChunkCityBookmarks];
    b->historySnapshots = s->view.historySnapshots;
    b->missionRecords = &s->missionRecords;
    b->smallObeliskSpots = s->monumentData.smallObelisk;
    b->largeObeliskSpots = s->monumentData.largeObelisk;
    b->monumentScripts = monumentAnimationScripts;
}

void SavedSceneBindWorkSpots(SavedSceneStorage *s,
    SavedGameSpotBindings *b)
{
    b->caesareum = s->monumentData.caesareum;
    b->lighthouse = s->monumentData.lighthouse;
    b->library = s->monumentData.library;
    b->abuSimbel = s->monumentData.abuSimbel;
    b->royalTombs = s->monumentData.royalGroups;
    b->scripts = monumentAnimationScripts;
}
