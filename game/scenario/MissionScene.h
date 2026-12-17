#pragma once

#include "commerce/EmpireImages.h"
#include "scenario/MapFileExists.h"
#include "scenario/CampaignMissionLoad.h"
#include "scenario/SavedSceneReader.h"
#include "scenario/SceneInitializeBindings.h"
#include "scenario/ScenarioStartBindings.h"
#include "map/SurfaceImageTables.h"
#include "building/ConstructionSupport.h"
#include "simulation/FloodBuild.h"
#include "map/SceneGrid.h"
#include "map/SurfaceTiles.h"
#include "runtime/TextLoading.h"
#include "map/RoadAccess.h"
#include "ui/BriefingHint.h"
#include "core/CrtRandom.h"
#include "commerce/ResourceSupply.h"
#include "commerce/GranarySupply.h"
#include "map/NativeLeafQueries.h"
#include "map/RotatedBuildings.h"
#include "simulation/IndustryQueries.h"
#include "ui/CityMessageRecord.h"

/* Borrowed program/asset catalogues, not live scene storage. Only the table
 * fields named below are used; transient pointers in these templates are
 * ignored and replaced by owned records in the factory. */
typedef struct MissionSceneProgramContext {
    const MapSurfaceContext *surfaceTables; /*footprints/rings/distanceOffsets*/
    const RoadAccessContext *roadTables; /*ringOffsets/ringXy*/
    const RoadAccessMap *accessTables; /*perimeter/coordinate offsets*/
    const ComplexProgressContext *complexTables; /*constant data; scene supplies live pools/targets*/
    const PyramidSummaryContext *pyramidTables; /*constant data; scene supplies live pools/work fields*/
    const BuildMenuContext *menuTables; /*types/tutorialRules/sidebar initial rows/final mission*/
    const EmpireCityImageCatalog *empireImages;
    const BuildingTypeProperties *buildingProperties; /*237 five-DWORD rows*/
    const int32_t (*defaultResourcePrices)[2]; /*native005D2E60, five pairs*/
    const uint32_t *exportCategories; /*six values*/
    const uint32_t (*exportLimits)[6]; /*four population rows*/
    const CampaignIndex *campaignIndex;
    const int32_t *difficultyPercentages,*startingFavor,*salaryByRank;
    const int32_t *farmProgressMax,*farmHarvestMonths; /*0x00BCA34C/56F5B8*/
    int32_t *pyramidSizeSelector; /*Native5E6970; same cell for city input and preview*/
} MissionSceneProgramContext;

typedef struct MissionSceneInputs {
    const MissionSceneProgramContext *program;
    SettingsFile *settings;
    const int32_t *editorFlag; /* the host's 0x00605A3C */
    uint32_t *scrollRequested; /* the host's 0x00E38DCC */
    BriefingState *briefing;
    uint8_t *windowId,*redrawRequested;
    uint8_t *gamePaused; /* the host's 0x00E38E60 pause byte; NULL keeps a scene cell */
    /* The live generator's seeds 0x00D3B384 and 0x00D3B380. Native saves and
       loads them in place as ChunkRandomFirst/Second; NULL keeps chunk cells. */
    uint32_t *randomSeed1, *randomSeed2;
    const TextCatalog *text;
    const FileReadPartContext *packageFiles;
    SavedSceneReaderInputs reader;
    const SavedSceneMemory *memory; /*NULL selects the CRT heap*/
    BuildingModelLoadContext *buildingModels;
    FigureModelLoadContext *figureModels;
    TaxSentimentModelLoadContext *taxModel;
    const SpriteLibraryLoadContext *libraries;
    const SpriteGroupRecord *groups;
    const SpriteImageRecordContext *images;
    const int32_t *imageCount;
    void *clockUserData;
    CityMessageGetTime getTime;
    ProfileGetTickCount getTick;
    ProfileQueryCounter queryCounter,queryFrequency;
    uint32_t randomSeed;
    int32_t screenWidth;
    /* The custom-scenario arm of 0x005405B0 asks 0x005409D0 whether
       "maps\<name>.map" exists. 0x005409D0 works on the host's own
       file-name state (the extension cell 0x00E38AEC, filled from
       0x00576274 "map") and the 0x004CE3F0 probe, which the scene cannot
       reach; NULL leaves that arm rejected. */
    const MapFileExistsContext *customMapExists;
} MissionSceneInputs;

typedef struct MissionScene MissionScene;
enum MissionSceneStatusContext {
    MissionSceneReady=1,
    MissionSceneInitialized=2,
    MissionSceneLoaded=3,
    MissionSceneIoFailed=-1,
    MissionSceneUnsupported=-2
};

/* Mission0/Nubt only. This owner supplies the actual reader, flood reset,
 * all45 initialization providers and the real scenario-start final steps.
 * Active-building/custom/monument-carry scenes are explicitly unsupported;
 * missing construction/kingdom/ferry child providers are never no-op stubs.
 * Models/libraries/program tables and platform IO/clocks remain borrowed. */
MissionScene *MissionSceneCreate(const MissionSceneInputs *inputs);
void MissionSceneDestroy(MissionScene *scene);
int32_t MissionSceneLoadNubt(MissionScene *scene);
int32_t MissionSceneStatus(const MissionScene *scene);

/* The entry can be passed directly to CampaignMissionBindEntry.
 * All returned views are owned by scene and remain valid until destroy. */
CampaignMissionEntry *MissionSceneEntry(MissionScene *scene);
/* 0x006FDCB8 (finished and started records) and 0x0070278C. */
MissionRecordsState *MissionSceneMissionRecords(MissionScene *scene);
MissionSpecialPositions *MissionSceneSpecialPositions(MissionScene *scene);
const SavedSceneStorage *MissionSceneStorage(const MissionScene *scene);
const SavedGameGeometry *MissionSceneGeometry(const MissionScene *scene);
/* Live owners the saved-game write 004D4E20 binds: the reader holding the
   ten histories and their allocator, the codec scratch and the row tables
   the terrain pass walks. */
SavedSceneReader *MissionSceneReader(MissionScene *scene);
uint8_t *MissionSceneCodecScratch(MissionScene *scene);
const int32_t *MissionSceneRowXStart(const MissionScene *scene);
const int32_t *MissionSceneRowXEnd(const MissionScene *scene);
const int32_t *MissionSceneRowStartOffset(const MissionScene *scene);
int32_t MissionSceneRowCount(const MissionScene *scene);
/* Live owners the saved-game load 004D5100 binds: the initializer it reruns,
   the 11 image tables 0x005CA658..0x005CC678 and the road-region grids
   0x00A76AEC/0x00A69FDC that 0046FA40 clears, and the storage owner the
   three undo link passes rebuild. */
SavedGameInitializeContext *MissionSceneInitialize(MissionScene *scene);
/* Binds the initialize operations and storage views over the scene without
   reading a file: a map started from the map selection (the editor's too)
   needs them before any saved game was read. */
void MissionSceneBindInitialize(MissionScene *scene);
SurfaceImageTables *MissionSceneImageTables(MissionScene *scene);
uint8_t *MissionSceneRoadRegions(MissionScene *scene);
uint8_t *MissionSceneRoadShades(MissionScene *scene);
/* 0x00A835FC: the soldier-strength grid 0x004BA090 writes. */
uint8_t *MissionSceneSoldierStrength(MissionScene *scene);
struct ConstructionSupportContext;
ConstructionSupportContext *MissionSceneConstructionSupport(
    MissionScene *scene);
FloodListsContext *MissionSceneFloodLists(MissionScene *scene);
/* The mission record apply 0x00418BF0 of the scenario start: the city binds
   its current player, the monument receivers and the rebuild calls. */
struct MissionRecordApplyState *MissionSceneRecordApply(
    MissionScene *scene);
struct MissionRecordApplyOperations *MissionSceneRecordOperations(
    MissionScene *scene);
/* The calls of the kingdom road access step 0x00457AF0 the city binds. */
struct BuildingAccessOperations *MissionSceneKingdomOperations(
    MissionScene *scene);
const MapGridGeometry *MissionSceneGridGeometry(
    const MissionScene *scene);
/* Run the scene's bound save-load initializer step `step` (PHARAOH_INIT_*), which
   the simulation ticks reuse for the same native owners. 0 when unbound. */
int32_t MissionSceneRunInitStep(MissionScene *scene, int32_t step);
/* 0x004D5980, the map-load reset the custom map load 0x004DE600 ends with,
   over this scene's cells. eventRandom is the generator 0x00D3B364 with
   its pool 0x00D3B1C8 and index 0x00D3B1C4 that 0x00448A90 draws from;
   updateMap is 0x004860D0. 0 when a cell is unresolved. */
struct RandomGeneratorContext;
/* 0x00EA1820, the flag 0x004E7E20 derives and 0x004E7E10 clears. */
uint32_t *MissionSceneDerivedFlag(MissionScene *scene);
/* Bind 0x00540A10, the new-game setup 0x005405B0 calls for a custom map;
   until then that call stays NULL and 0x005405B0 keeps the loaded game. */
void MissionSceneBindCustomSetup(MissionScene *scene,
    void *user, int32_t (*setup)(void *user));
/* Called once the scene views are bound for a load and before its building
   tiles are rebuilt, so the host can create the owners the rebuild uses. */
void MissionSceneBindOwnersHook(MissionScene *scene,
    void *user, void (*bindOwners)(void *user));
/* Called by every city start right after its map grid is rebuilt, so the host
   can renew what it keeps of the previous map's size and walkers. */
void MissionSceneBindMapReadyHook(MissionScene *scene,
    void *user, void (*mapReady)(void *user));
/* 0x004BE160 over this scene's flood lists for tiles x0,y0..x1,y1. */
void MissionSceneBuildFloods(MissionScene *scene,
    int32_t x0, int32_t y0, int32_t x1, int32_t y1);
int32_t MissionSceneMapLoadReset(MissionScene *scene,
    const struct RandomGeneratorContext *eventRandom, void *user,
    void (*updateMap)(void *user));
const CityViewContext *MissionSceneView(const MissionScene *scene);
/* The same view and rotated-image context, writable for the map rotation 0x00409EB0. */
CityViewContext *MissionSceneCityView(MissionScene *scene);
/* 0x006FDC50: Alt+D widens the editor camera bounds and the minimap view. */
int32_t *MissionSceneExtraCameraBounds(MissionScene *scene);
RotatedBuildingContext *MissionSceneRotatedBuildings(MissionScene *scene);
int32_t *MissionSceneMapOrientation(MissionScene *scene); /* 0x00BCA2E0 */
/* The empire image context and its catalog of city image groups. */
const EmpireImagesContext *MissionSceneEmpireImages(
    const MissionScene *scene);
int32_t *MissionSceneCurrentOverlay(MissionScene *scene);
/* The walker whose action runs, 0x00D056F8. */
int32_t *MissionSceneCurrentWalker(MissionScene *scene);
/* The mummy event was called by the cheat, 0x00EA137C. */
uint8_t *MissionSceneMummyRevenge(MissionScene *scene);
int32_t *MissionScenePreviousOverlay(MissionScene *scene);
/* 0x00605A0C, the every-building-allowed cell the build menu reads. */
int32_t *MissionSceneCheatAllowAll(MissionScene *scene);
const int32_t *MissionScenePyramidStyle(const MissionScene *scene);
/* Live pyramid summary (frontier 0x00EAAC44/0x00EAAF58) and complex monument progress. */
PyramidSummaryContext *MissionScenePyramidSummary(MissionScene *scene);
struct SceneMonumentImages *MissionSceneMonumentImages(MissionScene *scene);
ComplexProgressContext *MissionSceneComplexProgress(MissionScene *scene);
/* The building access context 0x004E0030.. the kingdom entry checks use. */
BuildingAccessContext *MissionSceneKingdomAccess(MissionScene *scene);
struct MonumentGoalScoreLiveState;
/* Fill the progress owners 0x004F78A0 uses (pyramid, 0x004F53D0, complex,
   library, caesareum, lighthouse and royal tombs) from this scene. */
void MissionSceneMonumentGoalOwners(MissionScene *scene,
    struct MonumentGoalScoreLiveState *score);
/* Borrowed Native5E6970 cell; bind city-input obeliskSize and preview tool to this same pointer. */
int32_t *MissionScenePyramidSizeSelector(MissionScene *scene);
OccupancyState *MissionSceneOccupancy(MissionScene *scene);
MapSurfaceContext *MissionSceneSurface(MissionScene *scene);
/* The city sound records 0x00702900 (70 x 32 DWORDs) and their last play tick 0x007028FC. */
int32_t (*missionSceneSoundRecords(MissionScene *scene))[32];
uint32_t *MissionSceneSoundTick(MissionScene *scene);
RoadAccessContext *MissionSceneRoadAccess(MissionScene *scene);
/* Simulation-host views of scene-owned state (map leaf queries share the
 * native area iteration cells; the farm query is the counts owner's). */
void MissionSceneBindMapLeaf(MissionScene *scene,
    NativeMapLeafContext *leaf);
const IndustryQueryContext *MissionSceneFarmQuery(const MissionScene *scene);
const MissionSceneProgramContext *MissionSceneProgram(const MissionScene *scene);
BuildMenuContext *MissionSceneBuildMenuLive(MissionScene *scene);
SceneRouting *MissionSceneRouting(MissionScene *scene);
/* Walker action profile 0x00489A80 state owned by the scenario start. */
struct WalkerActionProfileState;
struct WalkerActionProfileState *MissionSceneWalkerProfile(MissionScene *scene);
/* Shared route scratch: distances 0x00EED760 and queue 0x00F203A0. */
struct RoutingSearchState;
struct RoutingSearchState *MissionSceneRouteSearch(MissionScene *scene);
/* Undo backup: ids 0x00BA746C, count 0x00BC95F0, available 0x00BC968C. */
struct MapBuildingUndo;
const struct MapBuildingUndo *MissionSceneUndo(const MissionScene *scene);
struct ConstructionLoadContext;
struct ConstructionLoadOperations *MissionSceneConstructionOperations(
    MissionScene *scene);
struct ConstructionLoadContext *MissionSceneConstruction(MissionScene *scene);
/* Player monument slots owned by the loaded mission. */
struct MonumentSlotContext;
struct MonumentSlotContext *MissionSceneMonumentSlots(MissionScene *scene);
const SceneMonumentAssets *MissionSceneMonumentAssets(const MissionScene *scene);
struct FloodWorld;
struct FloodWorld *MissionSceneFloodWorld(MissionScene *scene);
const int16_t *MissionSceneGodsEnabled(const MissionScene *scene);
/* The 0x00775810 export-keep amounts (36 DWORDs) written by init step 0x00443330. */
const int32_t *MissionSceneExportKeep(const MissionScene *scene);
/* Native 0x0078D5F0: five entertainment venue coverage DWORDs. */
const int32_t *MissionSceneVenueCoverage(const MissionScene *scene);
/* Road-access map 0x0047FE60 family; results land in its resultX/resultY. */
struct RoadAccessMap;
const struct RoadAccessMap *MissionSceneAccessMap(const MissionScene *scene);
const BuildingTypeProperties *MissionSceneBuildingProperties(
    const MissionScene *scene);
CrtRandom *MissionSceneRandom(MissionScene *scene);
int32_t MissionSceneFloodState(const MissionScene *scene);
void MissionSceneDetermineAvailableFoods(MissionScene *scene);
const ResourceAvailabilityContext *MissionSceneResourceAvailability(
    const MissionScene *scene);
const int32_t *MissionSceneFoodCount(const MissionScene *scene);
const int32_t *MissionSceneFoodIds(const MissionScene *scene);
const GranarySupplyContext *MissionSceneGranarySupply(
    const MissionScene *scene);
const CityBuildingCounts *MissionSceneCounts(const MissionScene *scene);
const BuildMenuContext *MissionSceneBuildMenu(const MissionScene *scene);
/* The scene-owned 0x00468170 context; its coverage rows are 0x0078D5F0..0x0078D61C. */
struct SceneUi *MissionSceneUi(MissionScene *scene);
void MissionSceneBindBriefingHint(MissionScene *scene,
    BriefingHintContext *hint,TextSelection *selection);
const CityMessageScenarioReset *MissionSceneMessages(const MissionScene *scene);
/* 0x00E950D8, the count of active city warnings. */
int32_t *MissionSceneWarningCount(MissionScene *scene);
/* Runtime scratch used by native 4E1640 while sorting the saved message bank. */
CityMessageRecord *MissionSceneMessageSwap(MissionScene *scene);
void MissionSceneSortMessages(MissionScene *scene);
/* Actual initialized702900 record bank; camera uses its702984 view. */
struct CameraScrollContext;
void MissionSceneBindCamera(MissionScene *,struct CameraScrollContext *);
/* Data ownership only: caller owns the actual224-byte UI state and supplies
 * platform input/drawing/operation providers before invoking any dispatcher. */
struct BuildingInfoLiveContext;
struct BuildingInfoLiveInitContext;
void MissionSceneBindBuildingInfoWorld(MissionScene *,
    struct BuildingInfoLiveContext *,struct BuildingInfoLiveInitContext *);

struct CityDebugGridValues;
void MissionSceneBindDebugGridValues(MissionScene *,
    struct CityDebugGridValues *);

struct BuildingInfoInitProviders;
void MissionSceneBindInfoInitResources(MissionScene *,
    struct BuildingInfoInitProviders *);

struct BuildingInfoPhraseWeightBank;
struct BuildingInfoPhraseWeightBank *MissionSceneInfoPhraseBank(MissionScene *);

struct InfoIndustryLiveContext;
struct FoodSupplyQueryContext;
struct MapHouseWaterContext;
void MissionSceneBindInfoIndustryWorld(MissionScene *,
    struct InfoIndustryLiveContext *,struct FoodSupplyQueryContext *,
    struct MapHouseWaterContext *);
