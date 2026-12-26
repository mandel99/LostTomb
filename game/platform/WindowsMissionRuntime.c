#include "scenario/RequestDispatch.h"
#include "assets/ImageGroups.h"
#include "core/NativeFunctionIds.h"
#include "runtime/FileExistsMediaFallback.h"
#include "scenario/ScenarioMetadata.h"
#include "ui/BuildingInfoLive.h"
#include "ui/WindowIds.h"
#include "runtime/FileExtensionOperations.h"
#include "platform/WindowsMissionRuntime.h"
#include "platform/WindowsClock.h"
#include "runtime/CrtHeapAlloc.h"
#include "platform/WindowsSimulation.h"
#include "platform/WindowsEditor.h"
#include "ui/CityMessageQueue.h"
#include "platform/WindowsCityConstruction.h"
#include "platform/WindowsCustomScenario.h"
#include "platform/WindowsStartupDispatch.h"
#include "runtime/AutosaveDispatch.h"
#include "ui/PlayerSelection.h"
#include "platform/WindowsCheats.h"
#include "platform/WindowsCityKeys.h"
#include "platform/WindowsDisplayMode.h"
#include "ui/PlacementCost.h"
#include "ui/CheatActions.h"
#include "ui/BuildMenu.h"
#include "platform/WindowsDebugPanels.h"
#include "scenario/ScenarioStartMission.h"
#include "runtime/CameraScroll.h"
#include "runtime/GameTickGate.h"
#include "platform/WindowsAdvisors.h"
#include <mmsystem.h>
#include "platform/WindowsCityUi.h"
#include "platform/WindowsMenuState.h"
#include "scenario/MissionSceneProgram.h"
#include "scenario/CampaignContinue.h"
#include "ui/MissionIntermezzo.h"
#include "ui/BitmapFont.h"
#include "runtime/MouseUpdate.h"
#include "core/PkExplodeData.h"
#include "scenario/ScenarioSaveLive.h"
#include "scenario/SavedGameSchema.h"
#include "scenario/SavedRoutes.h"
#include "scenario/LoadExtensions.h"
#include "scenario/SavedSceneNative.h"
#include "scenario/ScenarioMetadata.h"
#include "editor/Validation.h"
#include "map/TerrainQueries.h"
#include "map/ImageContext.h"
#include "core/PercentageAdjust.h"
#include "core/PercentageScale.h"
#include "ui/ImageButtonInput.h"
#include "runtime/SoundStreamFade.h"
#include "runtime/GameFrameLive.h"
#include "runtime/AnimationFrameState.h"
#include "rendering/CityGround.h"
#include "rendering/CityTop.h"
#include "rendering/OverlayTiles.h"
#include "rendering/OverlayTop.h"
#include "rendering/HouseStatusOverlay.h"
#include "commerce/EmpireQueries.h"
#include "runtime/NativeLeafQueries.h"
#include "rendering/CityObjectLayers.h"
#include "rendering/CityBuildingGhost.h"
#include "ui/CityDebugGrid.h"
#include "military/FormationRecord.h"
#include "scenario/PlayerRecord.h"
#include "ui/CityMapInput.h"
#include "monuments/PyramidPlacementTables.h"
#include "platform/WindowsMessageList.h"
#include "ui/ConstructionInput.h"
#include "platform/WindowsGameInput.h"
#include "rendering/BuildingStockDraw.h"
#include "rendering/BuildingAnimationOffset.h"
#include "rendering/MonumentSpotDraw.h"
#include "rendering/SunTempleDraw.h"
#include "rendering/ObeliskDraw.h"
#include "rendering/AbuSimbelDraw.h"
#include "rendering/GranaryDraw.h"
#include "rendering/TempleAnnexDraw.h"
#include "rendering/PyramidDraw.h"
#include "rendering/PyramidWalkerDraw.h"
#include "rendering/ImageDraw.h"
#include "building/TempleImages.h"
#include "building/OccupancyQuery.h"
#include "building/TypeQueries.h"
#include "population/HouseEconomy.h"
#include "military/ShipwrightDemand.h"
#include "rendering/OpenTombOverlay.h"
#include "simulation/IndustryQueries.h"
#include "religion/BuildingTypes.h"
#include "map/HouseWater.h"
#include "map/FarmTiles.h"
#include <stdio.h>
#include "platform/WindowsNativeCells.h"
#include <stdlib.h>
#include <string.h>
/* The year-start autosave of the day tick (0x004D4E20, "last.sav"). */
static int32_t RuntimeAutosave(void *user,const char *file)
{
    return WindowsMissionRuntimeSaveFile(user,file);
}

struct WindowsMissionRuntime {
    WindowsStartupHost *host;
    BriefingState *briefing;
    uint8_t *window;
    MissionSceneProgramDataContext *program;
    MissionScene *scene;
    /* Opt-in (LOSTTOMB_SIMULATION=1) city simulation tick binding. */
    WindowsSimulation *simulation;
    WindowsCityConstruction *construction; /* map construction owners */
    WindowsAdvisors *advisors; /* advisor window 7 */
    uint8_t ghostSkipped,ghostSkipReported,briefingLoadReported,briefingDrawReported,
        renderCityReported;
    uint8_t simulationChecked,simulationEnabled;
    uint64_t simulationReported,simulationLogged;
    int32_t simulationTicksPerFrame; /* diagnostic override; 0 uses the native gate */
    uint32_t simulationLastTick; /* E94DB8 */
    /* Buffers of the autosave 0x004D5C30: the player directory and profile
       path it builds, and 0x00700998 when no startup dispatch owns it. */
    char autosaveDirectory[MAX_PATH],autosaveProfile[MAX_PATH],autosaveReplayPath[260];
    SpriteImageRecordContext *routeImages;
    int32_t imageCount;
    /* Saved-game write 0x004D4E20: the 181 live chunk records of the native
       table 0x005E09A0, the encoder state behind 0x0055BC50, the format
       name 0x005E17C4 and the stored scenario name 0x00EA184C. */
    ScenarioWriteChunkLive saveChunks[SavedSceneChunks];
    CompressedChunkState saveCompression;
    uint32_t saveCompressionMode;       /* 0x0126519C */
    uint32_t saveCompressionDictionary; /* 0x00603650 */
    uint8_t saveFormatName[8];          /* 0x005E17C4 */
    int32_t saveRowCount;
    /* Saved-game load 0x004D5100: the grid reset 0x0046FA40 context and the
       undo link owners, plus the cells this host has no other owner for. */
    MapGridResetContext loadGrids;
    CityUndoMaintenanceContext loadMaintenance;
    MapRandomState loadMapRandom;
    /* The native stream close 0x0055D1E0 is a no-op while the device is off,
       which is the state a failed sound startup leaves behind. */
    DigitalSoundDeviceState loadSoundOff;
    uint8_t loadComplete;        /* 0x00D3B1B8 */
    uint8_t loadReported;
    FileReadPartOperations fileOperations;
    FileReadPartContext files;
    FileExistsMediaFallbackContext customMapFiles;
    MapFileExistsContext customMapExists;
    /* The custom-scenario chain 0x00540A10 -> 0x004DE820 -> 0x004DE600, made
       once the city simulation and construction hosts exist. */
    WindowsCustomScenario *custom;
    uint8_t customReported,customDiagnosticDone;
    BriefingOperations draw;
    WindowsBriefingRenderer renderer;
    BriefingHintContext hint;
    ImageButtonRecord accept[1],difficulty[2],back[1],up[1],down[1];
    ImageButtonInputState input;
    uint32_t selectedChoice,cityWord;
    int32_t focus[4],specialMusic,musicFade,speechFade;
    WindowsMissionCampaignHooks campaignHooks;
    /* The view cells 0x00D3B56C/0x00D3B568/0x00D3B574/0x00D3B570 the
       choice background 0x0041AAA0 sets for the image draw. */
    int32_t choiceViewX,choiceViewY,choiceViewWidth,choiceViewHeight;
    uint8_t transitionMode,ioFailed;
    int32_t scrollDragPosition;
    const uint8_t **imagePixels;
    int32_t *imageGroupFirst;
    int16_t *spriteOffsetX,*spriteOffsetY;
    int32_t imagePixelCount;
    /* Library slots the cache was built from; the native draw reads the
       library pixels per image, so a slot reloaded in play (mausoleum and
       sphinx stages) must rebuild the cache. */
    struct {const uint8_t *pixels;uint32_t pixelBytes,imageCount;
        char name[SpriteLibraryNameBytes];} imageLibraries[SpriteLibraryCount];
    ImageDrawState imageDrawState;
    SpriteClipState imageClip;
    ImageDrawContext imageDraw;
    uint8_t *externalPixels;
    char bitmapName[SpriteLibraryBitmapNameBytes];
    CityGroundScan groundScan;
    CityGroundOperations groundOperations;
    CityGroundContext ground;
    BuildingAnimationContext buildingAnimations;
    BuildingAnimationOffsetContext animationOffset;
    BuildingStockDrawContext buildingStock;
    CityTopOperations topOperations;
    CityTopContext top;
    /* Overlay passes 0x004316F0 (ground) and 0x00439F10 (top). */
    OverlayTileOperations overlayTileOperations;
    OverlayTileContext overlayTiles;
    OverlayTopOperations overlayTopOperations;
    OverlayTopContext overlayTop;
    OverlayColumnDrawContext overlayColumnDraw;
    OverlayColumnContext overlayColumns;
    HouseStatusOverlayContext houseStatus;
    CityObjectLayerOperations highWalkerOperations;
    CityObjectLayerContext highWalkers;
    CityRenderOperations cityRenderOperations;
    CityRenderLiveBindings cityRenderLive;
    CityRenderContext cityRender;
    CityBuildingGhostContext buildingGhost;
    CityDebugGridValues debugGrids;
    CityDebugGridDrawContext debugGridDraw;
    WindowsCheatCity cheatCity;
    uint8_t gamePaused; /* 0x00E38E60, toggled by the P key 0x0041510D */
    /* Actual775610/78D7D8/DC/D4 and6059E8/994/5A5C/6DE514 program owners.
     * Pinned initial bytes are zero; never reset them during a frame. */
    /* The debug panel cells 78D7D4/D8/DC live in WindowsDebugPanelsCells. */
    uint32_t highlightCountdown;
    uint8_t victoryCheated; /* 0x00E38DD7, the Pharaohs Tomb cheat */
    int32_t constructionPlaceOk,anchorTile,anchorX,anchorY;
    /* Dispatcher map owners, rewritten each frame before the call (see game_frame). */
    CityViewState mapRendered;
    int32_t mapRenderedCameraX,mapRenderedCameraY;
    PyramidPreviewContext mapPreview;
    CityMapInputContext mapInput;
    uint8_t selectionLocked,constructionRoyalTomb;
    CityPixelHit mouseHit; /* actual70E3F8..408, distinct from scan.tile70E488 */
    int32_t mouseTileX,mouseTileY; /* BCA2C8/CC, distinct from BCA304/308 anchors */
    /* Native 0x006059D4..0x006059E8 in order: the drag cells, the drag flag and
     * the tool, which the construction loader clears as one block. */
    int32_t constructionStartY,constructionEndY,constructionStartX,constructionEndX;
    uint32_t constructionDragStarted;
    int32_t constructionTool;
    int32_t ferryState,ferryFirstBuilding; /* genuine BSS0 BCA310/BC9800 owners */
    FarmTileDrawContext farmTiles;
    MonumentSpotDrawContext monumentSpotDraw;
    MonumentSpotDrawOperations monumentSpotOperations;
    MonumentSpotGroupDrawContext monumentSpots;
    SunTempleDrawContext sunTemple;
    ObeliskDrawContext obelisk;
    AbuSimbelDrawContext abuSimbel;
    GranaryDrawContext granaryDraw;
    TempleAnnexDrawContext templeAnnex;
    PyramidCoordinateTableStorage pyramidCoordinateStorage;
    PyramidWalkerDrawContext pyramidWalker;
    WalkerOverlayContext walkerOverlay;
    WalkerDrawOperations walkerOperations;
    WalkerDrawContext walkerDraw;
    PyramidDrawContext pyramidDraw;
    uint16_t topPassSequence;
    AnimationFrameState animationFrames;
    uint32_t ambientScores[12],ambientTotal;
    uint32_t farmGameDay;
    int32_t farmGameTick;
    int32_t diagnosticFrameStatus;
    uint32_t navigationTick;
    uint32_t markedTile,markedX,markedY,advanceAnimation,lastAnimationTick,debugInvalid;
    uint16_t tint;
    int32_t soundSuppressed,buildingSoundIds[256];
    int32_t selectedWalkerX,selectedWalkerY;
    uint8_t skipWalkerDraw;
    int32_t walkerImageDirection;
    /* Native6DE515,605B3D and78D5EC have pinned zero initial values. */
    uint8_t alternateOverlay,walkerLayerCycleEnabled;
    uint32_t walkerLayerCycleCounter;
    int32_t citySoundId; /* 0x007028F8 */
};
/* 0x00EA184C is the second 32-byte name of the saved chunk ChunkPlayerNames
   (0x00EA182C): the name a saved game is stored under. */
static uint8_t *SavedGameName(WindowsMissionRuntime *r)
{
    return (uint8_t *)MissionSceneStorage(r->scene)->destinations[ChunkPlayerNames]+32;
}

/* ---- Overlay passes ---------------------------------------------------- */
static void OverlayDrawImage(void *data,int32_t image,int32_t x,int32_t y) /* 0x0053E590 */
{
    WindowsMissionRuntime *const r=data;
    r->groundOperations.drawImage(r->groundOperations.imageUserData,image,x,y);
}
static void OverlayDrawTop(void *data,int32_t image,int32_t x,int32_t y) /* 0x0053F250 */
{
    WindowsMissionRuntime *const r=data;
    r->groundOperations.drawTop(r->groundOperations.topUserData,image,x,y);
}
static uint8_t OverlayShowsBuilding(void *data,int32_t building) /* 0x00431690 */
{
    WindowsMissionRuntime *const r=data;
    return BuildingOverlayAllows(MissionSceneStorage(r->scene)->view.buildings,
        (const volatile uint32_t *)(const void *)MissionSceneCurrentOverlay(r->scene),
        overlayBuildingTypes,building);
}
static int32_t OverlayStorageAmount(void *data,int32_t building,int32_t resource) /* 0x0045D510 */
{
    WindowsMissionRuntime *const r=data;
    return StorageyardResourceAmount(
        MissionSceneStorage(r->scene)->view.buildings,building,resource);
}
static void OverlayGroundDesirability(void *data,int32_t x,int32_t y,uint32_t mode) /* 0x00433760 */
{OverlayDrawDesirability(&((WindowsMissionRuntime *)data)->overlayTiles,x,y,(uint8_t)mode);}
static void OverlayGroundFertility(void *data,int32_t x,int32_t y) /* 0x00434E10 */
{OverlayDrawFertilityGround(&((WindowsMissionRuntime *)data)->overlayTiles,x,y);}
static void OverlayGoods(void *data,int32_t x,int32_t y,int32_t resource,int32_t house) /* 0x00434AA0 */
{OverlayDrawGoodsGround(&((WindowsMissionRuntime *)data)->overlayTiles,x,y,resource,house);}
static void OverlayGroundGoods(void *data,int32_t x,int32_t y,uint32_t resource,uint32_t house)
{OverlayGoods(data,x,y,(int32_t)resource,(int32_t)house);}
static void OverlayGroundWater(void *data,int32_t x,int32_t y) /* 0x00431CE0 */
{OverlayDrawWaterGround(&((WindowsMissionRuntime *)data)->overlayTiles,x,y);}
static void OverlayGroundIrrigation(void *data,int32_t x,int32_t y) /* 0x00432620 */
{OverlayDrawIrrigationGround(&((WindowsMissionRuntime *)data)->overlayTiles,x,y);}
static void OverlayGroundProblems(void *data,int32_t building,int32_t x,int32_t y,uint32_t mode) /* 0x00432D30 */
{OverlayDrawBuildingProblems(&((WindowsMissionRuntime *)data)->overlayTiles,building,x,y,(int32_t)mode);}
static void OverlayTopWater(void *data,int32_t x,int32_t y) /* 0x00432320 */
{OverlayDrawWaterTop(&((WindowsMissionRuntime *)data)->overlayTiles,x,y);}
static void OverlayTopDesirability(void *data,int32_t x,int32_t y) /* 0x004339C0 */
{OverlayDrawDesirabilityTop(&((WindowsMissionRuntime *)data)->overlayTiles,x,y);}
static void OverlayTopFertility(void *data,int32_t x,int32_t y) /* 0x00435050 */
{OverlayDrawFertilityTop(&((WindowsMissionRuntime *)data)->overlayTiles,x,y);}
/* Overlay leaves the tile and top passes call without a null check. */
static int32_t OverlaySpecialService(void *data,int32_t building) /* 0x00459FF0 */
{
    const WindowsMissionRuntime *const r=data;
    return BuildingHasSpecialServiceKind(
        MissionSceneStorage(r->scene)->view.buildings,building);
}
static uint32_t OverlayResourcePermitted(void *data,int32_t building) /* 0x00459240 */
{
    const WindowsMissionRuntime *const r=data;
    const SavedSceneStorage *const saved=MissionSceneStorage(r->scene);
    return BuildingResourceIsPermitted(saved->view.buildings,building,
        saved->view.players[*saved->view.currentPlayer].resourcePermissions); /* +0x28B6 */
}
static uint8_t OverlayFloodplainFarm(void *data,int32_t building) /* 0x00488050 */
{
    const WindowsMissionRuntime *const r=data;
    return (uint8_t)BuildingIsFloodplainFarm(
        MissionSceneFarmQuery(r->scene),building);
}
static void OverlayEvolveText(void *data,int32_t building) /* 0x00454190 */
{
    WindowsMissionRuntime *const r=data;
    const SavedSceneStorage *const saved=MissionSceneStorage(r->scene);
    static const uint32_t noInfluence=0;
    const BuildingInfoLiveState *const info=WindowsCityUiInfoState(r->host);
    const uint32_t *const influence=info!=NULL?
        (const uint32_t *)(const void *)&info->worstDesirabilityBuilding:
        &noInfluence;
    const HouseEconomyContext economy={
        saved->view.buildings,r->host->houseModels,
        saved->view.players,
        (const uint32_t *)(const void *)saved->view.currentPlayer,
        MissionSceneFoodCount(r->scene),MissionSceneFoodIds(r->scene),
        influence};
    HouseUpdateEvolveText(&economy,building);
}
static uint8_t OverlayBoatNeeded(void *data,int32_t *building) /* 0x00460FB0 */
{
    const WindowsMissionRuntime *const r=data;
    const SavedSceneStorage *const saved=MissionSceneStorage(r->scene);
    return ShipwrightBoatNeeded(saved->view.buildings,saved->view.walkers,building);
}
static void OverlayTopTomb(void *data,int32_t x,int32_t y) /* 0x00432820 */
{
    WindowsMissionRuntime *const r=data;
    const SavedSceneStorage *const saved=MissionSceneStorage(r->scene);
    const ImageDrawContext *const d=&r->imageDraw;
    const UpperSpriteDrawContext upper={d->images,d->imagePixels,*d->imageCount,d->clip,
        d->surfacePixels,d->pitchBytes,*d->tint,&d->state->source.pixels};
    const CityGroundScan *const s=&r->groundScan; /* 0x0070E440 */
    const OpenTombOverlayContext tomb={.terrain=saved->view.terrain,
        .imageIds=(const int32_t *)(const void *)saved->view.images,
        .footprintSizes=saved->view.properties,
        .currentTile=(const int32_t *)(const void *)&s->tile,
        .waterTileImage=(const int32_t *)(const void *)&r->host->spriteTags[556].imageIndex, /* 0x00F56D14 */
        .activeImage=(int32_t *)(void *)&r->host->bitmapCurrentGlyph,
        .tileWidth=(const int32_t *)(const void *)&s->tileX[3],
        .tileHeight=(const int32_t *)(const void *)&s->tileY[3],
        .size2X=(const int32_t *)(const void *)&s->tileX[2],
        .size2Y=(const int32_t *)(const void *)&s->tileY[2],
        .size3X=(const int32_t *)(const void *)&s->tileX[1],
        .size3Y=(const int32_t *)(const void *)&s->tileY[1],
        .size4X=(const int32_t *)(const void *)&s->tileX[0],
        .size4Y=(const int32_t *)(const void *)&s->tileY[0],.upperSprite=&upper};
    MapDrawOpenTombOverlayTop(&tomb,x,y);
}
static void OverlayTopColumn(void *data,uint32_t overlay,int32_t building,int32_t x,int32_t y)
{OverlayDrawBuildingColumn(&((WindowsMissionRuntime *)data)->overlayColumns,
    overlay,building,x,y);}
static uint32_t OverlayCanProduce(void *data,int32_t resource) /* 0x00443B90 */
{
    WindowsMissionRuntime *const r=data;
    return EmpireCanProduceResource(
        MissionSceneResourceAvailability(r->scene)->supply,resource);
}
static uint32_t OverlayCanImport(void *data,int32_t resource) /* 0x004439C0 */
{
    WindowsMissionRuntime *const r=data;
    const EmpireSupplyContext *const supply=
        MissionSceneResourceAvailability(r->scene)->supply;
    const SavedSceneStorage *const saved=MissionSceneStorage(r->scene);
    const CityRecord *const player=
        &saved->view.players[*saved->view.currentPlayer];
    return EmpireCanImportResourcePotentially(supply->cities,supply->routeLimits,
        resource,player->raTradeBonusMonths,player->raTradePenaltyMonths,
        player->raTradeMinorPenaltyMonths);
}
static int32_t OverlayTaxIncome(void *data,int32_t building) /* 0x0046F1C0 */
{
    WindowsMissionRuntime *const r=data;
    return BuildingHouseTaxIncome(
        MissionSceneStorage(r->scene)->view.buildings,building);
}
static void OverlayStatusTop(void *data,int32_t building,int32_t x,int32_t y) /* 0x00435E70 */
{OverlayDrawBuildingStatusTop(&((WindowsMissionRuntime *)data)->overlayTiles,
    building,x,y);}
static void OverlayHouseStatus(void *data,int32_t building,int32_t x,int32_t y) /* 0x004360A0 */
{HouseStatusOverlayDraw(&((WindowsMissionRuntime *)data)->houseStatus,
    building,x,y);}
static uint8_t TopIsFarm(void *data,int32_t building)
{
    const WindowsMissionRuntime *const r=data;
    return (uint8_t)BuildingIsFarm(
        MissionSceneStorage(r->scene)->view.buildings,building);
}
static uint8_t AnimationIsFloodplainFarm(void *data,int32_t building)
{
    const WindowsMissionRuntime *const r=data;
    const SavedSceneStorage *const s=MissionSceneStorage(r->scene);
    if(!BuildingIsFarm(s->view.buildings,building)) return 0;
    return (uint8_t)BuildingHasActiveOccupant(
        MissionSceneOccupancy(r->scene),building);
}
static uint8_t TopIsFloodplainFarm(void *data,int32_t building)
{return (uint8_t)AnimationIsFloodplainFarm(data,building);}
static int32_t FarmIsOnFloodplain(void *data,int32_t building)
{return AnimationIsFloodplainFarm(data,building);}
static int32_t TopFarmNearWater(void *data,int32_t building)
{
    WindowsMissionRuntime *const r=data;
    return (int32_t)BuildingRegionHasWater(
        MissionSceneOccupancy(r->scene),building);
}
static int32_t TopFarmHasWaterAccess(void *data,int32_t building)
{
    WindowsMissionRuntime *const r=data;
    return FarmHasWaterAccess(
        MissionSceneStorage(r->scene)->view.buildings,building);
}
static void TopDrawFarm(void *data,int32_t building,int32_t x,int32_t y,
    int32_t extra)
{
    WindowsMissionRuntime *const r=data;
    MapDrawFarm(&r->farmTiles,building,x,y,(uint8_t)extra);
}
static int32_t TopIsPalace(void *data,int32_t building)
{
    const WindowsMissionRuntime *const r=data;
    return BuildingStoresTreasuryFunds(
        MissionSceneStorage(r->scene)->view.buildings,building);
}
static int32_t TopMainBuilding(void *data,int32_t building)
{
    const WindowsMissionRuntime *const r=data;
    const BuildingRecord *const buildings=
        MissionSceneStorage(r->scene)->view.buildings;
    return BuildingMainPartId(buildings,building);
}
static int32_t TopHousesWater(void *data,int32_t building,int32_t radius)
{
    WindowsMissionRuntime *const r=data;
    int32_t x=0,y=0;
    const SavedSceneStorage *const s=MissionSceneStorage(r->scene);
    const SavedGameGeometry *const g=MissionSceneGeometry(r->scene);
    const MapHouseWaterContext context={s->view.buildings,s->view.buildingIds,
        g->width,g->height,g->gridStart,&x,&y};
    return MapHousesWaterInRadius(&context,building,radius);
}
static int32_t TopAnimationOffset(void *data,int32_t image,int32_t tile)
{return BuildingAnimationOffset(&((WindowsMissionRuntime *)data)->animationOffset,image,tile);}
static void TopBuildingStock(void *data,int32_t building,int32_t x,int32_t y)
{BuildingDrawStock(&((WindowsMissionRuntime *)data)->buildingStock,building,x,y);}
static void TopDrawImage(void *data,int32_t image,int32_t x,int32_t y)
{ImageDraw(&((WindowsMissionRuntime *)data)->imageDraw,(uint32_t)image,(uint32_t)x,(uint32_t)y);}
static int32_t TopRoyalTombTable(void *data,int32_t chamberKind)
{(void)data;return RoyalTombSpotTable(chamberKind);}
static void TopSphinxSpots(void *data,int32_t x,int32_t y)
{SphinxDrawWorkSpots(&((WindowsMissionRuntime *)data)->monumentSpots,x,y);}
static void TopSunTempleSpots(void *data,int32_t x,int32_t y)
{SunTempleDrawWorkSpots(&((WindowsMissionRuntime *)data)->monumentSpots,x,y);}
static void TopLibrarySpots(void *data,int32_t x,int32_t y)
{LibraryDrawWorkSpots(&((WindowsMissionRuntime *)data)->monumentSpots,x,y);}
static void TopAbuSimbelSpots(void *data,int32_t x,int32_t y)
{AbuSimbelDrawWorkSpots(&((WindowsMissionRuntime *)data)->monumentSpots,x,y);}
static void TopCaesareumSpots(void *data,int32_t x,int32_t y)
{CaesareumDrawWorkSpots(&((WindowsMissionRuntime *)data)->monumentSpots,x,y);}
static void TopLighthouseSpots(void *data,int32_t x,int32_t y)
{LighthouseDrawWorkSpots(&((WindowsMissionRuntime *)data)->monumentSpots,x,y);}
static void TopRoyalTombSpots(void *data,int32_t x,int32_t y,int32_t building)
{RoyalTombDrawWorkSpots(&((WindowsMissionRuntime *)data)->monumentSpots,x,y,building);}
static void TopSunTempleBlocks(void *data,int32_t building,int32_t x,int32_t y)
{SunTempleDrawStageBlocks(&((WindowsMissionRuntime *)data)->sunTemple,building,x,y);}
static void TopObelisk(void *data,int32_t building,int32_t x,int32_t y)
{ObeliskDrawOverlay(&((WindowsMissionRuntime *)data)->obelisk,building,x,y);}
static void TopAbuSimbelBuilt(void *data,int32_t building,int32_t x,int32_t y)
{AbuSimbelDrawBuiltParts(&((WindowsMissionRuntime *)data)->abuSimbel,building,x,y);}
static void TopDetermineFoods(void *data)
{MissionSceneDetermineAvailableFoods(((WindowsMissionRuntime *)data)->scene);}
static void TopGranaryStores(void *data,int32_t building,int32_t tile,int32_t x,int32_t y)
{GranaryDrawStores(&((WindowsMissionRuntime *)data)->granaryDraw,building,(uint32_t)tile,x,y);}
static int32_t TopGodWithStatus(void *data,int32_t status)
{
    WindowsMissionRuntime *const r=data;
    const SavedSceneStorage *const saved=MissionSceneStorage(r->scene);
    return CityGodWithStatus(
        (const int16_t *)(const void *)(saved->view.metadata)->godStatus,status);
}
static void TopProjectTile(void *data,int32_t x,int32_t y,
    int32_t *pixelX,int32_t *pixelY)
{
    WindowsMissionRuntime *const r=data;
    const CityViewContext *const view=MissionSceneView(r->scene);
    CityViewTileToPixel(view->state,view->projection,
        view->mapBounds,x,y,pixelX,pixelY);
}
static void TopTempleAnnex(void *data,int32_t building,int32_t x,int32_t y)
{
    (void)x;(void)y;
    TempleComplexDrawAnnex(
        &((WindowsMissionRuntime *)data)->templeAnnex,building);
}
static void TopPyramidWalkerOffset(void *data,int32_t walker,
    int32_t *x,int32_t *y)
{PyramidWalkerPixelOffset(&((WindowsMissionRuntime *)data)->pyramidWalker,walker,x,y);}
static void TopWalkerNumber(void *data,int32_t value,int32_t prefix,
    const char *suffix,int32_t x,int32_t y,int32_t font,int32_t color)
{
    WindowsMissionRuntime *const r=data;(void)suffix;
    (void)r->draw.drawNumber(r->draw.userData,value,prefix,x,y,font,color);
}
static void TopDrawWalker(void *data,int32_t walker,int32_t x,int32_t y,
    uint32_t selection)
{CityDrawWalker(&((WindowsMissionRuntime *)data)->walkerDraw,walker,x,y,selection);}
static void TopDrawPyramid(void *data,int32_t image,int32_t x,int32_t y,
    int32_t building)
{PyramidDrawPart(&((WindowsMissionRuntime *)data)->pyramidDraw,image,x,y,building);}

/* resize==0 (inside a frame): the arrays the frame's contexts hold are
   rewritten in place; a changed image count waits for the next frame. */
static int32_t RebuildImagePixels(WindowsMissionRuntime *r,int32_t resize)
{
    WindowsStartupHost *const h=r->host;
    const int32_t count=(int32_t)h->loadedLibraries->nextImage;
    const uint8_t **pixels;
    int32_t librariesSame=1;
    for(int32_t k=0;k<SpriteLibraryCount;++k) {
        const SpriteLibrary *const library=&h->loadedLibraries->items[k];
        if(r->imageLibraries[k].pixels!=library->pixels||
            r->imageLibraries[k].pixelBytes!=library->pixelBytes||
            r->imageLibraries[k].imageCount!=library->imageCount||
            strcmp(r->imageLibraries[k].name,library->name)!=0) librariesSame=0;
    }
    if(librariesSame && count==r->imagePixelCount && r->imagePixels!=NULL &&
        r->imageGroupFirst!=NULL && r->spriteOffsetX!=NULL &&
        r->spriteOffsetY!=NULL) return 1;
    if(resize==0&&(count!=r->imagePixelCount||r->imagePixels==NULL||
        r->imageGroupFirst==NULL||r->spriteOffsetX==NULL||r->spriteOffsetY==NULL)) return 1;
    pixels=calloc((size_t)count,sizeof(*pixels));
    int16_t *const offsetX=calloc((size_t)count,sizeof(*offsetX));
    int16_t *const offsetY=calloc((size_t)count,sizeof(*offsetY));
    int32_t *const groupFirst=calloc(WindowsStartupTagCapacity,
        sizeof(*groupFirst));
    if(pixels==NULL || offsetX==NULL || offsetY==NULL || groupFirst==NULL) {
        free(pixels);free(offsetX);free(offsetY);free(groupFirst);return 0;
    }
    for(int32_t i=0;i<count;++i) {
        const SpriteImageRecordContext *const image=&h->spriteImages[i];
        if(image->isExternal==0 && image->libraryIndex<SpriteLibraryCount) {
            const SpriteLibrary *const library=
                &h->loadedLibraries->items[image->libraryIndex];
            if(library->pixels!=NULL && image->pixelOffset<=library->pixelBytes &&
                image->pixelBytes<=library->pixelBytes-image->pixelOffset)
                pixels[i]=library->pixels+image->pixelOffset;
        }
        offsetX[i]=image->spriteOffsetX;offsetY[i]=image->spriteOffsetY;
    }
    for(int32_t i=0;i<WindowsStartupTagCapacity;++i)
        groupFirst[i]=(int32_t)h->spriteTags[i].imageIndex;
    if(resize==0) {
        memcpy((void *)r->imagePixels,pixels,(size_t)count*sizeof(*pixels));
        memcpy(r->imageGroupFirst,groupFirst,WindowsStartupTagCapacity*sizeof(*groupFirst));
        memcpy(r->spriteOffsetX,offsetX,(size_t)count*sizeof(*offsetX));
        memcpy(r->spriteOffsetY,offsetY,(size_t)count*sizeof(*offsetY));
        free(pixels);free(offsetX);free(offsetY);free(groupFirst);
    } else {
        free(r->imagePixels);free(r->imageGroupFirst);
        free(r->spriteOffsetX);free(r->spriteOffsetY);
        r->imagePixels=pixels;r->imageGroupFirst=groupFirst;
        r->spriteOffsetX=offsetX;r->spriteOffsetY=offsetY;r->imagePixelCount=count;
    }
    for(int32_t k=0;k<SpriteLibraryCount;++k) {
        const SpriteLibrary *const library=&h->loadedLibraries->items[k];
        r->imageLibraries[k].pixels=library->pixels;
        r->imageLibraries[k].pixelBytes=library->pixelBytes;
        r->imageLibraries[k].imageCount=library->imageCount;
        memcpy(r->imageLibraries[k].name,library->name,sizeof library->name);
    }
    return 1;
}



static void DrawCityFootprint(void *data)
{
    WindowsMissionRuntime *const r=data;
    /* Preflight below admits only the currently bound tool0 domain. */
    if(r->ghostSkipped) return;
    (void)CityBuildingGhost(&r->buildingGhost);
}
static void DrawCityGridValue(void *data,int32_t x,int32_t y)
{
    WindowsMissionRuntime *const r=data;
    CityDebugDrawGridValue(&r->debugGridDraw,x,y);
}

static int32_t HostReadFile(void *data,int32_t file,void *out,uint32_t bytes)
{
    WindowsMissionRuntime *r=data;
    const int32_t result=WindowsStartupHandleRead(file,out,bytes);
    if(result!=(int32_t)bytes) r->ioFailed=1;
    return result;
}
static int32_t SeekFile(void *data,int32_t file,int32_t offset,int32_t origin)
{(void)data;return WindowsStartupHandleSeek(file,offset,origin);}
static void *Allocate(void *data,uint32_t size)
{(void)data;return malloc(size);}
static void HostRelease(void *data,void *allocation)
{(void)data;free(allocation);}
static void Move(void *out,const void *in,uint32_t bytes)
{memmove(out,in,bytes);}
/* The route samples come from the game's CRT heap, as the save path and the
   empire editor allocate them. */
static void *RouteSamplesNew(void *data,uint32_t size) /* 0x00561A1D */
{return CrtOperatorNew(&((WindowsMissionRuntime *)data)->host->crt.heap,size);}
static void RouteSamplesFree(void *data,void *samples) /* 0x00561A2B */
{CrtFree(&((WindowsMissionRuntime *)data)->host->crt.heap,samples);}
static void SelectMessage(void *data,int32_t group,int32_t id)
{
    WindowsMissionRuntime *r=data;
    TextSelect(&r->host->textSelection,group,id);
}
static void SelectSecondaryMessage(void *data,int32_t group,int32_t id)
{
    WindowsMissionRuntime *r=data;
    TextSelectSecondary(&r->host->textSelection,group,id);
}
static void ReadError(void *data,const char *title,const char *body,int32_t argument)
{
    WindowsMissionRuntime *r=data;
    (void)title;(void)body;(void)argument;r->ioFailed=1;
    OutputDebugStringA("LostTomb: saved scene read failed\n");
}
static void HostCodecError(void *data,const char *message)
{
    WindowsMissionRuntime *r=data;r->ioFailed=1;
    OutputDebugStringA(message);
}
static uint32_t ClockTick(void *data)
{(void)data;return WindowsTickCountMs();}
static int32_t ClockCounter(void *data,int64_t *out)
{LARGE_INTEGER value;(void)data;const int result=QueryPerformanceCounter(&value);if(result)*out=value.QuadPart;return result;}
static int32_t ClockFrequency(void *data,int64_t *out)
{LARGE_INTEGER value;(void)data;const int result=QueryPerformanceFrequency(&value);if(result)*out=value.QuadPart;return result;}

/* Exact logical fields from the pinned tables579788,5C81B0,5797B0,
 *5C7DF8,5C7E20. The gaps between native arrays are deliberately not packed:
 *00425990's post-table trigger is supplied separately from its real address. */
static void Button(ImageButtonRecord *b,int16_t x,int16_t width,int16_t height,
    int16_t trigger,int16_t group,int16_t offset,uint32_t action,uint32_t parameter)
{
    memset(b,0,sizeof(*b));b->x=x;b->width=width;b->height=height;
    b->trigger=trigger;b->imageGroup=group;b->imageOffset=offset;b->enabled=1;
    const uint32_t right=ActionNone,zero=0;
    memcpy(b->leftAction,&action,4);memcpy(b->rightAction,&right,4);
    memcpy(b->primaryParameter,&parameter,4);memcpy(b->secondaryParameter,&zero,4);
}
static void FadeSpeech(void *data,int32_t channel)
{
    WindowsMissionRuntime *r=data;
    SoundStreamFadeContext fade={&r->host->sound.state,
        &r->host->sound.streamOperations,&r->host->sound.ready,
        &r->musicFade,&r->speechFade};
    SoundStreamFadeToStop(&fade,(uint32_t)channel);
}
static CampaignContinueState ContinueState(WindowsMissionRuntime *r)
{
    /* 0x007027A4 is the byte the host keeps as campaignStatus (the
       mission advance clears it, the pick 0x00419090 sets it); the
       continue owner reads its low byte. */
    r->selectedChoice=r->host->campaignStatus;
    const SavedSceneStorage *s=MissionSceneStorage(r->scene);
    CityRecord *p=&s->view.players[*s->view.currentPlayer];
    return (CampaignContinueState){
        .index=&r->host->campaignIndex,.settings=&r->host->settings,
        .currentWindowId=r->window,.transitionMode=&r->transitionMode,
        .redrawRequested=&r->host->graphics.redrawRequested,.selectedChoice=&r->selectedChoice,
        .focusIds={&r->focus[0],&r->focus[1],&r->focus[2],&r->focus[3]},
        .previousCityOverlay=MissionScenePreviousOverlay(r->scene),
        .cityStateWord=&p->cityStateWord,
        .difficulty=&p->difficulty,.maximumDifficulty=r->host->settings.difficulty,
        .specialMusicPlaying=&r->specialMusic};
}
/* The difficulty owner reloads the models of the host and the scene. */
typedef struct DifficultyTarget {
    WindowsStartupHost *host;
    const MissionScene *scene;
} DifficultyTarget;
static void DifficultyBuildings(void *data)
{
    const DifficultyTarget *t=data;
    (void)BuildingModelLoad(&t->host->buildingModelContext);
}
static void DifficultyFigures(void *data)
{
    const DifficultyTarget *t=data;
    (void)FigureModelLoad(&t->host->figureModelContext);
}
static void DifficultyTaxes(void *data)
{
    const DifficultyTarget *t=data;
    (void)TaxSentimentModelLoad(&t->host->taxModelContext);
}
static void DifficultyImages(void *data)
{
    const DifficultyTarget *t=data;
    const SavedSceneStorage *s=MissionSceneStorage(t->scene);
    SceneEnemyAssets assets={&t->host->spriteLibraries,
        &s->view.metadata->enemyKind, /* 0x004BC721 reads 0x007848FC */
        &t->host->enemyModels,&t->host->figureModels};
    SceneInitializeEnemyProperties(&assets);
}
static int32_t Adjust(void *data,int32_t value,int32_t percent)
{(void)data;return AdjustByPercentage(value,percent);}
void WindowsAdjustDifficulty(WindowsStartupHost *host,
    const MissionScene *scene,uint8_t window,uint32_t parameter)
{
    DifficultyTarget t={host,scene};
    const SavedSceneStorage *s=MissionSceneStorage(scene);
    CityRecord *p=&s->view.players[*s->view.currentPlayer];
    int32_t value=s->view.metadata->initialFunds;
    const MapSelectionOperations ops={.userData=&t,
        .refreshDifficultyA=DifficultyBuildings,.refreshDifficultyB=DifficultyFigures,
        .refreshDifficultyC=DifficultyTaxes,.reloadMapAssets=DifficultyImages,.adjustValue=Adjust};
    MapSelectionAdjustDifficulty((int32_t)parameter,&host->settings.difficulty,
        window,value,MissionSceneProgram(scene)->difficultyPercentages,
        &p->treasury,&host->graphics.redrawRequested,&ops);
}
static void ContinueStoreRecords(void *data)
{
    const WindowsMissionRuntime *r=data;
    if(r->campaignHooks.storeMissionRecords!=NULL)
        r->campaignHooks.storeMissionRecords(r->campaignHooks.userData);
}
static void ContinueBeginBriefing(void *data)
{
    const WindowsMissionRuntime *r=data;
    if(r->campaignHooks.beginBriefing!=NULL)
        r->campaignHooks.beginBriefing(r->campaignHooks.userData);
}
/* The native reads past the campaign table on a bad link; report it once. */
static void CampaignSelectionFailure(void *data,uint32_t origin)
{
    static int32_t reported;
    char line[96];
    (void)data;
    if(reported!=0) return;
    reported=1;
    (void)snprintf(line,sizeof line,"LostTomb: campaign link out of range at 0x%08X\n",
        (unsigned)origin);
    WindowsDiagnosticLog(line);
}
static void DispatchButton(void *data,uint32_t action)
{
    WindowsMissionRuntime *r=data;
    const uint32_t parameter=r->input.primaryParameter;
    if(action==ActionCampaignContinue) {
        CampaignContinueState state=ContinueState(r);
        const CampaignContinueOperations ops={.userData=r,
            .storeMissionRecords=ContinueStoreRecords,
            .beginBriefing=ContinueBeginBriefing,.fadeMusic=FadeSpeech,
            .selectionFailure=CampaignSelectionFailure};
        CampaignContinue(&state,&ops);
    } else if(action==ActionCampaignBriefingBack) {
        CampaignContinueState state=ContinueState(r);
        CampaignBriefingBack(&state);
    } else if(action==ActionAdjustDifficulty) {
        WindowsAdjustDifficulty(r->host,r->scene,*r->window,parameter);
    } else if(action==ActionMessageScroll) {
        if(parameter==0 && r->briefing->scrollPosition>0) --r->briefing->scrollPosition;
        else if(parameter==1 && r->briefing->scrollPosition<r->briefing->scrollMaximum) ++r->briefing->scrollPosition;
        RichTextResetLinks(&r->renderer.text);r->briefing->scrollDrag=0;
        r->host->graphics.redrawRequested=2;
    }
    /* Every table's right callback0051F780 is the proven empty native RET. */
}
static int32_t HandleButtons(void *data,int32_t x,int32_t y,
    enum BriefingButtonTable table,int32_t count)
{
    WindowsMissionRuntime *r=data;
    ImageButtonRecord *buttons=table==BriefingAcceptButton?r->accept:
        table==BriefingDifficultyButtons?r->difficulty:r->back;
    const int16_t after=table==BriefingAcceptButton?31:
        table==BriefingDifficultyButtons?4:288;
    return ImageButtonsHandleMouse(x,y,buttons,count,after,&r->input);
}
static uint8_t HasChoices(void *data)
{
    WindowsMissionRuntime *r=data;
    return r->draw.campaignHasChoices(r->draw.userData);
}
static void CreateCityHosts(WindowsMissionRuntime *r);
static void BindCityOwners(void *user)
{
    WindowsMissionRuntime *const r=user;
    if(!r->simulationChecked) CreateCityHosts(r);
}

static void MapReady(void *user)
{
    WindowsMissionRuntime *const r=user;
    WindowsSimulationMapReady(r->simulation);
    WindowsCityConstructionMapReady(r->construction);
}

static void HandleScroll(void *data)
{
    WindowsMissionRuntime *r=data;BriefingState *b=r->briefing;
    r->up[0].enabled=b->scrollUpEnabled;r->down[0].enabled=b->scrollDownEnabled;
    if(ImageButtonsHandleMouse(b->panelX+560,b->panelY+168,r->up,1,39,&r->input)!=0) return;
    if(ImageButtonsHandleMouse(b->panelX+560,b->panelY+382,r->down,1,18,&r->input)!=0) return;
    RichTextScrollbarState scroll={r->input.cursorX,r->input.cursorY,r->input.leftDown,
        b->textX,b->textY,b->textWidthBlocks,b->textHeightBlocks,b->scrollMaximum,
        b->scrollPosition,0,0,0};
    if(RichTextHandleScrollbar(&scroll,&r->renderer.text)!=0) {
        b->scrollPosition=scroll.scrollPosition;b->scrollDrag=scroll.dragging;
        r->scrollDragPosition=scroll.dragPosition;
        r->host->graphics.redrawRequested=scroll.redrawRequested;
    }
}

WindowsMissionRuntime *WindowsMissionRuntimeCreate(
    WindowsStartupHost *host,BriefingState *briefing,uint8_t *window)
{
    WindowsMissionRuntime *r=calloc(1,sizeof(*r));if(r==NULL) return NULL;
    r->host=host;r->briefing=briefing;r->window=window;
    r->program=MissionSceneProgramCreate(&host->campaignIndex,
        (const uint32_t (*)[6])(const void *)host->tradeRecommendations);
    r->imageCount=(int32_t)host->loadedLibraries->nextImage;
    r->routeImages=calloc((size_t)r->imageCount,sizeof(*r->routeImages));
    if(r->program==NULL || r->routeImages==NULL) {WindowsMissionRuntimeDestroy(r);return NULL;}
    for(int32_t i=0;i<r->imageCount;++i) {
        r->routeImages[i].width=host->spriteImages[i].width;
        r->routeImages[i].height=host->spriteImages[i].height;
    }
    /* The file-path scratch, the media root and the directory reset are single
       native globals; the host owns them, so the runtime borrows. */
    r->customMapFiles=(FileExistsMediaFallbackContext){
        &host->fileSize,&host->mediaRoot,&host->directoryReset};
    r->customMapExists=(MapFileExistsContext){&host->filePath,
        &r->customMapFiles,"map"};
    r->fileOperations=(FileReadPartOperations){SeekFile,HostReadFile};
    r->files=(FileReadPartContext){&host->fileSize,&r->fileOperations,r,
        &host->mediaRoot,&host->directoryReset,&host->textSelection,
        host->mediaRootPath};
    MissionSceneInputs inputs={.program=MissionSceneProgramData(r->program),
        .settings=&host->settings,.editorFlag=(const int32_t *)(const void *)&host->editorActive,
        .scrollRequested=&host->cityScrollRequested,.briefing=briefing,.windowId=window,.gamePaused=&r->gamePaused,
        .randomSeed1=&host->windowStartup.randomGenerator.seed1, /* 0x00D3B384 */
        .randomSeed2=&host->windowStartup.randomGenerator.seed2, /* 0x00D3B380 */
        .redrawRequested=&host->graphics.redrawRequested,.text=&host->textCatalog,
        .packageFiles=&r->files,.buildingModels=&host->buildingModelContext,
        .figureModels=&host->figureModelContext,.taxModel=&host->taxModelContext,
        .libraries=&host->spriteLibraries,
        .groups=(const SpriteGroupRecord *)(const void *)host->spriteTags,
        .images=host->spriteImages,
        .imageCount=(const int32_t *)(const void *)&host->loadedLibraries->nextImage,.clockUserData=r,
        .getTime=ClockTick,.getTick=ClockTick,.queryCounter=ClockCounter,.queryFrequency=ClockFrequency,
        .randomSeed=GetTickCount(),.screenWidth=host->graphics.renderWidth,
        .customMapExists=&r->customMapExists};
    inputs.reader.io=(ChunkIoContext){.readRaw=HostReadFile,.allocate=Allocate,.free=HostRelease,
        .move=Move,.setMessage=SelectMessage,
        .setSecondaryMessage=SelectSecondaryMessage,.showError=ReadError,.userData=r,
        .messageBody=&host->textSelection.current,.messageTitle=&host->textSelection.current};
    if(host->crt.processHeap!=NULL) {
        inputs.reader.routeUserData=r;
        inputs.reader.routeAllocate=RouteSamplesNew;
        inputs.reader.routeFree=RouteSamplesFree;
    }
    inputs.reader.compressed=(CompressedChunkState){.explodeTables=&pkExplodeTables,
        .crcTable=compressionCrcTable,.reportError=HostCodecError,.errorUserData=r};
    inputs.reader.routeImages=r->routeImages;inputs.reader.routeImageCount=r->imageCount;
    r->scene=MissionSceneCreate(&inputs);
    if(r->scene==NULL) {WindowsMissionRuntimeDestroy(r);return NULL;}
    /* Diagnostics read the saved chunks and the pause byte by native address. */
    WindowsNativeCellsBindStorage(MissionSceneStorage(r->scene));
    WindowsNativeCellRegister(0x00E38E60u,&r->gamePaused,1,"runtime.gamePaused");
    WindowsNativeCellRegister(0x00604950u,MissionSceneRandom(r->scene),4,"scene.crtRandom");
    /* The game generator 0x004CDD60: seeds, draw pool and its index. */
    WindowsNativeCellRegister(0x00D3B364u,&r->host->windowStartup.randomGenerator,
        sizeof r->host->windowStartup.randomGenerator,"host.gameRandom");
    WindowsNativeCellRegister(0x00D3B1C8u,r->host->gameRandomPool,
        sizeof r->host->gameRandomPool,"host.gameRandomPool");
    WindowsNativeCellRegister(0x00D3B1C4u,&r->host->gameRandomPoolIndex,4,
        "host.gameRandomPoolIndex");
    /* The unsaved road network grids 0x0046FA40 clears: region and shade. */
    WindowsNativeCellRegister(0x00A76AECu,MissionSceneRoadRegions(r->scene),
        RoadGridTiles,"scene.roadRegions");
    WindowsNativeCellRegister(0x00A69FDCu,MissionSceneRoadShades(r->scene),
        RoadGridTiles,"scene.roadShades");
    /* 0x00414BD0 resizes the city view and the external-image cell. */
    WindowsDisplayModeBindMission(MissionSceneCityView(r->scene),
        &r->externalPixels);
    /* Flood list records come from the game's CRT heap (operator new
     * 0x00561A1D, delete 0x00561A2B) before the first load builds them. */
    if(host->crt.processHeap!=NULL) MissionSceneFloodLists(r->scene)->heap=&host->crt.heap;
    MissionSceneBindBriefingHint(r->scene,&r->hint,&host->textSelection);
    MissionSceneBindOwnersHook(r->scene,r,BindCityOwners);
    MissionSceneBindMapReadyHook(r->scene,r,MapReady);
    CampaignMissionBindEntry(MissionSceneEntry(r->scene),&r->draw);
    {
        /* 0x0041A180 loads 0x00E37078 with 0x007027B4 as the previous game
           left them; carry the host's copies into this scene. */
        uint8_t *const replay=WindowsMissionRuntimeReplayCell(r);
        char *const name=WindowsMissionRuntimeMapNameCell(r);
        if(replay!=NULL) *replay=host->gameIsReplay;
        MissionSceneMissionRecords(r->scene)->finished=host->missionFinished;
        *MissionSceneSpecialPositions(r->scene)=host->specialPositions;
        if(name!=NULL) {
            if(host->scenarioName[0]!='\0') (void)strncpy_s(name,64,host->scenarioName,_TRUNCATE);
            else (void)strncpy_s(name,64,"Nubt",_TRUNCATE);
            MissionSceneEntry(r->scene)->scenarioName=name;
        }
    }
    WindowsStartupHostBindBriefingRenderer(&r->renderer,host,briefing,
        (const uint32_t *)(const void *)&host->settings.isCustomScenario,&r->hint,
        (const uint8_t *)host->mediaRootPath,&r->draw);
    Button(r->accept,0,27,27,4,461,0,ActionCampaignContinue,1);
    Button(&r->difficulty[0],0,17,17,4,481,0,ActionAdjustDifficulty,0);
    Button(&r->difficulty[1],17,17,17,4,285,0,ActionAdjustDifficulty,1);
    Button(r->back,0,31,20,4,359,8,ActionCampaignBriefingBack,0);
    Button(r->up,0,39,26,6,365,8,ActionMessageScroll,0);
    Button(r->down,0,39,26,6,365,12,ActionMessageScroll,1);
    r->input.userData=r;r->input.dispatch=DispatchButton;
    return r;
}
void WindowsMissionRuntimeDestroy(WindowsMissionRuntime *r)
{
    if(r==NULL) return;
    {
        const uint8_t *const replay=WindowsMissionRuntimeReplayCell(r);
        const char *const name=WindowsMissionRuntimeMapNameCell(r);
        if(replay!=NULL) r->host->gameIsReplay=*replay;
        if(r->scene!=NULL) {
            r->host->missionFinished=MissionSceneMissionRecords(r->scene)->finished;
            r->host->specialPositions=*MissionSceneSpecialPositions(r->scene);
        }
        if(name!=NULL) (void)strncpy_s(r->host->scenarioName,sizeof r->host->scenarioName,name,_TRUNCATE);
    }
    WindowsCheatsBindCity(NULL);
    WindowsCityKeysBind(r->host,NULL);
    WindowsDisplayModeReleaseMission(&r->externalPixels);
    /* The city UI outlives the mission; drop the repaint owner with the context
       it draws from. */
    WindowsCityUiBindCityRender(r->host,NULL,NULL);
    /* Glyphs and inline images take the menu sprite path again once the
       image draw of this runtime is gone. */
    if(r->host->gameImageDraw==&r->imageDraw) r->host->gameImageDraw=NULL;
    WindowsCustomScenarioDestroy(r->custom);
    WindowsCityConstructionDestroy(r->construction);
    WindowsAdvisorsDestroy(r->advisors);
    WindowsSimulationDestroy(r->simulation);
    /* The saved chunks die with the scene: a later native-address lookup
       (the next mission's tick cells, a diagnostic read between missions)
       must not reach the freed storage. */
    if(r->scene!=NULL) WindowsNativeCellsUnbindStorage(MissionSceneStorage(r->scene));
    MissionSceneDestroy(r->scene);MissionSceneProgramDestroy(r->program);
    free(r->imagePixels);free(r->imageGroupFirst);
    free(r->spriteOffsetX);free(r->spriteOffsetY);
    free(r->routeImages);free(r);
}
const MissionScene *WindowsMissionRuntimeScene(const WindowsMissionRuntime *r)
{return r->scene;}

ImageDrawContext *WindowsMissionRuntimeImageDraw(WindowsMissionRuntime *r)
{return &r->imageDraw;}

void WindowsMissionRuntimeBriefing(WindowsMissionRuntime *r,
    int32_t mouseX,int32_t mouseY,uint8_t leftPressed,uint8_t rightPressed,uint8_t leftDown)
{
    BriefingState *b=r->briefing;WindowsStartupHost *h=r->host;
    b->originX=(h->graphics.renderWidth-640)/2;b->originY=(h->graphics.renderHeight-480)/2;
    b->windowWidth=h->graphics.renderWidth;b->windowHeight=h->graphics.renderHeight;
    b->currentWindowId=*r->window;b->redrawRequested=h->graphics.redrawRequested;
    b->difficulty=h->settings.difficulty;
    /* 0041A180 loads the full mission before reading any scenario goal. The
     * draw controller owns the started test, so populate its goal snapshot
     * after invoking exactly that same bound load on the first frame. */
    if(b->started==0) {
        b->started=1;r->draw.loadSelectedMission(r->draw.loadUserData);
        r->imageCount=(int32_t)h->loadedLibraries->nextImage;
        b->currentWindowId=*r->window;
        b->redrawRequested=h->graphics.redrawRequested;
        if(b->currentWindowId==WindowCity) return;
    }
    if(r->ioFailed || MissionSceneStatus(r->scene)<0) {
        /* One report: a briefing that cannot load leaves the screen frozen. */
        if(r->briefingLoadReported==0) {
            char line[160];r->briefingLoadReported=1;
            const SavedSceneStorage *const saved=MissionSceneStorage(r->scene);
            (void)snprintf(line,sizeof(line),
                "LostTomb: briefing load failed io %u scene status %d (custom %d mission %d player %d)\n",
                (unsigned)r->ioFailed,(int)MissionSceneStatus(r->scene),
                (int)h->settings.isCustomScenario,(int)h->settings.missionId,
                saved!=NULL&&saved->view.currentPlayer!=NULL?(int)*saved->view.currentPlayer:-99);
            WindowsDiagnosticLog(line);
        }
        return;
    }
    const ScenarioMetadata *m=MissionSceneStorage(r->scene)->view.metadata;
    BriefingScenario goals;
    goals.populationEnabled=m->populationGoalEnabled;goals.population=m->populationGoal;
    goals.houses=m->houseGoal;goals.housesLevel=m->houseLevel;
    memcpy(goals.ratingValues,m->ratingGoals,sizeof goals.ratingValues);
    memcpy(goals.ratingEnabled,m->ratingGoalEnabled,sizeof goals.ratingEnabled);
    BriefingDraw(b,&goals,&r->draw);
    if(r->briefingDrawReported==0) {
        r->briefingDrawReported=1;
        WindowsDiagnosticLog("LostTomb: briefing drawn\n");
    }
    r->input.cursorX=mouseX;r->input.cursorY=mouseY;r->input.leftPressed=leftPressed;
    r->input.rightPressed=rightPressed;r->input.leftDown=leftDown;
    const BriefingWindowInputOperations input={r,HandleButtons,HasChoices,HandleScroll};
    BriefingWindowInput(*r->window,b->panelX,b->panelY,&input);
    /* 0x004D75D0 draws the start briefing 0x35 and the mission review 0x3B
       alike; only the start has the back button. */
    if(*r->window!=WindowMissionBriefing&&*r->window!=WindowMissionBriefingAlt) return;
    WindowsStartupHostDrawImageButtons(h,b->panelX+564,b->panelY+410,r->accept,1);
    WindowsStartupHostDrawImageButtons(h,b->panelX+110,b->panelY+416,r->difficulty,2);
    if(*r->window==WindowMissionBriefing&&HasChoices(r)) WindowsStartupHostDrawImageButtons(h,b->panelX+10,b->panelY+412,r->back,1);
    if(b->scrollMaximum>0) {
        WindowsStartupHostDrawImageButtons(h,b->panelX+554,b->panelY+168,r->up,1);
        WindowsStartupHostDrawImageButtons(h,b->panelX+554,b->panelY+382,r->down,1);
        int32_t percent=b->scrollPosition<1?0:b->scrollPosition>=b->scrollMaximum?100:
            ScaleValueToPercent(b->scrollPosition,b->scrollMaximum).value;
        int32_t offset=AdjustByPercentage(b->textHeightBlocks*16-77,percent);
        if(b->scrollDrag!=0) offset=r->scrollDragPosition;
        r->draw.drawBackground(r->draw.userData,284,39,
            b->textX+b->textWidthBlocks*16+6,b->textY+26+offset);
    }
}

WindowsMissionMusicCells WindowsMissionRuntimeMusicCells(
    WindowsMissionRuntime *r)
{
    return (WindowsMissionMusicCells){&r->musicFade,&r->speechFade,
        &r->specialMusic};
}

void WindowsMissionRuntimeBindCampaignHooks(WindowsMissionRuntime *r,
    const WindowsMissionCampaignHooks *hooks)
{
    r->campaignHooks=*hooks;
}

/* Mouse hit 0x004CF620 against the cursor of this frame. */
static int32_t ChoiceMouseInside(void *data,int32_t x,int32_t y,int32_t width,int32_t height)
{
    const WindowsMissionRuntime *r=data;
    return MouseInsideRect(r->input.cursorX,r->input.cursorY,x,y,width,height);
}
static void ChoiceDrawSprite(void *data,int32_t image,int32_t x,int32_t y)
{
    const WindowsMissionRuntime *r=data;
    WindowsStartupHostDrawImage(r->host,image,x,y);
}
/* 0x004CCBB0 through the briefing's language draw. */
static void ChoiceDrawLanguage(void *data,int32_t group,int32_t entry,int32_t x,int32_t y,
    int32_t font,int32_t color)
{
    const WindowsMissionRuntime *r=data;
    (void)r->draw.drawLanguage(r->draw.userData,group,entry,x,y,font,color);
}
/* 0x004CCFD0 over the briefing's word metrics and the 200-byte line buffer
   0x00E3439C that follows the 256- and 100-byte text buffers. */
static void ChoiceDrawLanguageMultiline(void *data,int32_t group,int32_t entry,
    int32_t x,int32_t y,int32_t width,int32_t font,int32_t color)
{
    WindowsMissionRuntime *r=data;
    WindowsStartupHost *const h=r->host;
    const BitmapFont *const f=WindowsStartupHostNativeFont(h,font);
    if(f==NULL||f->firstImage==0) return;
    /* The native passes the font cell's first glyph image (0x00F56F8C), not
       the tag; the word metrics measure against the loaded images. */
    r->renderer.text.images=h->spriteImages;
    r->renderer.text.imageCount=h->loadedLibraries->nextImage;
    const BitmapWrappedNativeContext drawing={f,&h->textInput.drawing,
        &r->renderer.text,(uint8_t *)(void *)(h->bitmapTextBuffers+256+100),
        &r->renderer.text.maximumLineWidth};
    const BitmapTextCatalogWrappedNativeContext catalog={&h->textSelection,
        &drawing,&h->textSelection.current};
    BitmapTextDrawCatalogWrappedNative(&catalog,group,entry,x,y,width,
        (int32_t)f->firstImage,(uint16_t)color);
}
/* 0x0047D350, the fanfare request of the pick, returns at once. */
static void ChoiceFanfare(void *data,const char *path,uint32_t one,uint32_t zero)
{(void)data;(void)path;(void)one;(void)zero;}

void WindowsMissionRuntimeMissionChoice(WindowsMissionRuntime *r,
    int32_t mouseX,int32_t mouseY,uint8_t leftPressed,uint8_t leftReleased,uint8_t leftDown)
{
    enum {
        ChoiceBackgroundGroup=12,   /* 0x00F55C14 */
        ChoiceLinkGroup=13,         /* 0x00F55C1C */
        ChoiceMarkerGroup=20,       /* 0x00F55C54 */
        ChoiceTextFont=640,         /* 0x00F56FB4 */
        ChoiceDescriptionFont=635   /* 0x00F56F8C */
    };
    WindowsStartupHost *const h=r->host;
    BriefingState *const b=r->briefing;
    const int32_t originX=(h->graphics.renderWidth-640)/2;  /* 0x00E38DA8 */
    const int32_t originY=(h->graphics.renderHeight-480)/2; /* 0x00E38DA4 */
    r->input.cursorX=mouseX;r->input.cursorY=mouseY;r->input.leftPressed=leftPressed;
    r->input.rightPressed=0;r->input.leftDown=leftDown;
    MissionChoiceRenderState state={.index=&h->campaignIndex,.settings=&h->settings,
        .selectedChoice=h->campaignStatus,.originX=originX,.originY=originY,
        .screenWidth=h->graphics.renderWidth,.screenHeight=h->graphics.renderHeight,
        .choiceBackgroundImage=(int32_t)h->spriteTags[ChoiceBackgroundGroup].imageIndex,
        .choiceLinkImageBase=(int32_t)h->spriteTags[ChoiceLinkGroup].imageIndex,
        .markerImageBase=(int32_t)h->spriteTags[ChoiceMarkerGroup].imageIndex,
        .largeFont=ChoiceTextFont,.blackFont=ChoiceDescriptionFont,
        .panelX=&b->panelX,.panelY=&b->panelY,                /* 0x006FDCA0/0x006FDC9C */
        .viewX=&r->choiceViewX,.viewY=&r->choiceViewY,
        .viewWidth=&r->choiceViewWidth,.viewHeight=&r->choiceViewHeight};
    const MissionChoiceRenderOperations draw={r,ChoiceMouseInside,ChoiceDrawSprite,
        ChoiceDrawLanguage,ChoiceDrawLanguageMultiline};
    /* Outside a game frame the glyphs take the menu sprite path. */
    ImageDrawContext *const gameDraw=h->gameImageDraw;
    h->gameImageDraw=NULL;
    /* 0x004D71C0: the background on a requested redraw, which it clears. */
    if(h->graphics.redrawRequested!=0) {
        MissionChoiceDraw(&state,&draw);
        h->graphics.redrawRequested=0;
    }
    /* 0x004D75D0: the accept button once a choice is picked, then the markers. */
    if(h->campaignStatus!=0)
        WindowsStartupHostDrawImageButtons(h,b->panelX+580,b->panelY+410,
            r->accept,1);
    MissionChoiceDrawMarkers(&state,&draw);
    h->gameImageDraw=gameDraw;
    /* 0x004D8310: the accept button 0x00579788 (0x00418220), else the pick. */
    if(h->campaignStatus!=0&&
        HandleButtons(r,b->panelX+580,b->panelY+410,BriefingAcceptButton,1)!=0)
        return;
    MissionChoiceInputState pick={.index=&h->campaignIndex,.settings=&h->settings,
        .inputEnabled=leftReleased,.originX=originX,.originY=originY,
        .selectedChoice=&h->campaignStatus,.redrawRequested=&h->graphics.redrawRequested};
    const MissionChoiceInputOperations pickOps={r,ChoiceMouseInside,ChoiceFanfare,
        CampaignSelectionFailure};
    MissionChoiceHandleInput(&pick,&pickOps);
}

static uint32_t NavigationClock(void *data)
{(void)data;return WindowsTimeMs();}

/* Pinned DWORD table 0x005E1C50: windows that suspend the simulation. The
   delay table at 0x005E1DB4 follows its 89 entries. */
static const int32_t tickWindowSuppression[GameTickWindowCount]={
    1,0,0,1,1,1,0,1,0,1,1,1,1,1,1,1,1,1,0,1,1,1,1,1,1,1,1,1,1,0,0,0,0,1,1,0,
    1,1,1,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,
    0,0,1,1,1,1,1,1,1,1,1,1,1,1,0,0,1};
static const int32_t tickSpeedDelays[GameTickSpeedLevelCount]={
    0,20,35,55,80,110,160,240,350,500};

/* Native 4DDCB0 ahead of one simulation tick. The pause E38E60 is the P key
   of the window procedure (0x0041510D); the special-window permission D3A6C4
   applies to windows 12h/23h, which never reach this frame, and stays zero. */
static int32_t SimulationDue(WindowsMissionRuntime *r)
{
    const GameTickGateOperations clock={r,NavigationClock};
    GameTickGateState gate={.lastReadyTick=r->simulationLastTick,
        .gameSpeed=r->host->settings.gameSpeed,.activeWindowId=*r->window,
        .nativeTickPauseFlag=r->gamePaused,
        .windowTickSuppression=tickWindowSuppression,
        .nativeTickBlockerA=(int32_t)r->constructionDragStarted,
        .nativeTickBlockerB=(int32_t)r->host->cityScrollRequested,
        .speedDelayTicks=tickSpeedDelays};
    const int32_t due=GameTickGatePoll(&gate,&clock);
    r->simulationLastTick=gate.lastReadyTick;
    return due!=0;
}

static void DiagnosticCustomMap(WindowsMissionRuntime *r);

/* The native construction, image and simulation owners are globals, so a
   mission that starts with placed buildings rebuilds their tiles while it
   loads. The scene creates the host owners once its views are bound for the
   first load (BindCityOwners); otherwise the first city frame does. */
/* The farm tile context of 0x00488C20. Native globals are live from the
 * start, and the saved-game building tile step (0x00485F70) already draws
 * every farm through 0x00488E60; bind it before the scene loads too. */
static void BindFarmTiles(WindowsMissionRuntime *r)
{
    const WindowsStartupHost *const h=r->host;
    const SavedSceneStorage *const saved=MissionSceneStorage(r->scene);
    const CityViewContext *const view=MissionSceneView(r->scene);
    const SpriteGroupRecord *const groups=
        (const SpriteGroupRecord *)(const void *)h->spriteTags;
    /* Native mission start resets gameTimeDay and gameTimeTick to zero.
     * Their simulation-tick owner is not connected in this runtime yet. */
    r->farmTiles=(FarmTileDrawContext){
        .surface=MissionSceneSurface(r->scene),.draw=&r->imageDraw,
        .meadowFarmImageFirst=(int32_t)groups[ImageGroupMeadowFarm].firstImage,
        .tileHalfWidth=view->state->viewport->tileHalfWidth,
        .tileHalfHeight=view->state->viewport->tileHalfHeight,
        .tileHeight=view->state->viewport->tileHeight,.userData=r,
        .hasWaterAccess=TopFarmHasWaterAccess,
        .sprites=saved->destinations[ChunkBuildingDamage],
        .floodplainFarmImageFirst=(int32_t)groups[ImageGroupFloodplainFarm].firstImage,
        .laborerWorkImageFirst=(int32_t)groups[ImageGroupLaborerSow].firstImage,
        .laborerGrownImageFirst=(int32_t)groups[ImageGroupLaborerTend].firstImage,
        .laborerHarvestImageFirst=(int32_t)groups[ImageGroupLaborerHarvest].firstImage,
        .farmMaxProgress=2000,
        .floodState=(int32_t)MissionSceneFloodState(r->scene),
        .gameDay=(int32_t)r->farmGameDay,.gameTick=r->farmGameTick,
        .locustsCountdown=saved->destinations[ChunkLocustCountdown]!=NULL?
            *(const int32_t *)saved->destinations[ChunkLocustCountdown]:0,
        .reedGathererImageFirst=(int32_t)groups[ImageGroupReedGatherer].firstImage,
        .cattleRanchImageFirst=(int32_t)groups[ImageGroupCattleRanch].firstImage,
        .groups=groups,
        .isOnFloodplain=FarmIsOnFloodplain,
        .isNearWater=TopFarmNearWater};
}

static void CreateCityHosts(WindowsMissionRuntime *r)
{
    const CityViewContext *const view=MissionSceneView(r->scene);
    char flag[8];
    const DWORD n=GetEnvironmentVariableA("LOSTTOMB_SIMULATION",flag,sizeof flag);
    r->simulationChecked=1;
    /* The owners bind the fields of the human player's record. A saved game
       or a custom map from the menu creates them before it is read, while the
       cell 0x00EAAC28 is still 0; every start then selects player 1. */
    if(*MissionSceneStorage(r->scene)->view.currentPlayer==0)
        *MissionSceneStorage(r->scene)->view.currentPlayer=1;
    /* They also copy scene bindings the first load would set only later. */
    if(MissionSceneInitialize(r->scene)->operations==NULL)
        MissionSceneBindInitialize(r->scene);
    r->simulationEnabled=(uint8_t)!(n>0&&n<sizeof flag&&flag[0]=='0');
    r->simulation=WindowsSimulationCreate(r->host,r->scene);
    WindowsSimulationBindAutosave(r->simulation,RuntimeAutosave,r);
    if(r->simulation!=NULL)
    {
        (void)WindowsSimulationBindMessages(r->simulation,&r->host->mediaRoot,&r->host->directoryReset,
            &r->renderer.text);
        BindFarmTiles(r);
        WindowsSimulationBindFarmDraw(r->simulation,&r->farmTiles);
        {
            const WindowsCityConstructionCells cells={.tool=&r->constructionTool,
                .placeOk=&r->constructionPlaceOk,.anchorTile=&r->anchorTile,
                .anchorX=&r->anchorX,.anchorY=&r->anchorY,
                .mapX=&r->mouseTileX,.mapY=&r->mouseTileY,
                .selectionLocked=&r->selectionLocked,
                .dragStarted=&r->constructionDragStarted,
                .startX=&r->constructionStartX,.endX=&r->constructionEndX,
                .startY=&r->constructionStartY,.endY=&r->constructionEndY,
                .ferryState=&r->ferryState,.ferryFirstBuilding=&r->ferryFirstBuilding,
                .editorActive=view->event54SuppressFlood,
                .currentWindow=r->window,.gamePaused=&r->gamePaused};
            r->construction=WindowsCityConstructionCreate(r->host,r->scene,
                r->simulation,&cells);
            WindowsDiagnosticLog(r->construction!=NULL?
                "LostTomb: city construction host bound\n":
                "LostTomb: city construction host unavailable (no message channel)\n");
            const WindowsUnitSelectionCells units=
                WindowsCityConstructionUnitSelection(r->construction);
            WindowsSimulationBindPlayerCells(r->simulation,&r->constructionTool,&units);
        }
    }
    r->advisors=WindowsAdvisorsCreate(r->host,r->scene,r->simulation,r->window);
    WindowsCityConstructionBindPopup(r->construction,
        WindowsAdvisorsPopup(r->advisors));
    WindowsAdvisorsBindRuntimeCells(r->advisors,r->animationFrames.updateDue,
        &r->imageDrawState,&r->imageClip);
    r->simulationTicksPerFrame=0;
    if(GetEnvironmentVariableA("LOSTTOMB_SIMULATION_TICKS_PER_FRAME",flag,sizeof flag)>0) {
        const long ticks=strtol(flag,NULL,10);
        if(ticks>0&&ticks<=10000) r->simulationTicksPerFrame=(int32_t)ticks;
    }
}

/* 0x004D5C30 children: the player directory 0x005169C0, the mission save
   0x004D4E20, the profile path 0x00516A20 and its write 0x0041B8A0. */
static char *AutosaveDirectory(void *user)
{
    WindowsMissionRuntime *const r=user;
    return PlayerDirectoryPath(r->autosaveDirectory,r->host->settings.playerName);
}
static void AutosaveWrite(void *user,const char *path)
{
    (void)WindowsMissionRuntimeSaveFile(user,path);
}
static uint32_t AutosaveProfilePath(void *user)
{
    WindowsMissionRuntime *const r=user;
    return (uint32_t)(uintptr_t)PlayerRecordPath(r->autosaveProfile,
        r->host->settings.playerName);
}
static void AutosaveSaveProfile(void *user,uint32_t path)
{
    WindowsMissionRuntime *const r=user;
    (void)path; /* the host's profile write recomputes the same path 0x00516A20 */
    WindowsStartupHostSaveProfile(r->host);
}
/* Frame 0x004D6B60 runs the autosave dispatch 0x004D5C30 after each tick:
   the first tick of a mission writes autosave.sav, or autosave_replay.sav
   that the replay row 0x00418510 loads when 0x007027B4 is 1. */
static void MissionAutosave(WindowsMissionRuntime *r)
{
    const SavedSceneStorage *const s=MissionSceneStorage(r->scene);
    if(s==NULL||s->view.players==NULL||s->view.currentPlayer==NULL||
       s->view.gameIsReplay==NULL) return;
    CityRecord *const p=&s->view.players[*s->view.currentPlayer];
    const AutosaveDispatchState state={
        .event54SuppressFlood=(const int32_t *)(const void *)
            &r->host->editorActive,                          /* 0x00605A3C */
        .currentPlayerSaveState=(int32_t *)(void *)&p->cityStateWord, /* 0x00EA5F8C */
        .saveStateBlocker=&r->host->settings.autosave,           /* 0x00E38EEC */
        .replaySaveMode=s->view.gameIsReplay,                  /* 0x007027B4 */
        .replaySavePath=r->host->replaySavePath!=NULL?r->host->replaySavePath:
            r->autosaveReplayPath};                              /* 0x00700998 */
    const AutosaveDispatchOperations operations={r,AutosaveDirectory,
        AutosaveWrite,AutosaveProfilePath,AutosaveSaveProfile};
    AutosaveDispatch(&state,&operations);
}

/* With "Compliance Now Possible" chosen in the Popup Messages dialog (bit 3 of
   0x00E38EF0), the message policy 0x004E0F90 sends the request itself through
   0x0044C1A0, the dispatch the overseers use. */
static void BindMessageRequests(WindowsMissionRuntime *r)
{
    enum { PopupComplianceOff = 8 };
    WindowsCityMessages *const messages=
        WindowsSimulationCityMessages(r->simulation);
    const RequestDispatchContext *requests;
    if(messages==NULL||(r->host->settings.messageFilter&PopupComplianceOff)==0) return;
    requests=WindowsAdvisorsRequestDispatch(r->advisors);
    if(requests!=NULL) messages->policy.requests=requests;
}

/* Initialize the shared city owners on the first city frame, then run the
   simulation at the native game speed. LOSTTOMB_SIMULATION=0 disables it;
   LOSTTOMB_SIMULATION_TICKS_PER_FRAME forces ticks for diagnostics. */
static void RunSimulation(WindowsMissionRuntime *r)
{
    char text[160]="";
    uint64_t unbound;
    if(!r->simulationChecked) CreateCityHosts(r);
    if(r->customDiagnosticDone==0) DiagnosticCustomMap(r);
    if(r->simulation==NULL||r->simulationEnabled==0) return;
    const int32_t ticks=r->simulationTicksPerFrame>0?r->simulationTicksPerFrame:
        SimulationDue(r);
    if(ticks==0) return;
    /* Native has one window id, E38DDA; the host mirrors it. A message the
       tick publishes (0x004E0CF0) opens window 5 in the host copy, so take
       that back, as the queue step below does. */
    r->host->currentWindowId=*r->window;
    /* A tick that changes the window (a popup, the victory dialog or video)
       ends this frame's ticks, as one native tick per frame would. */
    for(int32_t i=0;i<ticks&&r->host->currentWindowId==*r->window;++i) {
        BindMessageRequests(r);
        WindowsSimulationTick(r->simulation);
        MissionAutosave(r);
    }
    if(r->host->currentWindowId!=*r->window)*r->window=r->host->currentWindowId;
    unbound=WindowsSimulationUnboundTickSteps(r->simulation)^
        (WindowsSimulationUnboundDaySteps(r->simulation)<<1)^
        WindowsSimulationUnboundCallbacks(r->simulation);
    if(unbound!=r->simulationReported) {
        r->simulationReported=unbound;
        wsprintfA(text,"LostTomb simulation unbound: tick %08lx%08lx day %08lx%08lx callbacks %08lx\r\n",
            (unsigned long)(WindowsSimulationUnboundTickSteps(r->simulation)>>32),
            (unsigned long)WindowsSimulationUnboundTickSteps(r->simulation),
            (unsigned long)(WindowsSimulationUnboundDaySteps(r->simulation)>>32),
            (unsigned long)WindowsSimulationUnboundDaySteps(r->simulation),
            (unsigned long)WindowsSimulationUnboundCallbacks(r->simulation));
        WindowsDiagnosticLog(text);
    }
    {
        /* Optional diagnostic log: date after every tick plus the report above. */
        char path[MAX_PATH],line[96];
        const DWORD n=GetEnvironmentVariableA("LOSTTOMB_SIMULATION_LOG",path,sizeof path);
        if(n>0&&n<sizeof path) {
            int32_t date[4];
            HANDLE file=CreateFileA(path,FILE_APPEND_DATA,FILE_SHARE_READ,NULL,OPEN_ALWAYS,
                FILE_ATTRIBUTE_NORMAL,NULL);
            if(file!=INVALID_HANDLE_VALUE) {
                DWORD written;
                WindowsSimulationDate(r->simulation,date);
                wsprintfA(line,"tick %ld day %ld month %ld year %ld\r\n",(long)date[0],
                    (long)date[1],(long)date[2],(long)date[3]);
                (void)WriteFile(file,line,(DWORD)lstrlenA(line),&written,NULL);
                if(unbound==r->simulationReported&&r->simulationLogged!=unbound) {
                    r->simulationLogged=unbound;
                    (void)WriteFile(file,text,(DWORD)lstrlenA(text),&written,NULL);
                }
                CloseHandle(file);
            }
        }
    }
}

/* 0x004DDDC0 for the windows that draw over the city (the message dialog's
   background case, and the editor sidebar). The renderer context is this
   runtime's, rebuilt by the city branch of the frame below; the dialog windows
   return before that, so they repaint from the context the last city frame
   left. Nothing is drawn until one city frame has built it. */
static void RuntimeRenderCity(void *data)
{
    WindowsMissionRuntime *const r=data;
    if(r==NULL) return;
    (void)RebuildImagePixels(r,0);
    if(!CityRenderBoundForCurrentMode(&r->cityRender)) {
        if(r->renderCityReported==0) {
            r->renderCityReported=1;
            WindowsDiagnosticLog(
                "LostTomb: city repaint 0x004DDDC0 asked for before the city frame bound it\n");
        }
        return;
    }
    CityRenderCurrentView(&r->cityRender);
}

/* The city cells of the -debug keys of 0x004158D4. */
static void CheatCityGodEffect(void *data,int32_t god,int32_t unused,int32_t forced)
{
    (void)unused;
    (void)WindowsSimulationGodEffect(((WindowsMissionRuntime *)data)->simulation,
        god,forced);
}
static int CheatCityHippoStomp(void *data)
{
    WindowsMissionRuntime *const r=data;
    return WindowsSimulationHippoStomp(r->simulation,r->window,
        &r->mouseTileX,&r->mouseTileY);
}
static int CheatCityAncientAstronauts(void *data)
{
    return WindowsSimulationAncientAstronauts(
        ((WindowsMissionRuntime *)data)->simulation);
}
static int CheatCityMockAttack(void *data,int which)
{
    return WindowsSimulationMockAttack(
        ((WindowsMissionRuntime *)data)->simulation,which);
}
static void CheatCityRefreshBuildMenu(void *data) /* 0x00404350, 0x004051A0 */
{
    BuildMenuContext *const menu=
        MissionSceneBuildMenuLive(((WindowsMissionRuntime *)data)->scene);
    BuildMenuUpdate(menu);
    SidebarUpdateBuildButtons(menu);
}

void WindowsMissionRuntimeDiagnosticBuildMenu(WindowsMissionRuntime *r)
{
    if(r!=NULL&&r->scene!=NULL) CheatCityRefreshBuildMenu(r);
}

/* Diagnostics: send the goods of request event EVENT as the dispatch
   button does (0x0044C1A0). */
int WindowsMissionRuntimeDiagnosticDispatch(WindowsMissionRuntime *r,int32_t event)
{
    const RequestDispatchContext *c;
    if(r==NULL||r->scene==NULL||r->advisors==NULL) return 0;
    c=WindowsAdvisorsRequestDispatch(r->advisors);
    if(c==NULL) return 0;
    ScenarioRequestDispatch(c,event);
    return 1;
}

static void MusicSetVolume(void *data,int32_t volume) /* 0x0055F38D */
{
    WindowsStartupHost *const h=data;
    DigitalSoundSetMusicVolume(&h->sound.state,volume,
        &h->sound.streamOperations);
}
static void MusicPlay(void *data,const char *path,int32_t channel,int32_t loops) /* 0x0055F449 */
{
    WindowsStartupHost *const h=data;
    (void)DigitalSoundStreamPlay(&h->sound.state,path,(uint32_t)channel,
        (uint32_t)loops,&h->sound.streamOperations);
}
static uint32_t MusicMilliseconds(void *data) /* timeGetTime */
{
    (void)data;
    return WindowsTimeMs();
}

/* Frame 0x004D6B60 from 0x004D6EE0: with at most 15 enemies and 4 boats
   out the battle music 0x00E92BF0 ends with a music fade, and when the
   music stream is idle and 0x00F55B94 blocks nothing the city window runs
   the music manager 0x00539820 at 0x004D6F26 for the mission 0x00E38EA8,
   the current player's population, the music switch 0x00E38E64 and the
   music volume 0x00E38EC8. A larger attack starts the battle track on the
   music stream once. The frame's tail then steps the music fade. */
static void MissionMusicFrame(WindowsMissionRuntime *r,uint8_t window)
{
    WindowsStartupHost *const h=r->host;
    const SavedSceneStorage *const saved=MissionSceneStorage(r->scene);
    uint32_t *delayMs=NULL;
    MusicManager *const music=WindowsGameInputMusic(h->gameInput,&delayMs);
    if(music==NULL) return;
    const CityRecord *const player=
        &saved->view.players[*saved->view.currentPlayer];
    const CityRecord *const framePlayer=
        player;
    if(framePlayer->enemiesInCity<=15&&framePlayer->boatsOut<=4) {
        if(music->battleActive==1) {
            r->musicFade=1;
            music->battleActive=0;
        }
        if(DigitalSoundStreamIsPlaying(&h->sound.state,0,
                &h->sound.streamOperations)==0&&r->specialMusic==0&&
                window==WindowCity) {
            MusicUpdateState update={.manager=music,
                .random=MissionSceneRandom(r->scene),
                .soundReady=h->sound.ready,
                .windowActive=h->settings.soundMusicEnabled,
                .categoryIndex=h->settings.missionId,
                .population=player->population,
                .volume=h->settings.soundMusicVolume,.delayMs=delayMs,
                .userData=h,.setVolume=MusicSetVolume,.playStream=MusicPlay,
                .milliseconds=MusicMilliseconds};
            MusicManagerUpdate(&update);
        }
    } else if(h->sound.ready!=0&&music->battleActive==0&&
            h->settings.soundMusicEnabled!=0) {
        (void)DigitalSoundStreamPlay(&h->sound.state,
            "audio\\music\\battle.mp3",0,0,&h->sound.streamOperations); /* 0x005E1DE0 */
        music->battleActive=1;
    }
    if(r->musicFade!=0) {
        const SoundStreamFadeContext fade={&h->sound.state,
            &h->sound.streamOperations,&h->sound.ready,&r->musicFade,&r->speechFade};
        SoundStreamFadeDown(&fade,0);
    }
}

void WindowsMissionRuntimeBindMessageBox(WindowsMissionRuntime *r,
    MessageBoxModalState *state,const MessageBoxModalOperations *operations)
{
    if(r!=NULL) WindowsAdvisorsBindMessageBox(r->advisors,state,operations);
}
void WindowsMissionRuntimeBindMessageVideo(WindowsMissionRuntime *r,
    SmackerWindowVideoState *video,const SmackerWindowVideoStopOperations *stop,
    int32_t (*start)(void *,const char *,int32_t,int32_t,int32_t,int32_t),void *startUser)
{
    if(r!=NULL) WindowsAdvisorsBindMessageVideo(r->advisors,video,stop,start,startUser);
}
const int32_t *WindowsMissionRuntimeMessageVideo(WindowsMissionRuntime *r)
{
    WindowsCityMessages *const m=r!=NULL&&r->simulation!=NULL?
        WindowsSimulationCityMessages(r->simulation):NULL;
    return m!=NULL?(const int32_t *)(const void *)&m->dialogVisible:NULL;
}
int32_t WindowsMissionRuntimeMessageVideoInput(WindowsMissionRuntime *r,
    int32_t mouseX,int32_t mouseY)
{
    return r!=NULL?WindowsAdvisorsMessageVideoInput(r->advisors,mouseX,mouseY):0;
}
int32_t WindowsMissionRuntimeGameFrame(
    WindowsMissionRuntime *r,int32_t mouseX,int32_t mouseY,
    uint8_t leftDown,uint8_t rightWentDown)
{
    WindowsStartupHost *const h=r->host;
    const uint8_t entryWindow=*r->window;
    const SavedSceneStorage *const saved=MissionSceneStorage(r->scene);
    const CityViewContext *const view=MissionSceneView(r->scene);
    uint8_t *surface;
    int32_t pitch;
    r->diagnosticFrameStatus=-1;
    if(r->ioFailed || MissionSceneStatus(r->scene)<0) return 0;
    /* The camera bounds read the live 0x006FDC50 that Alt+D toggles. */
    MissionSceneCityView(r->scene)->debugExtraCameraBoundsEnabled=
        *MissionSceneExtraCameraBounds(r->scene);
    if(h->gameInput==NULL) return 0;
    r->cheatCity=(WindowsCheatCity){.userData=r,
        .allowAll=MissionSceneCheatAllowAll(r->scene),
        .godEffect=CheatCityGodEffect,.refreshBuildMenu=CheatCityRefreshBuildMenu,
        .hippoStomp=CheatCityHippoStomp,.ancientAstronauts=CheatCityAncientAstronauts,
        .mockAttack=CheatCityMockAttack};
    WindowsCheatsBindCity(&r->cheatCity);
    {
        const WindowsCityKeyCity keys={r->scene,r->simulation,r->advisors,
            r->window,&r->gamePaused,r->construction,
            &r->selectionLocked,&r->alternateOverlay};
        WindowsCityKeysBind(h,&keys);
    }
    WindowsAdvisorsBindVictoryCheated(r->advisors,&r->victoryCheated);
    /* Frame 0x004D6B60 updates the city sound records 0x0041D560 at 0x004D6CEB, then
       tries the random tile sound 0x0053ACF0 on the city window. */
    SoundCityPlay(missionSceneSoundRecords(r->scene),
        (int32_t)h->gameInput->mouse.currentTime,
        (int32_t *)(void *)MissionSceneSoundTick(r->scene),&r->citySoundId);
    MissionMusicFrame(r,entryWindow);
    if(entryWindow==WindowCity) WindowsSimulationAmbientFrame(r->simulation,&r->mouseHit);
    WindowsSimulationAmbientStream(r->simulation,entryWindow,r->ambientScores,
        &r->ambientTotal);
    /* 0x0040F2C0 reads 0x00605A0C on every animated building. */
    r->animationOffset.cheatAllowAll=*r->cheatCity.allowAll;
    r->diagnosticFrameStatus=-2;
    if(RebuildImagePixels(r,1)==0) return 0;
    r->diagnosticFrameStatus=-3;
    if(WindowsStartupHostBeginGameFrame(h,&surface,&pitch)==0) return 0;
    r->diagnosticFrameStatus=-4;
    r->imageClip.clipXMin=0;r->imageClip.clipYMin=0;
    r->imageClip.clipXMax=h->graphics.renderWidth;
    r->imageClip.clipYMax=h->graphics.renderHeight;
    r->imageClip.windowWidth=h->graphics.renderWidth;
    r->imageDraw=(ImageDrawContext){
        .images=h->spriteImages,.imagePixels=r->imagePixels,
        .imageCount=&r->imagePixelCount,.libraries=h->loadedLibraries->items,
        .state=&r->imageDrawState,.clip=&r->imageClip,
        .surfacePixels=surface,.pitchBytes=pitch,.tint=&r->tint,
        .solidColor=h->textInput.drawing.color,.screenWidth=&h->graphics.renderWidth,
        .screenHeight=&h->graphics.renderHeight,
        .specialImage=(const int32_t *)(const void *)&h->spriteTags[0].imageIndex+
            ImageGroupEmpireMap*2, /* the world map background 0x00F56DB4 */
        .pixelMode=&h->spritePixels.pixelMode,.windowId=r->window,
        .files=&r->files,.pixelMemory=&h->spritePixels,
        .externalPixels=&r->externalPixels,.bitmapNameScratch=r->bitmapName};
    h->gameImageDraw=&r->imageDraw;
    const CityMessageScenarioReset *const messages=MissionSceneMessages(r->scene);
    WindowsCityMessages *const cityMessages=r->simulation!=NULL?
        WindowsSimulationCityMessages(r->simulation):NULL;
    /* 0x0051F680 enables the go-to-problem button from E951D8, the shared
       special-message flag and problem count, not from E950D4. */
    const WindowsCityUiScene uiScene={saved,view,
        MissionSceneBuildMenu(r->scene),MissionSceneCurrentOverlay(r->scene),
        messages->messagesUsed,cityMessages!=NULL?
            (const int32_t *)(const void *)&cityMessages->specialPresent:messages->countProblem,&r->tint,r->scene,&r->renderer.text,
        WindowsSimulationMinimapDirty(r->simulation),
        &r->selectedWalkerX,&r->selectedWalkerY,&r->gamePaused,
        &r->constructionRoyalTomb,WindowsSimulationUndoReady(r->simulation),
        (int32_t *)(void *)MissionSceneUndo(r->scene)->available};
    /* E92E0C is the actual shared timeGetTime sample already published by
     * the Native mouse-update binding, not a second render clock. The game
     * frame 0x004D6B60 updates the animation slots (0x0040F270) before it
     * dispatches any window, so the advisor pages and the world map see them. */
    AnimationFrameStateUpdate(&r->animationFrames,
        h->gameInput->mouse.currentTime);
    /* Native 4D71C0 draws the window 7 background on a redraw request. */
    const uint8_t redrawAtEntry=h->graphics.redrawRequested;
    /* The sidebar background in begin_frame is 4D71C0's city case; advisor-owned
       windows draw their own background instead (0x50/0x4F only cover part of the page). */
    if(WindowsAdvisorsOwnsWindow(entryWindow)) h->graphics.redrawRequested=0;
    if(WindowsCityUiBeginFrame(h,&r->imageDraw,&uiScene,
        r->window,r->imageGroupFirst)==0) {
        WindowsStartupHostEndGameFrame(h);
        return 0;
    }
    WindowsCityUiBindAdvisorHook(h,WindowsAdvisorsOpen,r->advisors);
    {
        int32_t *panelX,*panelY;
        WindowsAdvisorsPanelCells(r->advisors,&panelX,&panelY);
        WindowsCityUiBindInfoDialogs(h,WindowsAdvisorsPopup(r->advisors),
            WindowsAdvisorsDialogClose(r->advisors),
            WindowsSimulationMessageQueue(r->simulation),panelX,panelY);
    }
    /* 0x0040B590 is the editor's city route and the play-mode world map
       button (the sidebar's top right button). */
    WindowsCityUiBindEditorRoute(h,WindowsAdvisorsEditorRoute(r->advisors));
    if(h->editorActive==1) {
        WindowsCityUiBindEditorPopup(h,WindowsAdvisorsEditorPopup,r->advisors);
        WindowsAdvisorsBindEmpireLoad(r->advisors,
            WindowsCustomScenarioEmpireLoadSlot,r->custom);
        WindowsCityUiBindEmpireLoad(h,WindowsCustomScenarioEmpireLoadSlot,r->custom);
    }
    WindowsCityUiBindCityRender(h,RuntimeRenderCity,r);
    {
        /* File row 0 (0x004023A0) clears these scene cells and reads 0x007027B4. */
        WindowsMenuRestartCells *const cells=WindowsCityUiRestartCells(h);
        if(cells!=NULL) {
            cells->sweepCountdown=saved->destinations[ChunkSweepCountdown];
            cells->frogPlagueCountdown=saved->destinations[ChunkFrogsCountdown];
            cells->pyramidCountdown=saved->destinations[ChunkPyramidSpeedupCountdown];
            cells->hailCountdown=saved->destinations[ChunkHailstormCountdown];
            cells->constructionTool=&r->constructionTool;
            cells->cityOverlay=MissionSceneCurrentOverlay(r->scene);
            cells->previousCityOverlay=MissionScenePreviousOverlay(r->scene);
            cells->entryMode=saved->view.gameIsReplay;
            cells->missionRecords=(MissionRecordsState *)(void *)&saved->missionRecords;
        }
    }
    if(WindowsAdvisorsOwnsWindow(entryWindow)) {
        /* Native window 7 and its labor priority popup 0x2A: advisor background, foreground and input only. */
        h->graphics.redrawRequested=redrawAtEntry;
        const GameTickGateOperations clock={r,NavigationClock};
        const CameraScrollInput scroll={&mouseX,&mouseY,&h->graphics.renderWidth,
            &h->graphics.renderHeight,&h->cityScrollRequested,&h->keyScrollWest,
            &h->keyScrollEast,&h->keyScrollNorth,&h->keyScrollSouth,
            &r->navigationTick,&h->settings.scrollSpeed,&clock};
        const int32_t drawn=WindowsAdvisorsFrame(r->advisors,mouseX,mouseY,&scroll);
        /* 0x004D6B60 draws the top bar 0x0051F0A0(0) and the message count
           after every window, the message dialog (window 5) included. */
        WindowsCityUiDrawTopbar(h);
        WindowsStartupHostEndGameFrame(h);
        r->diagnosticFrameStatus=drawn?1:-11;
        return drawn;
    }
    /* Window 0x55, the cheat prompt: no background (0x004D71C0 default), the
       prompt 0x0041D210 and its input 0x0041D310 over the frozen city. */
    if(entryWindow==WindowCheatInput) {
        const int32_t player=*saved->view.currentPlayer;
        CityRecord *const record=saved->view.players!=NULL&&player>=0&&
            player<SavedPlayerRecords?&saved->view.players[player]:NULL;
        WindowsSimulationNewGameCellsContext gameCells={0};
        WindowsSimulationNewGameCells(r->simulation,&gameCells);
        CheatEventOperations events;
        const int eventsBound=WindowsSimulationCheatOperations(r->simulation,&events);
        const WindowsCheatCells cells={
            .text=WindowsCustomScenarioCheatText(r->custom),
            .forceWin=gameCells.forceWin,
            .victoryCheated=&r->victoryCheated,
            .treasury=record!=NULL?&record->treasury:NULL,
            .playerValue=record!=NULL?&record->cityScoreBase:NULL,
            .warnings=WindowsSimulationCityWarnings(r->simulation),
            .events=eventsBound?&events:NULL};
        const int32_t drawn=WindowsCheatsFrame(h,r->window,&cells);
        WindowsCityUiDrawTopbar(h);
        WindowsStartupHostEndGameFrame(h);
        r->diagnosticFrameStatus=drawn?1:-12;
        return drawn;
    }
    /* Window 0x11, the message list: 0x004E1870 on a redraw, 0x004E1A50 and
       0x004E1E10 over the frozen city. */
    if(entryWindow==WindowMessageList&&WindowsMessageListFrame(h,r->scene,
           r->simulation,r->window,redrawAtEntry)) {
        WindowsCityUiDrawTopbar(h);
        WindowsStartupHostEndGameFrame(h);
        r->diagnosticFrameStatus=1;
        return 1;
    }
    /* 0x004D8310 cases 0x56/0x0b/0x0c: the option windows opened from the
       Options menu rows. They run their own input over the frozen city. */
    if(WindowsCityUiOptionsInput(h,mouseX,mouseY)||
       WindowsCityUiEditorWindowInput(h)) {
        /* The tick gate 0x004DDCB0 also runs here: of these windows the
           0x005E1C50 table lets Game Options (0x56) tick. */
        if(tickWindowSuppression[entryWindow]==0) RunSimulation(r);
        WindowsCityUiDrawForeground(h);
        WindowsStartupHostEndGameFrame(h);
        r->diagnosticFrameStatus=1;
        return 1;
    }
    if(entryWindow==WindowCityOverlayMenu)
        (void)WindowsCityUiOverlayMenuInput(h,mouseX,mouseY);
    if(entryWindow==WindowBuildingInfo) {
        if(!WindowsCityUiEmptyInfoInput(h)) {
            r->diagnosticFrameStatus=-7;WindowsStartupHostEndGameFrame(h);return 0;
        }
    }
    /* 0x004D8310 cases 0x1E/0x49/0x1F/0x20, the unit command windows: the map
       select 0x00405F80, the minimap 0x00406190/0x004061E0 while the sidebar is
       expanded, the camera scroll 0x004CF660/0x004DDDE0; a right click returns
       to the city (the transport/warship command clears its active cell) and
       clears the warnings 0x004E2AB0, a left press runs the target owner. */
    if(entryWindow==WindowLegionCommand||entryWindow==WindowFortLegionCommand||
       entryWindow==WindowTransportCommand||entryWindow==WindowWarshipCommand) {
        CityViewState rendered=*view->state;
        int32_t renderedCameraX=(int32_t)r->groundScan.cameraColumn;
        int32_t renderedCameraY=(int32_t)r->groundScan.cameraRow;
        rendered.cameraX=&renderedCameraX;rendered.cameraY=&renderedCameraY;
        MapSurfaceContext *const mapSurface=MissionSceneSurface(r->scene);
        PyramidPreviewContext preview={.surface=mapSurface,
            .tool=MissionScenePyramidSizeSelector(r->scene),
            .selectedTile=mapSurface->currentTile,.anchorTile=(uint32_t *)(void *)&r->anchorTile,
            .anchorX=&r->anchorX,.anchorY=&r->anchorY};
        PyramidPreviewBindTables(&preview);
        const CityMapInputContext select={&rendered,view->projection,&r->mouseHit,
            &mouseX,&mouseY,&r->mouseTileX,&r->mouseTileY,&r->selectionLocked,
            &r->constructionTool,&preview};
        CityViewMouseSelect(&select);
        if(!WindowsCityUiMinimapInput(h,mouseX,mouseY,leftDown,rightWentDown)) {
            const GameTickGateOperations clock={r,NavigationClock};
            const CameraScrollInput scroll={&mouseX,&mouseY,&h->graphics.renderWidth,
                &h->graphics.renderHeight,&h->cityScrollRequested,&h->keyScrollWest,
                &h->keyScrollEast,&h->keyScrollNorth,&h->keyScrollSouth,
                &r->navigationTick,&h->settings.scrollSpeed,&clock};
            CameraScrollContext camera;
            MissionSceneBindCamera(r->scene,&camera);
            CameraScrollApply(&camera,CameraScrollDirection(&scroll));
            if(h->gameInput->mouse.rightButtonReleased) { /* E38DF8 */
                const WindowsUnitSelectionCells units=
                    WindowsCityConstructionUnitSelection(r->construction);
                *r->window=WindowCity;
                if(entryWindow==WindowTransportCommand&&units.transportActive!=NULL)
                    *units.transportActive=0; /* D05708 */
                if(entryWindow==WindowWarshipCommand&&units.warshipActive!=NULL)
                    *units.warshipActive=0; /* D0570C */
                WindowsCityUiClearWarnings(h);
                h->graphics.redrawRequested=1;
            } else {
                CityViewMouseSelect(&select);
                if(h->gameInput->mouse.leftButtonPressed) /* E38E03 */
                    WindowsCityKeysUnitTarget(h,entryWindow,&r->mouseTileX,
                        &r->mouseTileY);
            }
        }
    }
    /* Native city branch orders camera scrolling before sidebar navigation.
       Full menu/construction dispatch is a separate pending owner.
       Frame 0x004D6B60 polls the tick gate 0x004DDCB0 for every window; the
       gate refuses a window whose 0x005E1C50 entry is set, and windows 12h/23h
       unless D3A6C4 (always zero) permits them. Windows reaching this point
       that tick include the overlay menu and the unit command windows. */
    if(entryWindow!=WindowCityAlternate && entryWindow!=WindowTooltip &&
       tickWindowSuppression[entryWindow]==0) {
        RunSimulation(r);
    }
    if(entryWindow==WindowCity || entryWindow==WindowCitySidebarSlide || entryWindow==WindowCityTopMenu || entryWindow==WindowCityBuildMenu) {
        const GameTickGateOperations clock={r,NavigationClock};
        const CameraScrollInput scroll={&mouseX,&mouseY,&h->graphics.renderWidth,
            &h->graphics.renderHeight,&h->cityScrollRequested,&h->keyScrollWest,
            &h->keyScrollEast,&h->keyScrollNorth,&h->keyScrollSouth,
            &r->navigationTick,&h->settings.scrollSpeed,&clock};
        CameraScrollContext camera;
        MissionSceneBindCamera(r->scene,&camera);
        /* Map owners for the dispatcher: this frame's last-rendered view (camera
           from the ground scan), the pyramid preview, and the map input that
           borrows them. They persist in r; each frame overwrites them before use. */
        {
            MapSurfaceContext *const mapSurface=MissionSceneSurface(r->scene);
            r->mapRendered=*view->state;
            r->mapRenderedCameraX=(int32_t)r->groundScan.cameraColumn;
            r->mapRenderedCameraY=(int32_t)r->groundScan.cameraRow;
            r->mapRendered.cameraX=&r->mapRenderedCameraX;r->mapRendered.cameraY=&r->mapRenderedCameraY;
            r->mapPreview=(PyramidPreviewContext){.surface=mapSurface,
                .tool=MissionScenePyramidSizeSelector(r->scene),
                .selectedTile=mapSurface->currentTile,.anchorTile=(uint32_t *)(void *)&r->anchorTile,
                .anchorX=&r->anchorX,.anchorY=&r->anchorY};
            PyramidPreviewBindTables(&r->mapPreview);
            r->mapInput=(CityMapInputContext){&r->mapRendered,view->projection,&r->mouseHit,
                &mouseX,&mouseY,&r->mouseTileX,&r->mouseTileY,&r->selectionLocked,
                &r->constructionTool,&r->mapPreview};
        }
        /* Native 4D8310 for windows 1,3,6. It is skipped (returns 0) while the
           host lacks a real owner for any dispatcher member. */
        const int cityInput=entryWindow==WindowCity||entryWindow==WindowCityTopMenu||
            entryWindow==WindowCityBuildMenu;
        /* The bulldozer may open the demolition question (window 0x3F). */
        if(cityInput) WindowsAdvisorsArmPopup(r->advisors);
        const int32_t dispatched=cityInput?
            WindowsCityUiIngameDispatch(h,mouseX,mouseY,&scroll,&camera,
                &r->mapInput,&r->constructionPlaceOk,r->simulation,r->construction):0;
        if(cityInput) WindowsAdvisorsShowPopup(r->advisors);
        if(entryWindow==WindowCitySidebarSlide)
            WindowsCityUiSidebarSlideInput(h,mouseX,mouseY,&scroll,&camera);
        else if(entryWindow==WindowCity&&dispatched==0)
            CameraScrollApply(&camera,CameraScrollDirection(&scroll));
        const int32_t navigation=entryWindow==WindowCity?
            (dispatched!=0||WindowsCityUiNavigation(h,mouseX,mouseY,leftDown,rightWentDown)!=0):1;
        if(!navigation&&r->constructionTool==BuildingNone) {
            /*430790 uses last-rendered70E474/478, not the independently
             * scrollable camera70E3D4/3D8. This is a scalar view descriptor. */
            CityViewState rendered=*view->state;
            int32_t renderedCameraX=(int32_t)r->groundScan.cameraColumn;
            int32_t renderedCameraY=(int32_t)r->groundScan.cameraRow;
            rendered.cameraX=&renderedCameraX;rendered.cameraY=&renderedCameraY;
            MapSurfaceContext *const mapSurface=MissionSceneSurface(r->scene);
            PyramidPreviewContext preview={.surface=mapSurface,
                .tool=MissionScenePyramidSizeSelector(r->scene),
                .selectedTile=mapSurface->currentTile,.anchorTile=(uint32_t *)(void *)&r->anchorTile,
                .anchorX=&r->anchorX,.anchorY=&r->anchorY};
            PyramidPreviewBindTables(&preview);
            const CityMapInputContext select={&rendered,view->projection,&r->mouseHit,
                &mouseX,&mouseY,&r->mouseTileX,&r->mouseTileY,&r->selectionLocked,&r->constructionTool,&preview};
            CityViewMouseSelect(&select);r->constructionPlaceOk=0;
            if(*mapSurface->currentTile!=0&&h->gameInput->mouse.rightButtonReleased&&
               !h->gameInput->mouse.leftButtonPressed&&!h->gameInput->mouse.leftButtonDown&&
               !h->gameInput->mouse.leftButtonReleased) {
                const ConstructionInputContext cancel={.currentWindow=r->window,
                    .redraw=&h->graphics.redrawRequested,.tool=&r->constructionTool,
                    .dragStarted=&r->constructionDragStarted,.startX=&r->constructionStartX,
                    .endX=&r->constructionEndX,.startY=&r->constructionStartY,.endY=&r->constructionEndY,
                    .ferryState=&r->ferryState,.ferryFirstBuilding=&r->ferryFirstBuilding,
                    .buildings=saved->view.buildings};
                if(ConstructionCancelLive(&cancel)==0&&
                   WindowsCityUiOpenEmptyTerrain(h,r->scene,r->simulation,
                       r->construction,&r->mouseTileX,&r->mouseTileY)<0) {
                    OutputDebugStringA("LostTomb: selected information tile needs unbound providers\n");
                    r->diagnosticFrameStatus=-9;WindowsStartupHostEndGameFrame(h);return 0;
                }
            }
        }
    }
    memset(&r->groundOperations,0,sizeof(r->groundOperations));
    CityGroundBindSpriteDraw(&r->groundOperations,&r->imageDraw);
    /* The overlay ground cases of 0x004316F0 over the overlay tile context. */
    r->groundOperations.userData=r;
    r->groundOperations.drawDesirabilityOverlay=OverlayGroundDesirability;
    r->groundOperations.drawFertilityOverlay=OverlayGroundFertility;
    r->groundOperations.drawResourceOverlay=OverlayGroundGoods;
    r->groundOperations.drawWaterOverlay=OverlayGroundWater;
    r->groundOperations.drawIrrigationOverlay=OverlayGroundIrrigation;
    r->groundOperations.drawBuildingOverlay=OverlayGroundProblems;
    /* Native globals F56BD4/F56BDC/F56D24/F57224/F572EC are the live
     * first-image members of groups 516/517/558/718/743 (image-field base
     * F55BB4): a library reloaded after this bind moves them. */
    const SpriteGroupRecord *const groups=
        (const SpriteGroupRecord *)(const void *)h->spriteTags;
    r->markedTile=UINT32_C(0xffffffff);
    r->ground=(CityGroundContext){
        .scan=&r->groundScan,.cells=(const uint32_t *)(const void *)view->projection->cells,
        .buildingIds=saved->view.buildingIds,.walkerIds=saved->view.walkerIds,
        .images=saved->view.images,.terrain=saved->view.terrain,
        .footprints=saved->view.properties,.propertyFlags=saved->view.edges,
        .buildings=saved->view.buildings,.walkers=saved->view.walkers,
        .currentImage=&h->bitmapCurrentGlyph,.ambientScores=r->ambientScores,
        .ambientTotal=&r->ambientTotal,.tint=&r->tint,.markedTile=&r->markedTile,
        .advanceAnimation=&r->advanceAnimation,.debugInvalid=&r->debugInvalid,
        .overlay=(const uint32_t *)(const void *)MissionSceneCurrentOverlay(r->scene),
        .markedX=&r->markedX,.markedY=&r->markedY,
        .alternateOverlay=&r->alternateOverlay,
        .waterImage=&groups[ImageGroupRiverbank].firstImage,.waterVariantA=&groups[ImageGroupDeepWater].firstImage,
        .waterVariantB=&groups[ImageGroupDeepWaterBlood].firstImage,.clearedImage=&groups[ImageGroupClearedLand].firstImage,
        .royalTombImage=&groups[ImageGroupMonumentRock].firstImage,
        .sweepCountdown=saved->destinations[ChunkSweepCountdown],.sweepStart=saved->destinations[ChunkSweepTotal],
        .buildingSoundIds=r->buildingSoundIds,.soundSuppressed=&r->soundSuppressed,
        /* The ground draw marks the same records 0x00702900 the mission set up. */
        .soundViews=(CitySoundViewRecord *)(void *)missionSceneSoundRecords(r->scene),
        .operations=&r->groundOperations};
    {
        r->buildingAnimations=(BuildingAnimationContext){&r->imageDraw,groups,saved->view.walkers};
        r->buildingStock=(BuildingStockDrawContext){saved->view.buildings,groups,
            &r->imageDraw,(const uint32_t *)(const void *)saved->view.cityOrientation};
        r->monumentSpotDraw=(MonumentSpotDrawContext){
            .scripts=monumentAnimationScripts,
            .groups=groups,.images=h->spriteImages,
            .imageRecordCount=r->imagePixelCount,
            .mapOrientation=*saved->view.cityOrientation};
        r->monumentSpotOperations=(MonumentSpotDrawOperations){r,TopDrawImage};
        r->monumentSpots=(MonumentSpotGroupDrawContext){
            .draw=&r->monumentSpotDraw,.sphinx=saved->monumentData.sphinx,
            .sunTemple=saved->monumentData.sunTemple,
            .library=saved->monumentData.library,.abuSimbel=saved->monumentData.abuSimbel,
            .caesareum=saved->monumentData.caesareum,
            .lighthouse=saved->monumentData.lighthouse,
            .royalTomb=saved->monumentData.royalTomb,
            .buildings=saved->view.buildings,
            .royalTombSpotTable=TopRoyalTombTable,
            .operations=&r->monumentSpotOperations,
            .libraryPositionVariant=(int32_t *)(void *)&saved->monumentData.libraryPositionVariant};
        r->sunTemple=(SunTempleDrawContext){saved->view.buildings,
            (int32_t)groups[ImageGroupMonumentFoundation].firstImage,r,TopDrawImage};
        r->obelisk=(ObeliskDrawContext){
            .buildings=saved->view.buildings,.spotDraw=&r->monumentSpotDraw,
            .smallSpots=saved->monumentData.smallObelisk,
            .largeSpots=saved->monumentData.largeObelisk,
            .operations=&r->monumentSpotOperations,
            .groundImageFirst=(int32_t)groups[ImageGroupMonumentFoundation].firstImage};
        r->abuSimbel=(AbuSimbelDrawContext){
            .buildings=saved->view.buildings,.mapOrientation=*saved->view.cityOrientation,
            .partAImageFirst=(int32_t)groups[ImageGroupAbuSimbelStatueTopFirst].firstImage,
            .partBImageFirst=(int32_t)groups[ImageGroupAbuSimbelStatueTopSecond].firstImage,
            .userData=r,.drawImage=TopDrawImage};
        r->granaryDraw=(GranaryDrawContext){
            .buildings=saved->view.buildings,.edgeFlags=saved->view.edges, /* 0x00B67D1C */
            .foodCount=MissionSceneFoodCount(r->scene),
            .foodList=MissionSceneFoodIds(r->scene),
            .foodPileImage=(const int32_t *)(const void *)&groups[ImageGroupGranaryFood].firstImage,
            .userData=r,.determineAvailableFoods=TopDetermineFoods,
            .drawImage=TopDrawImage};
        r->templeAnnex=(TempleAnnexDrawContext){
            .buildings=saved->view.buildings,
            .parts=(const TempleAnnexPart *)(const void *)
                templeImageTables.gateParts,
            .orientationParts=(const int32_t *)(const void *)
                &templeImageTables.gateOrder[0][0],
            .godImageGroups=(const int32_t *)(const void *)
                templeImageTables.gateGods,
            .groups=groups,.draw=&r->imageDraw,
            .mapOrientation=*saved->view.cityOrientation,
            .statueImageFirst=(int32_t)groups[ImageGroupStatueAnimation].firstImage,
            .tint=&r->tint,.userData=r,
            .godWithStatus=TopGodWithStatus,.projectTile=TopProjectTile};
        PyramidCoordinateTablesInit(&r->pyramidCoordinateStorage,
            &pyramidImageInitialData);
        r->pyramidWalker=(PyramidWalkerDrawContext){
            .walkers=saved->view.walkers,.buildings=saved->view.buildings,
            .view=view->state,.projection=view->projection,.bounds=view->mapBounds,
            .tables=&r->pyramidCoordinateStorage.tables,
            .pyramidStyle=(const uint32_t *)(const void *)
                MissionScenePyramidStyle(r->scene),
            .anchorOrientation=(const uint32_t *)(const void *)
                saved->view.cityOrientation};
        r->walkerOverlay=(WalkerOverlayContext){
            .overlay=MissionSceneCurrentOverlay(r->scene),.currentPlayer=saved->view.currentPlayer,
            .walkers=saved->view.walkers,.buildings=saved->view.buildings,
            .players=saved->view.players};
        r->walkerOperations=(WalkerDrawOperations){
            .userData=r,.pyramidWalkerOffset=TopPyramidWalkerOffset,
            .drawNumber=TopWalkerNumber};
        r->walkerDraw=(WalkerDrawContext){
            .walkers=saved->view.walkers,
            .formations=saved->destinations[ChunkFormations],
            .groups=groups,.draw=&r->imageDraw,.overlay=&r->walkerOverlay,
            .orientation=(const uint32_t *)(const void *)saved->view.cityOrientation,
            .tileHalfWidth=&view->state->viewport->tileHalfWidth,
            .tileHalfHeight=&view->state->viewport->tileHalfHeight,
            .selectedX=&r->selectedWalkerX,.selectedY=&r->selectedWalkerY,
            .skipDraw=&r->skipWalkerDraw,
            .imageDirection=&r->walkerImageDirection,
            .operations=&r->walkerOperations};
        r->pyramidDraw=(PyramidDrawContext){
            .buildings=saved->view.buildings,.buildingIds=saved->view.buildingIds,
            .walkerIds=saved->view.walkerIds,.random=saved->view.random,
            .groups=groups,.draw=&r->imageDraw,.walker=&r->walkerDraw,
            .layout=&pyramidImageInitialData,
            .style=(const uint32_t *)(const void *)
                MissionScenePyramidStyle(r->scene),
            .orientation=(const uint32_t *)(const void *)saved->view.cityOrientation,
            .tileHalfWidth=&view->state->viewport->tileHalfWidth,
            .tileHalfHeight=&view->state->viewport->tileHalfHeight};
        r->animationOffset=(BuildingAnimationOffsetContext){
            .buildingIds=saved->view.buildingIds,.sprites=saved->destinations[ChunkBuildingDamage],
            .buildings=saved->view.buildings,.models=h->buildingModels,
            .images=h->spriteImages,.imageCount=r->imagePixelCount,
            .animationShouldAdvance=r->animationFrames.updateDue,.cheatAllowAll=0,
            .userData=r,.isFloodplainFarm=AnimationIsFloodplainFarm,
            .housesWaterInRadius=TopHousesWater,.isPalace=TopIsPalace,
            .mainBuilding=TopMainBuilding};
        BindFarmTiles(r);
        memset(&r->topOperations,0,sizeof(r->topOperations));
        r->topOperations.userData=r;
        r->topOperations.drawPyramid=TopDrawPyramid;
        r->topOperations.isFarm=TopIsFarm;
        r->topOperations.drawFarm=TopDrawFarm;
        r->topOperations.drawSphinxSpots=TopSphinxSpots;
        r->topOperations.drawAbuSimbel=TopAbuSimbelBuilt;
        r->topOperations.drawObelisk=TopObelisk;
        r->topOperations.drawSunTempleBlocks=TopSunTempleBlocks;
        r->topOperations.drawSunTempleSpots=TopSunTempleSpots;
        r->topOperations.drawLibrarySpots=TopLibrarySpots;
        r->topOperations.drawAbuSimbelSpots=TopAbuSimbelSpots;
        r->topOperations.drawCaesareumSpots=TopCaesareumSpots;
        r->topOperations.drawLighthouseSpots=TopLighthouseSpots;
        r->topOperations.drawRoyalTombSpots=TopRoyalTombSpots;
        r->topOperations.drawWalker=TopDrawWalker;
        r->topOperations.drawGranaryStores=TopGranaryStores;
        r->topOperations.drawTempleAnnex=TopTempleAnnex;
        r->topOperations.animationOffset=TopAnimationOffset;
        r->topOperations.isFloodplainFarm=TopIsFloodplainFarm;
        r->topOperations.drawBuildingDetails=TopBuildingStock;
        r->top=(CityTopContext){.ground=&r->ground,.draw=&r->imageDraw,
            .animations=&r->buildingAnimations,.sprites=saved->destinations[ChunkBuildingDamage],
            .orientation=(const uint32_t *)(const void *)saved->view.cityOrientation,
            .passSequence=&r->topPassSequence,.operations=&r->topOperations};
        r->highWalkerOperations=(CityObjectLayerOperations){
            .userData=r,.drawWalker=TopDrawWalker,.drawGridValue=DrawCityGridValue};
        r->highWalkers=(CityObjectLayerContext){
            .ground=&r->ground,.cycleEnabled=&r->walkerLayerCycleEnabled,
            .cycleCounter=&r->walkerLayerCycleCounter,
            .debugGridA=&WindowsDebugPanelsCells()->building,
            .debugGridB=&WindowsDebugPanelsCells()->evolution,
            .debugGridC=&WindowsDebugPanelsCells()->walker,
            .operations=&r->highWalkerOperations};
        r->buildingGhost=(CityBuildingGhostContext){
            .tool=&r->constructionTool,.placementOk=&r->constructionPlaceOk,
            .scrollRequested=(const int32_t *)(const void *)&h->cityScrollRequested,
            .editor=view->event54SuppressFlood,.placementByte=&r->selectionLocked,
            .specialTool=&r->constructionRoyalTomb,.selectedTile=&r->anchorTile,
            .tileX=&r->anchorX,.tileY=&r->anchorY};
        MissionSceneBindDebugGridValues(r->scene,&r->debugGrids);
        r->debugGridDraw=(CityDebugGridDrawContext){
            .tile=&r->groundScan.tile,.mode=&h->settings.debugGridOverlay,
            .grids=&r->debugGrids,.buildings=saved->view.buildings,
            .walkers=saved->view.walkers,
            .font=WindowsStartupHostNativeFont(h,634),
            .text=&h->textInput.drawing,.numberText=h->bitmapTextBuffers,
            .fontId=(const int32_t *)(const void *)&h->spriteTags[634].imageIndex,
            .suffix=" "}; /* Native57C048 */
        const WindowsDebugPanelCells *const debugPanels=WindowsDebugPanelsCells();
        const int debugActive=debugPanels->building||debugPanels->evolution||debugPanels->walker;
        /* The construction host binds the ghost of its bound tools. Any other
           tool still renders the city, without the ghost. */
        r->ghostSkipped=r->constructionTool!=0&&
            (WindowsCityConstructionBindGhost(r->construction,&r->buildingGhost,
                &r->imageDraw)==0||
             CityBuildingGhostSupport(&r->buildingGhost).status!=
                BuildingGhostReady);
        if(r->ghostSkipped&&r->ghostSkipReported==0) {
            r->ghostSkipReported=1;
            WindowsDiagnosticLog("LostTomb: building ghost skipped while a construction tool is selected (ghost owners unbound)\n");
        }
        if((!r->ghostSkipped&&
           CityBuildingGhostSupport(&r->buildingGhost).status!=BuildingGhostReady)||
           (debugActive&&!CityDebugGridBoundForCurrentMode(&r->debugGridDraw))) {
            r->diagnosticFrameStatus=-5;
            WindowsStartupHostEndGameFrame(h);
            return 0;
        }
        r->cityRenderLive=(CityRenderLiveBindings){
            .cameraX=&r->groundScan.cameraColumn,.cameraY=&r->groundScan.cameraRow,
            .gridOrigin=&r->groundScan.gridOrigin,
            .clipLeft=&r->imageClip.clipXMin,.clipRight=&r->imageClip.clipXMax,
            .clipTop=&r->imageClip.clipYMin,.clipBottom=&r->imageClip.clipYMax,
            .lastAnimationTick=&r->lastAnimationTick,.advanceAnimation=&r->advanceAnimation,
            .highlightCountdown=&r->highlightCountdown,.scan=&r->groundScan};
        memset(&r->cityRenderOperations,0,sizeof(r->cityRenderOperations));
        CityRenderBindGround(&r->cityRenderOperations,&r->ground);
        CityRenderBindTop(&r->cityRenderOperations,&r->top);
        r->overlayTileOperations=(OverlayTileOperations){.userData=r,
            .drawImage=OverlayDrawImage,.drawTop=OverlayDrawTop,
            .showsBuilding=OverlayShowsBuilding,.tileToPixel=TopProjectTile,
            .isFarm=TopIsFarm,.storageAmount=OverlayStorageAmount,
            .drawStorageGoods=TopGranaryStores,.drawFarmCrops=TopDrawFarm,
            .hasSpecialService=OverlaySpecialService,
            .resourceIsPermitted=OverlayResourcePermitted,
            .isFloodplainFarm=OverlayFloodplainFarm,.updateEvolveText=OverlayEvolveText,
            .wharfNeedsBoat=OverlayBoatNeeded};
        r->overlayTiles=(OverlayTileContext){.scan=&r->groundScan,
            .terrain=saved->view.terrain,.images=saved->view.images,
            .footprints=saved->view.properties,.buildingIds=saved->view.buildingIds,
            .edges=saved->view.edges,.random=saved->view.random,
            .desirability=(const int8_t *)saved->destinations[ChunkDesirability],
            .buildings=saved->view.buildings,
            .walkers=saved->view.walkers,
            .buildingModels=h->buildingModels,
            .imageGroups=(const int32_t (*)[2])(const void *)h->spriteTags, /* 0x00F55BB0 */
            .sizeOffsets={overlayTileOffsets,overlayTileOffsets+4,
                overlayTileOffsets+13,overlayTileOffsets+29,
                overlayTileOffsets+54},
            .edgeKinds=overlayEdgeKinds,.partOffsets=overlayPartOffsets,
            .viewOrientation=(const int32_t *)(const void *)saved->view.cityOrientation,
            .overlay=(const uint32_t *)(const void *)MissionSceneCurrentOverlay(r->scene),
            .activeImage=&h->bitmapCurrentGlyph,
            .fertility=(const uint8_t *)saved->destinations[ChunkMeadow], /* 0x00A5D4CC, the grid 0x004339E0 reads */
            .ops=&r->overlayTileOperations};
        r->overlayTopOperations=(OverlayTopOperations){.userData=r,
            .showsBuilding=OverlayShowsBuilding,.drawWaterTop=OverlayTopWater,
            .drawDesirabilityTop=OverlayTopDesirability,
            .drawFertilityTop=OverlayTopFertility,.drawResource=OverlayGoods,
            .drawTombTop=OverlayTopTomb};
        r->overlayTopOperations.drawColumn=OverlayTopColumn;
        r->overlayColumnDraw=(OverlayColumnDrawContext){.images=&r->imageDraw,
            .columnImageBase=(const int32_t *)(const void *)&h->spriteTags[372].imageIndex, /* 0x00F56754 */
            .imageCount=&r->imagePixelCount,
            .imageRecords=h->spriteImages,
            .activeImage=(int32_t *)(void *)&h->bitmapCurrentGlyph,
            .buildings=saved->view.buildings};
        r->overlayColumns=(OverlayColumnContext){.column=&r->overlayColumnDraw,
            .buildings=saved->view.buildings,
            .images=saved->view.images,.edges=saved->view.edges,.tile=&r->groundScan.tile,
            .activeImage=(int32_t *)(void *)&h->bitmapCurrentGlyph,
            .orientation=(const int32_t *)(const void *)saved->view.cityOrientation,
            .partOffsets=overlayPartOffsets,
            /* 0x0070CDF4: the food types of the house model table 0x0070CDCC. */
            .houseModels=h->houseModels,
            .coinImageBase=(const int32_t *)(const void *)&h->spriteTags[464].imageIndex, /* 0x00F56A34 */
            .userData=r,.isFarm=TopIsFarm,.tileToPixel=TopProjectTile,
            .canProduce=OverlayCanProduce,.canImportPotentially=OverlayCanImport,
            .houseTaxIncome=OverlayTaxIncome,.statusTop=OverlayStatusTop,
            .houseStatus=OverlayHouseStatus};
        r->houseStatus=(HouseStatusOverlayContext){.buildings=saved->view.buildings,
            .images=&r->imageDraw,.tileImages=saved->view.images,
            .currentCell=(const int32_t *)(const void *)&r->groundScan.tile,
            .activeImage=(int32_t *)(void *)&h->bitmapCurrentGlyph,
            .tileWidth=(const int32_t *)(const void *)&r->groundScan.tileX[3], /* 0x0070E45C */
            .sicknessImage=(const int32_t *)(const void *)&h->spriteTags[366].imageIndex, /* 0x00F56724 */
            .frogImage=(const int32_t *)(const void *)&h->spriteTags[742].imageIndex}; /* 0x00F572E4 */
        r->overlayTop=(OverlayTopContext){&r->top,&r->overlayTopOperations};
        CityRenderBindOverlayTop(&r->cityRenderOperations,&r->overlayTop);
        CityRenderBindObjectLayers(&r->cityRenderOperations,&r->highWalkers);
        r->cityRenderOperations.drawFootprint=DrawCityFootprint;
        r->cityRenderOperations.passUserData[CityPassFootprint]=r;
        r->cityRender=(CityRenderContext){
            .viewport=view->state->viewport,.view=view->state,
            .gridOrigin=&MissionSceneGeometry(r->scene)->gridStart,
            .savedCameraX=view->state->cameraX,.savedCameraY=view->state->cameraY,
            .currentTick=&h->gameInput->mouse.currentTime,
            .overlay=MissionSceneCurrentOverlay(r->scene),
            .alternateBase=&r->alternateOverlay,.screenWidth=&h->graphics.renderWidth,
            .screenHeight=&h->graphics.renderHeight,.operations=&r->cityRenderOperations,
            .live=&r->cityRenderLive};
        if(!CityRenderBoundForCurrentMode(&r->cityRender)) {
            r->diagnosticFrameStatus=-6;
            WindowsStartupHostEndGameFrame(h);
            return 0;
        }
        /* 0x004D75D0 renders the city under the top menu dropdown (window 3),
           the build menu popup (window 6), the overlay menu (window 8) and
           the unit command windows too.
           A library this frame's input or simulation reloaded (the mausoleum
           image query 0x004DF360 does) refreshes the pixel cache first. */
        /* The editor's map dialog (0x00605A38 non-zero) replaces the render. */
        const int editorDialog=h->editorActive!=0&&
            WindowsEditorCells()->preview!=0;
        if((*r->window==WindowCity&&!editorDialog)||*r->window==WindowCityTopMenu||
           *r->window==WindowCityBuildMenu||*r->window==WindowCityOverlayMenu||
           *r->window==WindowLegionCommand||*r->window==WindowFortLegionCommand||
           *r->window==WindowTransportCommand||*r->window==WindowWarshipCommand) {
            (void)RebuildImagePixels(r,0);
            CityRenderCurrentView(&r->cityRender);
        }
    }
    if(*r->window==WindowBuildingInfo) {
        if(!WindowsCityUiDrawEmptyInfo(h,&r->cityRender)) {
            r->diagnosticFrameStatus=-8;WindowsStartupHostEndGameFrame(h);return 0;
        }
        WindowsCityUiDrawTopbar(h); /* 0x004D6B60 draws it after every window */
    } else if(*r->window==WindowCitySidebarSlide) {
        if(!WindowsCityUiSidebarSlide(h,&r->cityRender)) {
            r->diagnosticFrameStatus=-10;WindowsStartupHostEndGameFrame(h);return 0;
        }
        WindowsCityUiDrawTopbar(h);
    } else WindowsCityUiDrawForeground(h);
    /* 0x004D75D0 window 1 (editor off): the construction cost 0x0043E1A0 after
       the mission status, at the anchor tile 0x00BCA300/0x00BCA304/0x00BCA308. */
    if(*r->window==WindowCity&&h->editorActive==0) {
        uint32_t *const cost=WindowsCityConstructionPreviewCost(r->construction);
        const BitmapFont *const costFont=WindowsStartupHostNativeFont(h,634);
        if(cost!=NULL&&costFont!=NULL) {
            const PlacementCostContext placement={.city=view,.bounds=view->mapBounds,
                .active=&r->anchorTile,.tileX=&r->anchorX,.tileY=&r->anchorY,
                .hidden=(const int32_t *)(const void *)&h->cityScrollRequested, /* E38DCC */
                .cost=(int32_t *)(void *)cost,.players=saved->view.players,
                .currentPlayer=saved->view.currentPlayer,
                .screenWidth=&h->graphics.renderWidth,.screenHeight=&h->graphics.renderHeight,
                .fontImage=(const int32_t *)(const void *)&h->spriteTags[634].imageIndex, /* F56F84 */
                .clip=&r->imageClip,.font=costFont,.text=&h->textInput.drawing,
                .numberText=h->bitmapTextBuffers};
            PlacementCostDraw(&placement);
        }
    }
    /* 0x004D75D0 window 1: the debug panels after the sidebar (-debug only). */
    if(*r->window==WindowCity)
        WindowsDebugPanelsDraw(h,r->scene,saved,view,
            (int32_t *)(void *)MissionSceneSurface(r->scene)->currentTile,
            WindowsSimulationUndoReady(r->simulation));
    /* 0x004D75D0 window 1 (editor off): 0x004E1320 opens the next queued
       message. Its dialog writes the host copy of E38DDA; take that back. */
    if(*r->window==WindowCity&&h->editorActive==0) {
        const CityMessageQueueContext *const queue=
            WindowsSimulationMessageQueue(r->simulation);
        if(queue!=NULL) {
            h->currentWindowId=*r->window;
            CityMessageQueueProcess(queue);
            if(h->currentWindowId!=*r->window)*r->window=h->currentWindowId;
        }
    }
    /* 0x004E2720 after the top bar and the sidebar: the tutorial hint strip
       and the city warnings; other windows clear the warnings. */
    if(r->simulation!=NULL) WindowsCityUiDrawWarnings(h,r->simulation,r->window,&r->hint);
    if(*r->window==WindowCity||*r->window==WindowBuildingInfo) {
        /* Mouse help after the city input, as 0x004D6B60 orders it. The surface's
           current tile is the host's 0x00BCA2C4, as the pyramid preview uses it. */
        MapSurfaceContext *const tipSurface=MissionSceneSurface(r->scene);
        const WindowsTooltipOwner owner={
            .players=saved->view.players,
            .currentPlayer=(const int32_t *)(const void *)saved->view.currentPlayer,
            .editorActive=(const int32_t *)(const void *)&h->editorActive,
            .editorPreview=&WindowsEditorCells()->preview,
            .scenarioMode=&h->settings.isCustomScenario,
            .hoverTile=tipSurface!=NULL?
                (const int32_t *)(const void *)tipSurface->currentTile:NULL,
            .overlay=MissionSceneCurrentOverlay(r->scene),
            .walkerGrid=saved->view.walkerIds,.buildingGrid=saved->view.buildingIds,
            .terrainGrid=saved->view.terrain,.walkers=saved->view.walkers,
            .buildings=saved->view.buildings,
            .fertility=saved->destinations[ChunkMeadow],
            .desirability=saved->destinations[ChunkDesirability],
            .supply=MissionSceneResourceAvailability(r->scene)!=NULL?
                MissionSceneResourceAvailability(r->scene)->supply:NULL};
        WindowsCityUiTooltipFrame(h,&owner);
    }
    WindowsStartupHostEndGameFrame(h);
    r->diagnosticFrameStatus=1;
    return 1;
}

int32_t WindowsMissionRuntimeDiagnosticBeginGame(WindowsMissionRuntime *r)
{
    /* Diagnostic fixture: the first campaign mission, as selected by the
     * Begin Family History path. Do not inherit a saved custom-map setting. */
    /* LOSTTOMB_DIAGNOSTIC_MISSION=n selects campaign mission n instead (diagnostics only). */
    int32_t mission=0;
    {char text[16];const DWORD n=GetEnvironmentVariableA("LOSTTOMB_DIAGNOSTIC_MISSION",text,sizeof text);
     if(n>0&&n<sizeof text)mission=atoi(text);}
    r->host->settings.isCustomScenario=0;
    r->host->settings.currentMissionId=mission;
    r->host->settings.missionId=(int8_t)mission;
    if(r->briefing->started==0){
        r->briefing->started=1;
        r->draw.loadSelectedMission(r->draw.loadUserData);
    }
    if(r->ioFailed||MissionSceneStatus(r->scene)<0)return 0;
    DispatchButton(r,ActionCampaignContinue);
    return *r->window==WindowCity;
}

int32_t *WindowsMissionRuntimeToolCell(WindowsMissionRuntime *r)
{return r!=NULL?&r->constructionTool:NULL;}
/* Diagnostics: N simulation ticks 0x004D7090 regardless of the pause and the
   tick gate, as the original's state diff calls 0x004D7090 directly. No
   autosave: that step belongs to the frame, not to the tick. */
int32_t WindowsMissionRuntimeDiagnosticTickStep(WindowsMissionRuntime *r,int32_t step)
{
    char line[64];
    int32_t done;
    if(r==NULL) return -1;
    if(!r->simulationChecked) CreateCityHosts(r);
    if(r->simulation==NULL||r->simulationEnabled==0) return -1;
    r->host->currentWindowId=*r->window;
    (void)snprintf(line,sizeof line,"LostTomb: tick seed 0x%08X\n",
        (unsigned)MissionSceneRandom(r->scene)->seed);
    WindowsDiagnosticLog(line);
    WindowsSimulationDiagnosticClockLog(r->simulation,1);
    BindMessageRequests(r);
    done=WindowsSimulationTickStep(r->simulation,step);
    WindowsSimulationDiagnosticClockLog(r->simulation,0);
    (void)snprintf(line,sizeof line,"LostTomb: tick end seed 0x%08X\n",
        (unsigned)MissionSceneRandom(r->scene)->seed);
    WindowsDiagnosticLog(line);
    if(r->host->currentWindowId!=*r->window)*r->window=r->host->currentWindowId;
    return done;
}

int32_t WindowsMissionRuntimeDiagnosticTicks(WindowsMissionRuntime *r,int32_t count)
{
    int32_t done=0;
    if(r==NULL) return -1;
    if(!r->simulationChecked) CreateCityHosts(r);
    if(r->simulation==NULL||r->simulationEnabled==0) return -1;
    r->host->currentWindowId=*r->window;
    WindowsSimulationDiagnosticClockLog(r->simulation,1);
    for(;done<count;++done) {
        /* The CRT rand() seed 0x00604950 at each tick: frames advance it
           too, so a lockstep run gives these values to the original's ticks
           (each followed by that tick's srand lines). */
        char line[64];
        (void)snprintf(line,sizeof line,"LostTomb: tick seed 0x%08X\n",
            (unsigned)MissionSceneRandom(r->scene)->seed);
        WindowsDiagnosticLog(line);
        BindMessageRequests(r);
        WindowsSimulationTick(r->simulation);
    }
    WindowsSimulationDiagnosticClockLog(r->simulation,0);
    {
        char line[64];
        (void)snprintf(line,sizeof line,"LostTomb: tick end seed 0x%08X\n",
            (unsigned)MissionSceneRandom(r->scene)->seed);
        WindowsDiagnosticLog(line);
    }
    if(r->host->currentWindowId!=*r->window)*r->window=r->host->currentWindowId;
    return done;
}
void WindowsMissionRuntimeDiagnosticFlood(WindowsMissionRuntime *r,int32_t out[3])
{if(r!=NULL)WindowsSimulationDiagnosticFlood(r->simulation,out);else out[0]=out[1]=out[2]=-1;}
int32_t WindowsMissionRuntimeDiagnosticMessage(WindowsMissionRuntime *r,int32_t message,
    uint32_t argument0,uint32_t argument1,uint8_t forcePopup)
{return r!=NULL?WindowsSimulationDiagnosticMessage(r->simulation,message,argument0,argument1,forcePopup):0;}
int32_t *WindowsMissionRuntimeMouseTile(WindowsMissionRuntime *r,int32_t row)
{return r==NULL?NULL:row?&r->mouseTileY:&r->mouseTileX;}

MissionRecordsState *WindowsMissionRuntimeMissionRecords(WindowsMissionRuntime *r)
{return r!=NULL&&r->scene!=NULL?MissionSceneMissionRecords(r->scene):NULL;}

MissionSpecialPositions *WindowsMissionRuntimeSpecialPositions(WindowsMissionRuntime *r)
{return r!=NULL&&r->scene!=NULL?MissionSceneSpecialPositions(r->scene):NULL;}

uint8_t *WindowsMissionRuntimeReplayCell(WindowsMissionRuntime *r)
{
    const SavedSceneStorage *const s=r!=NULL&&r->scene!=NULL?
        MissionSceneStorage(r->scene):NULL;
    return s!=NULL?s->view.gameIsReplay:NULL;
}

int32_t WindowsMissionRuntimeDiagnosticFrameStatus(const WindowsMissionRuntime *r)
{return r->diagnosticFrameStatus;}

/* ---- Saved-game write 0x004D4E20 ------------------------------------- */

/* 0x00407F90 takes only the route, so the loaded scene's map objects and
   route images reach it through the one runtime that is saving. */
static WindowsMissionRuntime *saveRouteRuntime;
static void BindCustomScenario(WindowsMissionRuntime *r);

static void SaveBindRoute(EmpireRoute *route)
{
    WindowsMissionRuntime *const r = saveRouteRuntime;
    if (r == NULL) return;
    SavedRouteBindCities(route,
        &MissionSceneReader(r->scene)->routes);
}

static int32_t SaveWriteBytes(void *userData, uint32_t file,
    const void *source, uint32_t byteCount)
{
    WindowsMissionRuntime *const r = userData;
    return CrtWriteDescriptorLive(&r->host->crt.write, file,
        source, byteCount);
}

static void SaveCodecError(void *userData, const char *message)
{
    (void)userData;
    WindowsDiagnosticLog(message);
}

/* The cells both writers share: the scene's chunks, rows, routes and the CRT. */
static void SaveLiveFill(WindowsMissionRuntime *r, ScenarioSaveLive *live)
{
    SavedSceneReader *const reader = MissionSceneReader(r->scene);
    const SavedSceneStorage *const storage = MissionSceneStorage(r->scene);
    /* 0x0055BC50 encodes through the same scratch the reader decodes with,
       in binary mode over a 4096-byte dictionary. */
    r->saveCompressionMode = 0;
    r->saveCompressionDictionary = 0x1000u;
    r->saveCompression = (CompressedChunkState){
        .scratchInput = MissionSceneCodecScratch(r->scene),
        .explodeTables = &pkExplodeTables,
        .crcTable = compressionCrcTable,
        .reportError = SaveCodecError, .errorUserData = r,
        .write = SaveWriteBytes, .writeUserData = r,
        .compressionMode = &r->saveCompressionMode,
        .compressionDictionary = &r->saveCompressionDictionary };
    r->saveRowCount = MissionSceneRowCount(r->scene);
    memset(live, 0, sizeof *live);
    live->version = storage->destinations[ChunkFileVersion];
    live->chunkCount = storage->destinations[ChunkSchemaPresent];
    live->formatName = r->saveFormatName;
    live->formatSource = (const uint8_t *)"MAPS";
    live->currentFilename = (const uint8_t *)r->host->settings.playerName;
    live->savedFilename = SavedGameName(r);
    live->routes = storage->view.routes;
    live->fullChunks = r->saveChunks;
    live->workingChunks = storage->destinations[ChunkSchema];
    live->histories = reader->histories;
    live->snapshots = (SavedHistory *)(void *)
        storage->view.historySnapshots;
    live->historyMemory = &reader->historyMemory;
    live->directory = &r->host->directoryReset;
    live->terrain = (uint32_t *)(void *)storage->view.terrain;
    live->rowCount = &r->saveRowCount;
    live->rowXStart = MissionSceneRowXStart(r->scene);
    live->rowXEnd = MissionSceneRowXEnd(r->scene);
    live->rowStartOffset = MissionSceneRowStartOffset(r->scene);
    live->heap = &r->host->crt.heap;
    live->lowio = &r->host->crt.lowio;
    live->write = &r->host->crt.write;
    live->compression = &r->saveCompression;
    live->warning = r->simulation != NULL ?
        WindowsSimulationCityWarnings(r->simulation) : NULL;
    live->openShared = WindowsCrtRuntimeOpenShared;
    live->bindRoute = SaveBindRoute;
}

int32_t WindowsMissionRuntimeSaveFile(
    WindowsMissionRuntime *r, const char *path)
{
    ScenarioSaveLive live;
    int32_t result;

    if (r == NULL || r->scene == NULL || r->host == NULL) return 1;
    SavedGameSchemaBindWrite(r->saveChunks,
        MissionSceneStorage(r->scene)->destinations);
    SaveLiveFill(r, &live);
    saveRouteRuntime = r;
    result = ScenarioSaveFullLive(&live, path);
    saveRouteRuntime = NULL;
    return result;
}

/* Image groups 0x00F569D4 and 0x00F565DC, which the map save keeps in the
   scenario's hut, meeting and crops images. */
enum { MapSaveNativeImageTag = 452, MapSaveCropsImageTag = 325 };

int32_t WindowsMissionRuntimeSaveMap(
    WindowsMissionRuntime *r, const char *path)
{
    ScenarioWriteChunkLive chunks[WindowsMapChunks];
    WindowsEditorFertility fertility;
    ScenarioSaveLive live;
    const SavedSceneStorage *storage;
    ScenarioMetadata *m;
    uint8_t *formatName;
    const uint8_t *formatSource;
    int32_t result;

    if (r == NULL || r->scene == NULL || r->host == NULL) return 1;
    storage = MissionSceneStorage(r->scene);
    if (!WindowsCustomScenarioMapWriteTable(r->custom, chunks,
            &formatName, &formatSource) ||
        !WindowsEditorBindFertility(&fertility, r->host, r->scene,
            r->simulation)) {
        WindowsDiagnosticLog("LostTomb: map save 0x004D5520 unbound\n");
        return 1;
    }
    SaveLiveFill(r, &live);
    m = storage->view.metadata; /* 0x007848D8 */
    live.formatName = formatName;                 /* 0x005E17C4 */
    live.formatSource = formatSource;             /* 0x005E17CC */
    live.shortChunks = chunks;                     /* 0x005E17D8 */
    live.imageA = (const uint32_t *)(const void *)
        &r->host->spriteTags[MapSaveNativeImageTag].imageIndex;
    live.imageB = (const uint32_t *)(const void *)
        &r->host->spriteTags[MapSaveCropsImageTag].imageIndex;
    live.hutImageCopy = (uint32_t *)(void *)&m->hutImage;
    live.meetingImageCopy = (uint32_t *)(void *)&m->meetingImage;
    live.cropsImageCopy = (uint32_t *)(void *)&m->cropsImage;
    live.mapFlag = &m->scenarioFlag;
    live.mapCounter = &storage->view.metadata->kingdomSuppliesGrain;
    live.surface = MissionSceneSurface(r->scene);
    live.fertility = &fertility.all;
    if (live.mapCounter == NULL || live.surface == NULL) return 1;
    saveRouteRuntime = r;
    result = ScenarioSaveShortLive(&live, path);
    saveRouteRuntime = NULL;
    return result;
}

int32_t WindowsMissionRuntimeBindMapValidation(WindowsMissionRuntime *r,
    EditorValidationMap *map)
{
    const SavedSceneStorage *storage;
    const SavedGameGeometry *geometry;
    MapSurfaceContext *surface;
    ScenarioMetadata *m;
    if (r == NULL || r->scene == NULL || map == NULL) return 0;
    storage = MissionSceneStorage(r->scene);
    geometry = MissionSceneGeometry(r->scene);
    surface = MissionSceneSurface(r->scene);
    map->kinds = WindowsSimulationEditorTerrainKinds(r->simulation);
    if (storage == NULL || geometry == NULL || surface == NULL || surface->map == NULL ||
            map->kinds == NULL) return 0;
    m = storage->view.metadata; /* 0x007848D8 */
    map->terrain = surface->map->terrain;                /* 0x00AF598C */
    map->gridBase = &geometry->gridStart;              /* 0x00BCA2D8 */
    map->kindPoints = m->shortEntryX;                 /* 0x00784B64 */
    map->kindPoints32 = m->wideEntryX;                /* 0x00784CC0 */
    map->roadPoints = m->fishingPointX;               /* 0x00784B74 */
    map->allowedPair = &m->landEntryX;                 /* 0x00784C64 */
    map->roadPair = &m->riverEntryX;                  /* 0x00784C8C */
    /* 0x00784BC0 read as WORD lists, as the paint's point tools write it. */
    map->points = (const int16_t *)(const void *)m->invasionPointX;
    return 1;
}

int32_t WindowsMissionRuntimeLoadMap(WindowsMissionRuntime *r)
{
    if (r == NULL || r->scene == NULL) return 0;
    BindCustomScenario(r);
    if (!WindowsCustomScenarioBound(r->custom)) return 0;
    WindowsCustomScenarioLoadMap(r->custom); /* 0x004DE600 */
    return 1;
}

/* ---- Saved-game load 0x004D5100 -------------------------------------- */

/* The 18 grids 0x0046FA40 clears, in its own order. Fifteen are saved chunks
   and are resolved through the native descriptor table 0x005E09A0; the
   soldier-strength grid 0x00A835FC and the road region grids 0x00A76AEC and
   0x00A69FDC are not saved, and the scene owns those three cells. */
static const uint32_t loadGridAddresses[MapResetGridCount] = {
    0x00B7482Cu, 0x00B67D1Cu, 0x00B4E6FCu, 0x00AF598Cu, 0x00A5D4CCu,
    0x00AE8E7Cu, 0x00B350DCu, 0x00B285CCu, 0x00ADC36Cu, 0x00ACF85Cu,
    0x00AC2D4Cu, 0x00AB623Cu, 0x00A9CC1Cu, 0x00A9010Cu, 0x00A835FCu,
    0x00A76AECu, 0x00A69FDCu, 0x00A509BCu
};

static void *LoadGridChunk(const SavedSceneStorage *storage,
    uint32_t address)
{
    uint32_t index;
    for (index = 0; index < SavedSceneChunks; ++index) {
        if (savedSceneNativeAddresses[index] == address) {
            return storage->destinations[index];
        }
    }
    return NULL;
}

/* 0x004D5100 opens the file through the CRT 0x00568EC2, so 0x004D4360 reads
   its chunks with the CRT 0x005660ED. The scene's own reader is bound to the
   startup host's handle table, which knows nothing of that descriptor, so the
   external reader is swapped for the duration of the load. */
static int32_t LoadReadChunk(void *userData, int32_t file, void *out,
    uint32_t byteCount)
{
    WindowsMissionRuntime *const r = userData;
    return CrtReadDescriptorLive(&r->host->crt.read,
        (uint32_t)file, out, byteCount);
}

static void LoadFloodsReset(void *userData)
{
    WindowsMissionRuntime *const r = userData;
    FloodsReset(MissionSceneFloodLists(r->scene));
}

static void LoadImageContextReset(void *userData, void *table,
    int32_t count)
{
    (void)userData;
    MapImageContextReset(table, count);
}

static void LoadTerrainOutside(void *userData)
{
    WindowsMissionRuntime *const r = userData;
    MapTerrainInitializeOutside(
        MissionSceneGridGeometry(r->scene),
        MissionSceneStorage(r->scene)->view.terrain);
}

/* 0x0046FC80 advances the one native generator 0x00D3B1C4..0x00D3B387.
   MapRandomState has its own field order, so the live generator is copied in
   and back around the call. */
static void LoadRandomInit(void *userData)
{
    WindowsMissionRuntime *const r = userData;
    const RandomGeneratorContext *const live =
        WindowsStartupHostGameRandom(r->host);
    MapRandomState *const m = &r->loadMapRandom;
    if (live != NULL) {
        RandomGeneratorValues *const v = live->values;
        memcpy(m->pool, live->pool, sizeof m->pool);
        m->poolIndex = *live->poolIndex;
        m->iv1 = v->seed1; m->iv2 = v->seed2;
        m->random13bit = v->random1_3Bit; m->random17bit = v->random1_7Bit;
        m->random115bit = v->random1_15Bit; m->random23bit = v->random2_3Bit;
        m->random27bit = v->random2_7Bit; m->random215bit = v->random2_15Bit;
    }
    MapRandomInit(MissionSceneStorage(r->scene)->view.random, m);
    if (live != NULL) {
        RandomGeneratorValues *const v = live->values;
        memcpy(live->pool, m->pool, sizeof m->pool);
        *live->poolIndex = m->poolIndex;
        v->seed1 = m->iv1; v->seed2 = m->iv2;
        v->random1_3Bit = m->random13bit; v->random1_7Bit = m->random17bit;
        v->random1_15Bit = m->random115bit; v->random2_3Bit = m->random23bit;
        v->random2_7Bit = m->random27bit; v->random2_15Bit = m->random215bit;
    }
}

/* 0x00475B80 takes its grass base from 0x00F56B54, the cached first image of
   sprite group 500. */
static void LoadAlternateTerrain(void *userData)
{
    WindowsMissionRuntime *const r = userData;
    const SavedSceneViews *const v =
        &MissionSceneStorage(r->scene)->view;
    MapPropertyInitAlternateTerrain(v->random, v->properties,
        v->images, MissionSceneRowCount(r->scene),
        MissionSceneRowXStart(r->scene),
        MissionSceneRowXEnd(r->scene),
        MissionSceneRowStartOffset(r->scene),
        (int32_t)r->host->spriteTags[500].imageIndex);
}

/* The 0x0046FA40 context over this scene's grids, image tables and map
   callbacks; the saved-game load and the custom map load 0x004DE600 both
   clear the grids through it. */
static void PrepareLoadGrids(WindowsMissionRuntime *r)
{
    const SavedSceneStorage *storage;
    SurfaceImageTables *tables;
    uint32_t index;
    storage = MissionSceneStorage(r->scene);
    tables = MissionSceneImageTables(r->scene);
    for (index = 0; index < MapResetGridCount; ++index) {
        r->loadGrids.grids[index] =
            LoadGridChunk(storage, loadGridAddresses[index]);
    }
    r->loadGrids.grids[14] =
        MissionSceneSoldierStrength(r->scene);
    r->loadGrids.grids[15] = MissionSceneRoadRegions(r->scene);
    r->loadGrids.grids[16] = MissionSceneRoadShades(r->scene);
    r->loadGrids.distanceGrid = (uint32_t *)storage->view.variationTag;
    /* 0x00484EE0 is called over the 11 tables in the native clear order
       0x005CA658, 0x005CA958, 0x005CAC58, 0x005CB9D8, 0x005CBCD8, 0x005CBDC8,
       0x005CBEA8, 0x005CC158, 0x005CC268, 0x005CC378, 0x005CC678. */
    r->loadGrids.imageTables[0] = tables->water;
    r->loadGrids.imageTables[1] = tables->waterAuxiliary;
    r->loadGrids.imageTables[2] = tables->bank;
    r->loadGrids.imageTables[3] = tables->wallImages;
    r->loadGrids.imageTables[4] = tables->wallFloodImages;
    r->loadGrids.imageTables[5] = tables->elevationAuxiliary;
    r->loadGrids.imageTables[6] = tables->fault;
    r->loadGrids.imageTables[7] = tables->floodplain;
    r->loadGrids.imageTables[8] = tables->dirtRoad;
    r->loadGrids.imageTables[9] = tables->pavedRoad;
    r->loadGrids.imageTables[10] = tables->channel;
    r->loadGrids.user = r;
    r->loadGrids.floodsReset = LoadFloodsReset;
    r->loadGrids.imageContextReset = LoadImageContextReset;
    r->loadGrids.terrainInitializeOutside = LoadTerrainOutside;
    r->loadGrids.randomInit = LoadRandomInit;
    r->loadGrids.alternateTerrainInit = LoadAlternateTerrain;
}

static void ResetCustomGrids(void *runtime)
{
    WindowsMissionRuntime *const r = runtime;
    PrepareLoadGrids(r);
    MapGridsClearAll(&r->loadGrids);
}

int32_t WindowsMissionRuntimeLoadFile(
    WindowsMissionRuntime *r, const char *path)
{
    const SavedSceneStorage *storage;
    SavedSceneReader *reader;
    BuildingAllocationContext *allocation;
    SaveLoadLive live;

    if (r == NULL || r->scene == NULL || r->host == NULL) return 1;
    /* A load from the main menu comes before any city frame: the shared
       city owners must exist first, as for a map started from the menu. */
    if (!r->simulationChecked) CreateCityHosts(r);
    allocation = WindowsSimulationBuildingAllocation(r->simulation);
    if (allocation == NULL || allocation->highestId == NULL) {
        /* The three undo link passes 0x0045B4F0/0x0045B610/0x0045B6F0 rebuild
           the storage, ferry and repair queues of the loaded city, which this
           host only owns while the city simulation is bound. */
        if (r->loadReported == 0) {
            r->loadReported = 1;
            WindowsDiagnosticLog(
                "LostTomb: saved-game load needs the city simulation\n");
        }
        return 1;
    }
    PrepareLoadGrids(r);
    storage = MissionSceneStorage(r->scene);
    reader = MissionSceneReader(r->scene);
    r->loadMaintenance.support =
        MissionSceneConstructionSupport(r->scene);
    r->loadMaintenance.allocation = allocation;
    r->loadMaintenance.highestBuildingId =
        (const int32_t *)allocation->highestId;
    r->loadSoundOff.soundDisabled = 1;
    memset(&live, 0, sizeof live);
    live.flood = storage->view.floodplainSettings;
    live.grids = &r->loadGrids;
    live.directory = &r->host->directoryReset;
    live.loadingComplete = &r->loadComplete;
    live.openShared = WindowsCrtRuntimeOpenShared;
    live.sound = r->host->sound.ready != 0 ? &r->host->sound.state :
        &r->loadSoundOff;
    live.soundOps = &r->host->sound.streamOperations;
    live.musicFlag = WindowsSimulationSoundPlaying(r->simulation);
    live.read = &reader->read;
    live.lowio = &r->host->crt.lowio;
    live.initialize = MissionSceneInitialize(r->scene);
    live.maintenance = &r->loadMaintenance;
    live.inputName = r->host->settings.playerName;
    live.savedName = (char *)SavedGameName(r);
    /* The difficulty and treasury cells belong to the mission load
       0x004D51B0; the saved-game load 0x004D5100 never reads them. */
    {
        const ChunkRead hostRead = reader->io.external.readRaw;
        int32_t result;
        reader->io.external.readRaw = LoadReadChunk;
        result = SavedGameLoadFile(&live, path);
        reader->io.external.readRaw = hostRead;
        /* 0x0041861D closes its load by setting both redraw cells
           0x00E38DDA and 0x00E38DCA, so a load asks for the full repaint.
           It does not by itself fix the sidebar minimap; see NEXT.md. */
        if (result == 0) r->host->graphics.redrawRequested = 1;
        return result;
    }
}

static int32_t RunCustomSetup(void *user)
{
    const int32_t done = WindowsCustomScenarioSetup(
        ((WindowsMissionRuntime *)user)->custom);
    WindowsDiagnosticLog(done != 0 ?
        "LostTomb: custom setup 0x00540A10 ran\n" :
        "LostTomb: custom setup 0x00540A10 skipped\n");
    return done;
}

static void BindCustomScenario(WindowsMissionRuntime *r)
{
    const CityViewContext *view;
    WindowsCustomScenarioInputs inputs;
    if (r->custom != NULL) return;
    if (r->simulation == NULL || r->construction == NULL) {
        if (r->customReported == 0) {
            r->customReported = 1;
            WindowsDiagnosticLog(
                "LostTomb: custom scenario needs the city simulation\n");
        }
        return;
    }
    view = MissionSceneView(r->scene);
    inputs = (WindowsCustomScenarioInputs){
        .host = r->host, .scene = r->scene,
        /* 0x00605A3C, the editor DWORD the construction host reads too. */
        .editorMode = (const uint32_t *)(const void *)view->event54SuppressFlood,
        .simulation = r->simulation, .construction = r->construction,
        .runtime = r, .resetGrids = ResetCustomGrids,
        .constructionTool = &r->constructionTool,
        .debugWalker = &WindowsDebugPanelsCells()->walker,
        .debugBuilding = &WindowsDebugPanelsCells()->building,
        .debugEvolution = &WindowsDebugPanelsCells()->evolution,
        .victoryCheated = &r->victoryCheated};
    r->custom = WindowsCustomScenarioCreate(&inputs);
    if (WindowsCustomScenarioBound(r->custom))
        MissionSceneBindCustomSetup(r->scene, r, RunCustomSetup);
}

char *WindowsMissionRuntimeMapNameCell(WindowsMissionRuntime *r)
{
    if (r == NULL || r->scene == NULL) return NULL;
    return MissionSceneStorage(r->scene)->destinations[ChunkMapName];
}

void WindowsMissionRuntimeStartCustomMap(
    WindowsMissionRuntime *r, const char *name, int32_t mode)
{
    CampaignMissionEntry *entry;
    if (r == NULL || r->scene == NULL || name == NULL) return;
    /* A map started from the map selection (the editor's included) comes
       before any city frame: the shared city owners 0x00540A10 resets must
       exist first, as the first city frame would create them. */
    if (!r->simulationChecked) CreateCityHosts(r);
    {
        /* The map selection's name is the scenario name 0x00E37078 the
           setup 0x00540A10 and the editor title read. */
        char *const cell = WindowsMissionRuntimeMapNameCell(r);
        if (cell != NULL && cell != name) (void)strncpy_s(cell, 64, name, _TRUNCATE);
    }
    BindCustomScenario(r);
    entry = MissionSceneEntry(r->scene);
    if (entry == NULL || entry->start == NULL) return;
    ScenarioStartMission(entry->start, name, (char)mode);
    r->host->graphics.redrawRequested = 1;
    {
        char line[160];
        (void)snprintf(line, sizeof line,
            "LostTomb: custom map %.64s mode %d bound %d editor %u custom %d setup %d\n",
            name, (int)mode, (int)WindowsCustomScenarioBound(r->custom),
            (unsigned)r->host->editorActive,
            (int)r->host->settings.isCustomScenario,
            (int)(entry->start->setupNewGame != NULL));
        WindowsDiagnosticLog(line);
    }
}

/* Process-launch diagnostic: LOSTTOMB_DIAGNOSTIC_CUSTOM_MAP=<name> runs the
   custom arm of 0x00418510 once on the first city frame, with 0x00E38EBC set
   for the call, and logs the state 0x004DE820 leaves. */
static void DiagnosticCustomMap(WindowsMissionRuntime *r)
{
    char name[64],line[256];
    char *cell;
    const DWORD n=GetEnvironmentVariableA("LOSTTOMB_DIAGNOSTIC_CUSTOM_MAP",name,sizeof name);
    const SavedSceneStorage *storage;
    SavedGameInitializeContext *init;
    int32_t previous,treasury,year,funds;
    uint8_t *replay;
    r->customDiagnosticDone=1;
    if(n==0||n>=sizeof name) return;
    cell=WindowsMissionRuntimeMapNameCell(r);
    replay=WindowsMissionRuntimeReplayCell(r);
    if(cell==NULL||replay==NULL) {
        WindowsDiagnosticLog("LostTomb: custom map diagnostic has no scene\n");
        return;
    }
    memset(cell,0,64);memcpy(cell,name,n);
    previous=r->host->settings.isCustomScenario;
    r->host->settings.isCustomScenario=1;
    *replay=0; /* 0x00418610 */
    WindowsMissionRuntimeStartCustomMap(r,cell,0);
    r->host->settings.isCustomScenario=previous;
    storage=MissionSceneStorage(r->scene);
    init=MissionSceneInitialize(r->scene);
    treasury=storage->view.players[1].treasury;
    memcpy(&year,storage->destinations[ChunkYear],4);
    memcpy(&funds,&storage->view.metadata->initialFunds,4);
    snprintf(line,sizeof line,
        "LostTomb: custom map %s: bound %d map %dx%d start %d border %d climate %d "
        "funds %d treasury %d year %d title \"%.40s\" window %u\n",
        cell,WindowsCustomScenarioBound(r->custom),
        init->geometry->width,init->geometry->height,init->geometry->gridStart,
        init->geometry->gridBorder,*init->currentClimate,funds,treasury,year,
        storage->view.metadata->title,
        (unsigned)*r->window);
    WindowsDiagnosticLog(line);
}
