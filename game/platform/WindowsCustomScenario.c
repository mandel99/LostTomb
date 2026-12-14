#include "platform/WindowsCustomScenario.h"
#include "ui/MenuModeIds.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "platform/WindowsCrtRuntime.h"
#include "runtime/CrtHeapAlloc.h"
#include "platform/WindowsGameInput.h"
#include "runtime/CrtLowio.h"
#include "runtime/ExitAndFormatWrappers.h"
#include "runtime/FileDirectoryReset.h"
#include "runtime/LowioReadLive.h"
#include "scenario/MapFileLoad.h"
#include "scenario/SavedGameInitialize.h"
#include "scenario/SavedSceneNative.h"
#include "scenario/SavedSceneReader.h"
#include "scenario/ScenarioStateRead.h"
#include "simulation/FloodSettings.h"
#include "commerce/EmpireQueries.h"
#include "core/MemoryStrings.h"
#include "editor/CityDetailButtons.h"
#include "editor/PermissionButtons.h"
#include "events/EventQueries.h"
#include "runtime/FileExtensionOperations.h"
#include "scenario/ScenarioLoadMap.h"
#include "scenario/ScenarioInitCustom.h"
#include "scenario/CampaignMissionLoad.h"
#include "editor/MapReset.h"
#include "platform/WindowsEditor.h"
#include "scenario/ScenarioNewGameSetup.h"
#include "runtime/GameStateInitialization.h"
#include "core/StaticObjects.h"
#include "building/TypeQueries.h"
#include "commerce/StorageQueries.h"
#include "walker/RecordQueries.h"
#include "ui/CityMessageText.h"
#include "platform/WindowsCityUi.h"
#include "map/SurfaceTiles.h"
#include "scenario/ScenarioMetadata.h"
#include "walker/Create.h"
#include "scenario/ScenarioSaveLive.h"
#include "editor/EmpireFileRoutes.h"
#include "runtime/FileReadPart.h"
#include "runtime/FilePositionedWriting.h"
#include "runtime/CrtFileLength.h"
#include "runtime/GameFileUpgrade.h"
#include "commerce/EmpireRouteGeometry.h"
#include "commerce/EmpireImages.h"
#include "scenario/SavedRoutes.h"
#include "platform/WindowsStartupFiles.h"
#include "runtime/LowioWriteLive.h"

enum {
    MapDescriptors = WindowsMapChunks,
    /* 0x004D4AE0 reads 0x00784CE0..0x00784DA8: 100 WORDs, the first 50 set. */
    Version75Words = 100,
    Version75Ones = 50,
    /* 0x004D4AE0 clears 0x1B DWORDs and one WORD from 0x00784D3A. */
    Version9bBytes = 0x1b * 4 + 2
};

/* The .map descriptor table 0x005E17D8, read from the pinned executable.
   Entry 0 is the 4-byte name read into 0x005E17C4; entries 1 to 20 have the
   destination of a saved-game chunk, named here by that chunk's index. The
   executable stores 21 as an empty codec-1 entry and 22, 23 as zero; its
   static constructor 0x004D4A60 (MapSchemaFinish) fills them before
   any map is read or written: 21 the floodplain settings (36 bytes, codec 1),
   22 the resource prices (36 x 8 bytes) and 23 the grass humidity grid
   (51984 bytes, codec 1), the saved-game chunks 147, 53 and 170. Every
   shipped map holds all 24 entries. Only entry 16 (the events) has a
   migration, 0x005E0960 = {15628, 1, 0x82}, which is the saved-game events
   migration as well. */
static const struct MapChunk {
    uint8_t savedChunk;
    uint8_t codec;
    uint32_t elementSize;
    uint32_t elementCount;
} mapChunks[MapDescriptors] = {
    {0, 0, 4, 1},            /* 0x005E17C4 */
    {4, 0, 4, 1},            /* 0x00E945C0 file version */
    {5, 0, 4, 1},            /* 0x00E945C4 stored schema present */
    {6, 0, 20, 300},         /* 0x00E92E50 stored descriptors */
    {7, 0, 4, 51984},        /* 0x00B7482C */
    {8, 0, 1, 51984},        /* 0x00B67D1C */
    {10, 0, 4, 51984},       /* 0x00AF598C */
    {13, 0, 1, 51984},       /* 0x00B285CC */
    {15, 0, 1, 51984},       /* 0x00ACF85C */
    {17, 0, 1, 51984},       /* 0x00AB623C */
    {41, 0, 4, 1},           /* 0x00D3B384 */
    {42, 0, 4, 1},           /* 0x00D3B380 */
    {43, 0, 4, 1},           /* 0x00BCA2BC */
    {44, 0, 4, 1},           /* 0x00BCA2C0 */
    {75, 0, 1592, 1},        /* 0x007848D8 scenario record */
    {135, 0, 1, 51984},      /* 0x00A5D4CC */
    {136, 0, 18628, 1},      /* 0x00785D70 events */
    {141, 1, 32, 40},        /* 0x007843D8 */
    {142, 1, 98, 200},       /* 0x0077F748 */
    {143, 1, 324, 50},       /* 0x00776FB0 empire routes */
    {144, 0, 1, 51984},      /* 0x00A43EAC */
    {147, 1, 36, 1},         /* floodplain settings */
    {53, 0, 8, 36},          /* resource prices */
    {170, 1, 1, 51984}       /* grass humidity grid */
};

struct WindowsCustomScenario {
    WindowsCustomScenarioInputs inputs;
    SavedSceneReader *reader;
    const SavedSceneStorage *storage;
    int32_t bound;
    int32_t ratingReported;
    int32_t stepReported[17];
    int32_t editorReported;

    /* 0x005E17C4 and 0x005E17CC: the name the file's first chunk is read
       into and the "MAPS" it must equal. Data-section cells of the
       executable, not shared with any other owner. */
    char mapName[8];
    char mapNameExpected[8];
    ChunkDescriptor descriptors[MapDescriptors];
    ScenarioStateReadContext stateRead;

    FileSizeOperations crtFiles;
    FileSizeContext crtFileContext;
    MapFileLoadOperations mapFileOperations;
    MapFileLoadContext mapFile;

    ScenarioLoadMapContext loadMap;
    EditorCityDetailState cities;
    EditorPermissionState permissions;
    /* The generator cells 0x00D3B1C4..0x00D3B384 in the layout the event
       reset 0x00448A90 is written against; copied from and back to the
       host generator around it. */
    WindowsSimulationMapLoadCells distance;

    ScenarioInitCustomContext initCustom;
    EmpireCityInitContext cityInit;
    EmpireScrollBorrowedBounds scrollBounds;
    int32_t riverReported;

    /* 0x00540A10 and 0x00540B50. */
    ScenarioNewGameSetupContext setup;
    ScenarioPlayerInitContext playerInit;
    ScenarioInvasionResetContext invasionReset;
    ScenarioWalkerNameInitContext walkerNames;
    ScenarioRuntimeStateResetContext runtimeReset;
    GameStateInitState gameStateCells;
    GameStateInitTextBuffers textBuffers;
    CityWarningClearContext warningClear;
    MapRingInitContext rings;
    GameStateInitContext gameState;
    int32_t editorSetupReported;
    /* The editor arms of 0x004DE600 and 0x00540A10. */
    WalkerReservedInitContext reservedWalkers;
    EditorMapResetState mapReset;
    /* The empire file open 0x00443EA0 and its file operations. */
    FileReadPartOperations empireReadOperations;
    FileReadPartContext empireRead;
    FileWriteOperations empireWriteOperations;
    FileWriteContext empireWriter;
    FilePositionedWriteOperations empireSeekOperations;
    FilePositionedWriteContext empireAppend;
    EmpireFileOperations empireFileOperations;
    EmpireFileContext empireFile;
    /* Cells no other owner in this host carries; only these resets write
       them. */
    uint32_t table605a6c[51];               /* 0x00605A6C */
    uint8_t table605b38[51];                /* 0x00605B38 */
    uint32_t table70a8dc[1140];             /* 0x0070A8DC */
    ShipPlayerResetRecord ships[10];  /* 0x009783D8 */
    int32_t walkerSequenceBcd5f4;          /* 0x00BCD5F4 */
    char cheatText[256];                    /* 0x007027EC */
    /* 0x005E44A8: the five warning positions, {300, 30 + 25 * i} in the
       pinned EXE; 0x004E2AB0 rewrites the x of each. */
    CityWarningPositions warningPositions;
};

static void *Cell(const WindowsCustomScenario *c, uint32_t address,
    uint32_t bytes)
{
    void *const p = SavedSceneNativeAddress(c->storage, address,
        bytes);
    if (p == NULL) {
        char text[80];
        snprintf(text, sizeof text,
            "LostTomb: custom-scenario cell 0x%08X (%u bytes) unresolved\n",
            (unsigned)address, (unsigned)bytes);
        WindowsDiagnosticLog(text);
    }
    return p;
}

/* A cell the host may not own: the reset skips NULL, so a miss is silent. */
static void *OptionalCell(const WindowsCustomScenario *c,
    uint32_t address, uint32_t bytes)
{
    return SavedSceneNativeAddress(c->storage, address, bytes);
}

/* ---- 0x004D4AE0 -------------------------------------------------------- */

/* 0x00562370 is strcmp; it returns nonzero when the name is not "MAPS". */
static int32_t ValidateMapHeader(void *userData, const void *header,
    const void *expected)
{
    (void)userData;
    return strcmp((const char *)header, (const char *)expected) != 0;
}

static void FreeRouteSamples(void *userData, void *samples)
{
    WindowsCustomScenario *const c = userData;
    const SavedGameReadOperations *const ops = &c->reader->operations;
    ops->freeRouteSamples(ops->routeUserData != NULL ?
        ops->routeUserData : ops->userData, samples);
}

static void RebuildRoute(void *userData, EditorRoute *route)
{
    WindowsCustomScenario *const c = userData;
    const SavedGameReadOperations *const ops = &c->reader->operations;
    ops->rebuildRoute(ops->routeUserData != NULL ?
        ops->routeUserData : ops->userData, route);
}

/* The version upgrades are the saved-game reader's own: 0x004D4AE0 calls
   the same natives the saved-game read 0x004D41E0 does. */
static void RunUpgrade(WindowsCustomScenario *c,
    enum SavedGameUpgrade step)
{
    const SavedGameReadOperations *const ops = &c->reader->operations;
    ops->upgrade[step](ops->upgradeUserData[step] != NULL ?
        ops->upgradeUserData[step] : ops->userData);
}

static void Upgrade76(void *u) { RunUpgrade(u, SaveV76); }
static void Upgrade7f(void *u) { RunUpgrade(u, SaveV7f); }
static void Upgrade90(void *u) { RunUpgrade(u, SaveV90); }
static void Upgrade98(void *u) { RunUpgrade(u, SaveV98); }
static void Upgrade99(void *u) { RunUpgrade(u, SaveV99); }
static void Upgrade9bFirst(void *u)
{ RunUpgrade(u, SaveV9bBuildings); }
static void Upgrade9bSecond(void *u)
{ RunUpgrade(u, SaveV9bWords); }
static void Upgrade9c(void *u) { RunUpgrade(u, SaveV9c); }

/* 0x004BD330 with ECX = 0x00D38360, the floodplain settings. */
static void Upgrade7d(void *userData)
{
    WindowsCustomScenario *const c = userData;
    FloodplainSettingsSetDefaults(c->storage->view.floodplainSettings);
}

static int32_t BindDescriptors(WindowsCustomScenario *c)
{
    const ChunkDescriptor *const schema = c->reader->io.schema;
    uint32_t index;

    memset(c->descriptors, 0, sizeof(c->descriptors));
    c->descriptors[0] = (ChunkDescriptor){0, c->mapName, 4, 1, NULL};
    for (index = 1; index < MapDescriptors; ++index) {
        const struct MapChunk *const m = &mapChunks[index];
        ChunkDescriptor *const d = &c->descriptors[index];
        d->codec = m->codec;
        d->elementSize = (int32_t)m->elementSize;
        d->elementCount = (int32_t)m->elementCount;
        if (m->savedChunk == 0) continue;
        {
            const ChunkDescriptor *const s = &schema[m->savedChunk];
            if (s->destination == NULL || (uint32_t)s->elementSize *
                    (uint32_t)s->elementCount !=
                    m->elementSize * m->elementCount)
                return 0;
            d->destination = s->destination;
            d->migrations = m->savedChunk == 136 ? s->migrations : NULL;
        }
    }
    return 1;
}

/* ---- 0x004D5820 -------------------------------------------------------- */

/* The saved-game load reads its chunks through the CRT descriptor; the map
   load opens its file there too, so its reads take the same path. */
static int32_t ReadChunk(void *userData, int32_t file, void *out,
    uint32_t byteCount)
{
    WindowsCustomScenario *const c = userData;
    return CrtReadDescriptorLive(&c->inputs.host->crt.read,
        (uint32_t)file, out, byteCount);
}

/* 0x00568EAB, the CRT _open, and 0x005647EB, _close: the chunk reads go
   through the CRT descriptor, so the file is opened there too. */
static int32_t CrtOpen(void *userData, const char *path, uint32_t flags)
{
    (void)userData;
    return (int32_t)CrtOpenDefaultSharing(
        WindowsCrtRuntimeOpenShared, path, flags, 0);
}

static int32_t CrtClose(void *userData, int32_t file)
{
    WindowsCustomScenario *const c = userData;
    return CrtCloseDescriptor(&c->inputs.host->crt.lowio,
        (uint32_t)file);
}

static int32_t CrtSize(void *userData, int32_t file)
{
    (void)userData; (void)file;
    return -1;
}

static void RestoreDirectory(void *userData)
{
    WindowsCustomScenario *const c = userData;
    FileDirectoryReset(&c->inputs.host->directoryReset);
}

static void LoadScenarioSettings(void *userData)
{
    Upgrade7d(userData);
}

static void ParseMapFile(void *userData, int32_t file)
{
    WindowsCustomScenario *const c = userData;
    ScenarioStateRead(&c->stateRead, file);
}

static void InitializeMapAssets(void *userData)
{
    WindowsCustomScenario *const c = userData;
    MissionScene *const scene = c->inputs.scene;
    (void)MissionSceneRunInitStep(scene,
        InitMonumentScripts);
    (void)MissionSceneRunInitStep(scene,
        InitExtraScripts);
    (void)MissionSceneRunInitStep(scene,
        InitEnemyProperties);
}

/* 0x004F78A0(1) through 0x0056133C runs only when 0x00605A3C is 1, the
   editor, which this host does not run. The ratings bind 0x004F78A0 in the
   simulation; this editor arm reports once and keeps the cell. */
static int32_t CalculateMonumentRating(void *userData, int32_t factor)
{
    WindowsCustomScenario *const c = userData;
    (void)factor;
    if (c->ratingReported == 0) {
        c->ratingReported = 1;
        WindowsDiagnosticLog(
            "LostTomb: map load monument rating 0x004F78A0 unbound\n");
    }
    return *c->mapFile.storedMonumentRating;
}

/* ---- 0x004DE600 ---- */

static void ResetGrids(void *userData)
{
    WindowsCustomScenario *const c = userData;
    c->inputs.resetGrids(c->inputs.runtime);
}

static void RemoveExtension(void *userData, char *buffer)
{
    (void)userData;
    FileRemoveExtension(buffer); /* 0x004CE3A0 */
}

static void CopyExtension(void *userData, const char *source,
    char *destination, int32_t count)
{
    (void)userData;
    MemoryCopyForward((const unsigned char *)source, /* 0x004CBEA0 */
        (unsigned char *)destination, count);
}

static void AppendExtension(void *userData, char *buffer)
{
    WindowsCustomScenario *const c = userData;
    FileAppendExtension(&c->inputs.host->filePath, buffer); /* 0x004CE3C0 */
}

static int32_t LoadFile(void *userData, const char *path, int32_t mode)
{
    return WindowsCustomScenarioLoadMapFile(userData, path, mode);
}

/* 0x00444A80 reaches the empire objects 0x0077F748 through 0x00444A00,
   0x00443000, 0x00443040 and 0x00444A40. */
static int32_t TradeAmount(void *userData, int32_t city, int32_t resource)
{
    const WindowsCustomScenario *const c = userData;
    return EmpireObjectTradeAmount((const EmpireObjectRecord *)
        (const void *)c->storage->view.empireObjects, city, resource);
}

static int32_t CitySells(void *userData, int32_t city, int32_t resource)
{
    const WindowsCustomScenario *const c = userData;
    return (int32_t)EmpireObjectCitySellsResource(
        (const EmpireObjectRecord *)(const void *)c->storage->view.empireObjects,
        city, (uint32_t)resource);
}

static int32_t CityBuys(void *userData, int32_t city, int32_t resource)
{
    const WindowsCustomScenario *const c = userData;
    return (int32_t)EmpireObjectCityBuysResource(
        (const EmpireObjectRecord *)(const void *)c->storage->view.empireObjects,
        city, (uint32_t)resource);
}

static void PermissionSet(void *userData, int32_t city, int32_t resource,
    int32_t value)
{
    WindowsCustomScenario *const c = userData;
    EditorPermissionSet(&c->permissions, city, resource, value);
}

static void NormalizePermissions(void *userData)
{
    WindowsCustomScenario *const c = userData;
    EditorCityNormalizePermissions(&c->cities);
}

static void InitializeMapGrid(void *userData)
{
    WindowsCustomScenario *const c = userData;
    (void)MissionSceneRunInitStep(c->inputs.scene,
        InitMapGrid); /* 0x0046F7B0 */
}

static uint8_t MapInside(void *userData, int32_t x, int32_t y)
{
    const SavedGameInitializeOperations *const ops =
        MissionSceneInitialize(
            ((WindowsCustomScenario *)userData)->inputs.scene)->operations;
    return ops->mapInside(ops->userData, x, y); /* 0x0046F930 */
}

static void InitializeTextField(void *userData, int32_t field,
    const char *text, int32_t maxLength, int32_t width, int32_t restrictPunctuation,
    uint32_t font)
{
    WindowsCustomScenario *const c = userData;
    TextInputFieldInitialize(&c->inputs.host->textInput, field, /* 0x004CC560 */
        (char *)(uintptr_t)text, maxLength, width, (uint8_t)restrictPunctuation, font);
}

static void CalculateLookup(void *userData, int32_t orientation,
    int32_t argument)
{
    const SavedGameInitializeOperations *const ops =
        MissionSceneInitialize(
            ((WindowsCustomScenario *)userData)->inputs.scene)->operations;
    ops->calculateLookup(ops->userData, orientation, argument); /* 0x00430530 */
}

/* The editor arm of 0x004DE600 (0x004BB090, then 0x004BBD40 on the river
   entry) runs when 0x00605A3C is 1: the front menu's Mission Editor row
   0x00418051 sets it before the editor's map selection. */
static int32_t BindReservedWalkers(WindowsCustomScenario *c)
{
    WalkerCreateContext *const create =
        WindowsSimulationWalkerCreate(c->inputs.simulation);
    if (create == NULL) {
        if (c->editorReported == 0) {
            c->editorReported = 1;
            WindowsDiagnosticLog(
                "LostTomb: editor reserved walkers 0x004BB090 need the walker owner\n");
        }
        return 0;
    }
    c->reservedWalkers = (WalkerReservedInitContext){
        .walkerCreate = create, .invasionReset = &c->invasionReset,
        .clearedCounter = &c->walkerSequenceBcd5f4};
    return 1;
}
static void EditorPrepare(void *userData)
{
    WindowsCustomScenario *const c = userData;
    if (BindReservedWalkers(c))
        WalkerReservedInitialize(&c->reservedWalkers); /* 0x004BB090 */
}
static void SetRiverEntry(void *userData, int16_t x, int16_t y, int32_t enabled);
static void EditorCenter(void *userData, int16_t x, int16_t y, int32_t mode)
{
    SetRiverEntry(userData, x, y, mode); /* 0x004BBD40 */
}

static void ReportStep(WindowsCustomScenario *c, int32_t slot,
    uint32_t address)
{
    char line[80];
    if (c->stepReported[slot]) return;
    c->stepReported[slot] = 1;
    snprintf(line, sizeof line,
        "LostTomb: custom map load step 0x%08X unbound\n", (unsigned)address);
    WindowsDiagnosticLog(line);
}

static void SimulationStep(WindowsCustomScenario *c, int32_t slot,
    uint32_t address)
{
    if (!WindowsSimulationMapLoadStep(c->inputs.simulation, address,
            &c->distance))
        ReportStep(c, slot, address);
}

static void SceneStep(WindowsCustomScenario *c, int32_t slot,
    int32_t step, uint32_t address)
{
    if (!MissionSceneRunInitStep(c->inputs.scene, step))
        ReportStep(c, slot, address);
}

/* 0x004860D0 runs inside 0x004D5980 before the event reset; both draw
   from the one game generator. */
static void UpdateMap(void *userData)
{
    WindowsCustomScenario *const c = userData;
    SimulationStep(c, 2, 0x004860D0u);
}

static void FloodWalkers(void *u) { SimulationStep(u, 0, 0x004BBC10u); }
static void Herds(void *u) { SimulationStep(u, 1, 0x004BB3F0u); }
static void MapLoadReset(void *userData)
{
    WindowsCustomScenario *const c = userData;
    if (!MissionSceneMapLoadReset(c->inputs.scene,
            &c->inputs.host->gameRandomGenerator, c, UpdateMap)) {
        ReportStep(c, 3, 0x004D5980u);
    }
}
static void MapTiles(void *u) { SceneStep(u, 4, InitMapTiles, 0x004DEA50u); }
static void NativeSettlements(void *u) { SimulationStep(u, 5, 0x0046D480u); }
static void MapBounds(void *u) { SceneStep(u, 6, InitMapBounds, 0x004DDF90u); }
static void CameraBounds(void *u) { SceneStep(u, 7, InitCameraBounds, 0x004DE080u); }
static void RouteReset(void *u) { SceneStep(u, 8, InitRouteReset, 0x00517A20u); }
static void WaterRoutes(void *u) { SceneStep(u, 9, InitWaterRoutes, 0x005178B0u); }
static void CitizenRoutes(void *u) { SceneStep(u, 10, InitCitizenRoutes, 0x00517370u); }
static void NoncitizenRoutes(void *u)
{ SceneStep(u, 11, InitNoncitizenRoutes, 0x00517660u); }
static void WallRoutes(void *u) { SceneStep(u, 12, InitWallRoutes, 0x005178E0u); }

static int32_t BindLoadMap(WindowsCustomScenario *c)
{
    SavedGameInitializeContext *const init =
        MissionSceneInitialize(c->inputs.scene);
    ScenarioLoadMapContext *const m = &c->loadMap;
    WindowsStartupHost *const host = c->inputs.host;
    if (c->inputs.resetGrids == NULL || c->inputs.simulation == NULL ||
        c->inputs.construction == NULL || init->operations == NULL ||
        init->scenarioGeometry == NULL || init->geometry == NULL ||
        init->invasionX == NULL || init->invasionY == NULL ||
        init->diamondXMin == NULL || init->diamondYMin == NULL ||
        init->cityViewOrientation == NULL || host->spriteTags == NULL ||
        host->gameRandomGenerator.values == NULL ||
        host->gameRandomGenerator.pool == NULL ||
        host->gameRandomGenerator.poolIndex == NULL ||
        c->storage->view.empireObjects == NULL)
        return 0;
    WindowsCityConstructionDistanceCells(c->inputs.construction,
        &c->distance.distanceX, &c->distance.distanceY);
    c->permissions = (EditorPermissionState){
        .records = (EditorPermissionRecord *)(void *)c->storage->view.empireObjects};
    c->cities = (EditorCityDetailState){
        .cities = (EditorCityRecord *)(void *)c->storage->view.empireObjects,
        .tradeAmount = TradeAmount, .citySells = CitySells,
        .cityBuys = CityBuys, .permissionSet = PermissionSet, .userData = c};
    *m = (ScenarioLoadMapContext){
        .userData = c,
        .resetBeforeLoad = ResetGrids,          /* 0x0046FA40 */
        .directoryCapture = RemoveExtension,
        .selectFilename = CopyExtension,
        .directoryRestore = AppendExtension,
        .pathPrefix = "maps\\",                   /* 0x0057626C */
        .filenameSource = "map",                  /* 0x00576274 */
        .directoryBuffer = Cell(c, 0x00e37078u, 64),
        .selectedFilename = host->filePath.extension, /* 0x00E38AEC */
        .loadMapFile = LoadFile,                /* 0x004D5820 */
        .afterFileLoad = NormalizePermissions,  /* 0x00444A80 */
        .scenarioCoordinates = (const uint32_t *)(const void *)init->scenarioGeometry,
        .activeCoordinates = (uint32_t *)(void *)init->geometry, /* 0x00BCA2D0 */
        .initializeMapPosition = InitializeMapGrid,
        .pointX = init->invasionX,               /* 0x00784BC0 */
        .pointY = init->invasionY,               /* 0x00784BE0 */
        .pointCount = 16,
        .mapOriginX = init->diamondXMin,       /* 0x00BCA2E8 */
        .mapOriginY = init->diamondYMin,       /* 0x00BCA2EC */
        .validMapPoint = MapInside,
        .drawText = InitializeTextField,
        .title = Cell(c, 0x00784914u, 64),
        .description = Cell(c, 0x00784954u, 512),
        .textColor = &host->spriteTags[634].imageIndex, /* 0x00F56F84 */
        .calculateLookup = CalculateLookup,
        .orientation = (const uint32_t *)(const void *)init->cityViewOrientation, /* 0x00E94E04 */
        .editorMode = c->inputs.editorMode,
        .editorPrepare = EditorPrepare,
        .editorBounds = Cell(c, 0x00784c8cu, 8),
        .editorCenter = EditorCenter,
        .finalSteps = {FloodWalkers, Herds, MapLoadReset, MapTiles,
            NativeSettlements, MapBounds, CameraBounds, RouteReset,
            WaterRoutes, CitizenRoutes, NoncitizenRoutes, WallRoutes}};
    return m->directoryBuffer != NULL && m->title != NULL &&
        m->description != NULL && m->editorBounds != NULL &&
        c->distance.distanceX != NULL;
}

/* ---- 0x004DE820 ---- */

static void LoadMapStep(void *userData)
{
    WindowsCustomScenarioLoadMap(userData); /* 0x004DE600 */
}

static void CopyScenarioData(void *userData, const void *source,
    void *destination, uint32_t count)
{
    (void)userData;
    MemoryCopyForwardWords64(source, destination, (int)count); /* 0x0040F860 */
}

static void SetRiverEntry(void *userData, int16_t x, int16_t y, int32_t enabled)
{
    WindowsCustomScenario *const c = userData;
    if (WindowsSimulationSetRiverEntry(c->inputs.simulation, x, y,
            enabled) || c->riverReported) return;
    c->riverReported = 1;
    WindowsDiagnosticLog(
        "LostTomb: custom map load step 0x004BBD40 unbound\n");
}

static void ResetScenarioRecords(void *userData)
{
    WindowsCustomScenario *const c = userData;
    EditorRecordPoolClear(Cell(c, 0x0077af00u, 0x2260), /* 0x00444B10 */
        Cell(c, 0x0077aefcu, 4));
}

static void HostEmpireScrollBounds(void *userData)
{
    WindowsCustomScenario *const c = userData;
    EmpireCheckScrollBoundariesBorrowed(&c->scrollBounds); /* 0x00442800 */
}

static void BuildingMenu(void *u) { SceneStep(u, 13, InitBuildingMenu, 0x00404350u); }
static void Sidebar(void *u) { SceneStep(u, 14, InitSidebar, 0x004051A0u); }

/* 0x005D2A10..0x005D2A20: the empire map's content size and insets. */
static const int32_t empireBounds[5] = {1200, 1600, 16, 16, 130};

static int32_t BindInitCustom(WindowsCustomScenario *c)
{
    SavedGameInitializeContext *const init =
        MissionSceneInitialize(c->inputs.scene);
    const SavedSceneViews *const v = &c->storage->view;
    CampaignMissionEntry *const entry =
        MissionSceneEntry(c->inputs.scene);
    WindowsStartupHost *const host = c->inputs.host;
    ScenarioInitCustomContext *const m = &c->initCustom;
    if (entry == NULL || entry->start == NULL ||
        entry->start->difficultyPercentages == NULL ||
        v->currentPlayer == NULL || v->players == NULL ||
        v->empireCities == NULL || v->routes == NULL)
        return 0;
    c->cityInit = (EmpireCityInitContext){
        .objects = (EmpireObjectRecord *)(void *)v->empireObjects,
        .cities = (EmpireCityRecord *)(void *)v->empireCities, /* 0x0077DE00 */
        .routes = (const EmpireRouteRecord *)(const void *)v->routes, /* 0x00776FB0 */
        .tradeAmounts = Cell(c, 0x0077592cu, 20 * sizeof(EmpireTradeAmounts)),
        .tradeAmountDefaults = Cell(c, 0x0077646cu, 20 * sizeof(EmpireTradeAmounts))};
    c->scrollBounds = (EmpireScrollBorrowedBounds){
        .x = Cell(c, 0x00775910u, 4), .y = Cell(c, 0x0077590cu, 4),
        .contentWidth = &empireBounds[0], .contentHeight = &empireBounds[1],
        .horizontalInset = &empireBounds[2], .topInset = &empireBounds[3],
        .bottomInset = &empireBounds[4],
        .windowWidth = &host->graphics.renderWidth,   /* 0x00E38D9C */
        .windowHeight = &host->graphics.renderHeight}; /* 0x00E38D98 */
    *m = (ScenarioInitCustomContext){
        .userData = c,
        .currentPlayer = v->currentPlayer,         /* 0x00EAAC28 */
        .loadMap = LoadMapStep,
        .normalizeScenarioData = CopyScenarioData,
        .scenarioData = Cell(c, 0x007848d8u, 0x638),
        .editorMode = c->inputs.editorMode,
        .riverEntryExit = Cell(c, 0x00784c8cu, 8),
        .setRiverEntry = SetRiverEntry,          /* 0x004BBD40 */
        .postLoadSteps = {WaterRoutes, CitizenRoutes, NoncitizenRoutes,
            WallRoutes},
        .exitCoordinates = Cell(c, 0x00784c64u, 4),
        .quakeCoordinates = Cell(c, 0x00784c68u, 4),
        .mapWidth = (const uint32_t *)(const void *)&init->geometry->width,
        .mapHeight = (const uint32_t *)(const void *)&init->geometry->height,
        .mapGridStart = (const uint32_t *)(const void *)&init->geometry->gridStart,
        .players = v->players,                       /* 0x00EA1870 */
        .empireCityInit = &c->cityInit,           /* 0x00444720 */
        /* 0x00E39080. The difficulty the player chose is the settings
           cell, which 0x005405B0 also reads; the saved chunk holding the
           same address is the loaded game's copy. */
        .difficultyIndex = (const uint32_t *)(const void *)&host->settings.difficulty,
        .difficultyPercentages = entry->start->difficultyPercentages, /* 0x005D1960 */
        .initialFunds = Cell(c, 0x007848f8u, 4),
        .scenarioStartYear = Cell(c, 0x007848d8u, 2),
        .scenarioClimate = Cell(c, 0x007848dcu, 2),
        .housingGoalEnabled = Cell(c, 0x00784c48u, 4),
        .housingGoalYears = Cell(c, 0x00784c4cu, 4),
        .monumentGoalEnabled = Cell(c, 0x00784c50u, 4),
        .monumentGoalYears = Cell(c, 0x00784c54u, 4),
        .currentYear = Cell(c, 0x0078d7bcu, 4),
        .maximumYear = Cell(c, 0x0078d7b8u, 4),
        .currentClimate = init->currentClimate,     /* 0x00784F10 */
        .resetScenarioRecords = ResetScenarioRecords,
        .scrollByClimate = Cell(c, 0x007843d8u, 3 * 32),
        .scrollClimateStride = 32,
        .scrollX = c->scrollBounds.x, .scrollY = c->scrollBounds.y,
        .finalSteps = {HostEmpireScrollBounds, BuildingMenu, Sidebar}};
    return c->cityInit.tradeAmounts != NULL &&
        c->cityInit.tradeAmountDefaults != NULL &&
        c->scrollBounds.x != NULL && c->scrollBounds.y != NULL &&
        m->scenarioData != NULL && m->riverEntryExit != NULL &&
        m->exitCoordinates != NULL && m->quakeCoordinates != NULL &&
        m->initialFunds != NULL && m->scenarioStartYear != NULL &&
        m->scenarioClimate != NULL && m->housingGoalEnabled != NULL &&
        m->housingGoalYears != NULL && m->monumentGoalEnabled != NULL &&
        m->monumentGoalYears != NULL && m->currentYear != NULL &&
        m->maximumYear != NULL && m->scrollByClimate != NULL &&
        Cell(c, 0x0077af00u, 0x2260) != NULL && Cell(c, 0x0077aefcu, 4) != NULL;
}

/* ---- 0x00540A10 ---- */

static WindowsCustomScenario *Self(void *userData) { return userData; }

static void MessageReset(void *u)
{
    CityMessageInitializeScenario( /* 0x004E1770 */
        MissionSceneMessages(Self(u)->inputs.scene));
}
static void GameStateInit(void *u)
{
    WindowsCustomScenario *const c = u;
    const int32_t *const collapsed =
        WindowsCityUiCollapsedCell(c->inputs.host);
    /* 0x00540B50 reads 0x00F53F78 when it runs. */
    c->gameState.viewportMode = collapsed != NULL ? *collapsed : 0;
    /* 0x004E2AB0 reads 0x00E38DB0 when it runs. */
    c->warningClear.screenWidth = c->inputs.host->graphics.screenWidth;
    GameStateInitialize(&c->gameState);
}
static void TablesClear(void *u)
{
    NativeTablesClear0040f250(Self(u)->table605a6c, Self(u)->table605b38);
}
static void CitySound(void *u) { SceneStep(u, 15, InitCitySound, 0x0041D730u); }
static void StatePair(void *u) { SceneStep(u, 16, InitStatePair, 0x0041DF60u); }
static void FillOnes(void *u) { NativeFillOnes00404330(Self(u)->table70a8dc); }
static void BuildingsClear(void *u)
{
    WindowsCustomScenario *const c = u;
    BuildingClearAll(c->storage->view.buildings, /* 0x0046A230 */
        Cell(c, 0x0078d78cu, 4), Cell(c, 0x0078d7b4u, 4));
}
static void StoragesClear(void *u)
{
    WindowsCustomScenario *const c = u;
    BuildingStorageClearAll(Cell(c, 0x007900b8u, /* 0x0046B0E0 */
        BuildingStorageCount * sizeof(BuildingStorageRecord)));
}
static void FerryQueuesClear(void *u)
{
    WindowsCustomScenario *const c = u;
    FerryQueuesClearAll(Cell(c, 0x00eaaf68u, /* 0x0046EFB0 */
        FerryQueueCount * sizeof(FerryQueueRecord)));
}
static void FerryPathsClear(void *u)
{
    WindowsCustomScenario *const c = u;
    FerryPathsClearAll(Cell(c, 0x009784d8u, /* 0x0046F120 */
        FerryQueueCount * sizeof(FerryPathRecord)));
}
static void ShipsReset(void *u) { NativeShipRecordsReset0046a260(Self(u)->ships); }
static void WalkersClear(void *u)
{
    WindowsCustomScenario *const c = u;
    WindowsSimulationNewGameCellsContext cells;
    WindowsSimulationNewGameCells(c->inputs.simulation, &cells);
    WalkerInitScenario(c->storage->view.walkers, /* 0x004B4760 */
        cells.highestWalker, &c->walkerSequenceBcd5f4);
}
static void FormationsClear(void *u)
{
    WindowsCustomScenario *const c = u;
    FormationClearAll(Cell(c, 0x00bcb9c8u, /* 0x004B8290 */
        50 * sizeof(FormationTotalsRecord)), Cell(c, 0x00bcb9bcu, 4),
        Cell(c, 0x00bcb9b8u, 4), Cell(c, 0x00bcb9b4u, 4));
}
static void LargeTablesClear(void *u)
{
    WindowsCustomScenario *const c = u;
    NativeLargeTablesClear004b32a0( /* 0x004B32A0 */
        Cell(c, 0x00c8ad38u, 125000u * 4u), Cell(c, 0x00d04e58u, 500u * 4u));
}
static void InitializeCustom(void *u) { WindowsCustomScenarioInit(u); }

/* ---- 0x004DE430, the editor's map reset ---- */

/* 0x005E2A64: width, height, grid start and border of the six map sizes. */
static const EditorMapSize editorMapSizes[6] = {
    {56, 56, 19694, 172}, {84, 84, 16488, 144}, {112, 112, 13282, 116},
    {140, 140, 10076, 88}, {170, 170, 6641, 58}, {226, 226, 229, 2}};

/* The reset's values reach the scenario record before 0x0046F7B0 reads the
   live geometry: the size into 0x00784904 and 0x00BCA2D0, and -1 into the
   entry, exit, quake and river points, the invasion points and the
   short, fishing, wide and sea-landing point lists. */
static void MapResetRows(void *u)
{
    InitializeMapGrid(u); /* 0x0046F7B0 */
}
static void MapResetSetup(void *u, int32_t orientation, int32_t mode)
{
    CalculateLookup(u, orientation, mode); /* 0x00430530 */
}
static void MapResetConnect(void *u, int32_t left, int32_t top,
    int32_t right, int32_t bottom, int32_t first, int32_t second)
{
    WindowsCustomScenario *const c = u;
    MapRefreshEmptyRegion(MissionSceneSurface(c->inputs.scene),
        left, top, right, bottom, (uint8_t)first, (uint8_t)second); /* 0x004767D0 */
}
/* 0x004DE430 for map size `size` (0..5). */
static void EditorMapResetSize(WindowsCustomScenario *c, int32_t size)
{
    SavedGameInitializeContext *const init =
        MissionSceneInitialize(c->inputs.scene);
    const CityViewContext *const view =
        MissionSceneView(c->inputs.scene);
    EditorMapResetState *const s = &c->mapReset;
    *s = (EditorMapResetState){
        .sizes = editorMapSizes,
        .metadata = (ScenarioMetadata *)(void *)c->storage->view.metadata,
        .geometry = init->geometry,
        .grid = {.height = &init->geometry->height,
            .rowLeft = MissionSceneRowXStart(c->inputs.scene),
            .rowRight = MissionSceneRowXEnd(c->inputs.scene),
            .rowOffsets = MissionSceneRowStartOffset(c->inputs.scene),
            .images = SavedSceneNativeSymbol(c->storage,
                SceneNativeImageGrid, 228u * 228u * 4u)},
        .orientation = init->cityViewOrientation,
        .cameraX = view->state->cameraX, .cameraY = view->state->cameraY,
        .mapViewOrientation = init->mapViewOrientation,
        .prepareRows = MapResetRows, .prepareOffsets = ResetGrids,
        .setupMap = MapResetSetup, .connectMap = MapResetConnect,
        .refreshTerrain = MapBounds, .refreshRegions = CameraBounds,
        .refreshEditor = RouteReset, .refreshImages = CitizenRoutes,
        .refreshEdges = NoncitizenRoutes, .refreshFinal = WallRoutes,
        .userData = c};
    if (s->grid.images == NULL || c->storage->view.metadata == NULL) {
        ReportStep(c, 13, 0x004DE430u);
        return;
    }
    EditorMapReset(s, size);
}
/* 0x00540A10 calls 0x004DE430 with size 3 before 0x00443EA0. */
static void HostEditorMapReset(void *u) { EditorMapResetSize(u, 3); }
static int32_t EditorNewMap(void *u, int32_t size, int32_t editorRecords)
{
    return WindowsCustomScenarioEditorNewMap(u, size, editorRecords);
}

/* ---- The empire file (0x00443EA0) ------------------------------------- */
/* The file names 0x005D2A24 ("Pharaoh.emp", 0x005D2EB4) and 0x005D2A28
   ("Pharaoh2.emp", 0x005D2EA4) and the open mode 0x005D2EC0. */
static const char *const empireFileFirst = "Pharaoh.emp";
static const char *const empireFileSecond = "Pharaoh2.emp";
static const char empireFileMode[] = "r+b";

static int32_t EmpireHandleRead(void *userData, int32_t file,
    void *out, uint32_t bytes)
{
    (void)userData;
    return WindowsStartupHandleRead(file, out, bytes);
}
static int32_t EmpireHandleSeek(void *userData, int32_t file,
    int32_t offset, int32_t origin)
{
    (void)userData;
    return WindowsStartupHandleSeek(file, offset, origin);
}
/* 0x00568EAB, 0x005664D5 and 0x005647EB behind the append 0x004CE980;
   its seek is 0x005662E3. */
static int32_t EmpireCrtOpen(void *userData, const char *path,
    uint32_t flags, uint32_t permissions)
{
    (void)userData;
    return (int32_t)CrtOpenDefaultSharing(
        WindowsCrtRuntimeOpenShared, path, flags, permissions);
}
static int32_t EmpireCrtWrite(void *userData, int32_t file,
    const void *buffer, uint32_t bytes)
{
    WindowsCustomScenario *const c = userData;
    return CrtWriteDescriptorLive(&c->inputs.host->crt.write,
        (uint32_t)file, buffer, bytes);
}
static int32_t EmpireCrtSeek(void *userData, int32_t file,
    int32_t offset, int32_t origin)
{
    WindowsCustomScenario *const c = userData;
    return (int32_t)CrtSeekDescriptor(&c->inputs.host->crt.lowio,
        (uint32_t)file, offset, (uint32_t)origin);
}
static void EmpireReadPart(void *u, const char *file, void *buffer,
    int32_t size, int32_t offset) /* 0x004CE480 */
{
    WindowsCustomScenario *const c = u;
    (void)FileReadPart(&c->empireRead, file, buffer, size, offset);
}
static void EmpireAppend(void *u, const char *file, const void *buffer,
    int32_t size) /* 0x004CE980 */
{
    WindowsCustomScenario *const c = u;
    (void)FileAppend(&c->empireAppend, file, buffer, size);
}
static void EmpireWritePart(void *u, const char *file, const void *buffer,
    int32_t size, int32_t offset) /* 0x004CE920 */
{
    WindowsCustomScenario *const c = u;
    (void)FileWritePart(&c->empireAppend, file, buffer, size, offset);
}
static void EmpireUpgradeFlags(void *u) /* 0x004D19E0 */
{
    WindowsCustomScenario *const c = u;
    GameFileUpgradeEmpireObjectFlags(c->storage->view.empireObjects);
}
static void EmpireFree(void *u, void *block) /* 0x00561A2B */
{
    WindowsCustomScenario *const c = u;
    CrtFree(&c->inputs.host->crt.heap, block);
}
static void *EmpireAllocate(void *u, uint32_t size) /* 0x00561A1D */
{
    WindowsCustomScenario *const c = u;
    return CrtOperatorNew(&c->inputs.host->crt.heap, size);
}
static int32_t EmpireSamples(void *u, uint8_t *route, int32_t from,
    int32_t to, int32_t written) /* 0x00445D10 */
{
    (void)u;
    return EmpireRouteSegmentGenerateSamples(
        (EmpireRouteRecord *)(void *)route, from, to, (uint32_t)written);
}
static void EmpireBindCities(void *u, uint8_t *route) /* 0x00407F90 */
{
    WindowsCustomScenario *const c = u;
    SavedRouteBindCities((EditorRoute *)(void *)route,
        &MissionSceneReader(c->inputs.scene)->routes);
}
static void EmpireObjectImages(void *u) /* 0x00442660 */
{
    WindowsCustomScenario *const c = u;
    EmpireRefreshObjectImages(
        MissionSceneEmpireImages(c->inputs.scene));
}
static void EmpireCityDimensions(void *u) /* 0x004426C0 */
{
    WindowsCustomScenario *const c = u;
    EmpireRefreshCityImageDimensions(
        MissionSceneEmpireImages(c->inputs.scene));
}
static void *EmpireOpen(void *u, const char *file, const char *mode) /* 0x00561A0A */
{
    (void)u;
    return WindowsCrtRuntimeFopen(file, mode);
}
static int32_t EmpireFileNumber(void *u, void *stream) /* 0x0056B22E */
{
    (void)u;
    return (int32_t)CrtStreamDescriptor(
        (const CrtFileStream *)stream);
}
static int32_t EmpireFileLength(void *u, int32_t file) /* 0x0056B1B6 */
{
    WindowsCustomScenario *const c = u;
    return CrtFileLength(&c->inputs.host->crt.lowio, (uint32_t)file);
}
static int32_t EmpireClose(void *u, void *stream) /* 0x00561994 */
{
    (void)u;
    return WindowsCrtRuntimeFclose(stream);
}
static int32_t BindEmpireFile(WindowsCustomScenario *c)
{
    WindowsStartupHost *const h = c->inputs.host;
    SavedGameInitializeContext *const init =
        MissionSceneInitialize(c->inputs.scene);
    c->empireReadOperations = (FileReadPartOperations){
        EmpireHandleSeek, EmpireHandleRead};
    c->empireRead = (FileReadPartContext){&h->fileSize,
        &c->empireReadOperations, c, &h->mediaRoot, &h->directoryReset,
        &h->textSelection, h->mediaRootPath};
    c->empireWriteOperations = (FileWriteOperations){
        EmpireCrtOpen, EmpireCrtWrite, CrtClose};
    c->empireWriter = (FileWriteContext){&c->empireWriteOperations, c};
    c->empireSeekOperations = (FilePositionedWriteOperations){EmpireCrtSeek};
    c->empireAppend = (FilePositionedWriteContext){&c->empireWriter,
        &c->empireSeekOperations};
    c->empireFileOperations = (EmpireFileOperations){.userData = c,
        .readPart = EmpireReadPart, .writePart = EmpireWritePart,
        .upgradeObjectFlags = EmpireUpgradeFlags, .freeMemory = EmpireFree,
        .allocate = EmpireAllocate, .generateSamples = EmpireSamples,
        .bindCities = EmpireBindCities, .refreshObjectImages = EmpireObjectImages,
        .refreshCityDimensions = EmpireCityDimensions, .open = EmpireOpen,
        .fileNumber = EmpireFileNumber, .fileLength = EmpireFileLength,
        .close = EmpireClose, .append = EmpireAppend};
    c->empireFile = (EmpireFileContext){.fileName = &empireFileSecond,
        .firstFileName = &empireFileFirst,
        .slotHeaders = SavedSceneNativeSymbol(c->storage,
            SceneNativeEmpireSlotViews, 40u * 0x20u),
        .currentSlot = init->currentClimate,
        .objects = (uint8_t *)(void *)c->storage->view.empireObjects,
        .routes = (uint8_t *)(void *)c->storage->view.routes,
        .readMode = empireFileMode};
    return c->empireFile.slotHeaders != NULL && c->empireFile.currentSlot != NULL &&
        c->empireFile.objects != NULL && c->empireFile.routes != NULL &&
        MissionSceneEmpireImages(c->inputs.scene) != NULL;
}
/* 0x00443EA0 with 1 (0x00540A10): the second file Pharaoh2.emp. A file of
   the full size is only read; a short one would be padded first. The
   custom map load that follows replaces the objects and routes again. */
static void EditorEmpireFile(void *u)
{
    WindowsCustomScenario *const c = u;
    if (!BindEmpireFile(c)) {
        WindowsDiagnosticLog(
            "LostTomb: editor empire file 0x00443EA0 unbound\n");
        return;
    }
    EmpireFileOpen(&c->empireFile, &c->empireFileOperations, 1);
}

void WindowsCustomScenarioEmpireLoadSlot(void *custom, int32_t slot)
{
    WindowsCustomScenario *const c = custom;
    if (c == NULL || !BindEmpireFile(c)) {
        WindowsDiagnosticLog(
            "LostTomb: empire file slot load 0x00444270 unbound\n");
        return;
    }
    EmpireFileLoadSlot(&c->empireFile, &c->empireFileOperations, slot);
}

static int32_t BindSetup(WindowsCustomScenario *c)
{
    SavedGameInitializeContext *const init =
        MissionSceneInitialize(c->inputs.scene);
    const SavedSceneViews *const v = &c->storage->view;
    WindowsStartupHost *const host = c->inputs.host;
    CampaignMissionEntry *const entry =
        MissionSceneEntry(c->inputs.scene);
    WindowsCityMessages *const messages =
        WindowsSimulationCityMessages(c->inputs.simulation);
    const MissionSceneProgramContext *const program =
        MissionSceneProgram(c->inputs.scene);
    WindowsSimulationNewGameCellsContext sim;
    ScenarioPlayerRuntime *const playerOne = &v->players[1];
    uint32_t i;

    WindowsSimulationNewGameCells(c->inputs.simulation, &sim);
    if (sim.outcome == NULL || messages == NULL || program == NULL ||
        program->surfaceTables == NULL || c->inputs.constructionTool == NULL ||
        entry->start->playerNameDestination == NULL)
        return 0;
    for (i = 0; i < 5; ++i) {
        c->warningPositions[i][0] = 300;
        c->warningPositions[i][1] = (int32_t)(30 + 25 * i);
    }
    c->playerInit = (ScenarioPlayerInitContext){
        .playerRecords = (uint8_t *)(void *)v->players,     /* 0x00EA1870 */
        .word00ea186c = Cell(c, 0x00ea186cu, 2),
        .flag00ea1820 = MissionSceneDerivedFlag(c->inputs.scene)};
    c->invasionReset = (ScenarioInvasionResetContext){
        .eventCount = Cell(c, 0x00785d70u, 4),
        .invasionSearchFlag = sim.invasionSearchFlag,
        .currentEventIndex = sim.currentEventIndex};
    c->invasionReset.events = c->invasionReset.eventCount != NULL ?
        (ScenarioEvent *)(void *)((uint8_t *)(void *)
            c->invasionReset.eventCount + 4) : NULL;
    for (i = 0; i < 5; ++i)
        c->invasionReset.invasionAmounts[i] = Cell(c, 0x00d0562cu + 4u * i, 4);
    for (i = 0; i < 41; ++i)
        c->walkerNames.nameIds[i] = Cell(c, 0x00d05640u + 4u * i, 4);
    c->walkerNames.random = MissionSceneRandom(c->inputs.scene); /* 0x00604950 */
    for (i = 0; i < 17; ++i)
        c->runtimeReset.words78d7a0[i] =
            OptionalCell(c, 0x0078d7a0u + 4u * i, 4);
    for (i = 0; i < 12; ++i)
        c->runtimeReset.words78d5c0[i] =
            OptionalCell(c, 0x0078d5c0u + 4u * i, 4);
    /* 0x0078D5C8/5CC/5DC/5E0 are the simulation's tick-47 counters. */
    c->runtimeReset.words78d5c0[2] = sim.tick47[0];
    c->runtimeReset.words78d5c0[3] = sim.tick47[1];
    c->runtimeReset.words78d5c0[7] = sim.tick47[2];
    c->runtimeReset.words78d5c0[8] = sim.tick47[3];
    c->runtimeReset.word78d78c = Cell(c, 0x0078d78cu, 4);
    /* 0x0078D3EC and 0x0078D4B8 have no cell in this host; the reset skips
       a NULL cell. */
    for (i = 0; i < 51; ++i) {
        c->runtimeReset.words78d3ec[i] =
            OptionalCell(c, 0x0078d3ecu + 4u * i, 4);
        c->runtimeReset.words78d4b8[i] =
            OptionalCell(c, 0x0078d4b8u + 4u * i, 4);
    }
    c->gameStateCells = (GameStateInitState){
        .victoryState = sim.outcome,
        .debugCell78d7dc = (int32_t *)(void *)c->inputs.debug78d7dc,
        .debugCell78d7d8 = (int32_t *)(void *)c->inputs.debug78d7d8,
        .debugCell78d7d4 = (int32_t *)(void *)c->inputs.debug78d7d4,
        .cityViewOrientation = init->cityViewOrientation,
        .mapViewOrientation = init->mapViewOrientation};
    c->textBuffers = (GameStateInitTextBuffers){
        /* 0x00E38E74, the settings record's player name: the cell field 1
           edits once the dispatch binds it. */
        .field1Buffer = host->settings.playerName,
        /* 0x00E37100 belongs to the dispatch, which binds field 2 to it
           after this unit is made; setup reads it then. */
        .fileDialogName = NULL,
        .scenarioMapName = c->loadMap.directoryBuffer,          /* 0x00E37078 */
        .field5Buffer = (char *)(uintptr_t)c->loadMap.title,     /* 0x00784914 */
        .field6Buffer = (char *)(uintptr_t)c->loadMap.description, /* 0x00784954 */
        .cheatInputText = c->cheatText};
    c->warningClear = (CityWarningClearContext){
        .screenWidth = host->graphics.screenWidth,       /* 0x00E38DB0 */
        .warningState = (int32_t *)(void *)messages->warningState, /* 0x00F53F34 */
        .warningPositions = &c->warningPositions,
        .warnings = &messages->warningSlots};              /* 0x00E94E28 */
    c->rings = (MapRingInitContext){
        .ringOffsets = (RingOffsetTables *)(uintptr_t)program->surfaceTables->rings,
        .distanceGridOffsets = (int16_t *)(uintptr_t)program->surfaceTables->distanceOffsets};
    c->gameState = (GameStateInitContext){
        .state = &c->gameStateCells, .textBuffers = &c->textBuffers,
        .textInputState = &host->textInput, .cityWarningClear = &c->warningClear,
        .mapRing = &c->rings,
        .cityView = (CityViewContext *)(uintptr_t)MissionSceneView(c->inputs.scene),
        .randomGenerator = &host->gameRandomGenerator,
        .textFormatPrimary = host->spriteTags[634].imageIndex,    /* 0x00F56F84 */
        .textFormatSecondary = host->spriteTags[637].imageIndex}; /* 0x00F56F9C */
    c->setup = (ScenarioNewGameSetupContext){
        .userData = c,
        .victoryState = sim.outcome, .victoryForced = sim.forceWin,
        .victoryCheated = c->inputs.victoryCheated,
        .editorConstructionTool = (uint32_t *)(void *)c->inputs.constructionTool,
        .playerInit = &c->playerInit,
        .currentPlayer = v->currentPlayer,
        .playerFlag2 = &playerOne->playerActive,        /* 0x00EA624A */
        .playerFlag3 = &playerOne->nativeValue0003,    /* 0x00EA624B */
        .resetStepsBeforeInvasion = {MessageReset, GameStateInit,
            TablesClear, CitySound, StatePair, FillOnes, BuildingsClear,
            StoragesClear, FerryQueuesClear, FerryPathsClear, ShipsReset,
            WalkersClear},
        .invasionReset = &c->invasionReset,               /* 0x004B8C90 */
        .walkerNameInit = &c->walkerNames,               /* 0x004B58D0 */
        .resetStepsAfterWalkerNames = {FormationsClear, LargeTablesClear},
        .runtimeReset = &c->runtimeReset,                 /* 0x00451BE0 */
        .editorMode = c->inputs.editorMode,
        .currentClimate = init->currentClimate,
        .editorStepsBeforeCityInit = {HostEditorMapReset, EditorEmpireFile},
        .empireCityInit = &c->cityInit,
        .editorStepAfterCityInit = ResetScenarioRecords, /* 0x00444B10 */
        .walkerReservedInit = &c->reservedWalkers,          /* 0x004BB090 */
        .initializeCustomScenario = InitializeCustom,    /* 0x004DE820 */
        .currentPlayerName = host->settings.playerName,  /* 0x00E38E74 */
        .playerName = entry->start->playerNameDestination, /* 0x00EA184C */
        .playerNameInitialized = Cell(c, 0x00ea186du, 1),
        .difficultyIndex = (const uint32_t *)(const void *)&host->settings.difficulty,
        .difficultyPercentages = entry->start->difficultyPercentages,
        .playerTreasury = &playerOne->treasury}; /* 0x00EA6254 */
    if (c->playerInit.word00ea186c == NULL || c->invasionReset.eventCount == NULL ||
        c->walkerNames.random == NULL || c->setup.playerNameInitialized == NULL ||
        Cell(c, 0x0078d78cu, 4) == NULL || Cell(c, 0x0078d7b4u, 4) == NULL ||
        Cell(c, 0x007900b8u, BuildingStorageCount *
            sizeof(BuildingStorageRecord)) == NULL ||
        Cell(c, 0x00eaaf68u, FerryQueueCount *
            sizeof(FerryQueueRecord)) == NULL ||
        Cell(c, 0x009784d8u, FerryQueueCount *
            sizeof(FerryPathRecord)) == NULL ||
        Cell(c, 0x00bcb9c8u, 50 * sizeof(FormationTotalsRecord)) == NULL ||
        Cell(c, 0x00bcb9bcu, 4) == NULL || Cell(c, 0x00bcb9b8u, 4) == NULL ||
        Cell(c, 0x00bcb9b4u, 4) == NULL || Cell(c, 0x00c8ad38u, 125000u * 4u) == NULL ||
        Cell(c, 0x00d04e58u, 500u * 4u) == NULL)
        return 0;
    return 1;
}

/* Logs the owner whose context left a cell or callback unresolved. */
static int32_t BindStage(int32_t bound, const char *owner)
{
    if (bound == 0) {
        char text[80];
        snprintf(text, sizeof text,
            "LostTomb: custom-scenario %s context unbound\n", owner);
        WindowsDiagnosticLog(text);
    }
    return bound;
}

static int32_t Bind(WindowsCustomScenario *c)
{
    const SavedSceneStorage *const st = c->storage;
    ScenarioStateReadContext *const s = &c->stateRead;

    if (!BindDescriptors(c)) return 0;
    *s = (ScenarioStateReadContext){
        .chunkIo = &c->reader->io.chunks,
        .descriptors = c->descriptors,
        .header = c->mapName,
        .descriptorCount = c->mapNameExpected,
        .validateHeader = ValidateMapHeader,
        .routes = st->view.routes,
        .routeCount = 50,
        .routeStateWord = Cell(c, 0x007770e4u, 4),
        .routeStateFlag = Cell(c, 0x007770f1u, 1),
        .freeRouteSamples = FreeRouteSamples,
        .rebuildRoute = RebuildRoute,
        .version75Words = Cell(c, 0x00784ce0u, Version75Words * 2),
        .version75WordCount = Version75Words,
        .version75OneCount = Version75Ones,
        .version97Word = Cell(c, 0x00784b94u, 2),
        .upgrade76 = Upgrade76, .upgrade7d = Upgrade7d,
        .upgrade7f = Upgrade7f, .upgrade90 = Upgrade90,
        .upgrade98 = Upgrade98, .upgrade99 = Upgrade99,
        .upgrade9bFirst = Upgrade9bFirst,
        .upgrade9bSecond = Upgrade9bSecond,
        .version9bBytes = Cell(c, 0x00784d3au, Version9bBytes),
        .version9bByteCount = Version9bBytes,
        .upgrade9c = Upgrade9c,
        .lateValueD7b0 = Cell(c, 0x0078d7b0u, 4),
        .lateValueD7a8 = Cell(c, 0x0078d7a8u, 4),
        .lateValueD7a4 = Cell(c, 0x0078d7a4u, 4),
        .lateFlags = Cell(c, 0x00784cbcu, 2),
        .lateValueD7ac = Cell(c, 0x0078d7acu, 4),
        .lateValueD798 = Cell(c, 0x0078d798u, 4),
        .lateValueD7a0 = Cell(c, 0x0078d7a0u, 4),
        .userData = c
    };
    if (s->routes == NULL || s->routeStateWord == NULL ||
        s->routeStateFlag == NULL || s->version75Words == NULL ||
        s->version97Word == NULL || s->version9bBytes == NULL ||
        s->lateValueD7b0 == NULL || s->lateValueD7a8 == NULL ||
        s->lateValueD7a4 == NULL || s->lateFlags == NULL ||
        s->lateValueD7ac == NULL || s->lateValueD798 == NULL ||
        s->lateValueD7a0 == NULL || c->reader->operations.rebuildRoute == NULL ||
        c->reader->operations.freeRouteSamples == NULL)
        return 0;
    {
        static const enum SavedGameUpgrade used[] = {
            SaveV76, SaveV7f, SaveV90,
            SaveV98, SaveV99, SaveV9bBuildings,
            SaveV9bWords, SaveV9c};
        uint32_t i;
        for (i = 0; i < sizeof(used) / sizeof(used[0]); ++i)
            if (c->reader->operations.upgrade[used[i]] == NULL) return 0;
    }

    c->crtFiles = (FileSizeOperations){CrtOpen, CrtSize, CrtClose};
    c->crtFileContext = (FileSizeContext){&c->crtFiles, c};
    c->mapFileOperations = (MapFileLoadOperations){
        c, RestoreDirectory, LoadScenarioSettings, ParseMapFile,
        InitializeMapAssets, CalculateMonumentRating};
    c->mapFile = (MapFileLoadContext){
        .files = &c->crtFileContext,
        .operations = &c->mapFileOperations,
        /* 0x00784F10, the scene's current climate. */
        .currentMapEnvironment = MissionSceneInitialize(
            c->inputs.scene)->currentClimate,
        .selectedEnvironment = Cell(c, 0x007848dcu, 2),
        .ratingUpdateEnabled = c->inputs.editorMode,
        .storedMonumentRating = Cell(c, 0x00784c2cu, 4)
    };
    return c->mapFile.selectedEnvironment != NULL &&
        c->mapFile.currentMapEnvironment != NULL &&
        c->mapFile.ratingUpdateEnabled != NULL &&
        c->mapFile.storedMonumentRating != NULL &&
        BindStage(BindLoadMap(c), "0x004DE600") &&
        BindStage(BindInitCustom(c), "0x004DE820") &&
        BindStage(BindSetup(c), "0x00540A10");
}

WindowsCustomScenario *WindowsCustomScenarioCreate(
    const WindowsCustomScenarioInputs *inputs)
{
    WindowsCustomScenario *c;
    if (inputs == NULL || inputs->host == NULL || inputs->scene == NULL)
        return NULL;
    c = calloc(1, sizeof(*c));
    if (c == NULL) return NULL;
    c->inputs = *inputs;
    c->reader = MissionSceneReader(inputs->scene);
    c->storage = MissionSceneStorage(inputs->scene);
    memcpy(c->mapName, "MAPS", 4);
    memcpy(c->mapNameExpected, "MAPS", 4);
    c->bound = c->reader != NULL && c->storage != NULL && Bind(c);
    if (c->bound == 0)
        WindowsDiagnosticLog(
            "LostTomb: custom-scenario chain has an unresolved cell\n");
    else
        WindowsEditorBindNewMap(c, EditorNewMap);
    return c;
}

void WindowsCustomScenarioLoadMap(WindowsCustomScenario *c)
{
    if (c == NULL || c->bound == 0) return;
    ScenarioLoadMap(&c->loadMap);
}

int32_t WindowsCustomScenarioMapWriteTable(WindowsCustomScenario *c,
    ScenarioWriteChunkLive chunks[WindowsMapChunks], uint8_t **formatName,
    const uint8_t **formatSource)
{
    uint32_t index;
    if (c == NULL || c->bound == 0 || chunks == NULL || formatName == NULL ||
            formatSource == NULL) return 0;
    /* 0x005E17D8 as the short save 0x004D5520 writes it: the load table's
       destinations, codecs and shapes, chunk 0 being the name 0x005E17C4. */
    for (index = 0; index < MapDescriptors; ++index) {
        const ChunkDescriptor *const d = &c->descriptors[index];
        chunks[index] = (ScenarioWriteChunkLive){.compressed = d->codec,
            .data = (const uint8_t *)d->destination, .size = (uint32_t)d->elementSize,
            .count = (uint32_t)d->elementCount};
    }
    *formatName = (uint8_t *)(void *)c->mapName;
    *formatSource = (const uint8_t *)(const void *)c->mapNameExpected;
    return 1;
}

void WindowsCustomScenarioInit(WindowsCustomScenario *c)
{
    if (c == NULL || c->bound == 0) return;
    ScenarioInitCustom(&c->initCustom);
}

int32_t WindowsCustomScenarioSetup(WindowsCustomScenario *c)
{
    if (c == NULL || c->bound == 0) return 0;
    /* The editor arm (0x004DE430, 0x00443EA0, 0x00444720, 0x00444B10,
       0x004BB090) runs when the front menu's Mission Editor row 0x00418051
       set 0x00605A3C. */
    if (*c->inputs.editorMode == EditorModeMapEditor && !BindReservedWalkers(c)) {
        if (c->editorSetupReported == 0) {
            c->editorSetupReported = 1;
            WindowsDiagnosticLog(
                "LostTomb: custom setup editor arm needs the walker owner\n");
        }
        return 0;
    }
    c->textBuffers.fileDialogName = c->inputs.host->textInput.textBuffers[2];
    if (c->textBuffers.fileDialogName == NULL) {
        WindowsDiagnosticLog(
            "LostTomb: custom setup needs the dialog name 0x00E37100\n");
        return 0;
    }
    ScenarioNewGameSetup(&c->setup);
    return 1;
}

int32_t WindowsCustomScenarioBound(const WindowsCustomScenario *c)
{
    return c != NULL && c->bound != 0;
}

void WindowsCustomScenarioDestroy(WindowsCustomScenario *c)
{
    if (c != NULL && c->bound != 0) WindowsEditorBindNewMap(NULL, NULL);
    free(c);
}

/* The select list's New map choice (0x00403950): 0x004DE430, then with the
   editor flag 1 the trader records 0x00444B10 and reserved walkers 0x004BB090. */
int32_t WindowsCustomScenarioEditorNewMap(WindowsCustomScenario *c,
    int32_t size, int32_t editorRecords)
{
    if (c == NULL || c->bound == 0) return 0;
    if (editorRecords && !BindReservedWalkers(c)) return 0;
    EditorMapResetSize(c, size);
    if (editorRecords) {
        ResetScenarioRecords(c);
        EditorPrepare(c);
    }
    return 1;
}

int32_t WindowsCustomScenarioLoadMapFile(
    WindowsCustomScenario *c, const char *path, int32_t mode)
{
    ChunkIoContext *external;
    ChunkRead hostRead;
    void *hostUser;
    int32_t result;
    if (c == NULL || c->bound == 0) return 1;
    external = &c->reader->io.external;
    hostRead = external->readRaw;
    hostUser = external->userData;
    external->readRaw = ReadChunk;
    external->userData = c;
    result = MapFileLoad(&c->mapFile, path, mode);
    external->readRaw = hostRead;
    external->userData = hostUser;
    return result;
}

char *WindowsCustomScenarioCheatText(WindowsCustomScenario *custom)
{
    return custom != NULL ? custom->cheatText : NULL;
}
