#include "assets/ImageGroups.h"
#include "core/NativeFunctionIds.h"
#include "military/FormationRecord.h"
#include "walker/WalkerRecord.h"
#include "scenario/PlayerRecord.h"
/* Host owner of the city-map construction path. */
#include "platform/WindowsCityConstruction.h"
#include "walker/WalkerTypeIds.h"
#include "building/BuildingTypeIds.h"

#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include "building/ConstructionCommit.h"
#include "building/ConstructionBasicWarnings.h"
#include "building/ConstructionUndo.h"
#include "building/Allocation.h"
#include "building/HousingConstruction.h"
#include "building/HousingWarnings.h"
#include "building/LifecycleData.h"
#include "building/ConstructionLoad.h"
#include "building/Demolition.h"
#include "map/WaterBuildingImages.h"
#include "map/RotatedBuildings.h"
#include "map/TerrainUpdatesLive.h"
#include "monuments/PyramidPlacementTables.h"
#include "monuments/PyramidImages.h"
#include "map/FerryCrossingLive.h"
#include "map/ConstructionConnections.h"
#include "rendering/FerryGhost.h"
#include "scenario/SceneRouting.h"
#include "ui/CityUndoLive.h"
#include "rendering/CityBuildingGhost.h"
#include "rendering/ConstructionGhostParts.h"
#include "monuments/PlacementPreviewLive.h"
#include "monuments/MausoleumPreviewLive.h"
#include "rendering/TripleBuildingGhost.h"
#include "rendering/PairedBuildingGhost.h"
#include "rendering/VenueGhost.h"
#include "rendering/RotatingBuildingGhost.h"
#include "rendering/TempleComplexPreviewLive.h"
#include "rendering/EditorToolGhost.h"
#include "rendering/WaterLiftGhost.h"
#include "rendering/WaterBuildingGhost3.h"
#include "rendering/WaterLiftImage.h"
#include "building/OccupancyQuery.h"
#include "building/VenueGeometry.h"
#include "building/VenueImages.h"
#include "monuments/SunTempleParts.h"
#include "monuments/ComplexMonumentTables.h"
#include "scenario/SceneMonumentImages.h"
#include "map/FarmTiles.h"
#include "monuments/Definitions.h"
#include "scenario/SceneCounts.h"
#include "ui/CityPendingActions.h"
#include "editor/TerrainRefresh.h"
#include "map/HouseWater.h"
#include "ui/BuildingInfoIndustryLive.h"
#include "military/ConstructionAlert.h"
#include "military/ArmyUpdate.h"
#include "platform/WindowsCityMessages.h"
#include "platform/WindowsGameInput.h"
#include "scenario/ScenarioMetadata.h"
#include "platform/WindowsEditor.h"
#include "scenario/SceneRouting.h"
#include "walker/WalkerStateIds.h"
#include "building/BuildingStateIds.h"

enum { GridCells = 228 * 228 };

struct WindowsCityConstruction {
    WindowsStartupHost *host;
    MissionScene *scene;
    WindowsSimulation *simulation;
    WindowsCityConstructionCells cells;

    /* Runtime-only construction state, zero-initialized with the owner. */
    uint8_t gamePaused;
    uint8_t dragRefresh;
    uint8_t ferryLinkAccepted;
    uint8_t ferryLandingOk;
    uint32_t firstTile;
    uint32_t initialCellByte;
    uint32_t fallbackCell;
    uint32_t savedTool;
    uint32_t costs[36];
    uint32_t credit;
    uint32_t size;
    uint32_t commitState;
    uint32_t previewCost;
    uint32_t spent[3];
    uint32_t editorMode;
    uint32_t terrainRuleToken;
    ConstructionTerrainRule terrainRule;
    ConstructionRequirements requirements;
    uint32_t selectionTick;
    uint32_t walkTile; /* EAE000 */
    MapAreaCursor terrainCursor;
    int32_t obeliskSize,pyramidChoice;
    uint32_t *distanceX,*distanceY; /* 0x00D3B4FC/0x00D3B4F8: the simulation's one pair */
    int32_t startStatus,endStatus;
    int32_t selectedLegion;
    int32_t selectedWarship,warshipActive;
    int32_t selectedTransport,transportActive;

    WindowsSimulationConstruction shared;
    ConstructionRouteQueries routeQueries;
    ConstructionRouteContext routeDistances;
    LandRouteFillContext routeFill;
    RouteWalkContext routeWalk;
    ConstructionRouteActionsContext routes;
    WallTilePlacementContext wallTiles;
    WallConstructionContext walls;
    SurfacePaintContext paint;
    ConstructionFootprintContext footprint;
    BuildingFootprintMap waterFootprint;
    WaterLiftImageState waterLiftImages;
    WaterOrientationMap waterOrientation; /* 0x0047D060 */
    BridgePlacementState bridgeState;
    int32_t bridgeSpanStart;                  /* 0x00BC9704 */
    uint32_t ferryCrossing[5];                 /* 0x00BC96E0..0x00BC96F0 */
    int32_t ferryPendingRoute;                /* 0x0070E13C */
    FerryGhostContext ghostFerry;       /* 0x0043D300 */
    FerryGhostOperations ghostFerryOperations;
    FerryCrossingContext ferryCrossingScan;
    FerryRouteQueryContext ferryRoute;
    FerryLandingQueries ferryLandings;
    BridgePlacementContext bridge;
    BridgeRemovalContext bridgeRemoval;
    PyramidDemolitionContext pyramidDemolition;
    /* Sidebar undo 0x00485230: the backups 0x00484F60 records here. */
    CityUndoState undoState;
    CityUndoMaps undoMaps;
    CityUndoMaintenanceContext undoMaintenance;
    CityUndoLiveContext undoBackups;
    DemolitionState demolitionState;
    SoundEffectRequestState sound;
    DigitalSoundDeviceContext soundDevice;
    DemolitionContext demolition;
    VenueTileContext venue;
    EntertainmentConstructionContext entertainment;
    uint32_t venueOccupancy[25]; /* 775614 */
    ConstructionAccessWarnings accessWarnings;
    ConstructionResourceWarnings resourceWarnings;
    EventCalendarView calendar;
    ConstructionMilitaryWarnings militaryWarnings;
    uint32_t reportedWarnings;
    CityBuildingGhostOperations ghostOperations;
    MapImageContext ghostMatch;
    UpperSpriteDrawContext ghostUpper;
    GhostPartsContext ghostParts;
    PlacementPreviewLive ghostPreview;
    MausoleumPreviewLive ghostMausoleum;
    TripleGhostContext ghostTriple;     /* sphinx 0x00441490 */
    TripleGhostOperations ghostTripleOperations;
    PairedGhostContext ghostPaired;     /* forts 0x0043D720 */
    PairedGhostOperations ghostPairedOperations;
    VenueGhostContext ghostVenue;       /* venues 0x0043F5B0 */
    VenueGhostOperations ghostVenueOperations;
    EditorToolGhostContext ghostTool;   /* 0x0043E090 and the water previews */
    WaterLiftGhostState ghostLift;      /* 0x0043DD70 */
    WaterLiftGhostOperations ghostLiftOperations;
    WaterGhost3State ghostWater3;       /* docks 0x0043DF10 */
    RotatingGhostContext ghostRotating; /* statues 0x00441F80 */
    RotatingGhostOperations ghostRotatingOperations;
    TempleComplexPreviewLiveState ghostTemple; /* temple complexes 0x004C0F30 */
    PyramidPreviewContext pyramidPreview;  /* 0x004ECEC0 tables */
    PyramidDrawPreviewLiveState ghostPyramid;   /* 0x004EDBB0 */
    TempleUpgradePreviewLive ghostTempleUpgrade; /* altar and oracle 0x004C2F50 */
    ImageDrawContext *ghostImages;
    StorageWithdrawContext storage; /* 0x0045B4D0 for the monument goods */
    MonumentObjectOperations ghostMonument;

    /* Construction backup buffers. */
    uint32_t *savedImages,*savedTerrain;
    uint8_t *savedBytes[4];

    MapTerrainView mapView;
    TransportCursorGrid legionGrid;
    HouseHealthContext health;
    BuildingAllocationContext allocation;
    ConstructionUndoContext undo;
    ConstructionEntryPoints entryPoints;
    FoodSupplyQueryContext foodSupply;
    InfoIndustryLiveContext industry;
    MapHouseWaterContext houseWater;
    ConstructionBasicWarnings basic;
    HousingWarningContext housingWarnings;
    HousingConstructionContext housing;
    ConstructionAlertContext alert;
    ConstructionCommitContext commit;
    TempleComplexSiteContext templeSite; /* 0x004C3730 */
    ConstructionConnectionContext connection;
    ConstructionPreviewContext preview;
    EditorTerrainContext editor;

    /* Diagnostic report state. */
    int32_t reportedTool;
    uint32_t reportedDrag,reportedUndoTicks,reportedHighest;

    CitySelectionContext selection;
    ConstructionInputContext cancel; /* 0x00405BA0 after a pyramid, caesareum or grand tomb */
    ConstructionInputContext input;
    CityConstructionDragContext drag;
    ConstructionFinishContext finish;
};

/* 0x005F815C and 0x005F811C: route walk priorities and coordinate steps. */
static const int32_t routePreferredDirections[8][4]={{0,2,6,4},{0,2,6,4},{2,4,0,6},
    {2,4,0,6},{4,6,2,0},{4,6,2,0},{6,0,4,2},{6,0,4,2}};
static const RouteCoordinateDelta routeCoordinateDeltas[8]={{0,-1},{1,-1},{1,0},
    {1,1},{0,1},{-1,1},{-1,0},{-1,-1}};

static const int32_t ghostFootprintCounts[7]={0,1,4,9,16,25,36}; /* 0x005CFCD4 */
/* 0x005CFCF0 screen offsets and 0x005CFE10 grid offsets by orientation. */
static const GhostScreenOffset ghostScreenOffsets[36]={
    {0,0},{-30,15},{30,15},{0,30},{-60,30},{60,30},{-30,45},{30,45},{0,60},
    {-90,45},{90,45},{-60,60},{60,60},{-30,75},{30,75},{0,90},{-120,60},{120,60},
    {-90,75},{90,75},{-60,90},{60,90},{-30,105},{30,105},{0,120},{-150,75},{150,75},
    {-120,90},{120,90},{-90,105},{90,105},{-60,120},{60,120},{-30,135},{30,135},{0,150}};
static const int32_t ghostFootprintOffsets[4][36]={
    {0,228,1,229,456,2,457,230,458,684,3,685,
     231,686,459,687,912,4,913,232,914,460,915,688,
     916,1140,5,1141,233,1142,461,1143,689,1144,917,1145},
    {0,-1,228,227,-2,456,226,455,454,-3,684,225,
     683,453,682,681,-4,912,224,911,452,910,680,909,
     908,-5,1140,223,1139,451,1138,679,1137,907,1136,1135},
    {0,-228,-1,-229,-456,-2,-457,-230,-458,-684,-3,-685,
     -231,-686,-459,-687,-912,-4,-913,-232,-914,-460,-915,-688,
     -916,-1140,-5,-1141,-233,-1142,-461,-1143,-689,-1144,-917,-1145},
    {0,1,-228,-227,2,-456,-226,-455,-454,3,-684,-225,
     -683,-453,-682,-681,4,-912,-224,-911,-452,-910,-680,-909,
     -908,5,-1140,-223,-1139,-451,-1138,-679,-1137,-907,-1136,-1135}};

int32_t WindowsCityConstructionToolBound(int32_t tool)
{
    /* Fort parts, the unused god complexes and the pyramid parts are no
       player tools. */
    switch(tool) {
    case FortGround:case Fort:
    case TempleComplexGod5:case TempleComplexGod6:case TempleComplexGod7:case TempleComplexGod8:case TempleComplexGod9:
    case PyramidEntryTile:case MortuaryTemple:case Causeway:case ValleyTemple:
        return 0;
    default:return tool>=0&&tool<BuildingTypeCount;
    }
}

/* 0x0046A280, the full shipyard repair queue: OutputDebugStringA, IAT 0x0056F0F8. */
static void AllocationDebugOutput(void *data,const char *message)
{
    (void)data;OutputDebugStringA(message);
}
/* Native 488E60: redraw one farm from its record. */
static void FarmUpdateImage(void *data,int32_t building,uint32_t extra)
{
    const WindowsCityConstruction *const m=data;
    const FarmTileDrawContext *const draw=*m->shared.farmDraw;
    if(draw==NULL||draw->surface==NULL) return;
    const BuildingRecord *const b=&draw->surface->buildings[building];
    MapDrawFarm(draw,building,b->x,b->y,(uint8_t)extra);
}

/* Construction load 0x00470990 uses the same 0x0047CC70 footprint probe as
 * placement.  Its result is intentionally discarded after updating the live
 * orientation latches. */
static void ConstructionWaterDetermineOrientationSize2(void *data,int32_t x,int32_t y,
    int32_t rotateWithView,int32_t waterLift)
{
    WindowsCityConstruction *const m=data;
    (void)MapWaterDetermineOrientationSize2(&m->footprint,x,y,
        (uint32_t)rotateWithView,(uint8_t)waterLift);
}

/* Construction load 0x00470990 creates a temple complex through 0x004C3420. */
static void ConstructionTempleComplexCreate(void *data,int32_t building,int32_t x,int32_t y,
    uint32_t owner,int32_t kind,uint32_t creating)
{
    WindowsCityConstruction *const m=data;
    const CityUndoLiveContext *const undo=WindowsSimulationUndoLive(m->simulation);
    if(undo!=NULL) CityUndoTempleComplexCreate(undo,building,x,y,owner,kind,creating);
}

/* Loader members 0x005417B0, 0x0040DA90, 0x00417180 and 0x004015A0 of the
   scene's monument objects. */
static void ConstructionSunTempleCreate(void *data,int32_t x,int32_t y,uint32_t building)
{
    const WindowsCityConstruction *const m=data;
    SceneSunTempleCreate(MissionSceneMonumentImages(m->scene),x,y,(int32_t)building);
}
static void ConstructionLibraryPlace(void *data,int32_t x,int32_t y,int32_t building,bool skip)
{
    const WindowsCityConstruction *const m=data;
    SceneLibraryPlace(MissionSceneMonumentImages(m->scene),x,y,building,(uint8_t)skip);
}
static void ConstructionCaesareumPlace(void *data,int32_t x,int32_t y,int32_t building,bool skip)
{
    const WindowsCityConstruction *const m=data;
    SceneCaesareumPlace(MissionSceneMonumentImages(m->scene),x,y,building,(uint8_t)skip);
}
static void ConstructionLighthousePlace(void *data,int32_t x,int32_t y,int32_t building,bool skip)
{
    const WindowsCityConstruction *const m=data;
    SceneLighthousePlace(MissionSceneMonumentImages(m->scene),x,y,building,(uint8_t)skip);
}
static void ConstructionTombPlace(void *data,int32_t kind,int32_t x,int32_t y,int32_t building,bool skip)
{
    const WindowsCityConstruction *const m=data;
    SceneRoyalTombPlace(MissionSceneMonumentImages(m->scene),kind,x,y,building,(uint8_t)skip);
}
static void ConstructionSmallTombPlace(void *d,int32_t x,int32_t y,int32_t b,bool s)
{ConstructionTombPlace(d,0,x,y,b,s);}
static void ConstructionMediumTombPlace(void *d,int32_t x,int32_t y,int32_t b,bool s)
{ConstructionTombPlace(d,1,x,y,b,s);}
static void ConstructionLargeTombPlace(void *d,int32_t x,int32_t y,int32_t b,bool s)
{ConstructionTombPlace(d,2,x,y,b,s);}
static void ConstructionGrandTombPlace(void *d,int32_t x,int32_t y,int32_t b,bool s)
{ConstructionTombPlace(d,3,x,y,b,s);}
static void ConstructionMausoleumPlace(void *data,int32_t x,int32_t y,int32_t building,uint8_t mode)
{
    const WindowsCityConstruction *const m=data;
    SceneMausoleumPlace(MissionSceneMonumentImages(m->scene),x,y,building,mode);
}
static void ConstructionAbuSimbelPlace(void *data,int32_t x,int32_t y,int32_t building,bool skip)
{
    const WindowsCityConstruction *const m=data;
    SceneAbuSimbelPlace(MissionSceneMonumentImages(m->scene),x,y,building,(uint8_t)skip);
}

static WindowsCityMessages *CityMessages(WindowsSimulation *simulation)
{
    return WindowsSimulationCityMessages(simulation);
}

WindowsCityConstruction *WindowsCityConstructionCreate(
    WindowsStartupHost *h,MissionScene *scene,
    WindowsSimulation *simulation,
    const WindowsCityConstructionCells *cells)
{
    WindowsCityMessages *const messages=CityMessages(simulation);
    if(h==NULL||scene==NULL||cells==NULL||cells->editorActive==NULL||messages==NULL) return NULL;
    WindowsCityConstruction *const m=calloc(1,sizeof *m);
    if(m==NULL) return NULL;
    m->savedImages=calloc(GridCells,sizeof(uint32_t));
    m->savedTerrain=calloc(GridCells,sizeof(uint32_t));
    for(int32_t i=0;i<4;++i) m->savedBytes[i]=calloc(GridCells,1);
    if(m->savedImages==NULL||m->savedTerrain==NULL||m->savedBytes[0]==NULL||
       m->savedBytes[1]==NULL||m->savedBytes[2]==NULL||m->savedBytes[3]==NULL) {
        WindowsCityConstructionDestroy(m);
        return NULL;
    }
    m->host=h;m->scene=scene;m->simulation=simulation;m->cells=*cells;

    const SavedSceneStorage *const saved=MissionSceneStorage(scene);
    const SavedSceneViews *const v=&saved->view;
    const SavedGameGeometry *const geometry=MissionSceneGeometry(scene);
    MapSurfaceContext *const surface=MissionSceneSurface(scene);
    MapBuildingUndo *const sceneUndo=(MapBuildingUndo *)(uintptr_t)
        MissionSceneUndo(scene);
    SceneRouting *const routing=MissionSceneRouting(scene);
    ConstructionLoadContext *const load=MissionSceneConstruction(scene);
    SceneMonumentImages *const monuments=MissionSceneMonumentImages(scene);
    const uint32_t *const currentPlayer=(const uint32_t *)(const void *)v->currentPlayer;
    void *const formations=saved->destinations[ChunkFormations];
    /* Scenario construction restrictions loaded with the mission. */
    const ScenarioMetadata *const scenario=
        v->metadata;

    WindowsSimulationConstruction *const shared=&m->shared;
    WindowsSimulationBindConstruction(simulation,shared);
    m->distanceX=shared->distanceX;m->distanceY=shared->distanceY;
    const CityBuildingCounts *const counts=MissionSceneCounts(scene);

    m->mapView=(MapTerrainView){v->terrain,(int32_t)geometry->gridStart,
        (int32_t)geometry->width,(int32_t)geometry->height};
    m->legionGrid=(TransportCursorGrid){.firstWalkerIdByTile=v->walkerIds,
        .walkersById=v->walkers,
        .flagsByTile=v->terrain,.tileOrigin=(uint32_t)geometry->gridStart};
    m->health=(HouseHealthContext){.buildings=v->buildings,.houseModels=h->houseModels,
        .players=v->players,.currentPlayer=currentPlayer,
        .difficulty=&saved->view.metadata->difficultyLevel,
        .random=h->gameRandomGenerator,
        .search={v->terrain,v->walkerIds,v->walkers,surface->currentTile, /* 0x00BC9768 */
            geometry->gridStart,geometry->width,geometry->height}};
    m->allocation=(BuildingAllocationContext){.surface=surface,.players=v->players,
        .houseModels=h->houseModels,.definitions=buildingAllocationDefinitions,
        .waterPatterns=MissionSceneAccessMap(scene)->perimeterOffsets,
        .currentPlayer=currentPlayer,.rotation=shared->rotation,
        .nextSerial=saved->destinations[ChunkNextBuildingSerial],
        .highestId=saved->destinations[ChunkHighestBuilding],
        .ferryState=(uint32_t *)(void *)cells->ferryState,
        .firstFerry=(uint32_t *)(void *)cells->ferryFirstBuilding,
        .undo={shared->undoReady,
            (const int32_t *)(const void *)sceneUndo->available,
            (const int32_t *)(const void *)sceneUndo->count,sceneUndo->ids},
        .repairQueue=WindowsSimulationBuildingAllocation(simulation)->repairQueue,
        .health=&m->health,.warnings=&messages->warnings,
        .occupancy=MissionSceneOccupancy(scene),
        .outputDebug=AllocationDebugOutput};
    m->undo=(ConstructionUndoContext){.buildingUndo=sceneUndo,
        .currentTool=cells->tool,.savedTool=shared->undoTool,
        .costs=m->costs,
        .undoCursor=shared->undoCursor,.undoTicks=(uint32_t *)(void *)shared->undoTicks,
        .undoReady=(uint32_t *)(void *)shared->undoReady,.liveImages=v->images,.liveTerrain=v->terrain,
        .savedImages=m->savedImages,.savedTerrain=m->savedTerrain,
        .liveBytes={v->canalWater,v->properties,v->edges,saved->destinations[ChunkBuildingDamage]},
        .savedBytes={m->savedBytes[0],m->savedBytes[1],m->savedBytes[2],m->savedBytes[3]}};
    m->entryPoints=(ConstructionEntryPoints){
        scenario->shortEntryX,scenario->shortEntryY,
        scenario->wideEntryX,scenario->wideEntryY};
    MissionSceneBindInfoIndustryWorld(scene,&m->industry,&m->foodSupply,&m->houseWater);
    m->basic=(ConstructionBasicWarnings){.editorActive=(const uint32_t *)(const void *)cells->editorActive,
        .warnings=&messages->warnings,.models=h->buildingModels,.players=v->players,
        .currentPlayer=v->currentPlayer,.map=&m->mapView,
        /* The pre-commit warnings 0x004E3100..0x004E3200 read the active
         * counters 0x0070573C of the building each tool needs: a granary
         * needs a bazaar, a booth a juggler school, a bandstand a
         * conservatory, a pavilion a dance school and a fort a recruiter. */
        .granaryCount=(const int32_t *)(const void *)&counts->active[Bazaar],
        .boothCount=(const int32_t *)(const void *)&counts->active[JugglerSchool],
        .bandstandCount=(const int32_t *)(const void *)&counts->active[Conservatory],
        .pavilionCount=(const int32_t *)(const void *)&counts->active[DanceSchool],
        .fortCount=(const int32_t *)(const void *)&counts->active[Recruiter],
        .kingdomSuppliesGrain=&saved->view.metadata->kingdomSuppliesGrain,
        .foodSupply=&m->foodSupply};
    m->housingWarnings=(HousingWarningContext){.editorActive=(const uint32_t *)(const void *)cells->editorActive,
        .scenarioMode=saved->destinations[ChunkIsCustomScenario],
        .currentPlayer=currentPlayer,.missionId=&h->settings.missionId,
        .cities=v->players,
        .warnings=&messages->warnings};
    m->housing=(HousingConstructionContext){.allocation=&m->allocation,
        .foodWarnings=&m->basic,.housingWarnings=&m->housingWarnings,.routing=routing,
        .houseImage=&h->spriteTags[305].imageIndex,
        .placedCount=shared->placedCount,.mapChanged=&h->graphics.redrawRequested};
    m->alert=(ConstructionAlertContext){
        formations,m->distanceX,m->distanceY};
    /* Road and canal routes: EED760/F203A0 with the citizen grid EE0C50. */
    {
        const SpriteGroupRecord *const groups=
            (const SpriteGroupRecord *)(const void *)h->spriteTags;
        RoutingSearchState *const search=MissionSceneRouteSearch(scene);
        m->routeQueries=(ConstructionRouteQueries){.terrain=v->terrain,
            .imageIds=(const int32_t *)(const void *)surface->imageIds,
            .orientation=surface->orientation,.buildingIds=v->buildingIds,.buildings=v->buildings,
            .floodTiles=surface->floodTiles,.heightValues=surface->heightValues,
            .propertyFlags=v->properties,.distances=(const uint32_t *)(const void *)search->distance,
            .roadFlags=surface->adjacent,
            .canalImage=(const int32_t *)(const void *)&groups[ImageGroupCanal].firstImage,
            .floodplainImage=(const int32_t *)(const void *)&groups[ImageGroupFloodplainEdge].firstImage,
            .floodplainRoadImage=(const int32_t *)(const void *)&groups[ImageGroupFloodplainRoad].firstImage,
            .plazaRoadImage=(const int32_t *)(const void *)&groups[ImageGroupPlazaTiles].firstImage,
            .pavedRoadImage=(const int32_t *)(const void *)&groups[ImageGroupPavedRoad].firstImage,
            .dirtRoadImage=(const int32_t *)(const void *)&groups[ImageGroupDirtRoad].firstImage};
        m->routeDistances=(ConstructionRouteContext){.queries=&m->routeQueries,
            .mapOrigin=(const int32_t *)(const void *)&geometry->gridStart,.routing=routing->citizen,
            .distances=(uint32_t *)(void *)search->distance,.queue=(uint32_t *)(void *)search->queueItems,
            .marks=shared->routeMarks,.start=shared->routeStart,.head=shared->routeHead,
            .tail=shared->routeTail,.calls=shared->routeCalls};
    }
    m->routeFill=(LandRouteFillContext){&m->routeDistances,surface->geometry,
        &surface->geometry->diamondXMin,&surface->geometry->diamondYMin};
    m->routeWalk=(RouteWalkContext){.tiles=shared->roads,.queries=&m->routeQueries,
        .mapOrigin=(const int32_t *)(const void *)&geometry->gridStart,
        .distances=m->routeDistances.distances,.currentTile=&m->walkTile,
        .preferredDirections=routePreferredDirections,
        .tileDeltas=lifecycleNeighbourOffsets,.coordinateDeltas=routeCoordinateDeltas};
    m->routes=(ConstructionRouteActionsContext){.fill=&m->routeFill,.walk=&m->routeWalk,
        .backup=&m->undo,.cleared=v->canalWater,.routing=routing,
        .mapChanged=&h->graphics.redrawRequested};
    /* Wall prices 705F94 and 7078E4 are the model rows 6 and 168. */
    m->terrainCursor=(MapAreaCursor){surface->areaX,surface->areaY,surface->areaOffset};
    m->wallTiles=(WallTilePlacementContext){.surface=surface,
        .placedCount=shared->placedCount,.upgradeCredit=&m->credit,
        .basePrice=&h->buildingModels[6].cost,.firstUpgradePrice=&h->buildingModels[168].cost};
    m->walls=(WallConstructionContext){.tiles=&m->wallTiles,.backup=&m->undo,
        .cleared=v->canalWater,.entryPoints=&m->entryPoints,.routing=routing,
        .mapChanged=&h->graphics.redrawRequested};
    m->paint=(SurfacePaintContext){.surface=surface,.backup=&m->undo,
        .cleared=v->canalWater,.entryPoints=&m->entryPoints,.placedCount=shared->placedCount};
    m->footprint=(ConstructionFootprintContext){.surface=surface,
        .rows=shared->tileRows,.columns=shared->tileColumns,.placementOk=cells->placeOk,
        .blockingObjects=(const uint16_t *)(const void *)v->walkerIds,
        .rawOrientation=shared->rawOrientation,.adjustedOrientation=shared->adjustedOrientation,
        .tables=&constructionFootprintTables,.templeTables=&templeImageTables};
    m->bridge=(BridgePlacementContext){&m->bridgeState,routing,v->buildingDamageGrid};
    m->bridgeRemoval=(BridgeRemovalContext){v->terrain,v->buildingDamageGrid,
        v->properties,v->walkerIds};
    m->pyramidDemolition=(PyramidDemolitionContext){surface,shared->placedCount};
    WindowsGameInputBindSound(h->gameInput,h,&m->sound,&m->soundDevice);
    m->demolition=(DemolitionContext){.surface=surface,.backup=&m->undo,
        .cleared=v->canalWater,.placedCount=shared->placedCount,.state=&m->demolitionState,
        .bridge=&m->bridgeRemoval,.pyramid=&m->pyramidDemolition,.displaced=shared->displaced,
        .currentPlayer=currentPlayer,.warnings=&messages->warnings,.soundState=&m->sound,
        .soundDevice=&m->soundDevice,.routing=routing,
        .storages=v->storages,
        .shipQueues=m->allocation.repairQueue,
        .ferryQueues=shared->ferryQueues};
    m->venue.citizenRouting=routing->citizen;
    m->entertainment=(EntertainmentConstructionContext){.allocation=&m->allocation,
        .venueTiles=&m->venue,.backup=&m->undo,
        .players=v->players,
        .selectionX=(const uint32_t *)(const void *)cells->anchorX,
        .selectionY=(const uint32_t *)(const void *)cells->anchorY,
        .occupancy=m->venueOccupancy,
        .bandstandRanks=entertainmentBandstandRanks,
        .pavilionRanks=entertainmentPavilionRanks,
        .patternsBySize={entertainmentPattern2,entertainmentPattern3,
            entertainmentPattern4,entertainmentPattern5},
        .placedCount=shared->placedCount};
    m->accessWarnings=(ConstructionAccessWarnings){.editorActive=(const uint32_t *)(const void *)cells->editorActive,
        .warningShown=&messages->warningRedraw, /* E94E20 */
        .problemMessages=MissionSceneMessages(scene)->countProblem,
        .warnings=&messages->warnings,.roads=MissionSceneRoadAccess(scene),
        .map=&m->mapView,.patterns=MissionSceneAccessMap(scene)->perimeterOffsets};
    /* 78D64C/78D6DC are the scene's service counts; 705AF0 the type totals. */
    m->resourceWarnings=(ConstructionResourceWarnings){.editorActive=(const uint32_t *)(const void *)cells->editorActive,
        .industryActive=(const int32_t *)(const void *)counts->servicesActive,
        .industryTotal=(const int32_t *)(const void *)counts->servicesTotal,
        .buildingTotals=(const int32_t *)(const void *)counts->total,
        .supply=MissionSceneBuildMenu(scene)->supply,
        .objects=v->empireObjects,
        .warnings=&messages->warnings,.definitions=monumentDefinitions,
        .goalDefinitionIds=saved->view.metadata->goalDefinitionIds};
    m->calendar=(EventCalendarView){shared->scenarioStartYear,shared->year,shared->month};
    m->militaryWarnings=(ConstructionMilitaryWarnings){.editorActive=(const uint32_t *)(const void *)cells->editorActive,
        .invasionWarningShown=saved->destinations[ChunkLegionCount], /* BCB9B4 */
        .events=(ScenarioEvent *)(void *)(shared->events+4),
        .eventCount=(const int32_t *)(const void *)shared->events,
        .currentPlayer=v->currentPlayer,.invasionSearchFlag=shared->invasionSearchFlag,
        .currentEventIndex=shared->currentEventIndex,.calendar=&m->calendar,
        .players=v->players,.warnings=&messages->warnings};
    /* Building image publication shares these owners with the scene's loader. */
    {
        ConstructionLoadOperations *const operations=
            MissionSceneConstructionOperations(scene);
        operations->userData=m;
        operations->farmUpdateImage=FarmUpdateImage;
        operations->templeComplexCreate=ConstructionTempleComplexCreate;
        operations->sunTempleCreate=ConstructionSunTempleCreate;
        operations->libraryPlace=ConstructionLibraryPlace;
        operations->caesareumPlace=ConstructionCaesareumPlace;
        operations->abuSimbelPlace=ConstructionAbuSimbelPlace;
        operations->lighthousePlace=ConstructionLighthousePlace;
        operations->mausoleumPlace=ConstructionMausoleumPlace;
        operations->smallTombPlace=ConstructionSmallTombPlace;
        operations->mediumTombPlace=ConstructionMediumTombPlace;
        operations->largeTombPlace=ConstructionLargeTombPlace;
        operations->grandTombPlace=ConstructionGrandTombPlace;
        SceneBindMonumentConstruction(MissionSceneMonumentImages(scene),
            &m->allocation,operations->supportUserData);
        operations->waterDetermineOrientationSize2=
            ConstructionWaterDetermineOrientationSize2;
        load->allocation=&m->allocation;
        /* 0x006059D4..0x006059E8: end and start cells, drag flag and tool. */
        if(cells->endY==cells->startY+1&&cells->startX==cells->startY+2&&
            cells->endX==cells->startY+3&&(void *)cells->dragStarted==(void *)(cells->startY+4)&&
            cells->tool==cells->startY+5)
            load->monumentSelections=(uint32_t *)(void *)cells->startY;
        m->cancel=(ConstructionInputContext){.currentWindow=cells->currentWindow,
            .redraw=&h->graphics.redrawRequested,.tool=cells->tool,
            .dragStarted=cells->dragStarted,.startX=cells->startX,.endX=cells->endX,
            .startY=cells->startY,.endY=cells->endY,.ferryState=cells->ferryState,
            .ferryFirstBuilding=cells->ferryFirstBuilding,.buildings=surface->buildings};
        load->cancel=&m->cancel;
        load->houseImages=&houseImageInitialData;
        load->venueTiles=&m->venue;
        load->terrainCursor=&m->terrainCursor;
        load->waterOrientation=(const uint32_t *)(const void *)shared->rawOrientation;
        load->waterImageOffset=(const uint32_t *)(const void *)shared->adjustedOrientation;
        load->waterFootprint=&m->waterFootprint;
        load->waterLiftImages=&m->waterLiftImages;
        m->waterOrientation=(WaterOrientationMap){.terrain=v->terrain,
            .floodTiles=(const struct FloodTile *const *)(const void *)surface->floodTiles,
            .origin=&geometry->gridStart,.width=&geometry->width,.height=&geometry->height,
            .viewOrientation=surface->orientation,
            .footprintOffsets=waterSize3FootprintOffsets,
            .orientationMasks=waterSize3OrientationMasks,
            .accessOffsets=waterSize3AccessOffsets,
            .rawOrientation=shared->rawOrientation,.adjustedOrientation=shared->adjustedOrientation};
        load->waterOrientationMap=&m->waterOrientation;
        /* 0x00470990: a dock increments total[Dock] 0x00705C1C (0x004721BB),
           a warship wharf the wharf count 0x00BCB9B0 (0x0047142D). */
        load->dockCount=(uint32_t *)(void *)&counts->total[Dock];
        load->warshipWharfCount=(uint32_t *)(void *)shared->dockCount;
        load->ferryState=cells->ferryState;load->firstFerry=cells->ferryFirstBuilding;
    }
    /* Temple complex site 0x004C3730 for the commit of tools 65-69: view 0x00BCA2E0
       and the placement rotation 0x00BC9714. */
    m->templeSite=(TempleComplexSiteContext){.map=&m->mapView,
        .walkerIds=v->walkerIds,.entryPoints=&m->entryPoints,
        .orientation=surface->orientation,
        .constructionOrientation=(const int32_t *)(const void *)shared->rotation};
    m->commit=(ConstructionCommitContext){.allocation=&m->allocation,.creation=load,
        .waterOrientation=&m->waterOrientation,
        .cities=v->players,
        .models=h->buildingModels,.backup=&m->undo,.entryPoints=&m->entryPoints,
        .requirements=&m->requirements,.terrainRule=&m->terrainRule,
        .cost=shared->placementCost,.credit=&m->credit,.count=shared->placedCount,.size=&m->size,
        .commitState=&m->commitState,.editorMode=&m->editorMode,
        .selectedCell=(const uint32_t *)(const void *)cells->anchorTile,
        .spentPapyrus=&m->spent[0],.spentGranite=&m->spent[1],.spentSandstone=&m->spent[2],
        .dockCount=(const int32_t *)&counts->total[Dock],
        .warshipWharfCount=shared->dockCount,
        .legionCount=saved->destinations[ChunkLegionCount],
        .recruiterCount=(uint32_t *)(uintptr_t)&counts->total[95],.ferryLandingOk=&m->ferryLandingOk,
        .ferryLinkAccepted=&m->ferryLinkAccepted,.placementByte=cells->selectionLocked,
        .undoCursor=shared->undoCursor,.undoTicks=shared->undoTicks,
        .undoReady=shared->undoReady,.redraw=&h->graphics.redrawRequested,
        .basic=&m->basic,.housing=&m->housing,.resources=&m->resourceWarnings,
        .access=&m->accessWarnings,.military=&m->militaryWarnings,.demolition=&m->demolition,
        .routes=&m->routes,.walls=&m->walls,.paint=&m->paint,.bridge=&m->bridge,
        .entertainment=&m->entertainment,.footprint=&m->footprint,.dock=shared->dockAccess,
        .templeSite=&m->templeSite,
        /* Pyramid 183: 0x004ECEC0 over the preview tables bound with the ghost and the
           size selector 0x005E6970 (bytes at 0x00473E8F). */
        .pyramidPreview=&m->pyramidPreview,
        .pyramidTool=MissionScenePyramidSizeSelector(scene),
        .gatehouseParts=templeImageTables.gateParts,
        .monumentSite=&monuments->site,.mausoleum=&monuments->mausoleumProjection,.sunParts=sunTempleParts, /* 0x00601DD8 */
        .sunProgress=MissionSceneComplexProgress(scene),
        .abuSimbel={&monuments->placement[SceneMonumentAbuSimbel],
            &monuments->abuSimbelObject,SceneMonumentNoProgress},
        .library={&monuments->placement[SceneMonumentLibrary],
            &monuments->libraryObject,SceneMonumentNoProgress},
        .caesareum={&monuments->placement[SceneMonumentCaesareum],
            &monuments->caesareumObject,SceneMonumentNoProgress},
        .lighthouse={&monuments->placement[SceneMonumentLighthouse],
            &monuments->lighthouse,SceneMonumentNoProgress},
        /* Royal tombs: vtable +0x10 0x00547DE0 and +0x0C 0x004E52D0. */
        .smallTomb={&monuments->tombPlacement[0],monuments->tombObject[0],SceneMonumentNoProgress},
        .mediumTomb={&monuments->tombPlacement[1],monuments->tombObject[1],SceneMonumentNoProgress},
        .largeTomb={&monuments->tombPlacement[2],monuments->tombObject[2],SceneMonumentNoProgress},
        .grandTomb={&monuments->tombPlacement[3],monuments->tombObject[3],SceneMonumentNoProgress},
        .slots=MissionSceneMonumentSlots(scene),
        .alert=&m->alert,.routing=routing,.walkers=v->walkers,.storage=&m->storage};
    {
        /* Player 0's withdrawn/stored DWORDs 0x00EA60D0/0x00EA6160 and cursor
           0x00EA3FC2; withdrawCity substitutes them per player. */
        const uint32_t *const groups=(const uint32_t *)(const void *)&h->spriteTags[0].imageIndex;
        m->storage=(StorageWithdrawContext){.buildings=v->buildings,
            .tileImages=surface->imageIds,
            .pileImageFirst=groups+ImageGroupStorageYardGoods*2,
            .extendedPileImageFirst=groups+ImageGroupStorageYardGoodsLate*2,
            .emptyImage=groups+ImageGroupStorageYardSpace*2};
    }
    m->connection=(ConstructionConnectionContext){.backup=&m->undo,.footprint=&m->footprint,
        .routes=&m->routeDistances,.walk=&m->routeWalk,
        .models=h->buildingModels,.footprints=surface->footprints,
        .cleared=v->canalWater,.dragStarted=cells->dragStarted,
        .startStatus=&m->startStatus,.endStatus=&m->endStatus,
        .deltaX=m->distanceX,.deltaY=m->distanceY,.previewCost=&m->previewCost};
    m->preview=(ConstructionPreviewContext){.commit=&m->commit,
        .connection=&m->connection,
        .cities=v->players,
        /* Ferry 136 in 0x0046FEF0: landing 0x00486CF0 and route 0x00486A30,
           the queries the ferry ghost refreshes each frame. */
        .ferryRoute=&m->ferryRoute,.ferryLandings=&m->ferryLandings,
        .ferryLinkAccepted=&m->ferryLinkAccepted};
    m->editor=(EditorTerrainContext){.surface=surface,
        .view=MissionSceneView(scene),.elevation=v->elevationGrid,
        .selectedElevation=&m->initialCellByte};

    m->selection=(CitySelectionContext){.currentWindow=cells->currentWindow,
        .redraw=&h->graphics.redrawRequested,.constructionTool=cells->tool,
        .selectedGrid=(const int32_t *)(const void *)surface->currentTile,
        .cursorX=cells->mapX,.cursorY=cells->mapY,
        .gridStart=(const int32_t *)(const void *)&geometry->gridStart,
        .directionDeltas=lifecycleNeighbourOffsets,
        .walkerHeads=v->walkerIds,.walkers=v->walkers,.legionGrid=&m->legionGrid,
        .formations=formations,
        .selectedLegion=&m->selectedLegion,.selectedWarship=&m->selectedWarship,
        .warshipActive=&m->warshipActive,.selectedTransport=&m->selectedTransport,
        .transportActive=&m->transportActive};
    m->input=(ConstructionInputContext){
        .anchorTile=(const uint32_t *)(const void *)cells->anchorTile,
        .anchorX=cells->anchorX,.anchorY=cells->anchorY,
        .mapOrigin=(const int32_t *)(const void *)&geometry->gridStart,
        .inputLocked=cells->gamePaused!=NULL?cells->gamePaused:&m->gamePaused,
        .elevation=v->elevationGrid,
        .startY=cells->startY,.endY=cells->endY,.startX=cells->startX,.endX=cells->endX,
        .dragMoved=&m->dragRefresh,.currentWindow=cells->currentWindow,
        .redraw=&h->graphics.redrawRequested,.firstTile=&m->firstTile,
        .initialCellByte=&m->initialCellByte,.dragStarted=cells->dragStarted,
        .tool=cells->tool,.ferryState=cells->ferryState,
        .ferryFirstBuilding=cells->ferryFirstBuilding,.buildings=v->buildings,
        .undo=&m->undo,.routes=&m->routeDistances};
    m->drag=(CityConstructionDragContext){.input=&m->input,
        .selectedCell=(const uint32_t *)(const void *)cells->anchorTile,
        .mapX=cells->anchorX,.mapY=cells->anchorY,
        .placementLocked=cells->selectionLocked,
        .editorActive=cells->editorActive,
        .fallbackCell=&m->fallbackCell,.preview=&m->preview};
    m->finish=(ConstructionFinishContext){.input=&m->input,.commit=&m->commit,
        .editor=&m->editor,.selectionTile=surface->currentTile,
        .fallbackTile=&m->fallbackCell,.orientation=routing->mapOrientation};
    {
        const MonumentSlotContext *const goals=MissionSceneMonumentSlots(scene);
        if(goals->goalDefinitionIds!=NULL) {
            char line[96];
            (void)snprintf(line,sizeof line,"LostTomb: monument goals %d %d %d\n",
                goals->goalDefinitionIds[0],goals->goalDefinitionIds[1],goals->goalDefinitionIds[2]);
            WindowsDiagnosticLog(line);
        }
    }
    /* Undo 0x00485230 restores the cells 0x00484F60 saved: the same
       state, grids and records as m->undo, in its own member order. */
    m->undoState=(CityUndoState){
        .ready=(const uint32_t *)(const void *)shared->undoReady,
        .available=sceneUndo->available,.cost=shared->undoCursor,
        .count=sceneUndo->count,.savedTool=shared->undoTool,
        .resources=m->costs,.buildingIds=sceneUndo->ids,
        .buildingBackup=sceneUndo->backup};
    m->undoMaps=(CityUndoMaps){.terrain=v->terrain,.images=v->images,
        .canals=v->canalWater,.bitfields=v->properties,
        .sprites=saved->destinations[ChunkBuildingDamage],.edges=v->edges,
        .savedTerrain=m->savedTerrain,.savedImages=m->savedImages,
        .savedCanals=m->savedBytes[0],.savedBitfields=m->savedBytes[1],
        .savedSprites=m->savedBytes[3],.savedEdges=m->savedBytes[2]};
    /* 0x0046B320, 0x0046F030 and 0x0046A320 after the restore. */
    m->undoMaintenance=(CityUndoMaintenanceContext){
        .support=MissionSceneConstructionSupport(scene),
        .allocation=&m->allocation,
        .highestBuildingId=(const int32_t *)(const void *)m->allocation.highestId};
    m->undoBackups=(CityUndoLiveContext){.state=&m->undoState,
        .maps=&m->undoMaps,.maintenance=&m->undoMaintenance,
        .pyramid=&m->pyramidDemolition,.capture=sceneUndo};
    WindowsSimulationBindUndoBackups(simulation,&m->undoBackups);
    return m;
}

void WindowsCityConstructionDistanceCells(
    WindowsCityConstruction *m, uint32_t **x, uint32_t **y)
{
    *x = m != NULL ? m->distanceX : NULL;
    *y = m != NULL ? m->distanceY : NULL;
}

uint32_t *WindowsCityConstructionPreviewCost(WindowsCityConstruction *m)
{
    return m != NULL ? &m->previewCost : NULL;
}

WindowsUnitSelectionCells WindowsCityConstructionUnitSelection(
    WindowsCityConstruction *m)
{
    if (m == NULL) return (WindowsUnitSelectionCells){0};
    return (WindowsUnitSelectionCells){&m->selectedLegion, &m->selectedWarship,
        &m->warshipActive, &m->selectedTransport, &m->transportActive};
}

void WindowsCityConstructionDestroy(WindowsCityConstruction *m)
{
    if(m==NULL) return;
    if(m->simulation!=NULL) WindowsSimulationBindUndoBackups(m->simulation,NULL);
    free(m->savedImages);free(m->savedTerrain);
    for(int32_t i=0;i<4;++i) free(m->savedBytes[i]);
    free(m);
}

void WindowsCityConstructionBindPopup(WindowsCityConstruction *m,
    PopupWindowState *popup)
{
    if(m!=NULL) m->demolition.popup=popup;
}
void WindowsCityConstructionMapReady(WindowsCityConstruction *m)
{
    const SavedGameGeometry *geometry;
    if(m==NULL) return;
    geometry=MissionSceneGeometry(m->scene);
    m->mapView.origin=geometry->gridStart;
    m->mapView.width=geometry->width;
    m->mapView.height=geometry->height;
    m->legionGrid.tileOrigin=(uint32_t)geometry->gridStart;
    m->health.search.gridStart=geometry->gridStart;
    m->health.search.width=geometry->width;
    m->health.search.height=geometry->height;
    m->ferryLandings.origin=geometry->gridStart;
    m->ferryLandings.width=geometry->width;
    m->ferryLandings.height=geometry->height;
    m->houseWater.mapWidth=geometry->width;
    m->houseWater.mapHeight=geometry->height;
    m->houseWater.mapOrigin=geometry->gridStart;
}
void WindowsCityConstructionBindSelection(
    WindowsCityConstruction *m,CityBuildSelectionContext *s)
{
    if(m==NULL||s==NULL) return;
    ConstructionLoadContext *const load=MissionSceneConstruction(m->scene);
    MapSurfaceContext *const surface=MissionSceneSurface(m->scene);
    s->construction=&m->input;
    s->requirements=&m->requirements;
    s->terrainRule=&m->terrainRule;
    s->currentTick=(const int32_t *)(const void *)&m->host->gameInput->mouse.currentTime;
    s->orientation=MissionSceneRouting(m->scene)->mapOrientation;
    s->selectionTick=&m->selectionTick;
    s->variation=m->shared.rotation;
    s->selectedCell=(uint32_t *)(void *)m->cells.anchorTile;
    s->anchorCell=surface->currentTile;
    s->selectionLocked=m->cells.selectionLocked;
    /* The editor's process cells 0x00605A1C..0x00605A34 and the scenario's
       animal choice 0x00784B94 (chunk 75). */
    WindowsEditorCellsContext *const editor=WindowsEditorCells();
    ScenarioMetadata *const scenario=MissionSceneStorage(m->scene)->view.metadata;
    s->editorEntryPoint=&editor->entryPoint;
    s->editorCategory=&editor->tool;
    s->editorBrushSize=&editor->brushSize;
    s->editorInvasionPoint=&editor->invasionPoint;
    s->editorSpecialPoint=&editor->specialPoint;
    s->editorRiverPoint=&editor->riverPoint;
    s->editorOtherPoint=&editor->otherPoint;
    s->editorAnimal=&scenario->predatorVariant;
    s->obeliskSize=&m->obeliskSize;
    s->pyramidChoice=&m->pyramidChoice;
    s->cities=MissionSceneStorage(m->scene)->view.players;
    s->spriteLibraries=load->libraries;
    s->sphinxStageLibraryNames=load->sphinxStageNames;
    s->sphinxFixedLibraryName=load->sphinxFixedLibrary;
}

EditorTerrainContext *WindowsCityConstructionEditorTerrain(
    WindowsCityConstruction *m)
{
    return m!=NULL&&m->editor.surface!=NULL?&m->editor:NULL;
}
int32_t WindowsCityConstructionBindDispatch(
    WindowsCityConstruction *m,CityIngameDispatchContext *d)
{
    if(m==NULL||d==NULL||m->demolition.popup==NULL||
       !WindowsCityConstructionToolBound(*m->cells.tool))
        return 0;
    d->selection=&m->selection;
    d->construction=&m->input;
    d->drag=&m->drag;
    d->finish=&m->finish;
    return 1;
}

/* 0x005E44D0: part tile order of the monument previews by footprint cell. */
static const int32_t ghostPartTileOrder[36]={0,1,4,9,16,25,2,3,6,11,18,27,
    5,7,8,13,20,29,10,12,14,15,22,31,17,19,21,23,24,33,26,28,30,32,34,35};

/* 0x0060323C..0x006032E4: the special-part tile order 0x00603258 of the royal
   tomb previews with the seven words before it, which its orientation
   cases can index. */
static const int32_t ghostSpecialTileOrder[43]={-29,187,-29,82,-96,170,-100,
    0,1,4,9,16,25,2,3,6,11,18,27,5,7,8,13,20,29,10,12,14,15,22,31,
    17,19,21,23,24,33,26,28,30,32,34,35};

static void GhostSunTemple(void *data) /* 0x00541C00 */
{
    const WindowsCityConstruction *const m=data;
    GhostDrawSunTemple(&m->ghostParts);
}
/* vtable +0x10 of the previewed object, reached through its placement view. */
static uint8_t GhostAccept(void *object,uint32_t terrain,int32_t part)
{
    const MonumentPlacementObject *const p=object;
    return p->predicate(p,terrain,part);
}
/* 0x004E5490 for the library, caesareum and Abu Simbel members. */
static void GhostPreviewParts(void *data,MonumentObjectHeader *object,
    ProjectionRecord *parts,int32_t count)
{
    const WindowsCityConstruction *const m=data;
    SceneMonumentImages *const o=MissionSceneMonumentImages(m->scene);
    const int32_t k=object==&o->libraryObject.header?SceneMonumentLibrary:
        object==&o->caesareumObject.header?SceneMonumentCaesareum:
        SceneMonumentAbuSimbel;
    MonumentPreviewPartsLive(&m->ghostPreview,&o->placement[k],parts,count);
}
static void GhostLibrary(void *data) /* 0x0040D870 */
{
    const WindowsCityConstruction *const m=data;
    LibraryUpdatePartViews(&m->ghostMonument,
        &MissionSceneMonumentImages(m->scene)->libraryObject);
}
static void GhostCaesareum(void *data) /* 0x00416F90 */
{
    const WindowsCityConstruction *const m=data;
    CaesareumUpdatePartViews(&m->ghostMonument,
        &MissionSceneMonumentImages(m->scene)->caesareumObject);
}
static void GhostAbuSimbel(void *data) /* 0x00401420 */
{
    const WindowsCityConstruction *const m=data;
    AbuSimbelUpdatePartViews(&m->ghostMonument,
        &MissionSceneMonumentImages(m->scene)->abuSimbelObject);
}

/* 0x004E6610: the lighthouse forwards its two parts (+0x4C) to 0x004E5490. */
static void GhostLighthouse(void *data)
{
    const WindowsCityConstruction *const m=data;
    SceneMonumentImages *const o=MissionSceneMonumentImages(m->scene);
    MonumentPreviewPartsLive(&m->ghostPreview,&o->placement[SceneMonumentLighthouse],
        (const ProjectionRecord *)(const void *)lighthouseParts,2);
}

/* The sphinx ghost tables: second/third part offsets 0x005CDFA8/0x005CDFB8,
   the image steps 0x005D28B4..0x005D2913, and the zero BSS rows
   0x007756AC/0x007756CC that nothing in the executable writes. */
static const int32_t ghostTripleSecond[4]={6,6,6,6},ghostTripleThird[4]={12,12,12,12};
static const int32_t ghostTripleStepA[4][2]={{3,3},{3,-3},{-3,-3},{-3,3}};
static const int32_t ghostTripleStepB[4][2]={{6,6},{6,-6},{-6,-6},{-6,6}};
static const int32_t ghostTripleExtraA[4]={6,6,-6,-5},ghostTripleExtraB[4]={12,12,-12,-10};
static const int32_t ghostTripleZero[4][2]={{0,0},{0,0},{0,0},{0,0}};
static void TripleTileToPixel(void *data,int32_t x,int32_t y,int32_t *px,int32_t *py)
{
    const WindowsCityConstruction *const m=data;
    const CityViewContext *const view=MissionSceneView(m->scene);
    CityViewTileToPixel(view->state,view->projection,view->mapBounds,x,y,px,py);
}
static uint8_t TripleOutsideMap(void *data,int32_t x,int32_t y,int32_t size)
{
    const WindowsCityConstruction *const m=data;
    return (uint8_t)MapGridSizeReachesOutside(
        MissionSceneSurface(m->scene)->geometry,x,y,size);
}
static void TripleDrawImage(void *data,int32_t image,int32_t x,int32_t y)
{(void)ImageDraw(((WindowsCityConstruction *)data)->ghostImages,image,x,y);}
static void TripleDrawTop(void *data,int32_t image,int32_t x,int32_t y)
{(void)ImageDrawIsometricTop(&((WindowsCityConstruction *)data)->ghostUpper,image,x,y);}
/* Fort ghost tables 0x005D0B50/0x005D0B14 (part sizes), 0x005CDF78 (second
   part grid offset), 0x005D27E4/0x005D2804 (steps) and 0x005D2824 (x extra),
   read from the pinned EXE. */
static const int32_t ghostPairedFirstSize=3,ghostPairedSecondSize=4;
static const int32_t ghostPairedSecond[4]={-225,-224,4,3};
static const int32_t ghostPairedStepB[4][2]={{2,1},{1,-3},{-2,-2},{-2,1}};
static const int32_t ghostPairedStepA[4][2]={{0,0},{1,1},{0,0},{1,1}};
static const int32_t ghostPairedExtra[4]={4,3,-4,-3};

static void TripleDrawMasked(void *data,int32_t image,int32_t x,int32_t y,uint32_t mask)
{(void)ImageDrawMasked(((WindowsCityConstruction *)data)->ghostImages,image,x,y,mask);}
/* Venue ghost tile orders by view orientation, read from the pinned EXE. */
static const int32_t boothGhostTiles[4][4]={ /* 0x005D2078 */
    {0,1,2,3},
    {2,0,3,1},
    {3,2,1,0},
    {1,3,0,2},
};
static const int32_t bandstandGhostTiles[4][9]={ /* 0x005D20B8 */
    {0,1,2,3,4,5,6,7,8},
    {6,3,0,7,4,1,8,5,2},
    {8,7,6,5,4,3,2,1,0},
    {2,5,8,1,4,7,0,3,6},
};
static const int32_t pavilionGhostTiles[4][16]={ /* 0x005D2148 */
    {0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15},
    {12,8,4,0,13,9,5,1,14,10,6,2,15,11,7,3},
    {15,14,13,12,11,10,9,8,7,6,5,4,3,2,1,0},
    {3,7,11,15,2,6,10,14,1,5,9,13,0,4,8,12},
};
static const int32_t festivalSquareGhostTiles[4][25]={ /* 0x005D2248 */
    {0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24},
    {20,15,10,5,0,21,16,11,6,1,22,17,12,7,2,23,18,13,8,3,24,19,14,9,4},
    {24,23,22,21,20,19,18,17,16,15,14,13,12,11,10,9,8,7,6,5,4,3,2,1,0},
    {4,9,14,19,24,3,8,13,18,23,2,7,12,17,22,1,6,11,16,21,0,5,10,15,20},
};

static uint32_t VenueSiteValid(void *data,int32_t kind) /* 0x0043F410 */
{
    const WindowsCityConstruction *const m=data;
    return EntertainmentSiteValid(&m->entertainment,(EntertainmentKind)kind);
}

static void VenueFillRoadGrid(void *data,int32_t x,int32_t y,int32_t kind) /* 0x004413B0 */
{
    WindowsCityConstruction *const m=data;
    const MapTerrainView *const map=m->entertainment.allocation->surface->map;
    ConstructionVenueFillRoadGrid(m->venueOccupancy,map->terrain,(int32_t)map->origin,
        x,y,kind);
}

static int32_t VenueSelectSlot(void *data,int32_t x,int32_t y,int32_t *outX,int32_t *outY,
    int32_t kind,int32_t part) /* 0x00441130 */
{
    const WindowsCityConstruction *const m=data;
    return (int32_t)EntertainmentSelectSlot(&m->entertainment,x,y,outX,outY,
        (EntertainmentKind)kind,(EntertainmentKind)part);
}

static void VenueImages(void *data,int32_t direction,int32_t *first,int32_t *second) /* 0x004405C0 */
{
    const WindowsCityConstruction *const m=data;
    const SpriteGroupRecord *const groups=
        (const SpriteGroupRecord *)(const void *)m->host->spriteTags;
    VenueOrientationImages(*MissionSceneSurface(m->scene)->orientation,
        &groups[ImageGroupVenueRoad].firstImage,direction,first,second);
}

static void GhostVenue(void *data,int32_t kind) /* 0x0043F5B0 */
{
    const WindowsCityConstruction *const m=data;
    VenueGhostDraw(&m->ghostVenue,&m->ghostVenueOperations,kind);
}

static int32_t LiftOrientation(void *data,int32_t x,int32_t y,int32_t rotate,int32_t lift) /* 0x0047CC70 */
{
    WindowsCityConstruction *const m=data;
    return MapWaterDetermineOrientationSize2(&m->footprint,x,y,(uint32_t)rotate,
        (uint8_t)lift);
}

static uint8_t LiftRegionBlocked(void *data,int32_t x,int32_t y,int32_t w,int32_t h,
    uint32_t mask) /* 0x004893C0 */
{
    const WindowsCityConstruction *const m=data;
    return (uint8_t)RegionHasBlockingTile(MissionSceneOccupancy(m->scene),
        x,y,w,h,mask);
}

static int32_t LiftImage(void *data,int32_t variant,int32_t mode) /* 0x00487D30 */
{
    const WindowsCityConstruction *const m=data;
    return MapWaterLiftImage(&m->waterLiftImages,variant,mode);
}

static int32_t LiftOrientationFerry(void *data,int32_t x,int32_t y,uint32_t rotate,uint8_t allow)
{
    return LiftOrientation(data,x,y,(int32_t)rotate,(int32_t)allow);
}

static int32_t Water3Orientation(void *data,int32_t x,int32_t y,int32_t mode) /* 0x0047D060 */
{
    WindowsCityConstruction *const m=data;
    return MapWaterDetermineOrientationSize3(&m->waterOrientation,x,y,(uint8_t)mode);
}

static void GhostWaterLift(void *data,int32_t unused,int32_t mode) /* 0x0043DD70 */
{
    const WindowsCityConstruction *const m=data;
    if(m->ghostTool.tools==NULL) return;
    WaterLiftGhostDraw(&m->ghostLift,&m->ghostLiftOperations,unused,mode);
}

static void GhostWater3(void *data,int32_t imageGroup) /* 0x0043DF10 */
{
    const WindowsCityConstruction *const m=data;
    WaterBuildingGhost3Draw(&m->ghostWater3,imageGroup);
}

static void GhostEditorTool(void *data) /* 0x0043E090 */
{
    const WindowsCityConstruction *const m=data;
    if(m->ghostTool.tools==NULL) return;
    EditorToolGhostDraw(&m->ghostTool);
}

static int16_t GhostAsyncKey(int32_t key) /* IAT 0x0056F1E4 */
{return (int16_t)GetAsyncKeyState(key);}

static void GhostRotating(void *data) /* 0x00441F80 */
{
    const WindowsCityConstruction *const m=data;
    if(m->ghostRotating.buildingProperties==NULL) return;
    RotatingBuildingGhostDraw(&m->ghostRotating,&m->ghostRotatingOperations);
}

/* 0x005E00CC: temple complex anchors, 16 rows by view and rotation; 0x005DF850/
   0x005DF870 middle and end offsets, 0x005DF890/0x005DF8A0 adjusts (pinned EXE). */
static const TemplePreviewOffset ghostTempleAnchors[16]={{0,-2},{4,2},{2,4},{-2,0},
    {-2,0},{0,-2},{4,2},{2,4},{2,4},{-2,0},{0,-2},{4,2},{4,2},{2,4},{-2,0},{0,-2}};
static const TemplePreviewOffset ghostTempleMiddle[4]={{1,1},{1,-2},{-2,-2},{-2,1}};
static const TemplePreviewOffset ghostTempleEnd[4]={{3,3},{3,-3},{-3,-3},{-3,3}};
static const int32_t ghostTempleMiddleAdjust[4]={3,2,-3,-2};
static const int32_t ghostTempleEndAdjust[4]={6,5,-6,-5};

static void GhostTempleComplex(void *data,int32_t type) /* 0x004C0F30 */
{
    const WindowsCityConstruction *const m=data;
    if(m->ghostTemple.library==NULL) return;
    TempleComplexPreviewLive(&m->ghostTemple,type);
}

static void GhostTempleUpgrade(void *data,int32_t tool) /* 0x004C2F50 */
{
    const WindowsCityConstruction *const m=data;
    TempleUpgradeDrawPreviewLive(&m->ghostTempleUpgrade,tool);
}

/* 0x0047F200: the ghost probes the water span each frame; it writes the
   bridge state 0x00BC96F4..0x00BC9700 that the commit 0x0047F580 reads. */
static const int32_t bridgeNeighborOffsets[8]={-228,-227,1,229,228,227,-1,-229}; /* 0x005F80FC */
static void GhostBridgeProbe(void *data,int32_t x,int32_t y,int32_t mode)
{
    WindowsCityConstruction *const m=data;
    const SceneRouting *const routing=MissionSceneRouting(m->scene);
    const SavedGameGeometry *const geometry=MissionSceneGeometry(m->scene);
    BridgeSpanLive span={.origin=&geometry->gridStart,
        .terrain=MissionSceneSurface(m->scene)->map->terrain,
        .marks=routing->citizen,.neighborOffsets=bridgeNeighborOffsets,
        .direction=(int32_t *)(void *)&m->bridgeState.direction,
        .length=(int32_t *)(void *)&m->bridgeState.length,
        .end=(int32_t *)(void *)&m->bridgeState.available,
        .step=(int32_t *)(void *)&m->bridgeState.tileStep,.start=&m->bridgeSpanStart};
    (void)mode;
    MapFindShortWaterSpan(&span,x,y);
}

static int32_t FerryIsLanding(void *data,int32_t tile) /* 0x00486CF0 */
{
    const WindowsCityConstruction *const m=data;
    return MapIsFerryLandingAtOffset(&m->ferryLandings,tile);
}

static uint32_t FerryShorePattern(void *data,int32_t x,int32_t y,int32_t flags) /* 0x0047CBD0 */
{
    const WindowsCityConstruction *const m=data;
    (void)flags;
    return MapShorePattern(m->ferryRoute.map,x,y);
}

static uint32_t FerryRouteValid(void *data,int32_t x1,int32_t y1,int32_t x2,int32_t y2,
    uint32_t layout,int32_t orientation,int32_t wanted,uint32_t *path,int32_t *count) /* 0x00486A30 */
{
    const WindowsCityConstruction *const m=data;
    return ConstructionFerryRouteIsValid(&m->ferryRoute,x1,y1,x2,y2,layout,
        orientation,wanted,path,count);
}

static void FerryFirstLanding(void *data,int32_t x,int32_t y,int32_t flags) /* 0x0047F3E0 */
{
    const WindowsCityConstruction *const m=data;
    (void)flags;
    FerryScanCrossing(&m->ferryCrossingScan,x,y);
}

static void FerryMarkRoute(void *data,int32_t a,int32_t b) /* 0x0043DD70 */
{
    GhostWaterLift(data,a,b);
}

static void GhostFerry(void *data) /* 0x0043D300 */
{
    const WindowsCityConstruction *const m=data;
    if(m->ferryRoute.map==NULL||m->ghostFerry.landing==NULL) return;
    FerryGhostDraw(&m->ghostFerry,&m->ghostFerryOperations);
}

static int32_t SurfaceDrawMasked(void *data,int32_t image,int32_t x,int32_t y,
    uint32_t mask) /* 0x0053F4F0 on the sprite groups 0x00F55BB0 */
{return ImageDrawMasked(((WindowsCityConstruction *)data)->ghostImages,image,x,y,mask);}
static void GhostPyramid(void *data) /* 0x004EDBB0 */
{
    const WindowsCityConstruction *const m=data;
    if(m->ghostPyramid.tool==NULL||m->ghostPyramid.style==NULL) return;
    /* A complex temple's samples go through 0x004ED360 mode 1, which projects
       (0x004F0BA0) and draws (0x0053F4F0) through the surface's render owners. */
    MapSurfaceContext *const surface=m->pyramidPreview.surface;
    const MapSurfaceRenderOperations render={data,TripleTileToPixel,SurfaceDrawMasked};
    const MapSurfaceRenderOperations *const previous=surface!=NULL?surface->render:NULL;
    if(surface!=NULL) surface->render=&render;
    PyramidDrawPreviewLive(&m->ghostPyramid);
    if(surface!=NULL) surface->render=previous;
}

static void GhostGatehouse(void *data) /* 0x004BFCD0 */
{
    const WindowsCityConstruction *const m=data;
    GhostDrawGatehouse(&m->ghostParts);
}

static void GhostFort(void *data) /* 0x0043D720 */
{
    const WindowsCityConstruction *const m=data;
    PairedBuildingGhostDraw(&m->ghostPaired,&m->ghostPairedOperations);
}

static void GhostSphinx(void *data) /* 0x00441490 */
{
    const WindowsCityConstruction *const m=data;
    TripleBuildingGhostDraw(&m->ghostTriple,&m->ghostTripleOperations);
}

/* 0x005456E0/0x00558B80/0x00555E20/0x0054F410: each tomb forwards its parts
   and its shaft part index to 0x00545FC0. */
static void GhostTomb(const WindowsCityConstruction *m,int32_t k)
{
    SceneMonumentImages *const o=MissionSceneMonumentImages(m->scene);
    MonumentPreviewSpecialPartsLive(&m->ghostPreview,&o->tombPlacement[k],
        &((const RoyalTombObjectHead *)(const void *)o->tombObject[k])->shaftPart,o->tombParts[k],
        sceneRoyalTombPartCounts[k]);
}
static void GhostSmallTomb(void *data) {GhostTomb(data,0);}
static void GhostMediumTomb(void *data) {GhostTomb(data,1);}
static void GhostLargeTomb(void *data) {GhostTomb(data,2);}
static void GhostGrandTomb(void *data) {GhostTomb(data,3);}

static void GhostMausoleum(void *data) /* 0x004DEBE0 */
{
    const WindowsCityConstruction *const m=data;
    MausoleumPreviewDrawLive(&m->ghostMausoleum);
}

static int16_t GhostKeyState(void *data,int32_t key)
{(void)data;return (int16_t)GetAsyncKeyState(key);}
static int32_t GhostRoadCanal(void *data,int32_t tile)
{
    const WindowsCityConstruction *const m=data;
    const MapSurfaceContext *const s=MissionSceneSurface(m->scene);
    return MapCanalWithRoadImage(s->imageIds,m->routeQueries.canalImage,
        s->map->terrain,s->heightValues,tile);
}

int32_t WindowsCityConstructionBindGhost(WindowsCityConstruction *m,
    CityBuildingGhostContext *g,ImageDrawContext *images)
{
    if(m==NULL||!WindowsCityConstructionToolBound(*m->cells.tool)) return 0;
    WindowsStartupHost *const h=m->host;
    MapSurfaceContext *const s=MissionSceneSurface(m->scene);
    const SavedSceneViews *const v=&MissionSceneStorage(m->scene)->view;
    const SavedGameGeometry *const geometry=MissionSceneGeometry(m->scene);
    const CityViewContext *const view=MissionSceneView(m->scene);
    const SpriteGroupRecord *const groups=
        (const SpriteGroupRecord *)(const void *)h->spriteTags;
    /* 605A48 holds the rule's native entry; the rule itself is the C body. */
    m->terrainRuleToken=m->terrainRule==ConstructionTerrainRuleOre?FunctionConstructionTerrainRuleOre:
        m->terrainRule==ConstructionTerrainRulePlainRock?FunctionConstructionTerrainRulePlainRock:
        m->terrainRule==ConstructionTerrainRuleRock?FunctionConstructionTerrainRuleRock:0u;
    m->ghostOperations=(CityBuildingGhostOperations){
        .roadCanalImage={m,GhostRoadCanal},.keyState=GhostKeyState,
        .previewSunTemple={m,GhostSunTemple},.previewLibrary={m,GhostLibrary},
        .previewAbuSimbel={m,GhostAbuSimbel},.previewCaesareum={m,GhostCaesareum},
        .previewLighthouse={m,GhostLighthouse},.previewMausoleum={m,GhostMausoleum},
        .previewSphinx={m,GhostSphinx},.previewFort={m,GhostFort},.previewVenue={m,GhostVenue},
        .previewWaterLift={m,GhostWaterLift},.previewWaterside={m,GhostWater3},
        .previewEditorTool={m,GhostEditorTool},.previewGatehouse={m,GhostGatehouse},.previewRotating={m,GhostRotating},.previewTempleComplex={m,GhostTempleComplex},.previewTempleUpgrade={m,GhostTempleUpgrade},.bridgeProbe={m,GhostBridgeProbe},.previewFerry={m,GhostFerry},.previewPyramid={m,GhostPyramid},.previewSmallTomb={m,GhostSmallTomb},
        .previewMediumTomb={m,GhostMediumTomb},.previewLargeTomb={m,GhostLargeTomb},
        .previewGrandTomb={m,GhostGrandTomb}};
    {
        SceneMonumentImages *const o=MissionSceneMonumentImages(m->scene);
        const CityViewportGeometry *const vp=view->state->viewport;
        m->ghostParts=(GhostPartsContext){.view=view,.images=images,
            .ghostImage=(const int32_t *)(const void *)&groups[ImageGroupPlacementMask].firstImage, /* 0x00F56BE4 */
            .surface=s,.placement=&o->site,.sunParts=sunTempleParts,
            .cursorCell=(const uint32_t *)(const void *)m->cells.anchorTile,
            .cursorX=m->cells.anchorX,.cursorY=m->cells.anchorY,.viewOrientation=s->orientation,
            .tileWidth=&vp->tileHalfWidth,.tileHeight=&vp->tileHalfHeight,
            .offsetCounts=ghostFootprintCounts,
            .tileOffsets=(const int32_t (*)[2])(const void *)ghostScreenOffsets};
        /* Gatehouse parts 0x004BFE4D..0x004BFEA0: image groups 0x00F55BB4,
           the tint word 0x0070E120 and the upper sprite draw 0x0053F250. */
        m->ghostParts.imageGroups=(const GhostImageGroup *)(const void *)&groups[ImageGroupNone].firstImage;
        m->ghostParts.tint=(uint16_t *)(uintptr_t)images->tint;
        m->ghostParts.upper=&m->ghostUpper;
        m->ghostPreview=(PlacementPreviewLive){.view=view->state,.projection=view->projection,
            .geometry=s->geometry,.draw=images,.orientation=s->orientation,
            .tileHeight=&vp->tileHalfHeight,.tileWidth=&vp->tileHalfWidth,
            .anchor=m->cells.anchorTile,.origin=(const int32_t *)(const void *)&s->map->origin,
            .anchorX=m->cells.anchorX,.anchorY=m->cells.anchorY,
            .mapX=&s->geometry->diamondXMin,.mapY=&s->geometry->diamondYMin,
            .scratchCell=(int32_t *)(void *)s->currentTile,.terrain=s->map->terrain,
            .cellOffsets=(const int32_t (*)[2])(const void *)s->footprints,
            .pixelOffsets=(const int32_t (*)[2])(const void *)ghostScreenOffsets,
            .baseIndices=ghostPartTileOrder,.specialIndices=ghostSpecialTileOrder+7,
            .maskImage=m->ghostParts.ghostImage,
            .accept=GhostAccept};
        m->ghostMausoleum=(MausoleumPreviewLive){.placement=&o->site,
            .projection=&o->mausoleumProjection,.view=view->state,.lookup=view->projection,
            .bounds=view->mapBounds,.drawing=images,.cell=m->cells.anchorTile,
            .x=m->cells.anchorX,.y=m->cells.anchorY,.orientation=s->orientation,
            .tileWidth=&vp->tileHalfWidth,.tileHeight=&vp->tileHalfHeight,
            .image=m->ghostParts.ghostImage,.counts=ghostFootprintCounts,
            .positions=(const int32_t (*)[2])(const void *)ghostScreenOffsets};
        m->ghostImages=images;
        m->ghostTripleOperations=(TripleGhostOperations){m,TripleTileToPixel,
            TripleOutsideMap,TripleDrawImage,TripleDrawTop,TripleDrawMasked};
        m->ghostTriple=(TripleGhostContext){.tile=m->cells.anchorTile,
            .tileX=m->cells.anchorX,.tileY=m->cells.anchorY,.orientation=s->orientation,
            .players=v->players,
            .currentPlayer=(const uint32_t *)(const void *)v->currentPlayer,
            .terrain=s->map->terrain,.partSize=&ghostFootprintCounts[6], /* 0x005CFCEC */
            .tileOffsets=ghostFootprintOffsets,
            .pixelOffsets=(const int32_t (*)[2])(const void *)ghostScreenOffsets,
            .secondOffset=ghostTripleSecond,.thirdOffset=ghostTripleThird,
            .stepA=ghostTripleStepA,.stepB=ghostTripleStepB,
            .extraA=ghostTripleExtraA,.extraB=ghostTripleExtraB,
            .tilesA=ghostTripleZero,.tilesB=ghostTripleZero,
            .tileWidth2=&vp->tileWidth,.tileHeight2=&vp->tileHeight,
            .tileWidth3=&vp->tileHalfWidth,.tileHeight3=&vp->tileHalfHeight,
            .imageA=(const int32_t *)(const void *)&groups[ImageGroupMonumentPartFirst].firstImage, /* 0x00F56D54 */
            .imageB=(const int32_t *)(const void *)&groups[ImageGroupMonumentPartSecond].firstImage,
            .imageC=(const int32_t *)(const void *)&groups[ImageGroupMonumentPartThird].firstImage,
            .arrowImage=m->ghostParts.ghostImage,.drawMask=(uint16_t *)(uintptr_t)images->tint};
        m->ghostPairedOperations=(PairedGhostOperations){m,TripleTileToPixel,
            TripleDrawImage,TripleDrawTop,TripleDrawMasked};
        m->ghostPaired=(PairedGhostContext){.tile=m->cells.anchorTile,
            .tileX=m->cells.anchorX,.tileY=m->cells.anchorY,.orientation=s->orientation,
            .existingCount=(const int32_t *)MissionSceneStorage(m->scene)->destinations[ChunkLegionCount],
            .players=v->players,
            .currentPlayer=(const uint32_t *)(const void *)v->currentPlayer,
            .terrain=s->map->terrain,
            .floodTiles=(const uint8_t *const *)(const void *)s->floodTiles,
            .walkerIds=(const int16_t *)(const void *)v->walkerIds,
            .partSizes=ghostFootprintCounts,
            .firstSize=&ghostPairedFirstSize,.secondSize=&ghostPairedSecondSize,
            .tileOffsets=ghostFootprintOffsets,
            .pixelOffsets=(const int32_t (*)[2])(const void *)ghostScreenOffsets,
            .secondTileOffset=ghostPairedSecond,.secondStepB=ghostPairedStepB,
            .secondStepA=ghostPairedStepA,.secondXExtra=ghostPairedExtra,
            .tileWidth2=&vp->tileWidth,.tileHeight2=&vp->tileHeight,
            .tileWidth3=&vp->tileHalfWidth,.tileHeight3=&vp->tileHalfHeight,
            .baseImage=(const int32_t *)(const void *)&groups[ImageGroupFort].firstImage, /* 0x00F5662C */
            .arrowImage=m->ghostParts.ghostImage,.tool=(const int32_t *)(const void *)m->cells.tool,
            .drawMask=(uint16_t *)(uintptr_t)images->tint};
        {
            /* 0x00BC96D4 (the editor tool variant) has no host owner and stays 0. */
            static const int32_t noToolVariant=0;
            const struct ConstructionLoadContext *const load=
                MissionSceneConstruction(m->scene);
            const int32_t *const treasury=&v->players[*v->currentPlayer].treasury;
            m->ghostTool=(EditorToolGhostContext){.view=view,.images=images,
                .upper=&m->ghostUpper,
                .imageGroups=(const GhostImageGroup *)(const void *)&groups[ImageGroupNone].firstImage,
                .tools=load!=NULL&&load->properties!=NULL?load->properties:NULL,
                .tool=(const int32_t *)(const void *)m->cells.tool,.variant=&noToolVariant,
                .cursorX=m->cells.anchorX,.cursorY=m->cells.anchorY,
                .tileHeight=&vp->tileHalfHeight,.blockedImage=m->ghostParts.ghostImage,
                .tileOffsets=(const int32_t (*)[2])(const void *)ghostScreenOffsets,
                .tint=(uint16_t *)(uintptr_t)images->tint};
            m->ghostLiftOperations=(WaterLiftGhostOperations){m,LiftOrientation,
                LiftRegionBlocked,LiftImage};
            m->ghostLift=(WaterLiftGhostState){.tool=&m->ghostTool,.treasury=treasury,
                .liftImageBase=(const int32_t *)(const void *)&groups[ImageGroupWaterLift].firstImage, /* 0x00F56CCC */
                .liftVariant=m->footprint.adjustedOrientation,
                .regionBlocked=&m->waterLiftImages.usesVariant};
            m->ghostWater3=(WaterGhost3State){.tool=&m->ghostTool,.treasury=treasury,
                .variant=m->footprint.adjustedOrientation,.userData=m,
                .orientation=Water3Orientation};
        }
        m->ghostVenueOperations=(VenueGhostOperations){m,VenueSiteValid,
            VenueFillRoadGrid,VenueSelectSlot,TripleTileToPixel,VenueImages,
            TripleDrawImage,TripleDrawTop,TripleDrawMasked};
        m->ghostVenue=(VenueGhostContext){.tileX=m->cells.anchorX,
            .tileY=m->cells.anchorY,.orientation=s->orientation,
            .drawMask=(uint16_t *)(uintptr_t)images->tint,
            .placementOk=(uint32_t *)(void *)m->cells.placeOk,
            .arrowImage=m->ghostParts.ghostImage,
            .stageImage=(const int32_t *)(const void *)&groups[ImageGroupBooth].firstImage,   /* 0x00F567AC */
            .pavilionImage=(const int32_t *)(const void *)&groups[ImageGroupPavilion].firstImage, /* 0x00F5659C */
            .plazaImage=(const int32_t *)(const void *)&groups[ImageGroupPlaza].firstImage,    /* 0x00F56774 */
            .boothImages=(const int32_t *)(const void *)&groups[ImageGroupBoothStages].firstImage,        /* 0x00F5679C */
            .bandstandImages=(const int32_t *)(const void *)&groups[ImageGroupBandstand].firstImage,        /* 0x00F565EC */
            .pavilionImages=(const int32_t *)(const void *)&groups[ImageGroupPavilionStages].firstImage,        /* 0x00F565AC */
            .festivalSquareImages=(const int32_t *)(const void *)&groups[ImageGroupFestivalSquare].firstImage,        /* 0x00F565A4 */
            .boothLayouts={boothGhostTiles[0],boothGhostTiles[1],boothGhostTiles[2],boothGhostTiles[3]},
            .bandstandLayouts={bandstandGhostTiles[0],bandstandGhostTiles[1],bandstandGhostTiles[2],bandstandGhostTiles[3]},
            .pavilionLayouts={pavilionGhostTiles[0],pavilionGhostTiles[1],pavilionGhostTiles[2],pavilionGhostTiles[3]},
            .festivalSquareLayouts={festivalSquareGhostTiles[0],festivalSquareGhostTiles[1],festivalSquareGhostTiles[2],festivalSquareGhostTiles[3]}};
        /* Gatehouse preview 0x004BFCD0: tables 0x005DF768/0x005DF778/0x005DF78C/0x005DF810. */
        m->ghostParts.squares=templeImageTables.gateParts;
        m->ghostParts.partImageGroups=(const int32_t *)(const void *)templeImageTables.gateStyle;
        m->ghostParts.terrainImageGroups=(const int32_t *)(const void *)templeImageTables.gateGods;
        m->ghostParts.partOrders=(const int32_t (*)[4])(const void *)templeImageTables.gateOrder;
        m->ghostParts.godStatuses=(const int16_t *)(const void *)
            v->metadata->godStatus;
        m->ghostParts.cursorOrientation=(int32_t *)(void *)m->shared.rotation; /* 0x00BC9714 */
        m->ghostParts.placementBlocked=m->cells.placeOk;
        m->ghostParts.asyncKeyState=GhostAsyncKey;
        m->ghostRotatingOperations=(RotatingGhostOperations){m,TripleTileToPixel,
            GhostKeyState,TripleDrawImage,TripleDrawTop,TripleDrawMasked};
        {
            const struct ConstructionLoadContext *const load=
                MissionSceneConstruction(m->scene);
            m->ghostRotating=(RotatingGhostContext){.tile=(const int32_t *)(const void *)
                    m->cells.anchorTile,.tileX=m->cells.anchorX,.tileY=m->cells.anchorY,
                .orientation=s->orientation,.tool=(const int32_t *)(const void *)m->cells.tool,
                .buildingProperties=load!=NULL?load->properties:NULL,
                .rotation=(int32_t *)(void *)m->shared.rotation, /* 0x00BC9714 */
                .imageGroups=(const int32_t (*)[2])(const void *)groups, /* 0x00F55BB0 */
                .rotatedSize1=(const int32_t *)(const void *)&groups[ImageGroupSmallStatueVariants].firstImage, /* 0x00F5730C */
                .rotatedSize2=(const int32_t *)(const void *)&groups[ImageGroupMediumStatueVariants].firstImage, /* 0x00F57304 */
                .rotatedOther=(const int32_t *)(const void *)&groups[ImageGroupLargeStatueVariants].firstImage, /* 0x00F572FC */
                .editorActive=(const uint32_t *)(const void *)m->cells.editorActive,
                .mapWidth=&geometry->width,.mapHeight=&geometry->height,
                .terrain=s->map->terrain,
                .floodTiles=(const uint8_t *const *)(const void *)s->floodTiles,
                .walkerIds=(const int16_t *)(const void *)v->walkerIds,
                .partSizes=ghostFootprintCounts,.tileOffsets=ghostFootprintOffsets,
                .pixelOffsets=(const int32_t (*)[2])(const void *)ghostScreenOffsets,
                .players=v->players,
                .currentPlayer=(const uint32_t *)(const void *)v->currentPlayer,
                .arrowImage=m->ghostParts.ghostImage,
                .drawMask=(uint16_t *)(uintptr_t)images->tint};
        }
        {
            const struct ConstructionLoadContext *const load=
                MissionSceneConstruction(m->scene);
            m->ghostTemple=(TempleComplexPreviewLiveState){.cursorX=m->cells.anchorX,
                .cursorY=m->cells.anchorY,.viewOrientation=s->orientation,
                .gridOrigin=&geometry->gridStart,.rotation=(int32_t *)(void *)m->shared.rotation,
                .currentPlayer=(const int32_t *)(const void *)v->currentPlayer,
                .players=v->players,
                .terrain=s->map->terrain,.anchors=ghostTempleAnchors,
                .parts=(const TemplePreviewPart *)(const void *)
                    templeImageTables.decoration, /* 0x005DF9B0 */
                .groups=(const TemplePreviewImageGroup *)(const void *)&groups[0].firstImage,
                .middleOffsets=ghostTempleMiddle,.endOffsets=ghostTempleEnd,
                .middleAdjust=ghostTempleMiddleAdjust,.endAdjust=ghostTempleEndAdjust,
                .doubleWidth=&vp->tileWidth,.doubleHeight=&vp->tileHeight,
                .tileWidth=&vp->tileHalfWidth,.tileHeight=&vp->tileHalfHeight,
                .ghostImage=m->ghostParts.ghostImage,
                .firstImage=(const int32_t *)(const void *)&groups[ImageGroupTempleComplexFirst].firstImage,  /* 0x00F56D7C */
                .middleImage=(const int32_t *)(const void *)&groups[ImageGroupTempleComplexMiddle].firstImage, /* 0x00F56D84 */
                .lastImage=(const int32_t *)(const void *)&groups[ImageGroupTempleComplexLast].firstImage,   /* 0x00F56D8C */
                .tint=(uint16_t *)(uintptr_t)images->tint,
                .libraryNames=templeComplexLibraryNames,.view=view,.images=images,
                .upper=&m->ghostUpper,.library=load!=NULL?load->libraries:NULL,
                .asyncKeyState=GhostAsyncKey};
        }
        {
            FerryMapContext *const ferryMap=WindowsSimulationFerryMap(m->simulation);
            const struct ConstructionLoadContext *const load=
                MissionSceneConstruction(m->scene);
            m->ferryLandings=(FerryLandingQueries){.buildingIds=v->buildingIds,
                .buildings=v->buildings,.origin=geometry->gridStart,.width=geometry->width,
                .height=geometry->height,.viewOrientation=*s->orientation};
            m->ferryRoute=(FerryRouteQueryContext){ferryMap,
                (const int32_t *)(const void *)m->cells.ferryState,
                (const int32_t *)(const void *)&m->ferryCrossing[1]};
            m->ferryCrossingScan=(FerryCrossingContext){.map=ferryMap,
                .origin=(const uint32_t *)(const void *)&geometry->gridStart,
                .terrain=s->map->terrain,.obstruction=v->buildingDamageGrid,
                .restrictWater=(const uint32_t *)(const void *)m->cells.ferryState,
                .direction=&m->ferryCrossing[0],.length=&m->ferryCrossing[1],
                .endpoint=&m->ferryCrossing[2],.step=(int32_t *)(void *)&m->ferryCrossing[3],
                .start=&m->ferryCrossing[4]};
            m->ghostFerryOperations=(FerryGhostOperations){m,TripleTileToPixel,
                LiftOrientationFerry,FerryIsLanding,FerryShorePattern,FerryRouteValid,
                TripleDrawImage,TripleDrawTop,TripleDrawMasked,FerryFirstLanding,
                FerryMarkRoute};
            m->ghostFerry=(FerryGhostContext){.buildingIds=v->buildingIds,
                .buildings=v->buildings,
                .mapGridStart=&geometry->gridStart,.viewOrientation=s->orientation,
                .imageGroups=(const int32_t (*)[2])(const void *)groups,
                .landing=load!=NULL&&load->properties!=NULL?
                    &load->properties[FerryLanding]:NULL,
                .arrowImage=m->ghostParts.ghostImage,
                .arrowOffsets=(const int32_t (*)[2])(const void *)ghostScreenOffsets,
                .drawMask=(uint16_t *)(uintptr_t)images->tint,
                .tile=(const int32_t *)(const void *)m->cells.anchorTile,
                .tileX=m->cells.anchorX,.tileY=m->cells.anchorY,
                .secondLanding=m->cells.ferryState,.routeOk=&m->ferryLandingOk,
                .direction=(const int32_t *)(const void *)&m->ferryCrossing[0],
                .range=(const int32_t *)(const void *)&m->ferryCrossing[1],
                .firstBuilding=m->cells.ferryFirstBuilding,
                .pendingRoute=&m->ferryPendingRoute,.tileHeight=&vp->tileHalfHeight};
        }
        m->pyramidPreview=(PyramidPreviewContext){.surface=s,
            .tool=MissionScenePyramidSizeSelector(m->scene),       /* 0x005E6970 */
            .selectedTile=s->currentTile,.anchorTile=(uint32_t *)(void *)m->cells.anchorTile,
            .anchorX=m->cells.anchorX,.anchorY=m->cells.anchorY};
        PyramidPreviewBindTables(&m->pyramidPreview);
        m->ghostPyramid=(PyramidDrawPreviewLiveState){.placement=&m->ghostPreview,
            .preview=&m->pyramidPreview,.players=v->players,
            .currentPlayer=(const int32_t *)(const void *)v->currentPlayer,
            .style=MissionScenePyramidStyle(m->scene),               /* 0x005E4EF4 */
            .tool=m->pyramidPreview.tool,
            .doubleWidth=&vp->tileWidth,.doubleHeight=&vp->tileHeight,   /* 0x0070E458/448 */
            .sampleCount=&ghostFootprintCounts[2],                         /* 0x005CFCDC */
            .parts=pyramidPreviewParts,                             /* 0x005E6974 */
            .mastabaParts=&pyramidPreviewParts[PyramidPreviewMastabaRow],
            .complexOffsets=pyramidComplexTempleOffsets};         /* 0x005F5D08 */
        m->ghostTempleUpgrade=(TempleUpgradePreviewLive){.placement=&m->ghostPreview,
            .players=v->players,
            .currentPlayer=(const int32_t *)(const void *)v->currentPlayer,
            .buildings=v->buildings,.buildingIds=(const int16_t *)(const void *)v->buildingIds,
            .walkerIds=(const int16_t *)(const void *)v->walkerIds,
            .imageIds=(const int32_t *)(const void *)s->imageIds,
            .baseImageA=(const int32_t *)(const void *)&groups[ImageGroupTempleComplexLast].firstImage, /* 0x00F56D8C */
            .baseImageB=(const int32_t *)(const void *)&groups[ImageGroupTempleComplexMiddle].firstImage, /* 0x00F56D84 */
            .upgradeImage=(const int32_t *)(const void *)&groups[ImageGroupTempleComplexUpgrade].firstImage, /* 0x00F56DAC */
            .sampleCount=&ghostFootprintCounts[3],.sampleOffsets=ghostFootprintOffsets[0],
            .tint=(uint16_t *)(uintptr_t)images->tint,.upper=&m->ghostUpper};
        m->ghostMonument=(MonumentObjectOperations){.userData=m,
            .updatePartViews=GhostPreviewParts};
    }
    m->ghostMatch=(MapImageContext){s->adjacent,*s->orientation,s->selection};
    m->ghostUpper=(UpperSpriteDrawContext){images->images,images->imagePixels,
        *images->imageCount,images->clip,images->surfacePixels,images->pitchBytes,
        *images->tint,&images->state->source.pixels};
#define GHOST_GROUP(index) (const int32_t *)(const void *)&groups[index].firstImage
    g->orientation=s->orientation;g->viewOriginX=&s->geometry->diamondXMin;
    g->viewOriginY=&s->geometry->diamondYMin;
    g->mapOrigin=(const int32_t *)(const void *)&geometry->gridStart;
    g->geometry=s->geometry;g->map=s->map;g->walkerIds=v->walkerIds;
    g->propertyFlags=v->properties;g->tileDirection=v->buildingDamageGrid;
    g->imageIds=(const int32_t *)(const void *)v->images;
    g->objects=(const GhostMapObject *const *)(const void *)s->floodTiles;
    g->cities=m->commit.cities;g->previewCities=m->preview.cities;
    g->currentPlayer=m->allocation.currentPlayer;g->requirements=&m->requirements;
    g->terrainRuleToken=&m->terrainRuleToken;g->terrainPredicate=m->terrainRule;
    g->dragStarted=(const int32_t *)(const void *)m->cells.dragStarted;
    g->previewCost=(const int32_t *)(const void *)&m->previewCost;
    g->invasionPoint=&WindowsEditorCells()->invasionPoint;
    g->pyramidChoice=&m->pyramidChoice;
    g->recruiterCount=(const int32_t *)(const void *)m->commit.recruiterCount;
    g->variant=(int32_t *)(void *)m->shared.rotation;g->bridge=&m->bridgeState;
    g->definitions=MissionSceneBuildingProperties(m->scene);
    /* 0x00F55BB4 is the firstImage word of record 0, not the record. */
    g->imageGroups=(const GhostImageGroup *)(const void *)&groups[ImageGroupNone].firstImage;
    g->footprintCounts=ghostFootprintCounts;g->footprintOffsets=ghostFootprintOffsets;
    g->screenOffsets=ghostScreenOffsets;
    /* 70E448/44C/45C: tile height, half height and half width. */
    g->halfHeight=&view->state->viewport->tileHalfHeight;
    g->bridgeHeight=&view->state->viewport->tileHeight;
    g->halfWidth=&view->state->viewport->tileHalfWidth;
    g->dirtRoadImage=GHOST_GROUP(ImageGroupDirtRoad);g->floodplainImage=GHOST_GROUP(ImageGroupFloodplainEdge);
    g->canalImage=GHOST_GROUP(ImageGroupCanal);g->pavedRoadImage=GHOST_GROUP(ImageGroupPavedRoad);
    g->ghostMaskImage=GHOST_GROUP(ImageGroupPlacementMask);g->bridgeImage=GHOST_GROUP(ImageGroupBridge);
    g->reedGathererImage=GHOST_GROUP(ImageGroupReedGatherer);g->cattleRanchImage=GHOST_GROUP(ImageGroupCattleRanch);
    g->floodplainFarmImage=GHOST_GROUP(ImageGroupFloodplainFarm);g->meadowFarmImage=GHOST_GROUP(ImageGroupMeadowFarm);
    g->smallObeliskImage=GHOST_GROUP(ImageGroupMonumentPartFirst);g->mediumObeliskImage=GHOST_GROUP(ImageGroupMonumentPartSecond);
    g->largeObeliskImage=GHOST_GROUP(ImageGroupMonumentPartThird);g->storageYardTopImage=GHOST_GROUP(ImageGroupStorageYard);
    g->storageEmptyImage=GHOST_GROUP(ImageGroupStorageYardSpace);g->vacantLotImage=GHOST_GROUP(ImageGroupVacantLot);
#undef GHOST_GROUP
    g->tint=(uint16_t *)(uintptr_t)images->tint;g->images=images;g->upper=&m->ghostUpper;g->view=view;
    g->routes=&m->routeQueries;g->surface=s;g->imageMatch=&m->ghostMatch;
    g->area=&m->terrainCursor;g->food=&m->foodSupply;
    g->occupancy=MissionSceneOccupancy(m->scene);g->operations=&m->ghostOperations;
    return 1;
}

/* Diagnostics only: an unhandled fault logs its address and the stack words
   that fall inside this image, as offsets from the image base. */
static LONG WINAPI DiagnosticCrashFilter(EXCEPTION_POINTERS *e)
{
    char line[160];
    const uintptr_t base=(uintptr_t)GetModuleHandleA(NULL);
    const IMAGE_NT_HEADERS *const nt=(const IMAGE_NT_HEADERS *)(base+(uintptr_t)((const IMAGE_DOS_HEADER *)base)->e_lfanew);
    const uintptr_t end=base+nt->OptionalHeader.SizeOfImage;
    const uintptr_t *stack=(const uintptr_t *)(uintptr_t)e->ContextRecord->Esp;
    (void)snprintf(line,sizeof line,"LostTomb: crash %08lx at +%06x access %u %08lx\n",
        (unsigned long)e->ExceptionRecord->ExceptionCode,
        (unsigned)((uintptr_t)e->ExceptionRecord->ExceptionAddress-base),
        (unsigned)e->ExceptionRecord->ExceptionInformation[0],
        (unsigned long)e->ExceptionRecord->ExceptionInformation[1]);
    WindowsDiagnosticLog(line);
    for(int32_t i=0;i<256;++i) if(stack[i]>base+0x1000u&&stack[i]<end) {
        (void)snprintf(line,sizeof line,"LostTomb: crash stack %d +%06x\n",i,(unsigned)(stack[i]-base));
        WindowsDiagnosticLog(line);
    }
    return EXCEPTION_CONTINUE_SEARCH;
}

void WindowsCityConstructionInstallCrashLog(void)
{
    static int crashFilterSet;
    if(!crashFilterSet) {crashFilterSet=1;(void)SetUnhandledExceptionFilter(DiagnosticCrashFilter);}
}

void WindowsCityConstructionReport(WindowsCityConstruction *m)
{
    char line[256];
    if(m==NULL) return;
    WindowsCityConstructionInstallCrashLog();
    const uint32_t *const highest=m->allocation.highestId;
    const uint32_t highestNow=highest!=NULL?*highest:0u;
    if(*m->cells.tool!=m->reportedTool) {
        m->reportedTool=*m->cells.tool;
        (void)snprintf(line,sizeof line,"LostTomb: construction tool %d (bound %d)\n",
            m->reportedTool,WindowsCityConstructionToolBound(m->reportedTool));
        WindowsDiagnosticLog(line);
    }
    {
        /* LOSTTOMB_DIAGNOSTIC_STORED=n (diagnostics only): the current city's
           stored totals of every good every frame (the daily count rewrites them), for the
           monument resource gates. */
        char text[16];
        const DWORD n=GetEnvironmentVariableA("LOSTTOMB_DIAGNOSTIC_STORED",text,sizeof text);
        if(n>0&&n<sizeof text) {
            const uint32_t amount=(uint32_t)strtoul(text,NULL,10);
            CityRecord *const city=&m->commit.cities[*m->allocation.currentPlayer];
            for(int32_t r=0;r<36;++r) city->resourcesStored[r]=amount;
        }
    }
    {
        /* LOSTTOMB_DIAGNOSTIC_GUILD_STOCK=n (diagnostics only): every frame the
           construction guilds (types 177-179) hold n material units in their
           stock WORD +0x54, which the monument worker spawner 0x004612C0 gates
           at 400, so builders can be observed without a supply chain. */
        char text[16];
        const DWORD n=GetEnvironmentVariableA("LOSTTOMB_DIAGNOSTIC_GUILD_STOCK",text,sizeof text);
        if(n>0&&n<sizeof text) {
            const int16_t amount=(int16_t)strtol(text,NULL,10);
            const SavedSceneStorage *const saved=MissionSceneStorage(m->scene);
            for(int32_t i=1;i<BuildingRecordCount;++i) {
                const int32_t t=(uint8_t)saved->view.buildings[i].buildingType;
                if(saved->view.buildings[i].state!=BuildingStateUnused&&t>=177&&t<=StonemasonsGuild)
                    saved->view.buildings[i].guildMaterialStock=amount;
            }
        }
    }
    {
        /* LOSTTOMB_DIAGNOSTIC_CENSUS=n (diagnostics only): every n reports, the
           building types in use with their counts and the guild builders
           (walkers 79 carpenter, 80 bricklayer, 81 stonemason, 85 laborer). */
        static uint32_t censusFrame;
        char text[16];
        const DWORD n=GetEnvironmentVariableA("LOSTTOMB_DIAGNOSTIC_CENSUS",text,sizeof text);
        const uint32_t every=n>0&&n<sizeof text?(uint32_t)strtoul(text,NULL,10):0u;
        if(every!=0&&++censusFrame%every==0) {
            const SavedSceneStorage *const saved=MissionSceneStorage(m->scene);
            static char census[2048];
            int32_t counts[256]={0},builders[3]={0},walkers=0,used=0;
            int32_t people=0,homes=0;
            for(int32_t i=1;i<BuildingRecordCount;++i)
                if(saved->view.buildings[i].state!=BuildingStateUnused) {
                    const uint8_t type=(uint8_t)saved->view.buildings[i].buildingType;
                    ++counts[type];
                    /* House types 10..29 keep their occupants in housePopulation. */
                    if(type>=HouseCrudeHut&&type<=HousePalatialEstate) {
                        const int16_t occupants=saved->view.buildings[i].housePopulation;
                        people+=occupants;if(occupants>0)++homes;
                    }
                }
            for(int32_t i=1;i<WalkerRecordCount;++i) {
                const WalkerRecord *const w=&saved->view.walkers[i];
                if(w->state==WalkerStateUnused)continue;
                ++walkers;
                if(w->type>=Carpenter&&w->type<=StoneMason)++builders[w->type-Carpenter];
            }
            used=snprintf(census,sizeof census,"LostTomb: census walkers %d builders %d %d %d housed %d in %d buildings",
                walkers,builders[0],builders[1],builders[2],people,homes);
            for(int32_t i=1;i<WalkerRecordCount&&used>0&&used<(int32_t)sizeof census-48;++i) {
                const WalkerRecord *const w=&saved->view.walkers[i];
                if(w->state!=WalkerStateUnused&&((w->type>=Carpenter&&w->type<=StoneMason)||w->type==Laborer))
                    used+=snprintf(census+used,sizeof census-(size_t)used," builder#%d type %d at %d,%d action %u to %d",
                        i,w->type,w->x,w->y,w->actionState,w->destinationX);
            }
            for(int32_t i=1;i<BuildingRecordCount&&used>0&&used<(int32_t)sizeof census-48;++i)
                if(saved->view.buildings[i].state!=BuildingStateUnused&&(((uint8_t)saved->view.buildings[i].buildingType==Pyramid&&
                        saved->view.buildings[i].subtype==0)||(uint8_t)saved->view.buildings[i].buildingType==SmallObelisk||
                        (uint8_t)saved->view.buildings[i].buildingType==LargeObelisk))
                    used+=snprintf(census+used,sizeof census-(size_t)used," monument#%d type %d phase %d blocks %d",
                        i,(uint8_t)saved->view.buildings[i].buildingType,saved->view.buildings[i].pyramidWorkPhase,
                        saved->view.buildings[i].monumentRemainingBlocks);
            for(int32_t t=BuildingNone;t<256&&used>0&&used<(int32_t)sizeof census-16;++t)
                if(counts[t]!=0)used+=snprintf(census+used,sizeof census-(size_t)used," %d:%d",t,counts[t]);
            for(int32_t i=1;i<BuildingRecordCount&&used>0&&used<(int32_t)sizeof census-32;++i) {
                const int32_t t=(uint8_t)saved->view.buildings[i].buildingType;
                if(saved->view.buildings[i].state!=BuildingStateUnused&&(t==PomegranatesFarm||t==FigFarm||t==WorkCamp||(t>=177&&t<=StonemasonsGuild))) {
                    const SceneMonumentImages *const o=MissionSceneMonumentImages(m->scene);
                    const MapSurfaceContext *const tiles=MissionSceneSurface(m->scene);
                    const int32_t tile=o->site.origin!=NULL?*o->site.origin+
                        saved->view.buildings[i].x+saved->view.buildings[i].y*228:0;
                    used+=snprintf(census+used,sizeof census-(size_t)used," @%d=%d,%d image %u footprint %02x edge %02x terrain %08x",t,
                        saved->view.buildings[i].x,saved->view.buildings[i].y,tiles->imageIds[tile],
                        tiles->propertyFlags[tile],tiles->edgeFlags[tile],tiles->map->terrain[tile]);
                    used+=snprintf(census+used,sizeof census-(size_t)used," <tile %d view %08x %u %02x same %d %d>",tile,
                        saved->view.terrain[tile],saved->view.images[tile],saved->view.edges[tile],
                        (const void *)saved->view.terrain==(const void *)tiles->map->terrain,(const void *)saved->view.images==(const void *)tiles->imageIds);
                    if(t==PomegranatesFarm||t==WorkCamp) {
                        const SpriteImageRecordContext *const r=&m->host->spriteImages[tiles->imageIds[tile]];
                        used+=snprintf(census+used,sizeof census-(size_t)used," {lib %u off %u w %d h %d type %u bmp %u link %d}",
                            r->libraryIndex,r->pixelOffset,r->width,r->height,r->drawType,r->bitmapId,r->linkedImageOffset);
                        const SpriteLibrary *const lib=&m->host->loadedLibraries->items[r->libraryIndex];
                        uint32_t sum=0,nz=0;
                        if(lib->pixels!=NULL&&r->pixelOffset+r->pixelBytes<=lib->pixelBytes)
                            for(uint32_t q=0;q<r->pixelBytes;++q){sum+=lib->pixels[r->pixelOffset+q];nz+=lib->pixels[r->pixelOffset+q]!=0;}
                        used+=snprintf(census+used,sizeof census-(size_t)used," {bytes %u sum %u nonzero %u libbytes %u}",
                            r->pixelBytes,sum,nz,lib->pixelBytes);
                    }
                    if(t==PomegranatesFarm) for(int32_t k=0;k<9&&used<(int32_t)sizeof census-24;++k)
                        used+=snprintf(census+used,sizeof census-(size_t)used," [%u %02x %02x]",
                            tiles->imageIds[tile+k%3+k/3*228],tiles->edgeFlags[tile+k%3+k/3*228],
                            tiles->propertyFlags[tile+k%3+k/3*228]);
                }
            }
            if(used>0&&used<(int32_t)sizeof census-2) {census[used]='\n';census[used+1]=0;}
            WindowsDiagnosticLog(census);
        }
    }
    {
        /* LOSTTOMB_DIAGNOSTIC_CAMERA=x,y (diagnostics only): once, the city
           camera cells, so a scripted mouse reaches a fixed map place
           independently of the time-based edge scroll. */
        static int cameraSet;
        char text[32];
        const DWORD n=GetEnvironmentVariableA("LOSTTOMB_DIAGNOSTIC_CAMERA",text,sizeof text);
        if(!cameraSet&&n>0&&n<sizeof text) {
            const CityViewState *const view=MissionSceneView(m->scene)->state;
            char *next=NULL;
            cameraSet=1;
            *view->cameraX=(int32_t)strtol(text,&next,10);
            /* The native camera clamp keeps the row even (& 0xFFFE); an odd
               row shifts every other ground row by a whole tile. */
            if(next!=NULL&&*next==',')*view->cameraY=(int32_t)(strtol(next+1,NULL,10)&~1L);
            *view->redrawRequested=1;
        }
    }
    {
        /* LOSTTOMB_DIAGNOSTIC_TOMB_SCAN=k (diagnostics only): once, the royal
           tomb sites of kind k (0 small .. 3 grand; 4 the lighthouse) nearest
           the anchor tile, as map offsets from it. */
        static int scanned;
        char text[8];
        const DWORD n=GetEnvironmentVariableA("LOSTTOMB_DIAGNOSTIC_TOMB_SCAN",text,sizeof text);
        const int32_t anchor=*m->cells.anchorTile;
        SceneMonumentImages *const o=MissionSceneMonumentImages(m->scene);
        static int32_t loggedAnchor;
        if(n>0&&n<sizeof text&&anchor>0&&anchor!=loggedAnchor&&o->site.origin!=NULL) {
            loggedAnchor=anchor;
            const CityViewState *const view=MissionSceneView(m->scene)->state;
            const MapSurfaceContext *const tiles=MissionSceneSurface(m->scene);
            (void)snprintf(line,sizeof line,"LostTomb: tomb anchor %d,%d camera %d,%d terrain %08x image %u footprint %02x edge %02x\n",
                (anchor-*o->site.origin)%228,(anchor-*o->site.origin)/228,
                *view->cameraX,*view->cameraY,tiles->map->terrain[anchor],tiles->imageIds[anchor],
                tiles->propertyFlags[anchor],tiles->edgeFlags[anchor]);
            WindowsDiagnosticLog(line);
        }
        if(!scanned&&n>0&&n<sizeof text&&anchor>0&&o->site.origin!=NULL) {
            uint8_t (*const canPlace[5])(const MonumentPlacementContext *,
                const MonumentPlacementObject *,uint32_t)={
                SmallRoyalTombCanPlace,MediumRoyalTombCanPlace,
                LargeRoyalTombCanPlace,GrandRoyalTombCanPlace,
                LighthouseCanPlace};
            const uint32_t kind=(uint32_t)strtoul(text,NULL,10);
            const int32_t k=kind>4u?0:(int32_t)kind;
            const MonumentPlacementObject *const object=k==4?
                &o->placement[SceneMonumentLighthouse]:&o->tombPlacement[k];
            const int32_t ax=(anchor-*o->site.origin)%228,ay=(anchor-*o->site.origin)/228;
            int32_t found=0;
            scanned=1;
            for(int32_t r=0;r<120&&found<6;++r)
                for(int32_t y=ay-r;y<=ay+r&&found<6;++y)
                    for(int32_t x=ax-r;x<=ax+r&&found<6;++x) {
                        if((x-ax!=r&&ax-x!=r&&y-ay!=r&&ay-y!=r)||x<12||y<12||x>215||y>215)continue;
                        if(!canPlace[k](&o->site,object,
                            (uint32_t)(*o->site.origin+y*228+x)))continue;
                        ++found;
                        (void)snprintf(line,sizeof line,"LostTomb: tomb %d site %d,%d offset %d,%d\n",
                            k,x,y,x-ax,y-ay);
                        WindowsDiagnosticLog(line);
                    }
            (void)snprintf(line,sizeof line,"LostTomb: tomb %d scan from %d,%d found %d\n",k,ax,ay,found);
            WindowsDiagnosticLog(line);
        }
    }
    if(*m->cells.dragStarted!=m->reportedDrag) {
        m->reportedDrag=*m->cells.dragStarted;
        (void)snprintf(line,sizeof line,
            "LostTomb: construction drag %u anchor %d,%d start %d,%d end %d,%d\n",
            m->reportedDrag,*m->cells.anchorX,*m->cells.anchorY,
            *m->cells.startX,*m->cells.startY,*m->cells.endX,*m->cells.endY);
        WindowsDiagnosticLog(line);
    }
    {
        /* Warnings the commit posts (0x004E2970), one line per new slot. */
        const CityWarningContext *const w=m->basic.warnings;
        uint32_t used=0;
        for(uint32_t slot=0;w!=NULL&&w->warnings!=NULL&&slot<5;++slot) {
            if(!w->warnings[slot].inUse) continue;
            used|=1u<<slot;
            if(m->reportedWarnings&(1u<<slot)) continue;
            (void)snprintf(line,sizeof line,"LostTomb: construction warning %d\n",
                w->warnings[slot].warningId);
            WindowsDiagnosticLog(line);
        }
        m->reportedWarnings=used;
    }
    const uint32_t undoTicks=(uint32_t)*m->shared.undoTicks;
    if(undoTicks!=m->reportedUndoTicks||highestNow!=m->reportedHighest) {
        if(undoTicks==500u||highestNow!=m->reportedHighest) {
            (void)snprintf(line,sizeof line,
                "LostTomb: construction commit cost %u placed %u highest building %u undo %u\n",
                *m->shared.undoCursor,*m->shared.placedCount,highestNow,undoTicks);
            WindowsDiagnosticLog(line);
        }
        m->reportedUndoTicks=undoTicks;
        m->reportedHighest=highestNow;
    }
}
