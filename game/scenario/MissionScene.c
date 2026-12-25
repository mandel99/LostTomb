#include "assets/ImageGroups.h"
#include "scenario/MissionScene.h"
#include "scenario/ScenarioMetadata.h"
#include "monuments/ObeliskQueries.h"
#include "monuments/GoalScoreLive.h"
#include "monuments/ScenarioSlots.h"
#include "monuments/PyramidImages.h"
#include "monuments/PyramidEntranceTables.h"
#include "ui/BuildingInfoLive.h"
#include "ui/CityDebugGrid.h"
#include "ui/BuildingInfoIndustryLive.h"
#include "ui/BuildingInfoActionsLive.h"
#include "ui/BuildingInfoInitBindings.h"
#include "runtime/CameraScroll.h"
#include "building/ConstructionLoad.h"
#include "building/ConstructionSupport.h"
#include "core/CrtRandom.h"
#include "events/EventWrappers.h"
#include "events/EventManagerInit.h"
#include "events/EventQueries.h"
#include "map/RoutingSearch.h"
#include "scenario/SceneMonumentImages.h"
#include "rendering/MonumentSceneData.h"
#include "scenario/MapLoadResetLive.h"
#include "monuments/BaseProgress.h"
#include "population/HealthCoverage.h"
#include "ui/CityPendingActions.h"

#include <stdlib.h>
#include <string.h>
#include "scenario/PlayerRecord.h"
#include "building/BuildingRecord.h"
#include "ui/CityMessageRecord.h"
#include "commerce/EmpireQueries.h"

enum { SceneTiles=51984, SceneRows=228, CodecScratch=1200000 };
typedef union SceneDword { int32_t signedValue; uint32_t value;
    struct { int16_t low,high; } words; } SceneDword;

struct MissionScene {
    SavedSceneMemory memory;
    MissionSceneInputs inputs;
    int32_t status;
    SavedSceneStorage saved;
    SavedSceneReader reader;
    uint8_t codecScratch[CodecScratch];
    CrtRandom random;
    CampaignMissionLoadContext load;
    CampaignMissionLoadOperations loadOperations;
    CampaignMissionEntry entry;
    ScenarioStartMissionContext start;
    ScenarioStartBindings startBindings;
    SavedGameInitializeContext initialize;
    SavedGameInitializeOperations initializeOperations;
    SceneInitializeBindings bindings;
    SavedGameGeometry geometry;
    MapGridGeometry grid;
    MapTerrainView map;
    MapSurfaceContext surface;
    SurfaceImageTables imageTables;
    MapImageSelection imageSelection;
    PyramidTilePlacement pyramidPlacement;
    GodEffectContext pyramidCompletion; /* the inputs of 0x004F53D0 */
    MapBuildingUndo undo;
    BuildingRecord undoBuildings[4000];
    int16_t undoIds[525];
    uint32_t undoCount,undoAvailable;
    /* currentTile is the one native scan cell 0x00BC9768; adjacent 0x00BC97C0
       holds 16 dwords (0x00475FD0 clears all 16; the neighbour flags use the
       first 8); areaX/areaY the result pair 0x00D3B4E4/0x00D3B4E0. */
    uint32_t currentTile,adjacent[16],channelsPending,placementFailed,snapshotCalls;
    int32_t scanX,scanY,areaX,areaY;
    int32_t rowXStart[SceneRows],rowXEnd[SceneRows],rowStart[SceneRows];
    void *customSetupUser;
    int32_t (*customSetup)(void *user);
    int32_t mapOrientation,currentClimate,scenarioMode,extraCameraBounds;
    int16_t scenarioRank;
    SceneDword removalUndo;
    uint32_t editorActive,forcePaved,eventPopup;
    uint8_t healthPending,waterRevalidation,uiFlag,mummyRevenge;
    int32_t overlay,previousOverlay,customValue,warshipWharves,currentWalkerId;
    uint32_t pyramidQueueCount,pyramidQueue[4],pyramidStage3;
    CityViewState viewState;
    int32_t viewVisibleMinimumX,viewVisibleMinimumY,viewVisibleMaximumX,viewVisibleMaximumY;
    int32_t viewRenderedCameraX,viewRenderedCameraY; /* 0x0070E478/0x0070E474 */
    uint8_t viewRedrawRequested;
    CityProjectionLookup projection;
    CityViewContext view;
    SceneAssetBindings assets;
    SceneMonumentAssets monumentAssets;
    SceneEnemyAssets enemyAssets;
    int32_t pyramidStyle,mausoleumSize;
    BuildingInfoPhraseWeightBank phraseBank;
    int32_t activeWarningCount; /* 0x00E950D8: shown warnings, written by WarningDrawLive */
    CitySoundInitializeContext sound;
    int32_t soundRecords[70][32];
    uint32_t soundTick;
    SceneRecords records;
    uint32_t derivedFlag,statePair[2];
    int32_t routeReset[12996],constructionSize,transportCount,highestStorage;
    CityMessageProblemState messageProblem;
    SceneRouting routing;
    uint8_t routingCells[4][SceneTiles],regions[SceneTiles],shades[SceneTiles];
    uint32_t roadQueue[RoadQueueSize];
    /* 0x00A835FC, written by the soldier-strength pass 0x004BA090 and cleared
       with the other map grids by 0x0046FA40. It is not a saved chunk. */
    uint8_t soldierStrength[SceneTiles];
    uint32_t buildingsWithoutId;
    RoutingSearchState routeSearch;
    int32_t routeDistance[SceneTiles],routeQueue[SceneTiles];
    RoadNetworkContext roads;
    RoadAccessContext roadAccess;
    RoadAccessMap access;
    SpecialEntryMap specialEntry;
    AccessRepairMap repair;
    OccupancyState occupancy;
    SceneCounts countsContext;
    CityBuildingCounts counts;
    SceneUi ui;
    CityServiceCoverage coverage;
    SceneStorage storage;
    GranarySupplyContext granary;
    GranarySupplyCandidates granaryCandidates;
    uint32_t granaryCandidateCount,granaryTotals[36];
    MonumentSlotContext monumentSlots;
    SceneEconomy economy;
    EmpireSupplyContext supply;
    ResourceAvailabilityContext resources;
    int32_t resourceCount,foodCount,resourceIds[36],foodIds[36];
    EmpireImagesContext empireImages;
    EmpireCityImageCatalog empireCatalog;
    ExportKeepContext exportKeep;
    int32_t exportAmounts[36];
    MonumentResourceDemand demand;
    ComplexProgressContext complex;
    const int16_t *complexReferenceWalkerIds[13];
    PyramidSummaryContext pyramid;
    int32_t frontierCount,frontier[144];
    BaseMonumentProgress baseProgress[4];
    MonumentBuildRequirements requirements;
    BuildMenuContext menu;
    int32_t menuEnabled[38*30],selectedCategory,cheatAllowAll;
    SidebarBuildButton sidebar[2][12];
    BuildingAccessContext kingdom;
    BuildingAccessOperations kingdomOperations;
    RotatedBuildingContext rotated;
    VenueTileContext venue;
    FloodWorld floodWorld;
    FloodMemory floodMemory;
    FloodListsContext floodLists;
    FloodBuildContext floodBuild;
    FloodBuildOperations floodOperations;
    ConstructionLoadContext construction;
    ConstructionLoadOperations constructionOperations;
    ConstructionSupportContext constructionSupport;
    TempleImageContext templeImages;
    RotatedBuildingOperations rotatedOperations;
    SceneMonumentImages monumentImages;
    void *ownersUser;
    void (*bindOwners)(void *user);
    void *mapReadyUser;
    void (*mapReady)(void *user);
    SavedGameStepBinding buildingTilesStep;
    SavedGameStepBinding mapGridStep;
    BuildingFootprintMap rotatedFootprint;
    WaterLiftImageState rotatedWaterLift;
    MonumentAnimationRegistry animations;
    TextSelection text;
    CityMessageScenarioReset messages;
    CityMessageRecord messageSwap;
    int32_t messageQueue[20],messageQueueDelay,messageShown,messageScroll,messageListScroll;
    int32_t messagePosted,messageFire,messageCollapse,messageReserved[4],messageProblemCount;
    MissionRecordApplyState recordApply;
    MissionRecordApplyOperations recordOperations;
    MissionSpecialPositions specialPositions;
    WalkerActionProfileState profile;
    WalkerActionProfileCells profileCells;
    WalkerActionProfileEntry profiles[110];
    uint8_t tutorialLegions,tutorialA[26],tutorialB[15];
    uint32_t tutorialFirst,tutorialFive,tutorialReady[7],cheatsUsed;
    char playerName[32];
};

_Static_assert(sizeof(BuildingRecord)==264 &&
    sizeof(CityRecord)==0x49d8 &&
    offsetof(CityRecord,initialRank)==0x444c,
    "mission scene aliases retain native record strides");

static void *Allocate(void *user,uint32_t bytes)
{ (void)user;return malloc(bytes); }
static void Release(void *user,void *allocation)
{ (void)user;free(allocation); }
static void *Chunk(MissionScene *r,uint32_t index,uint32_t offset)
{ return (uint8_t *)r->saved.destinations[index]+offset; }

static void Construction(void *data,int32_t owner,int32_t kind,int32_t id,
    int32_t x,int32_t y,int32_t size,int32_t creating,int32_t mode)
{
    MissionScene *r=data;
    BuildingConstructionAddToMap(&r->construction,
        (uint32_t)owner,kind,id,x,y,size,(uint32_t)creating,(uint32_t)mode);
}
/* Native 0x005CFCD4 squares; the pyramid preview reads entry 2 at
 * 0x005CFCDC, four samples per piece. */
static const int32_t PreviewSampleSquares[7]={0,1,4,9,16,25,36};
/* Native 0x005CFCF0 screen offsets of footprint tiles, 8-byte rows. */
static const int32_t PreviewPixelOffsets[36][2]={
    {0,0},{-30,15},{30,15},{0,30},{-60,30},{60,30},{-30,45},{30,45},{0,60},
    {-90,45},{90,45},{-60,60},{60,60},{-30,75},{30,75},{0,90},{-120,60},{120,60},
    {-90,75},{90,75},{-60,90},{60,90},{-30,105},{30,105},{0,120},{-150,75},{150,75},
    {-120,90},{120,90},{-90,105},{90,105},{-60,120},{60,120},{-30,135},{30,135},{0,150}};

static void SelectRecordText(void *data,int32_t group,int32_t entry)
{
    MissionScene *r=data;
    TextSelect(&r->text,group,entry);
}
static void FinalizeRecords(void *data)
{ MapRefreshAllTiles(&((MissionScene *)data)->surface); }

/* Set only live pointers and metadata-qualified aliases. All allocations and
 * process-lifetime image table state survive this rebinding after the read. */
/* The first unfinished obelisk 0x004E59C0 the obelisk work spots animate. */
static int32_t FirstUnfinishedObelisk(void *data)
{
    const SavedSceneViews *const v=data;
    return ObeliskFirstUnfinished(v->buildings,v->players,v->currentPlayer);
}

static void BindLive(MissionScene *r)
{
    SavedSceneViews *v=&r->saved.view;
    const MissionSceneProgramContext *p=r->inputs.program;
    ScenarioMetadata *const meta=v->metadata;
    const int32_t player=*v->currentPlayer;
    /* 0x004D5BC0 stores the anchor in the player's festival square cells
       0x00EA6010/14, read by the festival and undo code. */
    r->records.anchorX=&v->players[player].festivalSquareX;
    r->records.anchorY=&v->players[player].festivalSquareY;
    r->scenarioMode=*(const int32_t *)(const void *)meta;
    r->map.terrain=v->terrain;
    r->surface.imageIds=v->images;r->surface.propertyFlags=v->properties;
    r->surface.edgeFlags=v->edges;r->surface.canalWater=v->canalWater;
    r->surface.heightValues=v->heightValues;r->surface.fertility=v->fertility;
    r->surface.variationTag=v->variationTag;r->surface.meadowValue=v->meadowValue;
    r->surface.random=v->random;r->surface.buildings=v->buildings;
    r->surface.buildingIds=v->buildingIds;
    r->surface.blockedGrid=v->walkerIds;
    r->surface.entryX=r->saved.destinations[ChunkEntryX];
    r->surface.entryY=r->saved.destinations[ChunkEntryY];
    r->surface.exitX=r->saved.destinations[ChunkExitX];
    r->surface.exitY=r->saved.destinations[ChunkExitY];
    r->surface.entryTile=r->saved.destinations[ChunkEntryTile];
    r->surface.exitTile=r->saved.destinations[ChunkExitTile];
    r->surface.buildingOrientation=(const uint32_t *)(const void *)v->cityOrientation;
    r->surface.scenarioEntryX=&meta->landEntryX;
    r->surface.scenarioEntryY=&meta->landEntryY;
    r->surface.scenarioExitX=&meta->landExitX;
    r->surface.scenarioExitY=&meta->landExitY;
    r->surface.sweepStart=r->saved.destinations[ChunkSweepTotal];
    r->surface.sweepCountdown=r->saved.destinations[ChunkSweepCountdown];
    r->records.terrain=v->terrain;r->records.propertyFlags=v->properties;
    r->records.overlayValues=v->canalWater;
    r->records.storages=v->storages;
    r->records.ferryPaths=r->saved.destinations[ChunkFerryPaths];
    r->records.highestBuilding=r->saved.destinations[ChunkHighestBuilding];
    r->records.highestBuildingEver=r->saved.destinations[ChunkHighestBuildingEver];
    r->roads.terrain=v->terrain;r->roads.players=v->players;
    r->roads.currentPlayer=v->currentPlayer;
    r->roadAccess.buildingIds=v->buildingIds;
    r->access.terrain=v->terrain;r->access.origin=r->geometry.gridStart;
    r->access.width=r->geometry.width;r->access.height=r->geometry.height;
    /* 0x0047FEB0 reads the five ranks at 00EA5F1C + current player * 0x49D8. */
    r->access.preferredRegions=v->players[*v->currentPlayer].largestRoadNetworks;
    r->specialEntry.buildings=v->buildings;
    r->routeSearch.terrain=v->terrain;
    /* One counter 0x00EADFD4 for every route search, saved in place. */
    r->routeSearch.totalRoutesCalculated=r->saved.destinations[ChunkRouteSearchCount];
    r->repair.terrain=v->terrain;r->repair.edges=v->edges;r->repair.footprints=v->properties;
    r->occupancy.terrain=v->terrain;
    r->occupancy.buildings=v->buildings;
    r->routing.tileDirection=r->saved.destinations[ChunkBuildingDamage];
    r->routing.footprints=v->properties;
    r->routing.floodTiles=r->floodWorld.tiles;
    r->routing.mapOrientation=&r->mapOrientation;
    r->routing.cityOrientation=v->cityOrientation;
    r->countsContext.highestBuilding=r->records.highestBuilding;
    r->countsContext.players=v->players;r->countsContext.currentPlayer=v->currentPlayer;
    r->ui.players=v->players;r->ui.currentPlayer=v->currentPlayer;
    r->ui.peopleAtAge=v->players[player].peopleAtAge;
    r->ui.healthBuildings=v->buildings;
    r->ui.godStatus=(const int16_t *)(const void *)meta->godStatus;
    r->supply.cities=v->empireCities;
    r->supply.routeLimits=r->saved.destinations[ChunkTradeLimits];
    r->supply.players=v->players;r->supply.currentPlayer=v->currentPlayer;
    r->supply.allowedBuildings=(const int16_t *)(const void *)meta->allowedBuildings;
    r->resources.events=(const ScenarioEvent *)Chunk(r,136,4);
    r->resources.eventCount=r->saved.destinations[ChunkEvents];
    r->monumentAssets.goalDefinitionIds=meta->goalDefinitionIds;
    r->monumentAssets.animationSet=&meta->monumentEra;
    /* Sun temple, mausoleum, royal tomb, caesareum, lighthouse, library and
     * Abu Simbel images for the loader 0x00470990 and the rotated refresh
     * 0x0046D840 of the city that was just read. */
    SceneBindMonumentImages(&r->monumentImages,&(SceneMonumentImageInputs){
        .surface=&r->surface,.assets=&r->monumentAssets,.walkers=v->walkers,.walkerGrid=v->walkerIds,
        .slotWalkers=r->saved.destinations[ChunkRouteWalkerIds],
        .currentWalker=&r->currentWalkerId,
        .overlay=&r->overlay,
        .tombsDelivered=r->saved.view.metadata->monumentStoredAmounts,
        .tombsRequired=r->saved.view.metadata->monumentRequiredAmounts,
        .currentPlayer=(const uint32_t *)(const void *)v->currentPlayer,
        .viewport=r->viewState.viewport,
        .mausoleumRotation=(const uint32_t *)(const void *)&r->specialPositions.mausoleumXAndOrientation},
        &r->construction,&r->rotatedOperations);
    /* Work spot rows the loader resets when a monument is placed (0x00470990). */
    r->animations=(MonumentAnimationRegistry){.sphinx=r->saved.monumentData.sphinx,
        .sunTemple=r->saved.monumentData.sunTemple,.library=r->saved.monumentData.library,
        .abuSimbel=r->saved.monumentData.abuSimbel,.caesareum=r->saved.monumentData.caesareum,
        .lighthouse=r->saved.monumentData.lighthouse,.royalTomb=r->saved.monumentData.royalGroups,
        .smallObelisk=r->saved.monumentData.smallObelisk,
        .largeObelisk=r->saved.monumentData.largeObelisk,.buildings=v->buildings,
        .findIncompleteObelisk=FirstUnfinishedObelisk,.findUser=v};
    r->construction.animations=&r->animations;
    r->construction.animationScripts=monumentAnimationScripts;
    r->construction.animationScriptCount=MonumentAnimationScriptCount;
    r->enemyAssets.enemyType=&meta->enemyKind;
    r->menu.allowedBuildings=r->supply.allowedBuildings;
    r->menu.complexesAllowed=(const int16_t *)(const void *)meta->templeComplexes;
    r->menu.godStatus=r->ui.godStatus;
    r->menu.goalTextIds=r->monumentAssets.goalDefinitionIds;
    r->demand.players=v->players;r->demand.currentPlayer=v->currentPlayer;
    r->demand.plannedKinds=r->monumentAssets.goalDefinitionIds;
    r->complex.buildings=v->buildings;r->complex.walkers=v->walkers;
    for(int32_t i=0;i<13;++i)
        r->complexReferenceWalkerIds[i]=&r->saved.monumentData.sunTemple[i].spot->walkerId;
    r->complex.referenceWalkerIds=r->complexReferenceWalkerIds;
    r->pyramid.buildings=v->buildings;r->pyramid.walkers=v->walkers;
    r->pyramid.tileBuildingIds=v->buildingIds;
    for(int32_t i=0;i<4;++i) {
        r->baseProgress[i].buildings=v->buildings;r->baseProgress[i].walkers=v->walkers;
    }
    /* DWORD +4 of the native receivers, set by their constructors: the
       library 0x006FD5D8 (0x0040D280) and the caesareum 0x006FD368
       (0x00416C20) store 2, the lighthouse 0x006DE548 (0x004E6400) 3. The
       royal-tomb progress never reads it. */
    r->baseProgress[0].parts=2;r->baseProgress[1].parts=2;r->baseProgress[2].parts=3;
    r->granary.buildings=v->buildings;
    r->granary.storages=v->storages;
    r->granary.highestBuilding=r->records.highestBuilding;
    r->empireImages.objects=v->empireObjects;
    memcpy(&r->scenarioRank,&meta->initialRank,sizeof r->scenarioRank);
    r->empireImages.scenarioRank=&r->scenarioRank;
    r->exportKeep.highestBuilding=r->records.highestBuilding;
    r->exportKeep.produced=(const uint32_t *)(const void *)meta->monumentRequiredAmounts;
    r->exportKeep.consumed=(const uint32_t *)(const void *)meta->monumentStoredAmounts;
    r->storage.storages=v->storages;
    r->kingdom.highestId=r->records.highestBuilding;
    r->construction.surface=&r->surface;
    r->construction.cities=v->players;
    r->construction.currentPlayer=(const uint32_t *)(const void *)v->currentPlayer;
    r->construction.properties=p->buildingProperties;
    r->construction.formations=r->saved.destinations[ChunkFormations];
    r->construction.ferryQueues=r->saved.destinations[ChunkFerryQueues];
    r->construction.savedLegions=(ConstructionSavedLegion *)(void *)r->saved.missionRecords.started.legions;
    r->constructionSupport.surface=&r->surface;
    r->constructionSupport.storages=v->storages;
    r->constructionSupport.ferryQueues=r->saved.destinations[ChunkFerryQueues];
    r->constructionSupport.resources=&r->resources;
    r->constructionSupport.highestStorage=&r->highestStorage;
    r->constructionSupport.monuments=&r->monumentSlots;
    /* The obelisk create 0x004E5940 resets the work spots and its image
       update 0x004E5840 loads the stage scripts through these. */
    r->constructionSupport.animations=&r->animations;
    r->constructionSupport.animationScripts=monumentAnimationScripts;
    r->constructionSupport.animationScriptCount=MonumentAnimationScriptCount;
    r->constructionSupport.random=&r->random;
    ConstructionBindSupportOperations(&r->constructionOperations,&r->constructionSupport);
    r->construction.operations=&r->constructionOperations;
    r->construction.resources=&r->resources;
    r->construction.random=&r->random;
    /* Rebuilding the tiles of buildings already placed in a mission (0x004D41E0)
     * publishes their images before the city construction host exists. */
    r->construction.houseImages=&houseImageInitialData;
    r->templeImages=(TempleImageContext){.surface=&r->surface,
        .players=v->players,.currentPlayer=v->currentPlayer,
        .godStatus=r->ui.godStatus, /* 0x007848E2 */
        .tables=&templeImageTables};
    TempleBindWallImages(&r->templeImages);
    r->construction.templeImages=&r->templeImages;
    r->start.players=v->players;r->start.currentPlayer=v->currentPlayer;
    r->start.scenarioInitialRank=&meta->initialRank;
    r->start.openPlay=&meta->openPlay;
    r->start.gameIsReplay=v->gameIsReplay;
    r->startBindings.scene=&r->saved;
}

/* 0x005409D0 over the host's file-name state. The native builds
 * "maps\<name>", strips any extension, writes the three bytes of
 * 0x00576274 ("map") into 0x00E38AEC and probes with 0x004CE3F0. The scene
 * owns no file system, so the host supplies that context. */
static bool SceneMapExists(void *data,char *path)
{
    MissionScene *r=data;
    if(r->inputs.customMapExists==NULL) return false;
    return ScenarioMapExists(r->inputs.customMapExists,path);
}

static void ReadState(void *data,int32_t file)
{
    MissionScene *r=data;
    SavedGameStateRead(&r->reader.read,file);
    /* 0x004D58B0 indexes mission1.pak by settings->missionId, so every
     * campaign mission reads from the same package the mission0 path uses and
     * the scenario name only reaches the custom-map branch of 0x005405B0.
     * The custom-map branch does not read through here. The settings chunk
     * just read may carry a custom flag (Selima's package does); 0x005405B0
     * chose the campaign branch before the read and clears that flag after
     * it, so it is not a reason to stop. Placed buildings and monuments are
     * rebuilt by the load (0x00485F70).*/
    if(*r->saved.view.currentPlayer<0 || *r->saved.view.currentPlayer>1) {
        r->status=MissionSceneUnsupported;return;
    }
    BindLive(r);
}
static void ResetFloodplain(void *data)
{
    MissionScene *r=data;
    FloodplainSettingsInitialize(r->saved.view.floodplainSettings);
}
/* 0x00485F70 publishes the images of the buildings already placed, through
 * the host's construction owners: let the host create them first. */
static void BuildingTilesWithOwners(void *data)
{
    MissionScene *r=data;
    if(r->bindOwners!=NULL) r->bindOwners(r->ownersUser);
    if(r->buildingTilesStep.apply!=NULL) r->buildingTilesStep.apply(r->buildingTilesStep.userData);
}

static void BindGeometryCopies(MissionScene *r)
{
    const SavedGameGeometry *g=r->initialize.scenarioGeometry;
    r->access.origin=g->gridStart;r->access.width=g->width;r->access.height=g->height;
    r->specialEntry.origin=&r->geometry.gridStart;
}
/* Every city start (campaign mission, saved game, custom map) has read its
 * player and map size when it reaches the grid 0x0046F7B0: the bindings that
 * hold either must follow here, before the rebuild steps use them. */
static void MapGridWithOwners(void *data)
{
    MissionScene *r=data;
    if(r->mapGridStep.apply!=NULL) r->mapGridStep.apply(r->mapGridStep.userData);
    BindLive(r);
    BindGeometryCopies(r);
    if(r->mapReady!=NULL) r->mapReady(r->mapReadyUser);
}

void MissionSceneBindInitialize(MissionScene *r)
{
    SavedGameBindSceneStorage(&r->bindings,&r->saved,&r->reader.read);
    /* Geometry-dependent copies are normalized only after the real reader. */
    BindGeometryCopies(r);
    SavedGameBindScene(&r->initializeOperations,&r->bindings);
    r->mapGridStep=r->initializeOperations.step[InitMapGrid];
    r->initializeOperations.step[InitMapGrid]=
        (SavedGameStepBinding){r,MapGridWithOwners};
    r->buildingTilesStep=r->initializeOperations.step[InitBuildingTiles];
    r->initializeOperations.step[InitBuildingTiles]=
        (SavedGameStepBinding){r,BuildingTilesWithOwners};
}

static void InitializeState(void *data)
{
    MissionScene *r=data;
    if(r->status<0) return;
    MissionSceneBindInitialize(r);
    SavedGameInitialize(&r->initialize);
    r->status=MissionSceneInitialized;
}

/* 7027B8 and 6FDC88 are saved chunks: the scenario start, the menu and the
 * simulation must share those cells. The arrays back a missing chunk. */
static uint8_t *TutorialFlags(MissionScene *r)
{
    uint8_t *live=r->saved.destinations[ChunkTutorialFlags];
    return live!=NULL?live:r->tutorialA;
}
static uint8_t *MenuFlags(MissionScene *r)
{
    uint8_t *live=r->saved.destinations[ChunkMenuFlags];
    return live!=NULL?live:r->tutorialB;
}
/* The start 0x005405B0 writes the saved cells 0x0078D830 and 0x0078D828
   (0x00540886, 0x00540893); the world map and advisors read the latter. */
static uint32_t *SavedCell(MissionScene *r,enum SavedChunk chunk,uint32_t *fallback)
{
    uint32_t *live=r->saved.destinations[chunk];
    return live!=NULL?live:fallback;
}

static void Configure(MissionScene *r)
{
    const MissionSceneInputs *in=&r->inputs;
    const MissionSceneProgramContext *p=in->program;
    const MapSurfaceContext *tables=p->surfaceTables;
    const SavedSceneViews *v=&r->saved.view;
    r->imageTables=surfaceImageInitialTables;
    r->surface=(MapSurfaceContext){
        .map=&r->map,.geometry=&r->grid,.borderSize=&r->geometry.gridBorder,
        .orientation=&r->mapOrientation,.editorActive=&r->editorActive,
        .forcePavedRoads=&r->forcePaved,
        .entryX=r->saved.destinations[ChunkEntryX],.entryY=r->saved.destinations[ChunkEntryY],
        .exitX=r->saved.destinations[ChunkExitX],.exitY=r->saved.destinations[ChunkExitY],
        .entryTile=r->saved.destinations[ChunkEntryTile],.exitTile=r->saved.destinations[ChunkExitTile],
        .rowXStart=r->rowXStart,.rowXEnd=r->rowXEnd,.rowStartOffset=r->rowStart,
        .areaX=&r->areaX,.areaY=&r->areaY,.areaOffset=(int32_t *)(void *)&r->currentTile,.channelsRefreshPending=&r->channelsPending,
        .currentTile=&r->currentTile,.adjacent=r->adjacent,.scanX=&r->scanX,.scanY=&r->scanY,
        /* 0x00487450 reads the metadata's climate byte 0x00784CB0, not the
           scene's current climate: an editor map load keeps the latter. */
        .climate=(const int16_t *)(const void *)
            &v->metadata->savedDifficulty,
        .waterRevalidationPending=&r->waterRevalidation,.blockedGrid=v->walkerIds,
        .floodTiles=r->floodWorld.tiles,.groups=in->groups,.footprints=tables->footprints,
        .placementFailed=&r->placementFailed,.selection=&r->imageSelection,
        .rings=tables->rings,.distanceOffsets=tables->distanceOffsets,
        .pyramidStyle=(const uint32_t *)(const void *)&r->pyramidStyle,
        .pyramidRegular=pyramidRegularSpecial,.pyramidStyleFive=pyramidMastabaSpecial,
        .pyramidQueueCount=&r->pyramidQueueCount,.pyramidQueue=r->pyramidQueue,
        .pyramidStage3Offset=&r->pyramidStage3,.pyramidComplexOffsets=pyramidComplexTempleOffsets,
        .pyramidPlacement=&r->pyramidPlacement,.undo=&r->undo,.snapshotCalls=&r->snapshotCalls,
        .previewCount=&PreviewSampleSquares[2],.previewOffsets=PreviewPixelOffsets};
    MapSurfaceBindImageTables(&r->surface,&r->imageTables);
    r->undo=(MapBuildingUndo){v->buildings,r->undoBuildings,r->undoIds,&r->undoCount,&r->undoAvailable};
    r->viewState=(CityViewState){.viewport=&r->projection.viewport,
        .visibleMinimumX=&r->viewVisibleMinimumX,.visibleMinimumY=&r->viewVisibleMinimumY,
        .visibleMaximumX=&r->viewVisibleMaximumX,.visibleMaximumY=&r->viewVisibleMaximumY,
        /* The native view camera is the saved camera 0x00BCA2BC/0x00BCA2C0
           that saved games and maps load. */
        .cameraX=v->cameraX,.cameraY=v->cameraY,
        .redrawRequested=&r->viewRedrawRequested,.orientation=&r->mapOrientation};
    r->view=(CityViewContext){.state=&r->viewState,.projection=&r->projection,
        .mapImageGrid=(const int32_t *)v->images,.mapBounds=&r->grid.bounds,.screenWidth=in->screenWidth,
        /* 0x00F56B44 is group 498's first image (0x00F55BB4 + 498 * 8), filled
           when the image collections load; 00430480/004306FA read it. */
        .invalidTileOffsetSeed=(int32_t)in->groups[ImageGroupMapEdge].firstImage,
        .event54SuppressFlood=in->editorFlag,.scrollRequested=in->scrollRequested};
    CityViewSetViewportWithSidebar(&r->view);
    /* The first layout centres the camera; later layouts keep the saved camera. */
    r->viewState.renderedCameraX=&r->viewRenderedCameraX;
    r->viewState.renderedCameraY=&r->viewRenderedCameraY;
    r->initialize=(SavedGameInitializeContext){
        .geometry=&r->geometry,.currentClimate=&r->currentClimate,
        .mapViewOrientation=&r->mapOrientation,.floodRevalidationPending=&r->waterRevalidation,
        .removalUndo=&r->removalUndo.signedValue,.cityOverlay=&r->overlay,.previousCityOverlay=&r->previousOverlay,
        .briefing=in->briefing,.messageScrollPosition=&r->messageScroll,.messageListScroll=&r->messageListScroll,
        .uiFlag=in->gamePaused!=NULL?in->gamePaused:&r->uiFlag, /* 0x00E38E60, cleared by 0x004D54A7 */
        .healthRecomputeDistances=&r->healthPending,.warshipWharfCount=&r->warshipWharves,
        .scenarioMode=&r->scenarioMode,.tutorialCounter=&r->customValue};
    r->monumentAssets=(SceneMonumentAssets){.libraries=in->libraries,.missionId=&in->settings->missionId,
        .scenarioName=r->saved.view.metadata->title, /* 0x00784914, compared at 0x0053D972 */
        .pyramidStyle=&r->pyramidStyle,.extraScriptMonument=(int32_t *)(void *)&r->phraseBank.extraScriptMonument,.mausoleumSize=&r->mausoleumSize};
    r->enemyAssets=(SceneEnemyAssets){.libraries=in->libraries,.enemyModels=in->figureModels->enemyModels,.figureModels=in->figureModels->figureModels};
    r->sound=(CitySoundInitializeContext){r->soundRecords,&r->soundTick,in->clockUserData,in->getTime};
    r->assets=(SceneAssetBindings){in->settings,in->buildingModels,in->figureModels,in->taxModel,&r->monumentAssets,&r->enemyAssets,&r->sound};
    r->records=(SceneRecords){.grid=&r->grid,.rowXStart=r->rowXStart,.rowXEnd=r->rowXEnd,.rowStartOffset=r->rowStart,
        .firstGardenImage=(const int32_t *)(const void *)&in->groups[ImageGroupGarden].firstImage,.derivedFlag=&r->derivedFlag,
        .statePairFirst=&r->statePair[0],.statePairSecond=&r->statePair[1],.routeResetValues=r->routeReset,
        .highestStorage=&r->highestStorage,.activeTransportCount=&r->transportCount,
        .buildingProperties=p->buildingProperties,.constructionSize=&r->constructionSize,
        .addBuildingToMap=Construction,.constructionUserData=r,.messageProblems=&r->messageProblem,
        .getTick=in->getTime,.clockUserData=in->clockUserData,.view=&r->view,
        .extraCameraBoundsEnabled=&r->extraCameraBounds};
    r->routing=(SceneRouting){.geometry=&r->geometry,.citizen=r->routingCells[0],.noncitizen=r->routingCells[1],
        .water=r->routingCells[2],.walls=r->routingCells[3],.clearedBuildingImage=&in->groups[ImageGroupNone].firstImage,
        .floodImageBase=&in->groups[ImageGroupFloodplainEdge].firstImage,.buildingsWithoutIdCleared=&r->buildingsWithoutId};
    r->roads=(RoadNetworkContext){.scanTile=&r->currentTile,.geometry=&r->geometry,.citizenRouting=(const int8_t *)r->routingCells[0],.regions=r->regions,.shades=r->shades,.queue=r->roadQueue};
    r->roadAccess=(RoadAccessContext){.resultX=&r->areaX,.resultY=&r->areaY,.ringOffsets=p->roadTables!=NULL?p->roadTables->ringOffsets:NULL,.ringXy=p->roadTables!=NULL?p->roadTables->ringXy:NULL};
    r->access=(RoadAccessMap){.routingDistance=r->routeDistance,.regionColor=r->regions,
        .perimeterOffsets=p->accessTables!=NULL?p->accessTables->perimeterOffsets:NULL,.coordinateOffsets=p->accessTables!=NULL?p->accessTables->coordinateOffsets:NULL,
        .resultX=&r->areaX,.resultY=&r->areaY,.lastTile=(int32_t *)(void *)&r->currentTile}; /* one native pair 0x00D3B4E4/0x00D3B4E0, scan cell 0x00BC9768 */
    /* 0x00481210 reads the entrance rows 0x005F3878/0x005F5498 and the pyramid
     * layout directions 0x005E4EF8 for every placed monument. */
    r->specialEntry=(SpecialEntryMap){.buildings=r->saved.view.buildings,
        .mastabaEntries=(const MastabaEntranceRow *)(const void *)
            &pyramidEntranceWords[MastabaEntranceFirstWord],
        .pyramidEntries=(const PyramidEntranceRow *)(const void *)pyramidEntranceWords,
        .layoutDirections=(const PyramidEntranceDirection *)(const void *)
            &pyramidImageInitialData.regular[0][0],
        .pyramidStyle=&r->pyramidStyle,.origin=&r->geometry.gridStart};
    r->routeSearch=(RoutingSearchState){.distance=r->routeDistance,.queueItems=r->routeQueue,.landCitizen=(const int8_t *)r->routingCells[0]};
    r->repair.routing=&r->routeSearch;
    r->occupancy=(OccupancyState){.lastOrigin=&r->currentTile,.offsets=(const OccupancyOffset *)(const void *)tables->footprints,
        .objects=(const struct FloodTile *const *)(const void *)r->floodWorld.tiles,.buildings=v->buildings};
    r->countsContext=(SceneCounts){.roads=&r->roads,.access=&r->roadAccess,
        .totalBuildings=r->counts.total,.activeBuildings=r->counts.active,
        .serviceTotals=r->counts.servicesTotal,.serviceActives=r->counts.servicesActive,
        .occupancy=&r->occupancy};
    r->ui=(SceneUi){.buildMenu=&r->menu,.activeBuildings=r->counts.active,.coverage=&r->coverage};
    r->supply.allowedBuildings=(const int16_t *)(const void *)
        v->metadata->allowedBuildings;
    r->resources=(ResourceAvailabilityContext){.supply=&r->supply,.resourceCount=&r->resourceCount,.resources=r->resourceIds,.foodCount=&r->foodCount,.foods=r->foodIds};
    r->empireCatalog=*p->empireImages;
    /*004425C0 reloads these live SG3 group first-image values.*/
    r->empireCatalog.defaultCityGroup=(int32_t)in->groups[ImageGroupEmpireCityDefault].firstImage;
    r->empireCatalog.rankTenCityGroup=(int32_t)in->groups[ImageGroupEmpireCityPharaoh].firstImage;
    r->empireCatalog.typeTwoCityGroup=(int32_t)in->groups[ImageGroupEmpireCityEgyptian].firstImage;
    r->empireCatalog.typeFourCityGroup=(int32_t)in->groups[ImageGroupEmpireCityForeign].firstImage;
    r->empireImages=(EmpireImagesContext){.catalog=&r->empireCatalog,
        .defaultImageBase=(const int32_t *)(const void *)&in->groups[ImageGroupEmpireOrnamentFirst].firstImage,
        .defaultImageLimit=(const int32_t *)(const void *)&in->groups[ImageGroupEmpireOrnamentLast].firstImage,.images=in->images,.imageCount=in->imageCount};
    r->economy=(SceneEconomy){&r->resources,&r->empireImages};
    r->complex=p->complexTables!=NULL?*p->complexTables:(ComplexProgressContext){0};
    r->pyramid=p->pyramidTables!=NULL?*p->pyramidTables:(PyramidSummaryContext){0};
    r->pyramid.style=&r->pyramidStyle;r->pyramid.frontierCount=&r->frontierCount;r->pyramid.frontierParts=r->frontier;
    r->demand=(MonumentResourceDemand){.complex=&r->complex,.pyramid=&r->pyramid};
    r->requirements=(MonumentBuildRequirements){&r->demand,monumentDefinitions,
        &r->baseProgress[0],&r->baseProgress[1],&r->baseProgress[2],&r->baseProgress[3]};
    r->menu=(BuildMenuContext){.supply=&r->supply,.monuments=&r->requirements,.settings=in->settings,
        .tutorialRules=p->menuTables->tutorialRules,.tutorialFlags=TutorialFlags(r),
        .isCustomScenario=&in->settings->isCustomScenario,.cheatAllowAll=&r->cheatAllowAll,.editorActive=(const int32_t *)(const void *)&r->editorActive,
        .finalMissionId=p->menuTables->finalMissionId,.types=p->menuTables->types,.enabled=r->menuEnabled,.selectedCategory=&r->selectedCategory,
        .sidebarButtons={r->sidebar[0],r->sidebar[1]}};
    memcpy(r->sidebar[0],p->menuTables->sidebarButtons[0],sizeof(r->sidebar[0]));
    memcpy(r->sidebar[1],p->menuTables->sidebarButtons[1],sizeof(r->sidebar[1]));
    r->granary=(GranarySupplyContext){.resourceTotals=r->granaryTotals,.candidates=&r->granaryCandidates,.candidateCount=&r->granaryCandidateCount};
    r->storage=(SceneStorage){.granarySupply=&r->granary,.monuments=&r->monumentSlots,.assetMonuments=&r->monumentAssets};
    r->exportKeep=(ExportKeepContext){.monuments=&r->demand,.categories=p->exportCategories,.populationLimits=p->exportLimits,.exportKeep=r->exportAmounts};
    r->kingdom=(BuildingAccessContext){.access=&r->access,.pyramid=&r->specialEntry,.repair=&r->repair,
        .eventPopup=&r->eventPopup,.removalUndo=&r->removalUndo.value,.operations=&r->kingdomOperations};
    /* 0x0046D840 refreshes gatehouses, temple complexes and water buildings
     * already placed by the mission while it loads. */
    RotatedBindTempleImages(&r->rotatedOperations,&r->templeImages);
    r->construction.libraries=in->libraries; /* 0x00F55BB0 */
    {
        /* 0x005E4588: the obelisk stage scripts, four small then six large. */
        static const char *const obeliskScripts[10]={"Obelisk3x3a","Obelisk3x3b",
            "Obelisk3x3c","Obelisk3x3d","Obelisk5x5a","Obelisk5x5b","Obelisk5x5c",
            "Obelisk5x5d","Obelisk5x5e","Obelisk5x5f"};
        r->constructionSupport.libraries=in->libraries;
        r->constructionSupport.obeliskScripts=obeliskScripts;
    }
    r->construction.templeScripts=templeComplexLibraryNames;
    r->construction.pyramidImages=&r->bindings.pyramidImages; /* bound by 0x0046F7B0 setup */
    r->rotated=(RotatedBuildingContext){.venue=&r->venue,
        .waterFootprint=&r->rotatedFootprint,.waterLift=&r->rotatedWaterLift,
        .properties=p->buildingProperties,.operations=&r->rotatedOperations};
    r->floodMemory=(FloodMemory){r->memory.userData,r->memory.allocate,r->memory.release};
    r->floodLists=(FloodListsContext){.world=&r->floodWorld,.memory=&r->floodMemory};
    r->floodBuild=(FloodBuildContext){.map=&r->map,.surface=&r->surface};
    r->bindings=(SceneInitializeBindings){.initialize=&r->initialize,.assets=&r->assets,.records=&r->records,
        .routing=&r->routing,.counts=&r->countsContext,.ui=&r->ui,.storage=&r->storage,.economy=&r->economy,
        .surface=&r->surface,.kingdom=&r->kingdom,.rotated=&r->rotated,.exportKeep=&r->exportKeep,
        .floods=&r->floodBuild,.floodLists=&r->floodLists,.floodOperations=&r->floodOperations};
    r->text.catalog=in->text;
    r->messages=(CityMessageScenarioReset){.queue=r->messageQueue,.queueDelay=&r->messageQueueDelay,.messagesUsed=r->saved.destinations[ChunkMessageCount],
        .shownIndex=&r->messageShown,.scrollPosition=&r->messageScroll,.listScroll=&r->messageListScroll,
        .postedOnce=&r->messagePosted,.fireLastTime=&r->messageFire,.collapseLastTime=&r->messageCollapse,
        .reserved1=&r->messageReserved[0],.reserved2=&r->messageReserved[1],.countProblem=&r->messageProblemCount,
        .queueReserved=&r->messageReserved[2],.problem=&r->messageProblem,.getTime=in->getTime,.clockUserData=in->clockUserData};
    r->recordApply.specialPositions=&r->specialPositions;
    r->recordApply.currentText=&r->text.current;
    r->recordOperations=(MissionRecordApplyOperations){.userData=r,.selectText=SelectRecordText,.finalizeRecords=FinalizeRecords};
    r->profile=(WalkerActionProfileState){.entries=r->profiles,.queryCounter=in->queryCounter,.getTickCount=in->getTick,.clockUserData=in->clockUserData};
    WalkerActionProfileBindCells(&r->profile,&r->profileCells);
    r->startBindings=(ScenarioStartBindings){&r->saved,&r->menu,&r->messages,&r->recordApply,&r->recordOperations,&r->profile,in->queryFrequency};
    r->start=(ScenarioStartMissionContext){.userData=r,
        /* 0x0057626C is "maps\\", the prefix 0x005405B0 puts in front of the
         * scenario name before the custom-map branch reads it. */
        .pathPrefix="maps\\",.mapExists=SceneMapExists,.settings=in->settings,
        .tutorialLegionsMessagePosted=&r->tutorialLegions,.currentWindowId=in->windowId,.windowRedrawRequested=in->redrawRequested,
        .playerNameDestination=r->playerName,.difficultyPercentages=p->difficultyPercentages,
        .startingFavorByDifficulty=p->startingFavor,.salaryByRank=p->salaryByRank,.campaignIndex=p->campaignIndex,
        .tutorialFirstMission=SavedCell(r,ChunkFirstTutorialActive,&r->tutorialFirst),
        .tutorialFirstFive=SavedCell(r,ChunkTutorialCounter,&r->tutorialFive),
        .tutorialReadyFlags={&r->tutorialReady[0],&r->tutorialReady[1],&r->tutorialReady[2],&r->tutorialReady[3],&r->tutorialReady[4],&r->tutorialReady[5],&r->tutorialReady[6]},
        .tutorialRules=p->menuTables->tutorialRules,.tutorialRuleCount=26,
        .tutorialFlagsA=TutorialFlags(r),.tutorialFlagsACount=26,.tutorialFlagsB=MenuFlags(r),.tutorialFlagsBCount=15};
    r->loadOperations=(CampaignMissionLoadOperations){r,ReadState,ResetFloodplain,InitializeState};
    r->load=(CampaignMissionLoadContext){in->packageFiles,in->settings,&r->cheatsUsed,&r->loadOperations};
    r->entry=(CampaignMissionEntry){&r->load,&r->start,in->briefing,"Nubt"};
    BindLive(r);
    ScenarioBindStartSteps(&r->start,&r->startBindings);
    CampaignMissionBindEntry(&r->entry,&(BriefingOperations){0});
}

/* 0x00448960 and 0x0051F780, the event object's element callbacks. */
static void ConstructSceneEvent(void *context,void *element)
{(void)context;(void)EditorEventInitialize(element);}
static void DestroySceneEvent(void *context,void *element)
{(void)context;(void)element;}

MissionScene *MissionSceneCreate(const MissionSceneInputs *in)
{
    if(in==NULL || in->program==NULL || in->settings==NULL || in->briefing==NULL ||
       in->windowId==NULL || in->redrawRequested==NULL || in->text==NULL || in->packageFiles==NULL ||
       in->buildingModels==NULL || in->figureModels==NULL || in->taxModel==NULL || in->libraries==NULL ||
       in->groups==NULL || in->images==NULL || in->imageCount==NULL || in->getTime==NULL ||
       in->getTick==NULL || in->queryCounter==NULL || in->queryFrequency==NULL) return NULL;
    const MissionSceneProgramContext *p=in->program;
    if(p->surfaceTables==NULL || p->menuTables==NULL || p->empireImages==NULL ||
       p->buildingProperties==NULL || p->exportCategories==NULL || p->exportLimits==NULL ||
       p->campaignIndex==NULL || p->difficultyPercentages==NULL || p->startingFavor==NULL || p->salaryByRank==NULL) return NULL;
    const SavedSceneMemory memory=in->memory!=NULL?*in->memory:(SavedSceneMemory){NULL,Allocate,Release};
    if(memory.allocate==NULL || memory.release==NULL) return NULL;
    MissionScene *r=memory.allocate(memory.userData,(uint32_t)sizeof(*r));
    if(r==NULL) return NULL;
    memset(r,0,sizeof(*r));r->memory=memory;r->inputs=*in;
    CrtRandomSeed(&r->random,in->randomSeed);
    if(!SavedSceneStorageOpen(&r->saved,in->settings,&r->memory)) {
        memory.release(memory.userData,r);return NULL;
    }
    /* One generator: the saved seeds are the live ones, as in native. */
    if(in->randomSeed1!=NULL) r->saved.destinations[ChunkRandomFirst]=in->randomSeed1;
    if(in->randomSeed2!=NULL) r->saved.destinations[ChunkRandomSecond]=in->randomSeed2;
    {
        /* 0x004483A0, the static constructor of the event object 0x00785D70:
           each event's id is its index and the invasion record is reset. A
           map started from the map selection (the editor's too) clears its
           invasions 0x004B8C90 before any file fills the object. */
        static const CrtEhVectorHost ehHost={NULL,NULL};
        const EventManagerInitContext events={&ehHost,ConstructSceneEvent,
            DestroySceneEvent,NULL};
        uint8_t *const manager=r->saved.destinations[ChunkEvents];
        if(manager!=NULL) (void)EventManagerStaticInit(&events,manager);
    }
    /* Native51/52 destinations ARE these mutable service counters. */
    r->saved.destinations[ChunkIndustryTotal]=r->counts.servicesTotal;
    r->saved.destinations[ChunkIndustryActive]=r->counts.servicesActive;
    /* Saved chunk 147 (0x00D38360) is Floods +0x32C40, not a second copy. */
    r->saved.destinations[ChunkFloodplain]=&r->floodWorld.settings;
    r->saved.view.floodplainSettings=
        &r->floodWorld.settings;
    SavedSceneReaderInputs reader=in->reader;
    reader.compressed.scratchInput=r->codecScratch;
    reader.random=&r->random;reader.pyramidStyle=&r->pyramidStyle;
    reader.defaultResourcePrices=in->program->defaultResourcePrices;
    reader.pyramidParts=(const int32_t *)pyramidPartCounts;
    reader.mastabaParts=(const int32_t *)mastabaPartCounts;
    SavedSceneReaderBind(&r->reader,&r->saved,&reader);
    Configure(r);r->status=MissionSceneReady;
    return r;
}
void MissionSceneDestroy(MissionScene *r)
{
    if(r==NULL) return;
    FloodsReset(&r->floodLists);
    SavedSceneReaderClose(&r->reader);
    SavedSceneStorageClose(&r->saved);
    const SavedSceneMemory memory=r->memory;
    memory.release(memory.userData,r);
}
int32_t MissionSceneLoadNubt(MissionScene *r)
{
    if(r==NULL) return MissionSceneIoFailed;
    /* The name reaches only the custom-map branch of 0x005405B0, which this
     * factory still rejects; the campaign branch takes its mission from
     * settings->missionId, so any campaign mission is admitted here. */
    if(r->inputs.settings->isCustomScenario!=0 ||
        r->status!=MissionSceneReady) return MissionSceneUnsupported;
    ScenarioStartMission(&r->start,"Nubt",0);
    if(r->status==MissionSceneInitialized) r->status=MissionSceneLoaded;
    else if(r->status==MissionSceneReady) r->status=MissionSceneIoFailed;
    return r->status;
}
int32_t MissionSceneStatus(const MissionScene *r)
{return r!=NULL?r->status:MissionSceneIoFailed;}
CampaignMissionEntry *MissionSceneEntry(MissionScene *r)
{return &r->entry;}
MissionRecordsState *MissionSceneMissionRecords(MissionScene *r)
{return &r->saved.missionRecords;}
MissionSpecialPositions *MissionSceneSpecialPositions(MissionScene *r)
{return &r->specialPositions;}
CrtRandom *MissionSceneRandom(MissionScene *r)
{return &r->random;}

/* Borrow the actual Native world owners. Platform UI, cursor/font/layout and
 * complete operations remain with the caller; no shadow world or callbacks. */
void MissionSceneBindBuildingInfoWorld(MissionScene *r,
    BuildingInfoLiveContext *ui,BuildingInfoLiveInitContext *init)
{
    static const int32_t neighbours[9]={0,-228,228,1,-1,-229,-227,227,229};
    SavedSceneViews *v=&r->saved.view;
    ui->buildings=v->buildings;ui->walkers=v->walkers;
    ui->formations=r->saved.destinations[ChunkFormations];
    ui->storage=v->storages;
    ui->foodCount=&r->foodCount;ui->foods=r->foodIds;
    ui->resourceCount=&r->resourceCount;ui->resources=r->resourceIds;
    ui->phraseCounts=r->phraseBank.weights;ui->tutorialFlags=MenuFlags(r);
    ui->currentWindow=r->inputs.windowId;ui->redrawRequested=r->inputs.redrawRequested;
    init->ui=ui;init->models=r->inputs.buildingModels->buildingModels;
    init->editorActive=(const int32_t *)(const void *)&r->editorActive;
    init->pendingWarningCount=&r->activeWarningCount;
    init->gridStart=&r->geometry.gridStart;
    init->buildingIds=v->buildingIds;init->walkerIds=v->walkerIds;
    init->rubbleTypes=r->saved.destinations[ChunkBuildingTypes];init->canals=v->canalWater;
    init->bitfields=v->properties;init->sprites=r->saved.destinations[ChunkBuildingDamage];
    init->terrain=v->terrain;
    init->entryFlag=r->saved.destinations[ChunkEntryTile];init->exitFlag=r->saved.destinations[ChunkExitTile];
    init->neighbours=neighbours;init->sentryRequest=r->saved.destinations[ChunkSoldiersAvailable];
}

/* Actual saved and routing owners; the A835FC combat-strength grid is this
 * scene's own cell, written by the soldier-strength pass 0x004BA090. */
void MissionSceneBindDebugGridValues(MissionScene *r,
    CityDebugGridValues *g)
{
    const SavedSceneViews *const v=&r->saved.view;
    *g=(CityDebugGridValues){
        .buildingIds=v->buildingIds,.walkerIds=v->walkerIds,
        .buildingDamage=r->saved.destinations[ChunkHeat],.terrain=v->terrain,
        .images=v->images,.serviceVisits=v->serviceVisits,
        .routingDistance=(const uint32_t *)(const void *)r->routeDistance,
        .bitfields=v->properties,.edges=v->edges,.canals=v->canalWater,
        .random=v->random,.sprites=r->saved.destinations[ChunkBuildingDamage],
        .elevation=r->saved.destinations[ChunkElevation],.desirability=r->saved.destinations[ChunkDesirability],
        .soldierStrength=r->soldierStrength,
        .oldTypes=r->saved.destinations[ChunkBuildingTypes],
        .landCitizen=(const int8_t *)(const void *)r->routingCells[0],
        .landNoncitizen=(const int8_t *)(const void *)r->routingCells[1],
        .water=(const int8_t *)(const void *)r->routingCells[2],
        .walls=(const int8_t *)(const void *)r->routingCells[3],
        .roadNetwork=r->regions,.roadSegment=r->shades};
}

/* These descriptors borrow the same saved world and D3B4E4/E0 area scratch
 * as the actual Native482650/47FD30 consumers. No private scan substitutes. */
void MissionSceneBindInfoIndustryWorld(MissionScene *r,
    InfoIndustryLiveContext *industry,FoodSupplyQueryContext *food,
    MapHouseWaterContext *water)
{
    const SavedSceneViews *const v=&r->saved.view;
    *food=(FoodSupplyQueryContext){
        .buildings=v->buildings,.models=r->inputs.buildingModels->buildingModels,
        .players=v->players,
        .currentPlayer=(const uint32_t *)(const void *)v->currentPlayer,
        .firstRatioPrice=(const uint32_t *)r->saved.destinations[ChunkIndustryActive]+8,
        .secondRatioPrice=(const uint32_t *)r->saved.destinations[ChunkIndustryActive]+7,
        .cities=(const EmpireCityRecord *)r->saved.destinations[ChunkEmpireCities],
        .tradeAmounts=(const EmpireTradeAmounts *)r->saved.destinations[ChunkTradeLimits],
        .mapOrigin=&r->geometry.gridStart,.currentTile=&r->currentTile,
        .soilValues=r->saved.destinations[ChunkMeadow],.footprints=r->surface.footprints,
        .occupancy=&r->occupancy};
    *water=(MapHouseWaterContext){
        .buildings=v->buildings,.buildingIds=v->buildingIds,
        .mapWidth=r->map.width,.mapHeight=r->map.height,.mapOrigin=r->map.origin,
        .resultX=&r->areaX,.resultY=&r->areaY};
    industry->food=food;industry->houseWater=water;
    industry->players=v->players;
    industry->currentPlayer=(const uint32_t *)(const void *)v->currentPlayer;
    industry->farmProgressMax=r->inputs.program->farmProgressMax;
    industry->month=r->saved.destinations[ChunkMonth];
    industry->floodSeasonMonth=&r->floodWorld.seasonMonth;
    industry->harvestMonths=r->inputs.program->farmHarvestMonths;
}

void MissionSceneBindInfoInitResources(MissionScene *r,
    BuildingInfoInitProviders *p)
{p->resources=&r->resources;}

BuildingInfoPhraseWeightBank *MissionSceneInfoPhraseBank(MissionScene *r)
{return &r->phraseBank;}

const SavedSceneStorage *MissionSceneStorage(const MissionScene *r)
{return &r->saved;}
const SavedGameGeometry *MissionSceneGeometry(const MissionScene *r)
{return &r->geometry;}
/* The saved-game write 004D4E20 transfers the ten histories, clears and
   rebuilds the route samples and compresses through the same scratch the
   reader uses, so it needs this scene's reader, its row tables and that
   buffer. */
SavedSceneReader *MissionSceneReader(MissionScene *r)
{return &r->reader;}
uint8_t *MissionSceneCodecScratch(MissionScene *r)
{return r->codecScratch;}
const int32_t *MissionSceneRowXStart(const MissionScene *r)
{return r->rowXStart;}
const int32_t *MissionSceneRowXEnd(const MissionScene *r)
{return r->rowXEnd;}
const int32_t *MissionSceneRowStartOffset(const MissionScene *r)
{return r->rowStart;}
int32_t MissionSceneRowCount(const MissionScene *r)
{(void)r;return SceneRows;}
/* The saved-game load 004D5100 clears every map grid through 0046FA40 and
   runs the same initializer the mission start runs, so it needs this scene's
   image tables, its two road-region grids (00A76AEC and 00A69FDC) and the
   initializer and storage owners. */
int32_t *MissionSceneExtraCameraBounds(MissionScene *r)
{return r!=NULL?&r->extraCameraBounds:NULL;}
SavedGameInitializeContext *MissionSceneInitialize(MissionScene *r)
{return &r->initialize;}
SurfaceImageTables *MissionSceneImageTables(MissionScene *r)
{return &r->imageTables;}
uint8_t *MissionSceneRoadRegions(MissionScene *r)
{return r->regions;}
uint8_t *MissionSceneRoadShades(MissionScene *r)
{return r->shades;}
uint8_t *MissionSceneSoldierStrength(MissionScene *r)
{return r->soldierStrength;}
ConstructionSupportContext *MissionSceneConstructionSupport(
    MissionScene *r)
{return &r->constructionSupport;}
FloodListsContext *MissionSceneFloodLists(MissionScene *r)
{return &r->floodLists;}
MissionRecordApplyState *MissionSceneRecordApply(MissionScene *r)
{return r!=NULL?&r->recordApply:NULL;}
MissionRecordApplyOperations *MissionSceneRecordOperations(
    MissionScene *r)
{return r!=NULL?&r->recordOperations:NULL;}
BuildingAccessOperations *MissionSceneKingdomOperations(
    MissionScene *r)
{return r!=NULL?&r->kingdomOperations:NULL;}
const MapGridGeometry *MissionSceneGridGeometry(
    const MissionScene *r)
{return &r->grid;}
int32_t MissionSceneRunInitStep(MissionScene *r,int32_t step)
{
    const SavedGameStepBinding *b;
    if(step<0||step>=InitStepCount) return 0;
    b=&r->initializeOperations.step[step];
    if(b->apply==NULL) return 0;
    b->apply(b->userData);
    return 1;
}
/* 0x004D5980. Every cell is the one the saved-game load 0x004D52A0 writes:
   the version 0x00E945C0, the revalidation flag 0x00BCA30C and the type-0xB6
   count 0x00BCB9B0 come from the initializer, the rest from storage. */
void MissionSceneBuildFloods(MissionScene *r,
    int32_t x0,int32_t y0,int32_t x1,int32_t y1)
{
    if(r!=NULL) FloodsBuild(&r->floodBuild,x0,y0,x1,y1);
}
int32_t MissionSceneMapLoadReset(MissionScene *r,
    const struct RandomGeneratorContext *eventRandom, void *user,
    void (*updateMap)(void *user))
{
    static const int32_t rows=SceneRows;
    const SavedSceneViews *v;
    ScenarioEventManager *manager;
    MapLoadResetContext c;
    if(r==NULL||eventRandom==NULL||updateMap==NULL) return 0;
    v=&r->saved.view;
    manager=r->saved.destinations[ChunkEvents];
    memset(&c,0,sizeof c);
    c.images=v->images;c.terrain=v->terrain;
    c.scratch=(uint32_t *)(void *)v->variationTag; /* 0x00A43EAC */
    c.rowCount=&rows;c.rowXStart=r->rowXStart;c.rowXEnd=r->rowXEnd;
    c.rowStartOffset=r->rowStart;c.floodSettings=v->floodplainSettings;
    c.version=r->initialize.fileVersion;
    c.pending=r->initialize.floodRevalidationPending;
    c.surface=&r->surface;c.width=&r->geometry.width;c.height=&r->geometry.height;
    c.floodBuild=&r->floodBuild;
    c.eventCount=&manager->count;
    c.events=manager!=NULL?manager->events:NULL;
    c.eventRandom=eventRandom;
    c.entryX=&r->saved.view.metadata->earthquakeX;
    c.entryY=&r->saved.view.metadata->earthquakeY;
    c.assets=&r->monumentAssets;c.players=v->players;
    c.player=v->currentPlayer;c.empire=&r->empireImages;
    c.hitObjects=v->empireObjects;
    c.cities=v->empireCities;
    c.view=&r->view;c.buildings=v->buildings;c.highestId=r->records.highestBuilding;
    c.warshipWharfCount=r->initialize.warshipWharfCount;
    c.user=user;c.updateMap=updateMap;
    if(c.images==NULL||c.terrain==NULL||c.scratch==NULL||c.floodSettings==NULL||
       c.version==NULL||c.pending==NULL||manager==NULL||c.entryX==NULL||
       c.entryY==NULL||c.players==NULL||c.player==NULL||c.hitObjects==NULL||
       c.cities==NULL||c.buildings==NULL||c.highestId==NULL||
       c.warshipWharfCount==NULL) return 0;
    MapLoadResetLive(&c);
    return 1;
}
uint32_t *MissionSceneDerivedFlag(MissionScene *r)
{return &r->derivedFlag;}
/* 0x00540A10 reaches its map through 0x00E37078, not through the path
   0x005405B0 passes it. */
static void SceneSetupNewGame(void *data,char *path)
{
    MissionScene *r=data;
    (void)path;
    (void)r->customSetup(r->customSetupUser);
}
void MissionSceneBindCustomSetup(MissionScene *r,
    void *user, int32_t (*setup)(void *user))
{
    r->customSetupUser=user;r->customSetup=setup;
    r->start.setupNewGame=setup!=NULL?SceneSetupNewGame:NULL;
}
void MissionSceneBindOwnersHook(MissionScene *r,
    void *user, void (*bindOwners)(void *user))
{r->ownersUser=user;r->bindOwners=bindOwners;}
void MissionSceneBindMapReadyHook(MissionScene *r,
    void *user, void (*mapReady)(void *user))
{r->mapReadyUser=user;r->mapReady=mapReady;}
const CityViewContext *MissionSceneView(const MissionScene *r)
{return &r->view;}
const EmpireImagesContext *MissionSceneEmpireImages(const MissionScene *r)
{return &r->empireImages;}
/* The monument-progress owners 0x004F78A0 dispatches to. 0x004F53D0 reads
   the style 0x005E4EF4, the part counts 0x0056F7D8 (style 5: 0x0056F7EC),
   the frontier 0x00EAAC44/0x00EAAF58, the complex-temple offsets 0x005F5D08,
   the grid start 0x00BCA2D8 and the placement result 0x00EAAE90, which is
   `missingType` of the placement block 0x00EAAE84. The library, caesareum,
   lighthouse and royal-tomb receivers are the scene's base progress. */
void MissionSceneMonumentGoalOwners(MissionScene *r,
    struct MonumentGoalScoreLiveState *score)
{
    GodEffectContext *const g=&r->pyramidCompletion;
    g->buildings=r->saved.view.buildings;
    g->pyramidStyle=(uint32_t)r->pyramidStyle;
    g->regularPartCounts=(const int32_t *)(const void *)pyramidPartCounts;
    g->styleFivePartCounts=(const int32_t *)(const void *)mastabaPartCounts;
    g->frontierParts=r->frontier;g->frontierCount=&r->frontierCount;
    g->complexTempleByVariant=pyramidComplexTempleOffsets;
    g->variantEntryOffsets=pyramidComplexTempleOffsets;
    g->gridStart=&r->geometry.gridStart;g->surface=&r->surface;
    g->segmentBlocked=(const int32_t *)(const void *)&r->pyramidPlacement.missingType;
    score->buildings=r->saved.view.buildings;
    score->pyramid=&r->pyramid;score->pyramidCompletion=g;score->complex=&r->complex;
    score->library=&r->baseProgress[0];score->caesareum=&r->baseProgress[1];
    score->lighthouse=&r->baseProgress[2];score->smallTomb=&r->baseProgress[3];
    score->mediumTomb=&r->baseProgress[3];score->largeTomb=&r->baseProgress[3];
    score->grandTomb=&r->baseProgress[3];
}
int32_t *MissionSceneCheatAllowAll(MissionScene *r)
{return &r->cheatAllowAll;}
const int32_t *MissionScenePyramidStyle(const MissionScene *r)
{return &r->pyramidStyle;}
PyramidSummaryContext *MissionScenePyramidSummary(MissionScene *r)
{return &r->pyramid;}
SceneMonumentImages *MissionSceneMonumentImages(MissionScene *r){return &r->monumentImages;}
ComplexProgressContext *MissionSceneComplexProgress(MissionScene *r)
{return &r->complex;}
BuildingAccessContext *MissionSceneKingdomAccess(MissionScene *r)
{return &r->kingdom;}
int32_t *MissionScenePyramidSizeSelector(MissionScene *r)
{return r->inputs.program->pyramidSizeSelector;}
OccupancyState *MissionSceneOccupancy(MissionScene *r)
{return &r->occupancy;}
MapSurfaceContext *MissionSceneSurface(MissionScene *r)
{return &r->surface;}
int32_t (*missionSceneSoundRecords(MissionScene *r))[32]
{return r->soundRecords;}
uint32_t *MissionSceneSoundTick(MissionScene *r)
{return &r->soundTick;}
RoadAccessContext *MissionSceneRoadAccess(MissionScene *r)
{return &r->roadAccess;}
void MissionSceneBindMapLeaf(MissionScene *r,NativeMapLeafContext *leaf)
{
    SavedSceneViews *v=&r->saved.view;
    *leaf=(NativeMapLeafContext){
        .buildings=v->buildings,.buildingGrid=v->buildingIds,
        .width=&r->map.width,.height=&r->map.height,
        .origin=(const uint32_t *)(const void *)&r->map.origin,.terrain=v->terrain,
        .rowTiles=r->rowStart,.rowLeft=r->rowXStart,.rowRight=r->rowXEnd,
        .cornerRotation=v->cityOrientation,.bridgeSprites=v->buildingDamageGrid,
        .markers=v->edges,.bitfields=v->properties,
        .resultX=(uint32_t *)(void *)&r->areaX,.resultY=(uint32_t *)(void *)&r->areaY};
}
const IndustryQueryContext *MissionSceneFarmQuery(const MissionScene *r)
{return &r->countsContext.farmQuery;}
const MissionSceneProgramContext *MissionSceneProgram(const MissionScene *r)
{return r->inputs.program;}
BuildMenuContext *MissionSceneBuildMenuLive(MissionScene *r)
{return &r->menu;}
SceneRouting *MissionSceneRouting(MissionScene *r)
{return &r->routing;}
WalkerActionProfileState *MissionSceneWalkerProfile(MissionScene *r)
{return &r->profile;}
RoutingSearchState *MissionSceneRouteSearch(MissionScene *r)
{return &r->routeSearch;}
const MapBuildingUndo *MissionSceneUndo(const MissionScene *r)
{return &r->undo;}
CityViewContext *MissionSceneCityView(MissionScene *r)
{return &r->view;}
RotatedBuildingContext *MissionSceneRotatedBuildings(MissionScene *r)
{return &r->rotated;}
int32_t *MissionSceneMapOrientation(MissionScene *r)
{return &r->mapOrientation;}
ConstructionLoadOperations *MissionSceneConstructionOperations(MissionScene *r)
{return &r->constructionOperations;}
ConstructionLoadContext *MissionSceneConstruction(MissionScene *r)
{return &r->construction;}
MonumentSlotContext *MissionSceneMonumentSlots(MissionScene *r)
{return &r->monumentSlots;}
const SceneMonumentAssets *MissionSceneMonumentAssets(const MissionScene *r)
{return &r->monumentAssets;}
struct FloodWorld *MissionSceneFloodWorld(MissionScene *r)
{return &r->floodWorld;}
const int16_t *MissionSceneGodsEnabled(const MissionScene *r)
{return r->ui.godStatus;}
const int32_t *MissionSceneExportKeep(const MissionScene *r)
{return r->exportAmounts;}
const int32_t *MissionSceneVenueCoverage(const MissionScene *r)
{return r->coverage.entertainment;}
const RoadAccessMap *MissionSceneAccessMap(const MissionScene *r)
{return &r->access;}
const BuildingTypeProperties *MissionSceneBuildingProperties(
    const MissionScene *r)
{return r->inputs.program->buildingProperties;}
int32_t MissionSceneFloodState(const MissionScene *r)
{return r->floodWorld.state;}
void MissionSceneDetermineAvailableFoods(MissionScene *r)
{CityResourceDetermineAvailable(&r->resources);}
/* 0x005596D0 context: F53E6C/F53E70 resource list and F53E74.. food list. */
const ResourceAvailabilityContext *MissionSceneResourceAvailability(
    const MissionScene *r)
{return &r->resources;}
const int32_t *MissionSceneFoodCount(const MissionScene *r)
{return &r->foodCount;}
const int32_t *MissionSceneFoodIds(const MissionScene *r)
{return r->foodIds;}
/* 0x0078D8D4 granary supply candidates and 0x0078D9A0 count. */
const GranarySupplyContext *MissionSceneGranarySupply(const MissionScene *r)
{return &r->granary;}
const CityBuildingCounts *MissionSceneCounts(const MissionScene *r)
{return &r->counts;}
const BuildMenuContext *MissionSceneBuildMenu(const MissionScene *r)
{return &r->menu;}
SceneUi *MissionSceneUi(MissionScene *r)
{return r!=NULL?&r->ui:NULL;}

void MissionSceneBindBriefingHint(MissionScene *r,
    BriefingHintContext *hint,TextSelection *selection)
{
    *hint=(BriefingHintContext){
        .scenarioMode=&r->inputs.settings->isCustomScenario,
        .currentPlayer=r->saved.view.currentPlayer,
        .missionId=&r->inputs.settings->missionId,
        .tutorialFlags=TutorialFlags(r),
        .activeBuildings=(const int32_t *)(const void *)r->counts.active,
        .players=r->saved.view.players,
        .monumentGoal=&r->saved.view.metadata->ratingGoals[2],
        .selection=selection};
}

const CityMessageScenarioReset *MissionSceneMessages(const MissionScene *r)
{return &r->messages;}
int32_t *MissionSceneWarningCount(MissionScene *r)
{return r!=NULL?&r->activeWarningCount:NULL;}

CityMessageRecord *MissionSceneMessageSwap(MissionScene *r)
{return r!=NULL?&r->messageSwap:NULL;}

void MissionSceneSortMessages(MissionScene *r)
{
    const CityPendingMessageContext c={
        .messages=r->messages.messages,.swap=&r->messageSwap,
        .selectedMessage=r->messages.shownIndex, /* E951E4, as 0x004E1640 */
        .messageCount=r->messages.messagesUsed,
        .scrollLimit=&r->messageScroll,.scrollIndex=&r->messageListScroll};
    CityMessagesSort(&c);
}

void MissionSceneBindCamera(MissionScene *r,CameraScrollContext *camera)
{
    /* Pinned5E2A60 DWORD1, sole observed xref is the scroll consumer. */
    static const int32_t verticalStep=1;
    camera->largeVerticalStep=&verticalStep;
    camera->view=&r->view;
    camera->decayRecords=(int32_t (*)[32])(void *)&r->soundRecords[1][1];
}

int32_t *MissionSceneCurrentOverlay(MissionScene *scene)
{ return &scene->overlay; }
uint8_t *MissionSceneMummyRevenge(MissionScene *scene)
{ return &scene->mummyRevenge; }
int32_t *MissionSceneCurrentWalker(MissionScene *scene)
{ return &scene->currentWalkerId; }
int32_t *MissionScenePreviousOverlay(MissionScene *scene)
{ return &scene->previousOverlay; }
