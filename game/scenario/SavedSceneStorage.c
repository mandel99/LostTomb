#include "scenario/SavedSceneStorage.h"

#include <stddef.h>
#include <stdlib.h>
#include <string.h>

#include "scenario/SavedSceneNative.h"
#include "scenario/ScenarioMetadata.h"

_Static_assert(sizeof(BuildingTypeRecord) == 264 &&
    sizeof(WalkerQueryRecord) == 388 &&
    sizeof(ScenarioPlayerRuntime) == 18904 &&
    sizeof(SavedHistory) == 820 &&
    sizeof(FloodplainSettings) == 36,
    "saved scene record shapes changed");
_Static_assert(sizeof(void *) != 4 ||
    (sizeof(EditorRoute) == 324 &&
     sizeof(MonumentSpotAnimation) == 24),
    "saved scene pointer record shapes changed");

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
enum { SavedChunkCustomScenario = 91 };
static int ArenaChunk(uint32_t index)
{ return index > 6 && index != SavedChunkCustomScenario && index != 174 && index != 175; }

/* Native keeps the building-id grid 0x00B4E6FC directly after the walker
   grid 0x00B350DC. The editor's map flags of unset points (bytes 255, 255)
   index past the walker grid (0x00494800), so the arena keeps that
   neighbour: the building ids follow the walker ids, not the chunk order. */
enum { SavedChunkBuildingIds = 9, SavedChunkWalkerIds = 12 };
static uint32_t ArenaOrder(uint32_t position)
{
    if (position >= SavedChunkBuildingIds && position < SavedChunkWalkerIds)
        return position + 1u;
    return position == SavedChunkWalkerIds ? SavedChunkBuildingIds : position;
}

/* The empire file read 0x00443EA0 fills the routes 0x00776FB0 with 0x4C90
   bytes, 0xD48 more than the 50 routes: native memory continues with a
   DWORD, the chunk 0x0077AEFC and the chunk 0x0077AF00, which take that
   tail. The arena keeps those two chunks at their native distance after
   the routes, inside the routes' span. */
enum { SavedChunkEmpireRoutes = 143, SavedChunkRouteTailFirst = 95,
    SavedChunkRouteTailSecond = 94 };
static int RouteTailChunk(uint32_t index)
{ return index == SavedChunkRouteTailFirst || index == SavedChunkRouteTailSecond; }
static uint32_t NativeDistance(uint32_t index, uint32_t base)
{ return savedSceneNativeAddresses[index] - savedSceneNativeAddresses[base]; }
static uint32_t ArenaBytes(const ChunkDescriptor *shape, uint32_t index)
{
    if (index == SavedChunkEmpireRoutes)
        return NativeDistance(SavedChunkRouteTailSecond, SavedChunkEmpireRoutes) +
            (uint32_t)shape[SavedChunkRouteTailSecond].elementSize *
            (uint32_t)shape[SavedChunkRouteTailSecond].elementCount;
    return (uint32_t)shape[index].elementSize * (uint32_t)shape[index].elementCount;
}

static void BindViews(SavedSceneStorage *s)
{
    void **const d = s->destinations;
    s->view = (SavedSceneViews){
        .images=d[7], .edges=d[8], .buildingIds=d[9], .terrain=d[10],
        .buildingDamageGrid=d[SavedSceneBuildingDamageGridChunk],
        .elevationGrid=d[SavedSceneElevationGridChunk],
        .heatGrid=d[SavedSceneHeatGridChunk],
        .canalWater=d[11], .walkerIds=d[12], .properties=d[13],
        .buildingTypeGrid=d[SavedSceneBuildingTypeGridChunk],
        .random=d[15], .heightValues=d[16], .walkers=d[21],
        .players=d[28], .currentPlayer=d[31], .buildings=d[32],
        .cityOrientation=d[33], .cameraX=d[43], .cameraY=d[44], .empireCities=d[50], .metadata=d[75],
        .storages=d[113], .historySnapshots=d[140], .empireObjects=d[142],
        .routes=d[143], .meadowValue=d[135], .variationTag=d[144],
        .floodplainSettings=d[147], .serviceVisits=d[148],
        .gameIsReplay=d[169], .fertility=d[170],
        .workSpots={d[171],d[172],d[146],d[149]}
    };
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
    s->destinations[SavedChunkRouteTailFirst] =
        (uint8_t *)s->destinations[SavedChunkEmpireRoutes] +
        NativeDistance(SavedChunkRouteTailFirst, SavedChunkEmpireRoutes);
    s->destinations[SavedChunkRouteTailSecond] =
        (uint8_t *)s->destinations[SavedChunkEmpireRoutes] +
        NativeDistance(SavedChunkRouteTailSecond, SavedChunkEmpireRoutes);
    s->destinations[0] = &settings->missionId;
    s->destinations[1] = &settings->campaign;
    s->destinations[2] = &settings->previousCampaignLink;
    s->destinations[3] = &settings->campaignLink;
    s->destinations[SavedChunkCustomScenario] = &settings->isCustomScenario;
    s->destinations[174] = &settings->difficulty;
    s->destinations[175] = &s->missionRecords.started;
    BindViews(s);
    MonumentSpotAnimation *const spots[9] = {
        s->destinations[171], s->destinations[172], s->destinations[146],
        s->destinations[149], s->destinations[176], s->destinations[179],
        s->destinations[177], s->destinations[178], s->destinations[180]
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
    s->destinations[4] = &io->chunks.fileVersion;
    s->destinations[5] = &io->chunks.storedSchemaPresent;
    s->destinations[6] = io->stored;
    read->settings = s->settings;
    read->buildings = s->view.buildings;
    read->players = s->view.players;
    read->currentPlayer = s->view.currentPlayer;
    read->routes = s->view.routes;
    for (uint32_t i=0; i<4; ++i) read->workSpots[i] = s->view.workSpots[i];
    ScenarioMetadata *const metadata =
        (ScenarioMetadata *)(void *)s->view.metadata;
    read->allowedBuildings = metadata->allowedBuildings;
    read->predatorVariant = (uint16_t *)(void *)&metadata->predatorVariant;
    /* 0x00784D3A: entries 45..99 of the allowed buildings. */
    read->allowedBuildingsTail = &metadata->allowedBuildings[45];
    read->animationSetBytes = &metadata->monumentEra;
    read->floodplainSettings = s->view.floodplainSettings;
    read->serviceVisitGrid = s->view.serviceVisits;
    read->gameIsReplay = s->view.gameIsReplay;
    read->frogsCountdown = s->destinations[105];
    read->pyramidSpeedupCountdown = s->destinations[106];
    read->mapSweepTotal = s->destinations[107];
    read->locustsCountdown = s->destinations[40];
    read->mummiesMax = s->destinations[173];
    read->hailstormCountdown = s->destinations[46];
    read->mapSweepCountdown = s->destinations[131];
    read->pyramidSpeedupActive = &s->pyramidSpeedupActive;
}

void SavedSceneBindUpgrades(SavedSceneStorage *s,
    SavedGameUpgradeBindings *b)
{
    b->walkers = s->view.walkers;
    b->formations = s->destinations[24];
    b->nameCounters = s->destinations[104];
    b->empireCities = s->view.empireCities;
    b->empireObjects = s->view.empireObjects;
    b->storages = s->view.storages;
    b->messages = s->destinations[77];
    b->eventCount = s->destinations[136];
    b->events = (void *)((uint8_t *)s->destinations[136] + 4);
    b->resourcePrices = (int32_t (*)[2])s->destinations[53] + 31;
    b->savedPairs = s->destinations[130];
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
